#include "surface.hpp"
#include "desktop.hpp"
#include <shlobj.h>
#include "scooby/windows_controllers.hpp"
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
fs::path profile_directory() {
    PWSTR path=nullptr;
    if(FAILED(SHGetKnownFolderPath(FOLDERID_LocalAppData,0,nullptr,&path)))
        throw std::runtime_error("Local AppData folder is unavailable");
    std::unique_ptr<wchar_t,decltype(&CoTaskMemFree)> memory(path,CoTaskMemFree);
    return fs::path(path)/"Caper64";
}
fs::path choose_data_folder(HWND parent,const fs::path& current) {
    ComPtr<IFileOpenDialog> picker;
    FILEOPENDIALOGOPTIONS options{};
    if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&picker))) ||
       FAILED(picker->GetOptions(&options)) ||
       FAILED(picker->SetOptions(options|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM|FOS_PATHMUSTEXIST|
                                 FOS_NOCHANGEDIR|FOS_DONTADDTORECENT)))
        throw std::runtime_error(desktop::FolderPanel::failure);
    picker->SetTitle(wide(ui::tr("Choose a data folder")).c_str());
    ComPtr<IShellItem> folder;
    if(SUCCEEDED(SHCreateItemFromParsingName(current.c_str(),nullptr,IID_PPV_ARGS(&folder))))
        picker->SetFolder(folder.Get());
    const auto result=picker->Show(parent);
    if(result==HRESULT_FROM_WIN32(ERROR_CANCELLED))return {};
    ComPtr<IShellItem> item;
    PWSTR path=nullptr;
    if(FAILED(result) || FAILED(picker->GetResult(&item)) || FAILED(item->GetDisplayName(SIGDN_FILESYSPATH,&path)))
        throw std::runtime_error(desktop::FolderPanel::failure);
    std::unique_ptr<wchar_t,decltype(&CoTaskMemFree)> memory(path,CoTaskMemFree);
    return fs::path(path);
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
    desktop::BackupPanel backups;
    desktop::FolderPanel folder;
    bool restart=false,confirm_reset=false;
    std::vector<int> resolutions{0};
    bool draft_active=false;
    bool keyboard_tab=false,controller_diagram=false;
    inline static frontend::WindowsControllers controllers;
    std::array<std::string,4> controller_names{};
    int selected_license=0,selected_control=0;
    ULONGLONG binding_started=0,binding_listening=0;
    std::unique_ptr<frontend::Channel> channel;
    LONG last_applied=0;
    ULONGLONG next_language_check=0;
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
            if(name=="backups")panel->backups.open(profile,preferences.revision);
            if(name=="storage")panel->folder=desktop::FolderPanel{folder.paths};
            panel->confirm_reset=false;
            if(name=="video")panel->resolutions=frontend::display_sizes(window);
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
        const auto [width,height]=desktop::size(page,root);
        RECT parent{};GetWindowRect(window,&parent);
        const auto dpi=GetDpiForWindow(window);
        RECT size{0,0,MulDiv(width,dpi,96),MulDiv(height,dpi,96)};
        AdjustWindowRectExForDpi(&size,WS_OVERLAPPEDWINDOW,FALSE,0,dpi);
        MONITORINFO monitor{sizeof(monitor)};GetMonitorInfoW(MonitorFromWindow(window,MONITOR_DEFAULTTONEAREST),&monitor);
        const int w=std::min(int(size.right-size.left),int(monitor.rcWork.right-monitor.rcWork.left));
        const int h=std::min(int(size.bottom-size.top),int(monitor.rcWork.bottom-monitor.rcWork.top));
        const int x=std::clamp(int((parent.left+parent.right-w)/2),int(monitor.rcWork.left),std::max(int(monitor.rcWork.left),int(monitor.rcWork.right)-w));
        const int y=std::clamp(int((parent.top+parent.bottom-h)/2),int(monitor.rcWork.top),std::max(int(monitor.rcWork.top),int(monitor.rcWork.bottom)-h));
        SetWindowPos(panel_window,nullptr,x,y,w,h,SWP_NOZORDER|SWP_NOACTIVATE);
        panel_surface->resize();
    }
    auto connected_controllers() const {
        return std::array{controllers.name(1),controllers.name(2),controllers.name(3),controllers.name(4)};
    }
    static bool select_controller_profile(frontend::Settings& s) {
        return frontend::select_profile(s,controllers.family(s.device));
    }
    void refresh_controller_panels(App* sender=nullptr) {
        if(surface && !host)update_confirm_button(*surface->document(),preferences.game);
        for(auto& [name,panel]:panels) {
            if(panel.get()==sender || !panel->modal() || (name!="controllers" && name!="enhancements"))continue;
            const auto& a=panel->preferences.game;
            const auto& b=preferences.game;
            const bool rebuild=a.profiles.connected!=b.profiles.connected || a.profiles.active!=b.profiles.active ||
                a.auto_profiles!=b.auto_profiles || a.pad_icons!=b.pad_icons || a.rumble!=b.rumble ||
                a.sensitivity!=b.sensitivity || a.reverse_ab!=b.reverse_ab;
            panel->preferences=preferences;
            if(rebuild)panel->show_page(name,false);
        }
    }
    std::string controller_choices() {
        controller_names=connected_controllers();
        // Opening the editor or unplugging a pad must not rewrite the
        // device selected in the game menu.
        std::vector<std::pair<int,std::string>> choices{{-1,"First connected"},{0,"Keyboard only"}};
        for(int slot=1;slot<=4;++slot){
            const auto& name=controller_names[slot-1];
            if(!name.empty())choices.emplace_back(slot,std::to_string(slot)+" - "+name);
            else if(slot==preferences.game.device)
                choices.emplace_back(slot,ui::format("Controller {0}",std::to_string(slot))+" ("+ui::tr("Disconnected")+")");
        }
        return select("device",preferences.game.device,choices);
    }
    void update_controller_status(){
        if(!keyboard_tab && connected_controllers()!=controller_names){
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
        const int slot=controllers.selected(preferences.game.device);
        const bool available=keyboard_tab || slot!=0;
        label("controller-status",keyboard_tab?"Keys stand in for the N64 controller":preferences.game.device==0?"Controller input disabled":slot?controllers.name(slot):"Connect a gamepad or use the keyboard.");
        label("device-state",keyboard_tab?"Ready":preferences.game.device==0?"Disabled":available?"Connected":"Disconnected");element("device-pill")->SetClass("offline",!available);
    }
    bool playing() const {return host ? host->playing() : game.handle!=nullptr;}
    bool popup() const {return page.rfind("menu-",0)==0;}
    bool modal() const {return !page.empty() && !popup();}
    void label(const char* id,const std::string& text){
        if(std::string(id)=="dialog-title"){SetWindowTextW(panel_window,wide(ui::tr(text)).c_str());return;}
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
        label("capture-phase","RELEASE ALL INPUTS");label("capture-title",ui::format("Bind N64 {0}",ui::tr(frontend::action_names.at(index))));
        auto name=pad?pad_name(preferences.game,preferences.game.face_button(preferences.game.pad.at(index))):key_name(preferences.game.keys.at(index));
        label("capture-current",ui::format("Current binding: {0}",ui::tr(name)));
        label("capture-count","");element("capture-progress")->SetProperty("width","100%");
    }
    void set_status(const std::string& text){
        if(host){host->set_status(text);return;}
        status=text;
        if(surface)label("status",text.starts_with("Ready")?"In game, press Esc or Back + Start for settings and Quit.":text);
    }
    // All windows write through the host, including the first change after
    // a corrupt settings file was detected at startup.
    void store_settings(const Preferences& next) {
        const auto contents=serialize(next);
        const auto original=profile/"settings.json";
        if(invalid_settings) {
            if(fs::exists(original))
                fs::copy_file(original,profile/("settings-invalid-"+std::to_string(GetTickCount64())+".json"));
            invalid_settings=false;
        }
        atomic_json(original,contents);
    }
    void save(bool classic=false) {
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
                next.display_fullscreen=preferences.display_fullscreen;
                next.display_width=preferences.display_width;next.display_height=preferences.display_height;
                dst.resolution=src.resolution;dst.filtering=src.filtering;
            } else if(page=="enhancements") {
                if(classic)frontend::restore_classic(dst);
                else desktop::merge_enhancements(dst,src);
            } else if(page=="language") {
                dst.language=src.language;
            } else if(page=="audio") {
                dst.volume=src.volume;dst.muted=src.muted;
            } else if(page=="controllers") {
                dst.keys=src.keys;dst.pad=src.pad;dst.device=src.device;dst.deadzone=src.deadzone;
                dst.reverse_ab=src.reverse_ab;dst.sensitivity=src.sensitivity;
            } else return;
            select_controller_profile(dst);
            host->store_settings(next);
            const bool changed_language=host->preferences.game.language!=dst.language;
            host->preferences=preferences=next;
            host->refresh_controller_panels(this);
            if(changed_language)host->refresh_language();
            return;
        }
        select_controller_profile(preferences.game);
        store_settings(preferences);
        refresh_controller_panels();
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
    void refresh_language() {
        refresh_home();
        if(popup())show_page(page,false);
        for(auto& [name,panel]:panels) {
            if(!panel->modal())continue;
            panel->preferences.game.language=preferences.game.language;
            panel->panel_saved.game.language=preferences.game.language;
            panel->show_page(panel->page,false);
        }
    }
    void refresh_home() {
        if(host)return;
        building=true;
        ui::set_language(preferences.game.language);
        update_home(*surface->document(),catalog,preferences.revision,playing() || operation.running());
        update_confirm_button(*surface->document(),preferences.game);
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
        controllers.close();
        home_pad_ready=chord_ready=false;
        try {launch_helper(game,"play",{L"--channel",session_name,L"--renderer",L"vulkan"});}
        catch(...){channel.reset();throw;}
        waiting_for_frame=true;
        set_status(ui::format("Starting USA {0} in its own window...",preferences.revision));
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
        const auto title=wide(ui::tr("Select your USA ROM"));
        const auto files=std::wstring(L"Nintendo 64 ROM")+L'\0'+L"*.z64;*.n64;*.v64"+L'\0'+wide(ui::tr("All files"))+L'\0'+L"*.*"+L'\0';
        dialog.lpstrTitle=title.c_str();dialog.lpstrFilter=files.c_str();
        dialog.lpstrFile=path.data();dialog.nMaxFile=DWORD(path.size());dialog.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST|OFN_NOCHANGEDIR;
        if(GetOpenFileNameW(&dialog))import_selected_rom(path.data());
    }
    void shortcut() {
        std::vector<wchar_t> path(32768);wcscpy_s(path.data(),path.size(),L"Caper64.lnk");
        OPENFILENAMEW dialog{sizeof(dialog)};dialog.hwndOwner=window;
        const auto title=wide(ui::tr("Save direct-launch shortcut..."));
        const auto files=wide(ui::tr("Windows shortcut"))+L'\0'+L"*.lnk"+L'\0';
        dialog.lpstrTitle=title.c_str();dialog.lpstrFilter=files.c_str();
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
    void show_page(const std::string& next,bool activate=true) {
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
            refresh_labels(*panel_surface->document());
            if(old_page!=page){size_panel();if(settings_page()){panel_saved=preferences;draft_active=true;}}
            for(const auto* name:{"video","audio","controllers","about","about-licenses","support","language","enhancements","backups","storage"})
                panel_surface->document()->SetClass(std::string("page-")+name,page==name);
            if(activate)ShowWindow(panel_window,SW_SHOW);
        }else if(panel_window)ShowWindow(panel_window,SW_HIDE);
        if(panel_surface)element("dialog-body")->SetInnerRML("");
        if(!host)for(const auto* name:{"game","controllers","video","audio","enhancements","help"})
            element((std::string("menu-")+name).c_str())->SetClass("selected",page==name || page==std::string("menu-")+name);
        if(page.empty()){building=false;return;}
        if(activate)SetFocus(active_window());
        std::string html,note="Preferences are saved automatically.";
        if(popup()) {
            const auto menu=page.substr(5);
            if(playing() && (menu=="audio" || menu=="video" || menu=="controllers" || menu=="enhancements")) {
                html=button("in-game","Esc in the game for settings",true);
            } else if(menu=="game") {
                if(playing())html+=button(manual_pause?"resume":"pause",manual_pause?"Resume game":"Pause game")+button("stop","Stop / return home");
                else html+=button("play","Play",operation.running() || !ready());
                html+=(playing()?std::string{}:language_menu())+button("verify","Verify game files...",playing() || operation.running())+button("rom","Select ROM...",playing() || operation.running())+
                    button("shortcut","Save direct-launch shortcut...",!ready())+button("saves","Open save folder")+
                    button("storage","Settings...",playing() || operation.running())+"<div class=\"separator\"/>"+button("quit","Quit");
            } else if(menu=="enhancements")html=button("enhancements","Enhancements...")+language_menu()+button("backups","Restore a save backup");
            else if(menu=="controllers")html=button("controllers","Controller mapping...")+menu_shortcut("pad-menu","Controller menu","Back+Start");
            else if(menu=="video")html=button("video","Video settings...")+menu_shortcut("fullscreen",preferences.fullscreen?"Start windowed":"Start fullscreen","F11");
            else if(menu=="audio")html=button("audio","Audio settings...")+menu_shortcut("mute",preferences.game.muted?"Unmute":"Mute","Ctrl+M");
            else html=button("logs","Open session logs")+button("support","Support report...")+button("about","About Caper64...");
            element("popup")->SetInnerRML(html);surface->context()->Update();
            RECT area{};GetClientRect(window,&area);
            const auto anchor=element(page.c_str())->GetAbsoluteOffset(Rml::BoxArea::Border).x;
            const auto x=std::clamp(anchor,0.0f,std::max(0.0f,float(area.right)-element("popup")->GetBox().GetSize().x));
            element("popup")->SetProperty("left",std::to_string(x)+"px");
            if(activate)element(page.c_str())->Focus(true);
        } else {
            auto& s=preferences.game;
            if(page=="language") {
                label("dialog-title","Language");
                html=language_panel(s.language);
            } else if(page=="enhancements") {
                label("dialog-title","Enhancements");
                html=desktop::enhancements(s,confirm_reset);
                note=desktop::enhancement_note(s);
            } else if(page=="storage") {
                label("dialog-title","Settings");
                html=folder.render();
                note=folder.message.empty()?"Ready":folder.message;
            } else if(page=="backups") {
                label("dialog-title","Restore a save backup");
                html=backups.render();
                note=backups.message.empty()?"Ready":backups.message;
            } else if(page=="video") {
                label("dialog-title","Video settings");
                html=desktop::video(preferences,resolutions);
            } else if(page=="audio") {
                label("dialog-title","Audio settings");
                html=desktop::audio(s);
            } else if(page=="controllers") {
                label("dialog-title","Controls");
                const auto device_heading=keyboard_tab?std::string("<strong>Keyboard</strong>"):controller_choices();
                html=desktop::controllers(s,keyboard_tab,controller_diagram,selected_control,device_heading,key_name);
                note="Changes save automatically.";
            } else if(page=="support") {
                label("dialog-title","Support report");
                html=desktop::support(operation.running());
                note="Nothing is uploaded.";
            } else {
                label("dialog-title","About Caper64");
                html=desktop::about(page=="about-licenses",selected_license,root,ready()?preferences.revision:"");
            }
            element("dialog-body")->SetInnerRML(html);label("dialog-note",note);element("dialog-body")->SetScrollTop(0);
            element("dialog-footer-actions")->SetInnerRML(settings_page()?button("cancel","Cancel")+button("apply","Apply",true):button("close","Close"));
            if(settings_page()){element("action-apply")->SetClass("primary",true);update_draft();}
            if(page=="video") {
                element("action-pause-inactive")->SetClass("selected",preferences.pause_inactive);
            }
            if(page=="audio"){
                element("action-mute")->SetClass("selected",s.muted!=0);
                element("volume-value")->SetClass("muted",s.muted!=0);
                if(s.muted)label("volume-note",ui::format("Volume stays at {0} for when you unmute.",std::to_string(s.volume)+"%"));
            }
            if(page=="controllers"){
                element(keyboard_tab?"action-controls-keyboard":"action-controls-controller")->SetClass("selected",true);
                if(!keyboard_tab)element(controller_diagram?"action-controls-diagram":"action-controls-list")->SetClass("selected",true);
                element("dialog-footer-actions")->SetInnerRML(desktop::controller_footer(keyboard_tab,s));
                element("action-close")->SetClass("primary",true);update_controller_status();
            }
            if(page=="about" || page=="about-licenses")element(("action-"+page).c_str())->SetClass("selected",true);
            if(page=="about-licenses")element(("action-license-"+std::to_string(selected_license)).c_str())->SetClass("selected",true);
        }
        building=false;
    }
    void set_setting(const std::string& name,const std::string& value) {
        if(page=="video" && desktop::set_mode(preferences,name,std::stoi(value))) {
            save();
            if(name=="mode")show_page(page);
            return;
        }
        if(page=="enhancements" && desktop::edit_enhancement(preferences.game,name,std::stoi(value))) {
            save();
            if(name=="refresh")show_page(page);
            if(name=="rumble")label("rumble-value",std::to_string(preferences.game.rumble)+"%");
            return;
        }
        {
            const int number=std::stoi(value);auto next=preferences.game;
            if(name=="resolution")next.resolution=number;else if(name=="filtering")next.filtering=number;
            else if(name=="volume")next.volume=number;else if(name=="device")next.device=number;
            else if(name=="deadzone")next.deadzone=number;else if(name=="sensitivity")next.sensitivity=number;else return;
            if(!frontend::valid(next))throw std::runtime_error("Unsupported preference value");preferences.game=next;
            if(name=="volume" && element("volume-value"))label("volume-value",preferences.game.muted?"Muted":std::to_string(number)+"%");
            if(name=="deadzone" && element("deadzone-value"))label("deadzone-value",std::to_string(number)+"%");
            if(name=="sensitivity" && element("sensitivity-value"))label("sensitivity-value",std::to_string(number)+"%");
        }
        save();refresh_home();if(name=="device" && page=="controllers")show_page("controllers");
    }
    void act(const std::string& action,const std::string& value="") {
        if(playing() && (action=="fullscreen" || action=="mute" || action.starts_with("setting:") || action.starts_with("language-"))){
            set_status("Change settings in the game with Esc or Back + Start.");return;
        }
        if(action.rfind("setting:",0)==0){set_setting(action.substr(8),value);return;}
        if(action.rfind("menu-",0)==0){show_page(page==action && value!="open"?"":action);return;}
        if(action=="close" || action=="cancel"){show_page("");return;}
        if(action=="pad-menu" && !playing() && !operation.running()){
            show_page("");hide_panels();surface->pad_menu().show(available_language_mask,frontend::display_sizes(window));return;
        }
        if(action=="language" || action=="enhancements" || action=="backups" || action=="storage"){
            (host ? host : this)->show_page(action);return;
        }
        if(page=="storage" && host && !playing() && action.starts_with("folder-")) {
            if(host->operation.running() || host->closing) {
                label("dialog-note","Waiting for the current file operation to finish...");
                return;
            }
            if(folder.paths.pinned)return;
            if(action=="folder-choose") {
                try {folder.select(choose_data_folder(panel_window,profile));}
                catch(const std::exception&) {folder.message=desktop::FolderPanel::failure;}
            } else if(folder.act(action)) {
                host->restart=host->closing=true;
                actions.clear();
                PostMessageW(window,WM_CLOSE,0,0);
                return;
            }
            show_page(page);
            return;
        }
        if(page=="enhancements" && !playing() && action.starts_with("classic-")) {
            const bool apply=confirm_reset && action=="classic-confirm";
            confirm_reset=action=="classic-prompt";
            if(apply)save(true);
            show_page(page);
            return;
        }
        if(page=="backups" && !playing() && action.starts_with("backup-")) {
            backups.handle(action);show_page(page);return;
        }
        if(page=="enhancements" && !playing() && desktop::edit_enhancement(preferences.game,action)) {
            save();show_page(page);return;
        }
        if(action.starts_with("language-")){
            preferences.game.language=frontend::installed_language(frontend::language_index(action.substr(9)),available_language_mask);
            save();show_page("language");return;
        }
        if(action=="apply") {draft_active=false;save();panel_saved=preferences;draft_active=true;update_draft();label("dialog-note","Saved");return;}
        if(action=="video" || action=="audio" || action=="controllers" || action=="support" || action=="about" || action=="about-licenses"){show_page(action);return;}
        if(action=="play"){start_game();return;}
        if(action=="stop"){show_page("");stop_game();return;}
        if(action=="pause" || action=="resume"){manual_pause=action=="pause";if(channel)frontend::write((*channel)->pause,manual_pause);show_page("");return;}
        if(action=="quit"){PostMessageW(window,WM_CLOSE,0,0);return;}
        if(action=="fullscreen"){toggle_fullscreen();if(!page.empty())show_page(page);return;}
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
        if(action.rfind("license-",0)==0){selected_license=std::clamp(std::stoi(action.substr(8)),0,desktop::last_notice);show_page("about-licenses");return;}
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
        if(action=="reverse-ab"){preferences.game.reverse_ab=!preferences.game.reverse_ab;save();show_page("controllers");return;}
        if(action=="reset-controls") {if(keyboard_tab)preferences.game.keys=frontend::Settings{}.keys;else preferences.game.reset_pad();save();show_page("controllers");return;}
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
            preferences=read_preferences(profile);
            preferences.game.language=frontend::installed_language(preferences.game.language,available_language_mask);
        } catch(const std::exception& e){result={{"ok",false},{"message",e.what()}};}
        set_status(result.value("message","Game stopped."));
        show_page("",false);refresh_language();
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
            static const std::array<const char*,6> menus{"menu-game","menu-controllers","menu-video","menu-audio","menu-enhancements","menu-help"};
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
        const auto sample=controllers.poll_menu(preferences.game.device);
        const auto& pad=sample.pad;
        const WORD chord=XINPUT_GAMEPAD_BACK|XINPUT_GAMEPAD_START;
        const auto held=pad.wButtons;
        if(!sample.available || (held&chord)==0)chord_ready=sample.available;
        if(!menu.visible() && chord_ready && (held&chord)==chord){
            show_page("");hide_panels();
            menu.show(available_language_mask,frontend::display_sizes(window));
        }
        if(menu.visible()){
            home_pad_ready=chord_ready=false;
            std::array<bool,256> keys{};
            for(int key=8;key<256;++key)keys[key]=(GetAsyncKeyState(key)&0x8000)!=0;
            POINT mouse{};GetCursorPos(&mouse);ScreenToClient(window,&mouse);
            menu.input(keys,pad,sample.selected_connected,mouse.x,mouse.y,(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0,wheel);
            wheel=0;
            auto next=preferences;
            const auto result=surface->render(&next);
            if(result==PadMenu::Result::changed) {
                const auto saved=preferences;
                preferences=next;
                try {save();} catch(...) {preferences=saved;throw;}
                if(saved.game.language!=preferences.game.language) refresh_language();
            } else if(result==PadMenu::Result::quit)PostMessageW(window,WM_CLOSE,0,0);
            return true;
        }
        if(sample.selected_connected && page.empty() && ready() && !(held&chord)){
            if(!frontend::pad_pressed(pad,preferences.game.face_button(13)))home_pad_ready=true;
            else if(home_pad_ready){home_pad_ready=false;start_game();}
        }else home_pad_ready=false;
        return false;
    }
    void tick() {
        if(!host){
            complete_operation();
            complete_game();
            if(channel && playing()){
                const auto serial=frontend::read((*channel)->applied_serial);
                if(serial!=last_applied && GetTickCount64()>=next_language_check){
                    const auto result=mirror_language(preferences,profile);
                    if(result==LanguageUpdate::retry)next_language_check=GetTickCount64()+240;
                    else last_applied=serial;
                    if(result==LanguageUpdate::changed)refresh_language();
                }
            }else {last_applied=0;next_language_check=0;}
        }
        if(!host && !playing() && !closing) {
            controllers.open(root/"bin");
            controllers.update();
            if(select_controller_profile(preferences.game)) {
                home_pad_ready=chord_ready=false;
                refresh_controller_panels();
            }
        }
        while(!actions.empty()){auto [action,value]=actions.front();actions.pop_front();act(action,value);}
        if(learning>=0 || pad_learning>=0) {
            bool held=false;
            if(learning>=0)for(int key=8;key<256;++key)if(GetKeyState(key)&0x8000){held=true;break;}
            if(!binding_listening && learning>=0 && !held && GetTickCount64()-binding_started>=400)binding_listening=GetTickCount64();
            if(binding_listening){
                const auto elapsed=GetTickCount64()-binding_listening;
                if(elapsed>=10000)cancel_binding();
                else {label("capture-phase","LISTENING");label("capture-count",ui::format("Cancels in {0} s",std::to_string((10000-elapsed+999)/1000)));element("capture-progress")->SetProperty("width",std::to_string(100.-elapsed/100.)+"%");}
            }
        }
        if(pad_learning>=0) {
            const auto sample=controllers.poll_menu(preferences.game.device);
            int pressed=0;
            if(sample.selected_connected)for(int code=1;code<=22;++code)if(frontend::pad_pressed(sample.pad,code)){pressed=code;break;}
            if(!sample.selected_connected){cancel_binding();}
            else if(!pressed && GetTickCount64()-binding_started>=400){pad_released=true;if(!binding_listening)binding_listening=GetTickCount64();}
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
    bool portable=false;
    int argc=0;auto** argv=CommandLineToArgvW(GetCommandLineW(),&argc);
    for(int i=1;i<argc;++i) {
        const std::wstring arg=argv[i];
        if(arg==L"--profile" && i+1<argc)app.profile=argv[++i];
        else if(arg==L"--rom" && i+1<argc)app.rom=fs::absolute(argv[++i]);
        else if(arg.starts_with(L"--rom=") && arg.size()>6)app.rom=fs::absolute(arg.substr(6));
        else if(arg==L"--play")app.quick_play=true;
        else if(arg==L"--portable")portable=true;
        else throw std::runtime_error("Unknown launcher argument");
    }
    LocalFree(argv);
    app.root=app.executable.parent_path();
    app.service=app.root/"bin/CaperService.exe";
    if(auto data=frontend::environment_value(L"RECOMPLAUNCHER_DATA"); !data.empty())app.profile=data;
    app.folder.paths.start(app.root,app.profile.empty() && !portable ? profile_directory() : fs::path{},
                           app.profile,portable);
    app.profile=app.folder.paths.current;
    fs::create_directories(app.profile);
    app.instance_lock=CreateFileW((app.profile/"launcher.lock").c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(app.instance_lock==INVALID_HANDLE_VALUE)throw std::runtime_error("This launcher profile is already open");
    available_language_mask=frontend::language_mask(app.root);
#ifdef CAPER_HAS_DLSSG
    frontend::frame_generation=frontend::probe_frame_generation(app.root/"bin");
#endif
    try {
        app.preferences=read_preferences(app.profile);
        app.preferences.game.language=frontend::installed_language(app.preferences.game.language,available_language_mask);
    }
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
    app.controllers.close();
    if(app.restart) {
        // A folder change always returns to the launcher. Do not repeat a
        // one-time import or a direct-play request.
        STARTUPINFOW startup{sizeof(startup)};
        PROCESS_INFORMATION child{};
        if(CreateProcessW(app.executable.c_str(),nullptr,nullptr,nullptr,FALSE,0,nullptr,
                          app.root.c_str(),&startup,&child)) {
            CloseHandle(child.hThread);CloseHandle(child.hProcess);
        } else {
            MessageBoxW(nullptr,wide(ui::tr("Restart Caper64 to use the new folder.")).c_str(),
                        L"Caper64",MB_OK|MB_ICONINFORMATION);
        }
    }
    CoUninitialize();
    return 0;
}catch(const std::exception& error){
    MessageBoxW(nullptr,wide(error.what()).c_str(),L"Caper64",MB_OK|MB_ICONERROR);
    app.shutdown_panels();app.main_surface.reset();app.surface=nullptr;
    return 1;
}
