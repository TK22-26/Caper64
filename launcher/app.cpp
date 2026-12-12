#include "surface.hpp"
#include "home.hpp"
#include <shlobj.h>
#include "glyphs.hpp"
#include "scooby/frontend_input.hpp"
#include <RmlUi/Core/Elements/ElementFormControl.h>
#include <RmlUi/Core/Elements/ElementFormControlSelect.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <commdlg.h>
#include <windowsx.h>
#include <dwmapi.h>
#include <wrl/client.h>
#include <deque>
#include <map>
#include <sstream>
#include <iomanip>
#include <functional>
#include <cctype>

using namespace scooby;
using namespace scooby::launcher;
using Microsoft::WRL::ComPtr;
namespace {
std::wstring wide(const std::string& s) {
    const int n=MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,s.data(),int(s.size()),nullptr,0);
    if(n<=0 && !s.empty())throw std::runtime_error("Invalid UTF-8 text");
    std::wstring out(n,0);MultiByteToWideChar(CP_UTF8,0,s.data(),int(s.size()),out.data(),n);return out;
}
std::string utf8(const std::wstring& s) {
    const int n=WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),nullptr,0,nullptr,nullptr);
    std::string out(n,0);WideCharToMultiByte(CP_UTF8,0,s.data(),int(s.size()),out.data(),n,nullptr,nullptr);return out;
}
std::wstring quote(const std::wstring& text) {
    std::wstring out=L"\"";unsigned slashes=0;
    for(auto c:text) {if(c==L'\\'){++slashes;continue;}
        if(c==L'\"'){out.append(slashes*2+1,L'\\');out+=c;}else{out.append(slashes,L'\\');out+=c;}slashes=0;}
    out.append(slashes*2,L'\\');return out+L"\"";
}
std::string key_name(int key) {
    if(!key)return "Unbound";UINT scan=MapVirtualKeyW(UINT(key),MAPVK_VK_TO_VSC);
    if(key==VK_UP || key==VK_DOWN || key==VK_LEFT || key==VK_RIGHT || key==VK_INSERT || key==VK_DELETE || key==VK_HOME || key==VK_END || key==VK_PRIOR || key==VK_NEXT)scan|=0x100;
    wchar_t name[128]{};if(GetKeyNameTextW(LONG(scan<<16),name,128))return utf8(name);
    return "Key "+std::to_string(key);
}
std::string icon_button(const std::string& action,const std::string& name,const std::string& icon,bool on=false) {
    return "<button id=\"action-"+action+"\" data-action=\""+action+"\"><img class=\"control-icon\" src=\"art/control-"+icon+(on?"-on.svg":"-off.svg")+"\"/><span>"+escaped(name)+"</span></button>";
}
std::string keyboard_label(int key) {
    if(key>=VK_LEFT && key<=VK_DOWN){static const char* names[]{"Left arrow","Up arrow","Right arrow","Down arrow"};return names[key-VK_LEFT];}
    if(key==VK_SPACE)return "Space bar";
    if((key>='A' && key<='Z') || (key>='0' && key<='9'))return std::string(1,char(key))+" key";
    return key_name(key);
}
std::string keyboard_glyph(int key,bool on) {
    if(!key)return glyph("","",on);
    if(key>=VK_LEFT && key<=VK_DOWN)return glyph(std::string("arrow-")+"LURD"[key-VK_LEFT],"",on);
    return glyph("key",escaped(key==VK_SPACE?"Space":key_name(key)),on);
}
struct Process {
    HANDLE handle=nullptr;fs::path result;
    bool running() const {return handle && WaitForSingleObject(handle,0)==WAIT_TIMEOUT;}
    void close(){if(handle)CloseHandle(handle);handle=nullptr;}
    ~Process(){close();}
};
LRESULT CALLBACK panel_procedure(HWND,UINT,WPARAM,LPARAM);
struct App : Rml::EventListener {
    HWND window=nullptr;
    App* host=nullptr;
    std::map<std::string,std::unique_ptr<App>> panels;
    std::wstring session_name;
    bool waiting_for_frame=false;
    bool chord_ready=false;
    float wheel=0;
    HANDLE instance_lock=INVALID_HANDLE_VALUE,job=nullptr;
    std::unique_ptr<Surface> main_surface,panel_surface;
    Surface* surface=nullptr;
    HWND panel_window=nullptr;
    bool exit_after_play=false;
    Preferences panel_saved;
    bool draft_active=false;
    bool keyboard_tab=false,controller_diagram=false;
    unsigned controller_mask=0;
    int selected_license=0,selected_control=0;
    ULONGLONG binding_started=0,binding_listening=0;
    std::unique_ptr<frontend::Channel> channel;
    fs::path root,profile,executable,service,rom;
    Preferences preferences;
    Process operation,game;
    json catalog;
    std::string page,status="Checking local game files...",operation_name;
    std::deque<std::pair<std::string,std::string>> actions;
    bool manual_pause=false,closing=false,quick_play=false,building=false,invalid_settings=false;
    bool last_active=true;
    int learning=-1,pad_learning=-1;
    bool pad_released=false,home_pad_ready=false;
    ULONGLONG stop_began=0,last_health=0;
    Rml::Element* element(const char* id){
        if(panel_surface)if(auto* e=panel_surface->document()->GetElementById(id))return e;
        return surface->document()->GetElementById(id);
    }
    Surface* active_surface(){return modal()?panel_surface.get():surface;}
    HWND active_window() const{return modal()?panel_window:window;}
    bool settings_page() const{return page=="audio" || page=="video";}
    void cancel_draft(){
        if(draft_active){preferences=panel_saved;draft_active=false;}
    }
    void open_panel(const std::string& name) {
        auto& panel=panels[name];
        if(!panel) {
            panel=std::make_unique<App>();
            panel->host=this; panel->window=window; panel->surface=surface;
            panel->root=root; panel->profile=profile; panel->executable=executable;
        }
        panel->catalog=catalog;
        if(!panel->modal()) {
            panel->preferences=preferences;
            panel->show_page(name);
        }
        if(IsIconic(panel->panel_window))ShowWindow(panel->panel_window,SW_RESTORE);
        SetForegroundWindow(panel->panel_window);
    }
    void hide_panels(){
        for(auto& [name,panel]:panels){
            panel->actions.clear();
            if(panel->modal())panel->show_page("");
        }
    }
    void shutdown_panels(){
        for(auto& [name,panel]:panels){
            panel->panel_surface.reset();
            if(panel->panel_window)DestroyWindow(panel->panel_window);
        }
        panels.clear();
    }
    void update_draft(){
        if(!draft_active)return;
        const bool changed=serialize(preferences)!=serialize(panel_saved);
        auto* apply=element("action-apply");
        if(changed)apply->RemoveAttribute("disabled");else apply->SetAttribute("disabled","");
        apply->SetClass("disabled",!changed);
        label("dialog-note",changed?"Changes not applied yet":"No changes");
        element("dialog-note")->SetClass("dirty",changed);
    }
    void ensure_panel(){
        if(panel_window)return;
        panel_window=CreateWindowExW(0,L"Caper64SettingsWindow",L"Caper64 settings",WS_OVERLAPPEDWINDOW,
            0,0,720,700,window,nullptr,GetModuleHandleW(nullptr),this);
        if(!panel_window)throw std::runtime_error("Cannot create settings window");
        const BOOL dark=TRUE;DwmSetWindowAttribute(panel_window,20,&dark,sizeof(dark));
        SendMessageW(panel_window,WM_SETICON,ICON_BIG,reinterpret_cast<LPARAM>(LoadIconW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1))));
        SendMessageW(panel_window,WM_SETICON,ICON_SMALL,reinterpret_cast<LPARAM>(LoadImageW(GetModuleHandleW(nullptr),MAKEINTRESOURCEW(1),IMAGE_ICON,GetSystemMetrics(SM_CXSMICON),GetSystemMetrics(SM_CYSMICON),LR_DEFAULTCOLOR)));
        panel_surface=std::make_unique<Surface>(panel_window,executable.parent_path()/"ui",profile/"interface.log",true);
        for(const auto* event:{"click","change","mouseover"})panel_surface->document()->AddEventListener(event,this);
    }
    void size_panel(){
        int width=720,height=560;
        if(page=="audio"){width=480;height=324;}
        else if(page=="language"){width=560;height=195+52*int((installed_languages(root).size()+1)/2);}
        else if(page=="controllers"){width=920;height=710;}
        else if(page=="about" || page=="about-licenses"){width=720;height=546;}
        else {if(page!="video")height=420;}
        RECT parent{};GetWindowRect(window,&parent);
        const auto dpi=GetDpiForWindow(window);
        RECT size{0,0,MulDiv(width,dpi,96),MulDiv(height-44,dpi,96)};
        AdjustWindowRectExForDpi(&size,WS_OVERLAPPEDWINDOW,FALSE,0,dpi);
        MONITORINFO monitor{sizeof(monitor)};GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor);
        const int w=std::min(int(size.right-size.left),int(monitor.rcWork.right-monitor.rcWork.left));
        const int h=std::min(int(size.bottom-size.top),int(monitor.rcWork.bottom-monitor.rcWork.top));
        const int x=std::clamp(int((parent.left+parent.right-w)/2),int(monitor.rcWork.left),std::max(int(monitor.rcWork.left),int(monitor.rcWork.right)-w));
        const int y=std::clamp(int((parent.top+parent.bottom-h)/2),int(monitor.rcWork.top),std::max(int(monitor.rcWork.top),int(monitor.rcWork.bottom)-h));
        SetWindowPos(panel_window,nullptr,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE);
        panel_surface->resize();
    }
    unsigned connected_controllers() const {
        unsigned mask=0;
        for(unsigned i=0;i<4;++i){XINPUT_STATE state{};if(XInputGetState(i,&state)==ERROR_SUCCESS)mask|=1u<<i;}
        return mask;
    }
    std::string controller_choices() {
        controller_mask=connected_controllers();
        // Opening the editor or unplugging a pad must not rewrite the
        // device selected in the game menu.
        std::vector<std::pair<int,std::string>> choices{{-1,"First connected"},{0,"Keyboard only"}};
        for(int slot=1;slot<=4;++slot){
            const bool connected=(controller_mask&(1u<<(slot-1)))!=0;
            if(connected || slot==preferences.game.device)
                choices.emplace_back(slot,"Xbox Controller "+std::to_string(slot)+(connected?"":" (offline)"));
        }
        return select("device",preferences.game.device,choices);
    }
    void update_controller_status(){
        const auto mask=connected_controllers();
        if(!keyboard_tab && mask!=controller_mask){
            auto* current=element("setting-device");
            if(current){
                const auto markup=controller_choices();
                const auto begin=markup.find('>')+1,end=markup.rfind("</select>");
                const bool was_building=building;building=true;
                auto* selector=static_cast<Rml::ElementFormControlSelect*>(current);
                selector->HideSelectBox();selector->RemoveAll();
                current->SetInnerRML(markup.substr(begin,end-begin));
                selector->SetValue(std::to_string(preferences.game.device));
                building=was_building;
            }
        }
        std::string connected;
        if(preferences.game.device!=0)for(unsigned i=0;i<4;++i){
            if(preferences.game.device>0 && i!=unsigned(preferences.game.device-1))continue;
            if(mask&(1u<<i)){if(!connected.empty())connected+=", ";connected+="XInput "+std::to_string(i+1);}
        }
        const bool available=keyboard_tab || (preferences.game.device!=0 && !connected.empty());
        label("controller-status",keyboard_tab?"Keys stand in for the N64 controller":preferences.game.device==0?"Controller input disabled":connected.empty()?"Connect an XInput gamepad or use the keyboard.":"Connected: "+connected);
        label("device-state",keyboard_tab?"Ready":preferences.game.device==0?"Disabled":available?"Connected":"Disconnected");element("device-pill")->SetClass("offline",!available);
    }
    bool playing() const {return host ? host->playing() : game.handle!=nullptr;}
    bool popup() const {return page.rfind("menu-",0)==0;}
    bool modal() const {return !page.empty() && !popup();}
    void label(const char* id,const std::string& text){
        if(std::string(id)=="dialog-title"){SetWindowTextW(panel_window,wide(text).c_str());return;}
        element(id)->SetInnerRML(escaped(text));
    }
    void cancel_binding(){
        learning=pad_learning=-1;binding_started=binding_listening=0;
        if(panel_surface)panel_surface->document()->SetClass("capturing",false);
    }
    void begin_binding(int index,bool pad){
        selected_control=index;learning=pad?-1:index;pad_learning=pad?index:-1;
        pad_released=false;binding_started=GetTickCount64();binding_listening=0;
        panel_surface->document()->SetClass("capturing",true);
        label("capture-phase","RELEASE ALL INPUTS");label("capture-title","Bind N64 "+std::string(frontend::action_names.at(index)));
        label("capture-current","Current binding: "+(pad?pad_name(preferences.game.pad.at(index)):key_name(preferences.game.keys.at(index))));
        label("capture-count","");element("capture-progress")->SetProperty("width","100%");
    }
    void set_status(const std::string& text){
        if(host){host->set_status(text);return;}
        status=text;
        if(surface)label("status",text.starts_with("Ready")?"In game, press Esc or Back + Start for settings and Quit.":text);
    }
    void save() {
        if(playing())return;
        if(draft_active){update_draft();return;}
        if(host) {
            // Modeless tools only commit the fields they edit. A volume
            // change must not replace a pending display or binding change.
            auto next=host->preferences;
            auto& dst=next.game;
            const auto& src=preferences.game;
            if(page=="video") {
                next.width=preferences.width;next.height=preferences.height;
                next.fullscreen=preferences.fullscreen;next.pause_inactive=preferences.pause_inactive;
                dst.resolution=src.resolution;dst.filtering=src.filtering;
            } else if(page=="audio") {
                dst.volume=src.volume;dst.muted=src.muted;
            } else if(page=="controllers") {
                dst.keys=src.keys;dst.pad=src.pad;dst.device=src.device;dst.deadzone=src.deadzone;
            } else return;
            atomic_json(profile/"settings.json",serialize(next));
            host->preferences=preferences=next;
            return;
        }
        if(invalid_settings) {
            const auto original=profile/"settings.json";
            if(fs::exists(original))fs::copy_file(original,profile/("settings-invalid-"+std::to_string(GetTickCount64())+".json"));
            invalid_settings=false;
        }
        atomic_json(profile/"settings.json",serialize(preferences));
    }
    void ProcessEvent(Rml::Event& event) override {
        if(building)return;
        auto* target=event.GetTargetElement();
        if(event.GetType()=="mouseover") {
            while(target && !target->HasAttribute("data-action"))target=target->GetParentNode();
            if(target && popup()) {
                const auto name=target->GetAttribute<Rml::String>("data-action","");
                if(name.rfind("menu-",0)==0 && name!=page)actions.emplace_back(name,"open");
            }
            return;
        }
        const char* attribute=event.GetType()=="change"?"data-setting":"data-action";
        while(target && !target->HasAttribute(attribute))target=target->GetParentNode();
        if(!target) {if(event.GetType()=="click" && popup())actions.emplace_back("close","");return;}
        if(target->HasAttribute("disabled"))return;
        const auto name=target->GetAttribute<Rml::String>(attribute,"");
        if(event.GetType()=="change") {
            if(auto* control=dynamic_cast<Rml::ElementFormControl*>(target))actions.emplace_back("setting:"+name,control->GetValue());
        } else if(name.rfind("menu-",0)==0) {
            // Hover and click can arrive before the action queue is drained.
            // Both must open the newly selected menu, without toggling it twice.
            actions.emplace_back(name,page==name?"toggle":"open");
        } else actions.emplace_back(name,"");
    }
    void layout(){if(surface && !IsIconic(window))surface->resize();}
    void sync_focus(){
        const auto foreground=GetForegroundWindow();
        const bool active=foreground==window || (foreground && GetAncestor(foreground,GA_ROOTOWNER)==window);
        if(!active && last_active){cancel_binding();if(popup())show_page("");}
        last_active=active;
    }
    void toggle_fullscreen() {
        preferences.fullscreen=!preferences.fullscreen;
        save();
    }
    void window_size(int width,int height) {
        preferences.width=width;preferences.height=height;save();
    }
    bool ready() const {return ready_to_play(catalog,preferences.revision);}
    void refresh_home() {
        if(host)return;
        building=true;
        update_home(*surface->document(),catalog,preferences.revision,playing() || operation.running());
        if(playing()){
            label("revision",waiting_for_frame?"Opening the game window...":"Game running  ·  Esc or Back + Start for settings");
            auto* stop=element("session-stop");
            stop->SetProperty("display","flex");
            element("play")->SetProperty("display","none");
            element("swap-rom")->SetProperty("display","none");
        }else{
            element("session-stop")->SetProperty("display","none");
            element("play")->RemoveProperty("display");element("swap-rom")->RemoveProperty("display");
        }
        set_status(status);building=false;
    }
    void launch_helper(Process& process,const std::string& action,const std::vector<std::wstring>& extra={}) {
        if(process.running())throw std::runtime_error("An operation is already running");process.close();
        fs::create_directories(profile/"operations");
        const auto& token=action;
        process.result=profile/"operations"/(token+".json");
        fs::remove(process.result);
        std::vector<std::wstring> args{service.wstring(),wide(action),L"--profile",profile.wstring(),
            L"--revision",wide(preferences.revision),L"--result-file",process.result.wstring()};
        args.insert(args.end(),extra.begin(),extra.end());std::wstring command;
        for(const auto& arg:args){if(!command.empty())command+=L' ';command+=quote(arg);}
        SECURITY_ATTRIBUTES sa{sizeof(sa),nullptr,TRUE};
        HANDLE log=CreateFileW((profile/"operations"/(token+".log")).c_str(),GENERIC_WRITE,FILE_SHARE_READ,&sa,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(log==INVALID_HANDLE_VALUE)throw std::runtime_error("Cannot create operation log");
        STARTUPINFOW si{sizeof(si)};si.dwFlags=STARTF_USESTDHANDLES;si.hStdOutput=si.hStdError=log;si.hStdInput=nullptr;
        PROCESS_INFORMATION info{};
        const bool created=CreateProcessW(service.c_str(),command.data(),nullptr,nullptr,TRUE,CREATE_NO_WINDOW|CREATE_SUSPENDED,
                                          nullptr,root.c_str(),&si,&info)!=FALSE;
        const auto launch_error=created?ERROR_SUCCESS:GetLastError();
        CloseHandle(log);
        if(!created)throw std::runtime_error("Cannot start bin/CaperService.exe (Windows error "+std::to_string(launch_error)+")");
        const bool is_game=&process==&game;
        if(is_game)AllowSetForegroundWindow(info.dwProcessId);
        if(is_game ? !channel->bind(info.hProcess) : !AssignProcessToJobObject(job,info.hProcess)) {
            TerminateProcess(info.hProcess,1);CloseHandle(info.hThread);CloseHandle(info.hProcess);
            throw std::runtime_error("Cannot supervise the local game process");
        }
        if(ResumeThread(info.hThread)==DWORD(-1)){
            TerminateProcess(info.hProcess,1);CloseHandle(info.hThread);CloseHandle(info.hProcess);
            throw std::runtime_error("Cannot start the game service");
        }
        process.handle=info.hProcess;CloseHandle(info.hThread);
    }
    void start_operation(const std::string& action,const std::vector<std::wstring>& extra={}) {
        if(operation.running())return;operation_name=action;launch_helper(operation,action,extra);refresh_home();
    }
    void start_game() {
        if(playing() || operation.running() || closing)return;
        if(!ready())throw std::runtime_error("Select and verify a supported ROM first");
        surface->pad_menu().hide();
        hide_panels();show_page("");save();
        auto session=std::make_unique<frontend::Channel>();
        session->create(session_name);
        channel=std::move(session);
        manual_pause=false;stop_began=0;
        try {launch_helper(game,"play",{L"--channel",session_name,L"--renderer",L"vulkan"});}
        catch(...){channel.reset();throw;}
        waiting_for_frame=true;
        set_status("Starting USA "+preferences.revision+" in its own window...");
        refresh_home();
    }
    bool reconnect() {
        BY_HANDLE_FILE_INFORMATION id{};
        if(!GetFileInformationByHandle(instance_lock,&id))throw std::runtime_error("Cannot identify the profile");
        session_name=L"Local\\Caper64-"+std::to_wstring(id.dwVolumeSerialNumber)+L"-"+
            std::to_wstring(id.nFileIndexHigh)+L"-"+std::to_wstring(id.nFileIndexLow);
        auto session=std::make_unique<frontend::Channel>();
        if(!session->open(session_name))return false;
        game.handle=session->reconnect();
        game.result=profile/"operations"/"play.json";
        channel=std::move(session);
        manual_pause=frontend::read((*channel)->pause)!=0;
        if(fs::exists(profile/"catalog.json"))catalog=read_json(profile/"catalog.json");
        quick_play=false;
        set_status("Connected to the running game. Press Esc in the game for settings.");
        refresh_home();
        return true;
    }
    void stop_game() {
        if(channel)frontend::write((*channel)->stop,1);
        if(!stop_began)stop_began=GetTickCount64();set_status("Stopping game and saving Controller Pak...");
    }
    fs::path saves() const {
        return profile/"saves"/("scooby-usa-"+preferences.revision);
    }
    void open_path(const fs::path& path,bool directory=false) {
        if(directory)fs::create_directories(path);
        if(INT_PTR(ShellExecuteW(window,L"open",path.c_str(),nullptr,nullptr,SW_SHOWNORMAL))<=32)throw std::runtime_error("Cannot open the selected local file or folder");
    }
    void import_selected_rom(const fs::path& path) {
        if(playing() || operation.running())return;
        set_status("Verifying and importing ROM...");start_operation("import",{L"--rom",path.wstring()});
    }
    void pick_rom() {
        if(playing() || operation.running())return;
        std::vector<wchar_t> path(32768);OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=window;
        dialog.lpstrFilter=L"Nintendo 64 ROM\0*.z64;*.n64;*.v64\0All files\0*.*\0";
        dialog.lpstrFile=path.data();dialog.nMaxFile=DWORD(path.size());dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
        if(GetOpenFileNameW(&dialog))import_selected_rom(path.data());
    }
    void shortcut() {
        std::vector<wchar_t> path(32768);wcscpy_s(path.data(),path.size(),L"Caper64.lnk");
        OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=window;dialog.lpstrFilter=L"Windows shortcut\0*.lnk\0";
        dialog.lpstrFile=path.data();dialog.nMaxFile=DWORD(path.size());dialog.lpstrDefExt=L"lnk";dialog.Flags=OFN_OVERWRITEPROMPT|OFN_NOCHANGEDIR;
        if(!GetSaveFileNameW(&dialog))return;
        ComPtr<IShellLinkW> link;HRESULT hr=CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link));
        if(FAILED(hr))throw std::runtime_error("Cannot create shortcut");
        link->SetPath(executable.c_str());link->SetWorkingDirectory(root.c_str());
        const auto arguments=L"--profile "+quote(profile.wstring())+L" --play";
        link->SetArguments(arguments.c_str());link->SetDescription(L"Caper64");
        ComPtr<IPersistFile> file;hr=link.As(&file);if(FAILED(hr) || FAILED(file->Save(path.data(),TRUE)))throw std::runtime_error("Cannot save shortcut");
        set_status("Direct-play shortcut saved.");
    }
    void show_page(const std::string& next) {
        if(!host && !next.empty() && !next.starts_with("menu-")){
            if(popup())show_page("");
            if(playing() && next!="about" && next!="support"){
                set_status("Press Esc or Back + Start in the game window to change settings.");return;
            }
            open_panel(next);return;
        }
        const std::string old_page=page;
        if(next!=page)cancel_draft();
        page=next;cancel_binding();building=true;
        auto* doc=surface->document();
        if(!host){
            doc->SetClass("menu-visible",popup());
            element("popup")->SetProperty("display",popup()?"block":"none");
            element("popup")->SetInnerRML("");
        }
        if(modal()){
            ensure_panel();
            if(old_page!=page){size_panel();if(settings_page()){panel_saved=preferences;draft_active=true;}}
            for(const auto* name:{"video","audio","controllers","about","about-licenses","support"})
                panel_surface->document()->SetClass(std::string("page-")+name,page==name);
            ShowWindow(panel_window,SW_SHOW);
        }else if(panel_window)ShowWindow(panel_window,SW_HIDE);
        if(panel_surface)element("dialog-body")->SetInnerRML("");
        if(!host)for(const auto* name:{"game","controllers","video","audio","help"})
            element((std::string("menu-")+name).c_str())->SetClass("selected",page==name || page==std::string("menu-")+name);
        if(page.empty()){building=false;return;}
        SetFocus(active_window());
        std::string html,note="Preferences are saved automatically.";
        if(popup()) {
            const auto menu=page.substr(5);
            if(playing() && (menu=="audio" || menu=="video" || menu=="controllers")) {
                html=button("in-game","Esc in the game for settings",true);
            } else if(menu=="game") {
                if(playing())html+=button(manual_pause?"resume":"pause",manual_pause?"Resume game":"Pause game")+button("stop","Stop / return home");
                else html+=button("play","Play",operation.running() || !ready());
                html+=(playing()?std::string{}:language_menu(root))+button("verify","Verify game files...",playing() || operation.running())+button("rom","Select ROM...",playing() || operation.running())+
                    button("shortcut","Save direct-launch shortcut...",!ready())+button("saves","Open save folder")+"<div class=\"separator\"/>"+button("quit","Quit");
            } else if(menu=="controllers")html=button("controllers","Controller mapping...")+menu_shortcut("pad-menu","Controller menu","Back+Start");
            else if(menu=="video")html=button("video","Video settings...")+menu_shortcut("fullscreen",preferences.fullscreen?"Start windowed":"Start fullscreen","F11");
            else if(menu=="audio")html=button("audio","Audio settings...")+menu_shortcut("mute",preferences.game.muted?"Unmute":"Mute","Ctrl+M");
            else html=button("logs","Open session logs")+button("support","Support report...")+button("about","About Caper64...");
            element("popup")->SetInnerRML(html);surface->context()->Update();
            RECT area{};GetClientRect(window,&area);
            const auto anchor=element(page.c_str())->GetAbsoluteOffset(Rml::BoxArea::Border).x;
            const auto x=std::clamp(anchor,0.0f,std::max(0.0f,float(area.right)-element("popup")->GetBox().GetSize().x));
            element("popup")->SetProperty("left",std::to_string(x)+"px");
            element(page.c_str())->Focus(true);
        } else {
            auto& s=preferences.game;
            if(page=="language") {
                label("dialog-title","Text language");
                html=language_panel(root,profile);
                note="Saved automatically. Changes apply next time you play.";
            } else if(page=="video") {
                label("dialog-title","Video settings");
                html=R"(<div class="panel"><div class="section-title">DISPLAY <span class="section-hint">Next game launch</span></div>)";
                html+=row("Window mode","<div class=\"segments\">"+button("windowed","Windowed")+button("borderless","Borderless")+"</div>");
                html+=row("Window size",select("window-size",preferences.width,{{1280,"1280 x 720"},{1600,"1600 x 900"},{1920,"1920 x 1080"},{2560,"2560 x 1440"}}));
                html+=R"(<div class="row toggle-row"><label>Pause when inactive<span class="sub-label">Pause the game when you click away from the window.</span></label><button id="action-pause-inactive" class="switch" data-action="pause-inactive"><span/></button></div><p class="panel-note info-note">Aspect ratio follows the original game setting.</p></div>)";
                html+=R"(<div class="panel resolution-panel"><div class="section-title">RENDERING</div>)";
                html+=row("Resolution",select("resolution",s.resolution,{{1,"Window"},{0,"1x"},{2,"2x"},{4,"4x"}}));
                html+=R"(<p class="panel-note info-note">Window follows the game window's resolution.</p>)";
                html+=row("Output filtering",select("filtering",s.filtering,{{0,"Smooth pixel scaling"},{1,"Bilinear"},{2,"Nearest"}}))+"</div>";
            } else if(page=="audio") {
                label("dialog-title","Audio settings");
                html=R"(<div class="audio-level"><label>Master volume<span id="volume-note" class="sub-label">Music, voices and effects</span></label><span id="volume-value">)"+(s.muted?"Muted":std::to_string(s.volume)+"%")+"</span></div>";
                html+="<div class=\"volume-controls\">"+button("volume-down","-")+"<input id=\"setting-volume\" class=\"volume\" type=\"range\" min=\"0\" max=\"100\" step=\"1\" value=\""+std::to_string(s.volume)+"\" data-setting=\"volume\"/>"+button("volume-up","+")+"</div>";
                html+=R"(<div class="mute-row"><label>Mute<span class="sub-label">Also in the Audio menu · Ctrl+M</span></label><button id="action-mute" class="switch" data-action="mute"><span/></button></div>)";
            } else if(page=="controllers") {
                label("dialog-title","Controls");
                const auto device_heading=keyboard_tab?std::string("<strong>Keyboard</strong>"):controller_choices();
                html="<div class=\"controller-toolbar\"><div class=\"segments\">"+icon_button("controls-controller","Controller","controller",!keyboard_tab)+icon_button("controls-keyboard","Keyboard","keyboard",keyboard_tab)+"</div><div class=\"device-info\">"+device_heading+"<p id=\"controller-status\" class=\"small muted\"></p></div><span id=\"device-pill\" class=\"device-pill\"><span class=\"status-dot\"/><span id=\"device-state\"/></span></div>";
                html+="<div class=\"controller-content\"><div class=\"controller-hint\"><span>"+std::string(controller_diagram && !keyboard_tab?"Pick an N64 control or click a part of the controller, then Rebind.":"Click a binding, let go of everything, then press the new input. Esc cancels.")+"</span>";
                if(!keyboard_tab)html+="<div class=\"segments\">"+button("controls-list","List")+button("controls-diagram","Controller view")+"</div>";
                html+="</div>";
                const auto binding=[&](unsigned i){
                    const bool fixed=!keyboard_tab && i>=14;
                    const bool diagram=controller_diagram && !keyboard_tab;
                    const bool selected=diagram && int(i)==selected_control;
                    static const char* directions[]{"up","down","left","right"};
                    const auto name=keyboard_tab?keyboard_label(s.keys[i]):fixed?std::string("Left stick ")+directions[i-14]:pad_name(s.pad[i]);
                    const int code=keyboard_tab?s.keys[i]:fixed?23:s.pad[i];
                    const auto key=keyboard_tab?std::string():pad_glyph_key(code,i);
                    const auto icon=keyboard_tab?keyboard_glyph(code,selected):glyph(key,key,selected,diagram?22:24);
                    std::string duplicate;
                    if(code && !fixed)for(unsigned j=0;j<(keyboard_tab?18u:14u);++j)if(j!=i && (keyboard_tab?s.keys[j]:s.pad[j])==code){duplicate="Also "+std::string(frontend::action_names[j]);break;}
                    std::string label=frontend::action_names[i];if(i>=10){label=label.substr(label.find(' ')+1);label[0]=char(std::toupper(label[0]));}
                    const auto action=(diagram?"select-pad-":keyboard_tab?"key-":"pad-")+std::to_string(i);
                    if(diagram)return "<button id=\"action-"+action+"\" data-action=\""+action+"\" class=\"diagram-row"+std::string(selected?" binding-selected":"")+"\"><span class=\"diagram-label\">"+escaped(label)+"</span>"+icon+"<span class=\"binding-name\">"+escaped(name)+"</span></button>";
                    std::string result="<div class=\"binding-row"+std::string(selected?" binding-selected":"")+"\"><label>"+escaped(label)+"</label>";
                    result+="<button id=\"action-"+action+"\" data-action=\""+action+"\""+(fixed?" disabled=\"disabled\" title=\"Fixed left-stick mapping\"":"")+">"+icon+"<span class=\"binding-name\">"+escaped(name)+"</span><span class=\"duplicate\">"+escaped(duplicate)+"</span></button>";
                    result+="<button id=\"action-clear-"+std::to_string(i)+"\" class=\"clear-binding"+std::string(fixed || !code?" disabled":"")+"\" title=\"Clear "+escaped(label)+" binding\" data-action=\"clear-"+std::to_string(i)+"\""+(fixed || !code?" disabled=\"disabled\"":"")+"><img class=\"clear-rest\" src=\"art/control-clear-off.svg\"/><img class=\"clear-hover\" src=\"art/control-clear-hover.svg\"/><img class=\"clear-active\" src=\"art/control-clear-active.svg\"/></button></div>";
                    return result;
                };
                const auto group=[&](const char* title,unsigned first,unsigned last,bool wide){
                    std::string result="<div class=\"binding-group"+std::string(wide?" wide":"")+"\"><div class=\"section-title\">"+title+"</div><div class=\"bindings\">";
                    for(unsigned i=first;i<last;++i)result+=binding(i);
                    return result+"</div></div>";
                };
                if(controller_diagram && !keyboard_tab)html+="<div class=\"diagram-view\"><div class=\"diagram-bindings\">";
                html+=group("BUTTONS",0,6,true)+"<div class=\"binding-columns\">"+group("C BUTTONS",6,10,false)+group("D-PAD",10,14,false)+group("ANALOG STICK",14,18,false)+"</div>";
                if(controller_diagram && !keyboard_tab){
                    const int code=selected_control>=14?23:s.pad.at(selected_control);
                    const auto art=code && code!=11 && code!=12?"art/controller-highlight-"+std::to_string(code)+".svg":"art/controller-xbox.svg";
                    html+="</div><div class=\"diagram-art\"><div class=\"controller-picture\"><img src=\""+art+"\"/>";
                    struct Hit{int code;float x,y,w,h;};
                    for(const auto hit:{Hit{17,220,165,130,40},Hit{18,632,165,130,40},Hit{9,190,206,190,55},Hit{10,601,206,190,55},Hit{23,218,299,104,104},Hit{19,553,427,104,104},Hit{5,531,324,46,46},Hit{6,406,324,46,46},Hit{1,353,414,50,46},Hit{2,353,498,50,46},Hit{3,313,454,46,50},Hit{4,397,454,46,50},Hit{13,682,377,62,62},Hit{14,740,320,62,62},Hit{15,625,320,62,62},Hit{16,682,262,62,62}})
                        html+="<button id=\"diagram-input-"+std::to_string(hit.code)+"\" data-action=\"diagram-input-"+std::to_string(hit.code)+"\" class=\"diagram-hit\" style=\"left:"+std::to_string((hit.x-40)/904*100)+"%;top:"+std::to_string((hit.y-140)/680*100)+"%;width:"+std::to_string(hit.w/904*100)+"%;height:"+std::to_string(hit.h/680*100)+"%;\"/>";
                    html+="</div><div class=\"diagram-selection\">"+glyph(pad_glyph_key(code,selected_control),pad_glyph_key(code,selected_control),true,36)+"<div><strong>N64 "+std::string(frontend::action_names.at(selected_control))+"</strong><span class=\"sub-label\">"+(selected_control>=14?"Left stick":pad_name(code))+"</span></div>"+button("clear-"+std::to_string(selected_control),"Clear",selected_control>=14)+button("pad-"+std::to_string(selected_control),"Rebind",selected_control>=14)+"</div></div></div>";
                }
                html+="<div id=\"controller-tuning\" class=\"controller-tuning\""+std::string(controller_diagram && !keyboard_tab?" style=\"display:none\"":"")+"><div class=\"section-title\">"+std::string(keyboard_tab?"KEYBOARD STICK":"ANALOG STICK")+"</div>";
                if(keyboard_tab)html+="<p class=\"panel-note\">Keys push the N64 stick all the way in one direction. There is no half-tilt on a keyboard, so walking slowly needs a controller.</p>";
                else html+="<div class=\"tuning-columns\"><div>Dead zone<span id=\"deadzone-value\" class=\"tuning-value\">"+std::to_string(s.deadzone)+"%</span><input id=\"setting-deadzone\" data-setting=\"deadzone\" class=\"resolution\" type=\"range\" min=\"5\" max=\"40\" step=\"1\" value=\""+std::to_string(s.deadzone)+"\"/></div><div class=\"muted\">Increase the dead zone if the stick moves while resting. Lower it for finer control near the center.</div></div>";
                html+="</div></div>";
                note="Changes save automatically.";
            } else if(page=="support") {
                label("dialog-title","Support report");
                html="<p>Save a report on this device for troubleshooting. You can review it before choosing whether to share it.</p>";
                html+=button("export","Create report",operation.running())+button("exports","Open report folder");
                note="Nothing is uploaded.";
            } else {
                label("dialog-title","About Caper64");
                html="<div class=\"about-tabs\">"+button("about","About")+button("about-licenses","Licenses and notices")+"</div><div class=\"case-paper\">";
                if(page=="about-licenses") {
                    static const char* names[]{"Original project code","RmlUi","FreeType","nlohmann JSON","JFG adaptations","Creepster","Fredoka","JetBrains Mono"};
                    static const char* licenses[]{"MIT","MIT","FreeType License","MIT","MIT","OFL 1.1","OFL 1.1","OFL 1.1"};
                    static const char* files[]{"Caper64-LICENSE.txt","RmlUi-LICENSE.txt","FreeType-LICENSE.txt","nlohmann-json-LICENSE.txt","JFG-LICENSE.txt","fonts/creepster-OFL.txt","fonts/fredoka-OFL.txt","fonts/jetbrainsmono-OFL.txt"};
                    html+="<div class=\"license-layout\"><div class=\"license-list\"><p>Third-party software in this build</p>";
                    for(int i=0;i<8;++i)html+=button("license-"+std::to_string(i),names[i]);
                    std::ifstream stream(executable.parent_path()/"ui"/files[selected_license]);
                    std::string text((std::istreambuf_iterator<char>(stream)),{});
                    html+="</div><div class=\"license-detail\"><h3>"+std::string(names[selected_license])+"</h3><span class=\"small muted\">"+licenses[selected_license]+"</span><div class=\"license-text\">"+escaped(text)+"</div>"+button("notices","Complete game/runtime notices")+"</div></div>";
                }else {
                    html+=R"(<div class="case-file"><div class="case-copy"><div class="case-eyebrow">CASE FILE · NATIVE PC RECOMPILATION</div><div class="case-title">Caper64</div><div class="case-subtitle">Scooby-Doo! Classic Creep Capers</div><p>Play the Nintendo 64 game on PC with your own ROM, using a controller or keyboard.</p><p class="case-notice">Scooby-Doo and all related characters and elements are trademarks of their respective owners. This is an unofficial fan project, not affiliated with or endorsed by them. No game data is included.</p><div class="case-links">)"+button("guide","Project guide")+button("support","Support report")+R"(</div></div><div class="case-tag"><div class="stamp">CASE OPEN</div><div class="evidence-tag"><img class="tag-shape" src="art/evidence-tag.svg"/><div class="section-title">EVIDENCE · BUILD</div><label>Version</label><span>v)" CAPER_VERSION R"(</span><label>Built</label><span>)"+std::string(__DATE__)+R"(</span><label>Game ROM version</label><span>)"+(ready()?"USA "+escaped(preferences.revision):"No ROM selected")+"</span>"+button("copy-build","Copy build info")+R"(</div><div class="stamp confidential">CONFIDENTIAL</div></div></div>)";
                }
                html+="</div>";
            }
            element("dialog-body")->SetInnerRML(html);label("dialog-note",note);element("dialog-body")->SetScrollTop(0);
            element("dialog-footer-actions")->SetInnerRML(settings_page()?button("cancel","Cancel")+button("apply","Apply",true):button("close","Close"));
            if(settings_page()){element("action-apply")->SetClass("primary",true);update_draft();}
            if(page=="video") {
                element("action-windowed")->SetClass("selected",!preferences.fullscreen);element("action-borderless")->SetClass("selected",preferences.fullscreen);
                element("action-pause-inactive")->SetClass("selected",preferences.pause_inactive);
                if(preferences.fullscreen)element("setting-window-size")->SetAttribute("disabled","");
            }
            if(page=="audio"){
                element("action-mute")->SetClass("selected",s.muted!=0);
                element("volume-value")->SetClass("muted",s.muted!=0);
                if(s.muted)label("volume-note","Volume stays at "+std::to_string(s.volume)+"% for when you unmute.");
            }
            if(page=="controllers"){
                element(keyboard_tab?"action-controls-keyboard":"action-controls-controller")->SetClass("selected",true);
                if(!keyboard_tab)element(controller_diagram?"action-controls-diagram":"action-controls-list")->SetClass("selected",true);
                element("dialog-footer-actions")->SetInnerRML(icon_button("reset-controls",keyboard_tab?"Restore keyboard defaults":"Restore controller defaults","reset")+button("close","Done"));
                element("action-close")->SetClass("primary",true);update_controller_status();
            }
            if(page=="about" || page=="about-licenses")element(("action-"+page).c_str())->SetClass("selected",true);
            if(page=="about-licenses")element(("action-license-"+std::to_string(selected_license)).c_str())->SetClass("selected",true);
        }
        building=false;
    }
    void set_setting(const std::string& name,const std::string& value) {
        if(name=="window-size"){
            const int width=std::stoi(value);if(width!=1280 && width!=1600 && width!=1920 && width!=2560)return;
            window_size(width,width*9/16);return;
        }
        else {
            const int number=std::stoi(value);auto next=preferences.game;
            if(name=="resolution")next.resolution=number;else if(name=="filtering")next.filtering=number;
            else if(name=="volume")next.volume=number;else if(name=="device")next.device=number;else if(name=="deadzone")next.deadzone=number;else return;
            if(!frontend::valid(next))throw std::runtime_error("Unsupported preference value");preferences.game=next;
            if(name=="volume" && element("volume-value"))label("volume-value",preferences.game.muted?"Muted":std::to_string(number)+"%");
            if(name=="deadzone" && element("deadzone-value"))label("deadzone-value",std::to_string(number)+"%");
        }
        save();refresh_home();if(name=="device" && page=="controllers")update_controller_status();
    }
    void act(const std::string& action,const std::string& value="") {
        if(playing() && (action=="fullscreen" || action=="mute" || action.starts_with("setting:") || action.starts_with("language-"))){
            set_status("Change settings in the game with Esc or Back + Start.");return;
        }
        if(action.rfind("setting:",0)==0){set_setting(action.substr(8),value);return;}
        if(action.rfind("menu-",0)==0){show_page(page==action && value!="open"?"":action);return;}
        if(action=="close" || action=="cancel"){show_page("");return;}
        if(action=="pad-menu" && !playing() && !operation.running()){
            show_page("");hide_panels();surface->pad_menu().show();return;
        }
        if(action=="language"){show_page("language");return;}
        if(action.starts_with("language-")){
            save_language(root,profile,action.substr(9));
            show_page("language");return;
        }
        if(action=="apply") {draft_active=false;save();panel_saved=preferences;draft_active=true;update_draft();label("dialog-note","Saved");return;}
        if(action=="video" || action=="audio" || action=="controllers" || action=="support" || action=="about" || action=="about-licenses"){show_page(action);return;}
        if(action=="play"){start_game();return;}
        if(action=="stop"){show_page("");stop_game();return;}
        if(action=="pause" || action=="resume"){manual_pause=action=="pause";if(channel)frontend::write((*channel)->pause,manual_pause);show_page("");return;}
        if(action=="quit"){PostMessageW(window,WM_CLOSE,0,0);return;}
        if(action=="fullscreen"){toggle_fullscreen();if(!page.empty())show_page(page);return;}
        if(action=="windowed" || action=="borderless"){if((action=="borderless")!=preferences.fullscreen)toggle_fullscreen();show_page("video");return;}
        if(action=="pause-inactive"){preferences.pause_inactive=!preferences.pause_inactive;save();show_page("video");return;}
        if(action=="mute"){preferences.game.muted=!preferences.game.muted;save();if(page=="audio" || page=="menu-audio")show_page(page);return;}
        if(action=="volume-up" || action=="volume-down"){preferences.game.volume=std::clamp(preferences.game.volume+(action=="volume-up"?5:-5),0,100);save();show_page("audio");return;}
        if(action=="rom"){show_page("");pick_rom();return;}
        if(action=="verify"){show_page("");set_status("Verifying local game files...");start_operation("catalog");return;}
        if(action=="saves"){open_path(saves(),true);return;}
        if(action=="logs"){open_path(profile/"operations",true);return;}
        if(action=="exports"){open_path(profile/"support",true);return;}
        if(action=="guide"){open_path(root/"README.md");return;}
        if(action=="notices"){open_path(root/"THIRD_PARTY_NOTICES.md");return;}
        if(action=="shortcut"){shortcut();return;}
        if(action.rfind("license-",0)==0){selected_license=std::clamp(std::stoi(action.substr(8)),0,7);show_page("about-licenses");return;}
        if(action=="copy-build"){
            const auto info=wide("Caper64 v" CAPER_VERSION "\r\nBuilt: "+std::string(__DATE__)+"\r\nGame ROM: "+(ready()?"USA "+preferences.revision:"No ROM selected"));
            if(OpenClipboard(panel_window)){
                const auto bytes=(info.size()+1)*sizeof(wchar_t);auto memory=GlobalAlloc(GMEM_MOVEABLE,bytes);
                if(memory){auto* data=GlobalLock(memory);if(data){memcpy(data,info.c_str(),bytes);GlobalUnlock(memory);EmptyClipboard();if(!SetClipboardData(CF_UNICODETEXT,memory))GlobalFree(memory);}else GlobalFree(memory);}
                CloseClipboard();label("action-copy-build","Copied");
            }return;
        }
        if(action=="export"){if(host){host->act(action);return;}set_status("Creating support report...");start_operation("support");return;}
        if(action=="controls-keyboard" || action=="controls-controller"){keyboard_tab=action=="controls-keyboard";show_page("controllers");return;}
        if(action=="controls-list" || action=="controls-diagram"){controller_diagram=action=="controls-diagram";show_page("controllers");return;}
        if(action=="reset-controls") {auto defaults=frontend::Settings{};if(keyboard_tab)preferences.game.keys=defaults.keys;else{preferences.game.pad=defaults.pad;preferences.game.deadzone=defaults.deadzone;}save();show_page("controllers");return;}
        if(action=="cancel-binding"){cancel_binding();return;}
        if(action.rfind("clear-",0)==0){const auto i=std::stoi(action.substr(6));if(keyboard_tab)preferences.game.keys.at(i)=0;else if(i<14)preferences.game.pad.at(i)=0;save();show_page("controllers");return;}
        if(action.rfind("select-pad-",0)==0){selected_control=std::stoi(action.substr(11));show_page("controllers");return;}
        if(action.rfind("diagram-input-",0)==0){
            const int code=std::stoi(action.substr(14));
            if(code==23)selected_control=14+(selected_control>=14?(selected_control-13)%4:0);
            else for(int step=1;step<=14;++step){const int i=(selected_control+step)%14;if(preferences.game.pad[i]==code || (code==19 && preferences.game.pad[i]>=19)){selected_control=i;break;}}
            show_page("controllers");return;
        }
        if(action.rfind("key-",0)==0){begin_binding(std::stoi(action.substr(4)),false);return;}
        if(action.rfind("pad-",0)==0){const int index=std::stoi(action.substr(4));if(index<14)begin_binding(index,true);return;}

    }
    void complete_operation() {
        if(!operation.handle || operation.running())return;
        auto result=fs::exists(operation.result)?read_json(operation.result):json{{"ok",false},{"message","Operation failed; inspect the operation log."}};
        operation.close();
        const bool ok=result.value("ok",false);
        if(ok && operation_name=="catalog")catalog=result;
        else if(ok && operation_name=="import")catalog=read_json(profile/"catalog.json");
        if(operation_name=="import" && result.value("ok",false)) {preferences.revision=result.at("revision").get<std::string>();save();}
        set_status(result.value("message",ready()?"Ready. Choose Play to begin.":"Select your supported USA ROM."));
        refresh_home();
        if(auto it=panels.find("support");it!=panels.end() && it->second->modal())
            it->second->label("dialog-note",status);
        if(quick_play){
            quick_play=false;
            if(!closing && ok && ready()){start_game();exit_after_play=true;}
        }
    }
    void complete_game() {
        if(!game.handle || game.running())return;
        game.close();channel.reset();manual_pause=false;stop_began=0;waiting_for_frame=false;
        json result={{"ok",false},{"message","Game stopped unexpectedly. Check the session log."}};
        try {
            if(fs::exists(game.result))result=read_json(game.result);
            preferences=deserialize(read_json(profile/"settings.json"));
        } catch(const std::exception& e){result={{"ok",false},{"message",e.what()}};}
        set_status(result.value("message","Game stopped."));
        refresh_home();show_page("");
        if(closing || (exit_after_play && result.value("ok",false)))PostMessageW(window,WM_CLOSE,0,0);
        else {
            if(IsIconic(window))ShowWindow(window,SW_RESTORE);
            SetForegroundWindow(window);SetFocus(window);
        }
        exit_after_play=false;
    }
    bool keyboard(UINT message,WPARAM key,LPARAM flags) {
        if(message!=WM_KEYDOWN && message!=WM_SYSKEYDOWN)return false;
        if(learning>=0 || pad_learning>=0) {
            if(key==VK_ESCAPE){cancel_binding();return true;}
            if(!binding_listening)return true;
            if(pad_learning>=0) {
                if(key==VK_DELETE){preferences.game.pad.at(pad_learning)=0;save();show_page("controllers");}return true;
            }
            if(key==VK_F10 || key==VK_F11 || key>=256)return true;
            const auto index=unsigned(learning);const int assigned=key==VK_DELETE?0:int(key);
            // Mark duplicate bindings without discarding either choice.
            preferences.game.keys.at(index)=assigned;save();show_page("controllers");return true;
        }
        if(flags&(1LL<<30))return false;
        if(key==VK_ESCAPE && modal()){
            Rml::ElementList selects;panel_surface->document()->QuerySelectorAll(selects,"select");
            for(auto* e:selects)if(auto* select=dynamic_cast<Rml::ElementFormControlSelect*>(e);select && select->IsSelectBoxVisible()){select->CancelSelectBox();return true;}
        }
        if(key==VK_RETURN && page.empty() && !playing() && !operation.running()){
            if(ready())start_game();else pick_rom();return true;
        }
        if(key==VK_ESCAPE || key==VK_F10){show_page(page.empty()?"menu-game":"");return true;}
        if(key==VK_F11 || (key=='M' && (GetKeyState(VK_CONTROL)&0x8000))){
            auto& main=host?*host:*this;
            auto it=main.panels.find(key==VK_F11?"video":"audio");
            auto& target=(it!=main.panels.end() && it->second->modal())?*it->second:main;
            target.act(key==VK_F11?"fullscreen":"mute");
            return true;
        }
        if(popup() && (key==VK_UP || key==VK_DOWN || key==VK_HOME || key==VK_END)) {
            Rml::ElementList items;element("popup")->QuerySelectorAll(items,"button");
            items.erase(std::remove_if(items.begin(),items.end(),[](auto* e){return e->HasAttribute("disabled");}),items.end());
            if(!items.empty()) {const auto it=std::find(items.begin(),items.end(),active_surface()->context()->GetFocusElement());
                int index=it==items.end()?(key==VK_UP?0:-1):int(it-items.begin());
                index=key==VK_HOME?0:key==VK_END?int(items.size())-1:(index+(key==VK_UP?-1:1)+int(items.size()))%int(items.size());items[index]->Focus(true);}return true;
        }
        if(popup() && (key==VK_LEFT || key==VK_RIGHT)) {
            static const std::array<const char*,5> menus{"menu-game","menu-controllers","menu-video","menu-audio","menu-help"};
            unsigned index=0;while(index+1<menus.size() && page!=menus[index])++index;show_page(menus[(index+(key==VK_RIGHT?1:menus.size()-1))%menus.size()]);return true;
        }
        if(key==VK_TAB && !page.empty()) {
            Rml::ElementList controls;element(popup()?"popup":"dialog")->QuerySelectorAll(controls,"button, input, select");
            controls.erase(std::remove_if(controls.begin(),controls.end(),[](auto* e){return !e->IsVisible(true)||e->HasAttribute("disabled");}),controls.end());
            if(!controls.empty()) {auto it=std::find(controls.begin(),controls.end(),active_surface()->context()->GetFocusElement());
                int index=it==controls.end()?-1:int(it-controls.begin());const bool back=(GetKeyState(VK_SHIFT)&0x8000)!=0;
                index=(index+(back?-1:1)+int(controls.size()))%int(controls.size());controls[index]->Focus(true);}return true;
        }
        if(key==VK_RETURN && popup()) {auto* e=active_surface()->context()->GetFocusElement();if(e && e->HasAttribute("data-action") && !e->HasAttribute("disabled"))e->Click();return true;}
        return false;
    }
    bool poll_home_pad() {
        auto& menu=surface->pad_menu();
        if(playing() || operation.running() || closing || GetForegroundWindow()!=window){
            if(menu.visible())menu.hide();
            home_pad_ready=chord_ready=false;
            wheel=0;
            return false;
        }
        XINPUT_STATE state{};
        bool connected=false;
        for(unsigned i=0;i<4;++i) {
            if(preferences.game.device>0 && i!=unsigned(preferences.game.device-1))continue;
            if(XInputGetState(i,&state)==ERROR_SUCCESS){connected=true;break;}
        }
        const WORD chord=XINPUT_GAMEPAD_BACK|XINPUT_GAMEPAD_START;
        const auto held=state.Gamepad.wButtons;
        if(!connected || (held&chord)==0)chord_ready=connected;
        if(!menu.visible() && chord_ready && (held&chord)==chord){
            show_page("");hide_panels();
            menu.show();
        }
        if(menu.visible()){
            home_pad_ready=chord_ready=false;
            std::array<bool,256> keys{};
            for(int key=8;key<256;++key)keys[key]=(GetAsyncKeyState(key)&0x8000)!=0;
            POINT mouse{};GetCursorPos(&mouse);ScreenToClient(window,&mouse);
            menu.input(keys,state.Gamepad,mouse.x,mouse.y,(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0,wheel);
            wheel=0;
            auto next=preferences;
            const auto result=surface->render(&next);
            if(result==PadMenu::Result::changed) {
                const auto saved=preferences;
                preferences=next;
                try {save();} catch(...) {preferences=saved;throw;}
            } else if(result==PadMenu::Result::quit)PostMessageW(window,WM_CLOSE,0,0);
            return true;
        }
        if(connected && page.empty() && ready() && preferences.game.device!=0 && !(held&chord)){
            if(!(held&XINPUT_GAMEPAD_A))home_pad_ready=true;
            else if(home_pad_ready){home_pad_ready=false;start_game();}
        }else home_pad_ready=false;
        return false;
    }
    void tick() {
        if(!host){complete_operation();complete_game();}
        while(!actions.empty()){auto [action,value]=actions.front();actions.pop_front();act(action,value);}
        if(learning>=0 || pad_learning>=0) {
            bool held=false;
            if(learning>=0)for(int key=8;key<256;++key)if(GetKeyState(key)&0x8000){held=true;break;}
            if(!binding_listening && learning>=0 && !held && GetTickCount64()-binding_started>=400)binding_listening=GetTickCount64();
            if(binding_listening){
                const auto elapsed=GetTickCount64()-binding_listening;
                if(elapsed>=10000)cancel_binding();
                else {label("capture-phase","LISTENING");label("capture-count","Cancels in "+std::to_string((10000-elapsed+999)/1000)+" s");element("capture-progress")->SetProperty("width",std::to_string(100.-elapsed/100.)+"%");}
            }
        }
        if(pad_learning>=0) {
            XINPUT_STATE state{};bool connected=false;
            for(unsigned i=0;i<4;++i){if(preferences.game.device>0 && i!=unsigned(preferences.game.device-1))continue;if(XInputGetState(i,&state)==ERROR_SUCCESS){connected=true;break;}}
            int pressed=0;if(connected)for(int code=1;code<=22;++code)if(frontend::pad_pressed(state.Gamepad,code)){pressed=code;break;}
            if(!pressed && GetTickCount64()-binding_started>=400){pad_released=true;if(!binding_listening)binding_listening=GetTickCount64();}
            else if(pressed && pad_released){preferences.game.pad.at(pad_learning)=pressed;save();show_page("controllers");}
        }
        if(page=="controllers" && GetTickCount64()-last_health>=500) {last_health=GetTickCount64();update_controller_status();}
        if(host) {
            if(modal() && !IsIconic(window) && !IsIconic(panel_window))panel_surface->render();
            return;
        }
        if(!IsIconic(window) && poll_home_pad())return;
        if(waiting_for_frame && channel && frontend::read((*channel)->first_frame)) {
            waiting_for_frame=false;
            set_status("Game running. Press Esc or Back + Start in the game for settings.");
            refresh_home();
            if(!IsIconic(window))ShowWindow(window,SW_SHOWMINNOACTIVE);
        }
        sync_focus();
        if(!IsIconic(window)){
            surface->render();
            for(auto& [name,panel]:panels)if(panel->modal())panel->tick();
        }
    }
};
App app;
LRESULT CALLBACK panel_procedure(HWND h,UINT m,WPARAM w,LPARAM l) {
    if(m==WM_NCCREATE)
        SetWindowLongPtrW(h,GWLP_USERDATA,reinterpret_cast<LONG_PTR>(reinterpret_cast<CREATESTRUCTW*>(l)->lpCreateParams));
    auto* owner=reinterpret_cast<App*>(GetWindowLongPtrW(h,GWLP_USERDATA));
    if(!owner)return DefWindowProcW(h,m,w,l);
    auto& panel=*owner;
    try {
        if(m==WM_CLOSE){panel.actions.emplace_back("cancel","");return 0;}
        if(m==WM_GETMINMAXINFO){auto* info=reinterpret_cast<MINMAXINFO*>(l);info->ptMinTrackSize={360,300};return 0;}
        if(m==WM_DPICHANGED){const auto* r=reinterpret_cast<RECT*>(l);SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);}
        if(m==WM_ACTIVATE && LOWORD(w)==WA_INACTIVE){panel.cancel_binding();}
        if(m==WM_ERASEBKGND)return 1;
        if(panel.panel_surface){
            if(m==WM_SIZE){if(w!=SIZE_MINIMIZED)panel.panel_surface->resize();return 0;}
            if(panel.keyboard(m,w,l))return 0;
            panel.panel_surface->message(h,m,w,l);
        }
    }catch(const std::exception& error){panel.set_status(error.what());
    }
    return DefWindowProcW(h,m,w,l);
}
LRESULT CALLBACK procedure(HWND h,UINT m,WPARAM w,LPARAM l) {
    try {
        if(m==WM_GETMINMAXINFO){
            auto* info=reinterpret_cast<MINMAXINFO*>(l);const auto dpi=GetDpiForWindow(h);
            RECT minimum{0,0,MulDiv(960,dpi,96),MulDiv(600,dpi,96)};
            AdjustWindowRectExForDpi(&minimum,DWORD(GetWindowLongPtrW(h,GWL_STYLE)),FALSE,DWORD(GetWindowLongPtrW(h,GWL_EXSTYLE)),dpi);
            info->ptMinTrackSize={minimum.right-minimum.left,minimum.bottom-minimum.top};return 0;
        }
        if(m==WM_SIZE && app.surface){if(w!=SIZE_MINIMIZED)app.layout();return 0;}
        if(m==WM_DPICHANGED){const auto* r=reinterpret_cast<RECT*>(l);SetWindowPos(h,nullptr,r->left,r->top,r->right-r->left,r->bottom-r->top,SWP_NOZORDER|SWP_NOACTIVATE);app.layout();return 0;}
        if(m==WM_CLOSE) {
            // Closing the launcher detaches. Stop is always an explicit
            // request and the game flushes its own Controller Pak on exit.
            if(app.operation.running()){app.set_status("Waiting for the current file operation to finish...");app.closing=true;return 0;}
            app.shutdown_panels();DestroyWindow(h);return 0;
        }
        if(m==WM_DESTROY){PostQuitMessage(0);return 0;}
        if(m==WM_ERASEBKGND){RECT r{};GetClientRect(h,&r);FillRect(reinterpret_cast<HDC>(w),&r,static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH)));return 1;}
        if(app.surface) {
            if(m==WM_TIMER){app.tick();if(app.closing && !app.operation.running())PostMessageW(h,WM_CLOSE,0,0);return 0;}
            if(app.surface->pad_menu().visible()) {
                if(m==WM_MOUSEWHEEL)app.wheel+=float(GET_WHEEL_DELTA_WPARAM(w))/WHEEL_DELTA;
                if(m==WM_SYSKEYDOWN && w==VK_F4)return DefWindowProcW(h,m,w,l);
                if((m>=WM_MOUSEFIRST && m<=WM_MOUSELAST) || (m>=WM_KEYFIRST && m<=WM_KEYLAST))return 0;
            }
            if(app.keyboard(m,w,l))return 0;
            if(m==WM_LBUTTONDOWN)SetFocus(h);
            app.surface->message(h,m,w,l);
        }
    }catch(const std::exception& error){app.set_status(error.what());
    }
    return DefWindowProcW(h,m,w,l);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int show) try {
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
    wchar_t module_path[32768]{};
    if(!GetModuleFileNameW(nullptr,module_path,32768))throw std::runtime_error("Cannot locate the Caper64 executable");
    app.executable=module_path;
    int argc=0;auto** argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    for(int i=1;i<argc;++i) {
        const std::wstring arg=argv[i];
        if(arg==L"--profile" && i+1<argc)app.profile=argv[++i];
        else if(arg==L"--rom" && i+1<argc)app.rom=fs::absolute(argv[++i]);
        else if(arg.starts_with(L"--rom=") && arg.size()>6)app.rom=fs::absolute(arg.substr(6));
        else if(arg==L"--play")app.quick_play=true;
        else throw std::runtime_error("Unknown launcher argument");
    }
    LocalFree(argv);
    app.root=app.executable.parent_path();
    app.service=app.root/"bin/CaperService.exe";
    if(const auto* data=_wgetenv(L"RECOMPLAUNCHER_DATA");data && *data)app.profile=data;
    if(app.profile.empty()){
        PWSTR path=nullptr;
        if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&path)))throw std::runtime_error("Local AppData folder is unavailable");
        app.profile=fs::path(path)/"Caper64";CoTaskMemFree(path);
    }
    app.profile=fs::absolute(app.profile);fs::create_directories(app.profile);
    app.instance_lock=CreateFileW((app.profile/"launcher.lock").c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(app.instance_lock==INVALID_HANDLE_VALUE)throw std::runtime_error("This launcher profile is already open");
    if(fs::exists(app.profile/"settings.json"))try {app.preferences=deserialize(read_json(app.profile/"settings.json"));}
        catch(const std::exception&){app.invalid_settings=true;app.status="Settings could not be loaded. Original file will be backed up before saving new preferences.";}
    app.preferences.renderer=0;
    app.job=CreateJobObjectW(nullptr,nullptr);JOBOBJECT_EXTENDED_LIMIT_INFORMATION limits{};limits.BasicLimitInformation.LimitFlags=JOB_OBJECT_LIMIT_KILL_ON_JOB_CLOSE;
    if(!app.job || !SetInformationJobObject(app.job,JobObjectExtendedLimitInformation,&limits,sizeof(limits)))throw std::runtime_error("Cannot supervise launcher processes");
    WNDCLASSW wc{};wc.hInstance=instance;wc.lpfnWndProc=procedure;wc.lpszClassName=L"Caper64Launcher";wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=static_cast<HBRUSH>(GetStockObject(BLACK_BRUSH));
    wc.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(1));
    WNDCLASSW panel_class=wc;panel_class.lpfnWndProc=panel_procedure;panel_class.lpszClassName=L"Caper64SettingsWindow";
    if(!RegisterClassW(&panel_class))throw std::runtime_error("Cannot register settings window");
    if(!RegisterClassW(&wc))throw std::runtime_error("Cannot register launcher window");
    RECT initial{0,0,std::min(1280,GetSystemMetrics(SM_CXSCREEN)-64),
        std::min(744,GetSystemMetrics(SM_CYSCREEN)-100)};
    AdjustWindowRectExForDpi(&initial,WS_OVERLAPPEDWINDOW,FALSE,0,GetDpiForSystem());
    app.window=CreateWindowExW(0,wc.lpszClassName,L"Caper64",WS_OVERLAPPEDWINDOW|WS_CLIPCHILDREN,
        CW_USEDEFAULT,CW_USEDEFAULT,initial.right-initial.left,initial.bottom-initial.top,nullptr,nullptr,instance,nullptr);
    if(!app.window)throw std::runtime_error("Cannot create launcher window");
    const BOOL dark_title=TRUE;DwmSetWindowAttribute(app.window,20,&dark_title,sizeof(dark_title));
    app.main_surface=std::make_unique<Surface>(app.window,app.root/"ui",app.profile/"interface.log");
    app.surface=app.main_surface.get();
    app.surface->document()->AddEventListener("click",&app);app.surface->document()->AddEventListener("change",&app);app.surface->document()->AddEventListener("mouseover",&app);app.layout();app.refresh_home();
    ShowWindow(app.window,show);UpdateWindow(app.window);
    if(!app.reconnect()) {
        if(!app.rom.empty())app.import_selected_rom(app.rom);
        else app.start_operation("catalog");
    }
    SetTimer(app.window,1,16,nullptr);
    MSG message{};while(GetMessageW(&message,nullptr,0,0)>0){TranslateMessage(&message);DispatchMessageW(&message);}
    KillTimer(app.window,1);app.shutdown_panels();app.main_surface.reset();app.surface=nullptr;app.channel.reset();if(app.job)CloseHandle(app.job);if(app.instance_lock!=INVALID_HANDLE_VALUE)CloseHandle(app.instance_lock);
    CoUninitialize();
    return 0;
}catch(const std::exception& error){
    MessageBoxW(nullptr,wide(error.what()).c_str(),L"Caper64",MB_OK|MB_ICONERROR);
    app.shutdown_panels();app.main_surface.reset();app.surface=nullptr;
    return 1;
}
