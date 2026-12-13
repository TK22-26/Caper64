// Linux launcher. The native game owns its own SDL window until it exits.
#include "desktop.hpp"
#include "pad_menu.hpp"
#include "scene_motion.hpp"
#include "scooby/frontend_input.hpp"
#include "svg_linux.hpp"
#include "scooby/linux_window.hpp"

#include <RmlUi_Platform_SDL.h>
#include <RmlUi/Core/Elements/ElementFormControl.h>
#include <RmlUi/Core/Elements/ElementFormControlSelect.h>
#include <fcntl.h>
#include <spawn.h>
#include <sys/file.h>
#include <sys/wait.h>
#include <cerrno>
#include <cctype>
#include <cstdlib>
#include <chrono>
#include <deque>
#include <iostream>
#include <memory>
#include <tuple>
#include <system_error>

using namespace scooby;
using namespace scooby::launcher;

namespace {
fs::path data_directory() {
    if(const auto* path=std::getenv("XDG_DATA_HOME");path && fs::path(path).is_absolute())
        return fs::path(path)/"Caper64";
    if(const auto* home=std::getenv("HOME");home && *home)
        return fs::path(home)/".local/share/Caper64";
    throw std::runtime_error("No user data folder available");
}

constexpr const char* game_hint="In game, press Esc or Back+Start for settings and Quit.";
constexpr const char* active_status="Closing the launcher leaves the game running.";

struct Session {
    const fs::path root=fs::canonical("/proc/self/exe").parent_path();
    fs::path profile,rom;
    Preferences prefs;
    json catalog;
    bool quick=false,reset_settings=false;
    int launcher_lock=-1,game_lock=-1;
    pid_t child=0;
    std::string status="Checking game files...";

    Session(int argc,char** argv) {
        for(int i=1;i<argc;++i) {
            const std::string arg=argv[i];
            if(arg=="--profile" && i+1<argc)profile=argv[++i];
            else if(arg=="--play")quick=true;
            else if(arg=="--rom" && i+1<argc)rom=fs::absolute(argv[++i]);
            else if(arg.starts_with("--rom=") && arg.size()>6)rom=fs::absolute(arg.substr(6));
            else throw std::runtime_error("Unknown launcher argument");
        }
        if(const auto* dir=std::getenv("RECOMPLAUNCHER_DATA");dir && *dir)profile=dir;
        if(profile.empty())profile=data_directory();
        profile=fs::absolute(profile);
        fs::create_directories(profile/"operations");
        launcher_lock=claim("launcher.lock");
        if(launcher_lock<0)throw std::runtime_error("Caper64 is already open in this profile");
        game_lock=claim("game.lock");
        reload();
        if(playing()){
            // Reconnect without starting another import, verification or game.
            status=active_status;
            try {catalog=read_json(profile/"catalog.json");}
            catch(const std::exception&){catalog=json::object();}
        }
    }
    ~Session(){
        if(game_lock>=0)close(game_lock);
        if(launcher_lock>=0)close(launcher_lock);
    }
    int claim(const char* name) const {
        const auto file=profile/name;
        int fd=open(file.c_str(),O_CLOEXEC|O_CREAT|O_RDWR,0600);
        if(fd<0)throw std::system_error(errno,std::generic_category(),"Cannot open profile lock");
        if(flock(fd,LOCK_EX|LOCK_NB)==0)return fd;
        const int error=errno;
        close(fd);
        if(error==EWOULDBLOCK)return -1;
        throw std::system_error(error,std::generic_category(),"Cannot lock profile");
    }
    bool playing() const {return game_lock<0;}
    bool ready() const {return !playing() && ready_to_play(catalog,prefs.revision);}
    void reload(){
        const auto file=profile/"settings.json";
        prefs=Preferences{};
        reset_settings=false;
        if(!fs::exists(file))return;
        try {
            prefs=deserialize(read_json(file));
            prefs.renderer=0;
        }catch(const std::exception&){
            if(playing())return;
            const auto stamp=std::chrono::system_clock::now().time_since_epoch().count();
            fs::copy_file(file,profile/("settings-invalid-"+std::to_string(stamp)+".json"));
            reset_settings=true;
            status="Settings couldn't be read. A backup was saved.";
        }
    }
    void save(const Preferences& next){
        if(playing())throw std::runtime_error(game_hint);
        if(!frontend::valid(next.game))throw std::runtime_error("Invalid controller or display settings");
        atomic_json(profile/"settings.json",serialize(next));
        prefs=next;
        reset_settings=false;
    }

    // Only Play inherits the locked file description. The service passes it to
    // the game through fork/exec, so closing the launcher cannot release it.
    pid_t spawn(const std::string& action,const fs::path& source={}) {
        if(playing())throw std::runtime_error(game_hint);
        const auto result=profile/"operations"/(action+".json");
        fs::remove(result);
        std::vector<std::string> args{(root/"bin/CaperService").string(),action,"--profile",profile.string(),
            "--revision",prefs.revision,"--result-file",result.string()};
        if(!source.empty()){args.push_back("--rom");args.push_back(source.string());}
        std::vector<char*> argv;
        for(auto& arg:args)argv.push_back(arg.data());
        argv.push_back(nullptr);
        posix_spawn_file_actions_t files;
        posix_spawnattr_t attributes;
        int error=posix_spawn_file_actions_init(&files);
        if(error)throw std::system_error(error,std::generic_category(),"Cannot prepare CaperService");
        error=posix_spawnattr_init(&attributes);
        pid_t pid=-1;
        if(!error){
            if(action=="play"){
                // dup2 with equal descriptors clears FD_CLOEXEC in the child.
                error=posix_spawn_file_actions_adddup2(&files,game_lock,game_lock);
#ifdef POSIX_SPAWN_SETSID
                if(!error)error=posix_spawnattr_setflags(&attributes,POSIX_SPAWN_SETSID);
#endif
            }
            if(!error)error=posix_spawn(&pid,argv[0],&files,&attributes,argv.data(),environ);
            posix_spawnattr_destroy(&attributes);
        }
        posix_spawn_file_actions_destroy(&files);
        if(error)throw std::system_error(error,std::generic_category(),"Cannot start bin/CaperService");
        return pid;
    }
    bool run(const std::string& action,const fs::path& source={}) {
        const auto pid=spawn(action,source);
        int code=0;
        while(waitpid(pid,&code,0)<0)
            if(errno!=EINTR)throw std::system_error(errno,std::generic_category(),"Cannot wait for CaperService");
        const auto result=profile/"operations"/(action+".json");
        if(!fs::exists(result))throw std::runtime_error("CaperService closed without a result");
        auto report=read_json(result);
        const bool ok=report.value("ok",false) && WIFEXITED(code) && WEXITSTATUS(code)==0;
        if(ok && action=="catalog")catalog=report;
        if(ok && action=="import"){
            catalog=read_json(profile/"catalog.json");
            auto next=prefs;
            next.revision=report.at("revision").get<std::string>();
            save(next);
        }
        if(!reset_settings || !ok)status=report.value("message",ok ? (ready()?game_hint:"Select your supported USA ROM.") : "Operation failed.");
        return ok;
    }
    void start(){
        if(!ready())return;
        fs::remove(profile/"operations"/"game-ready");
        if(reset_settings || !fs::exists(profile/"settings.json"))save(prefs);
        child=spawn("play");
        close(game_lock);
        game_lock=-1;
        status=active_status;
    }
    // Reattached launchers have no child PID. Only reacquiring the lease
    // proves both service and game have finished writing this profile.
    bool finished(){
        if(!playing())return false;
        if(child>0){
            const auto done=waitpid(child,nullptr,WNOHANG);
            if(done==0 || (done<0 && errno==EINTR))return false;
            child=0;
        }
        game_lock=claim("game.lock");
        if(playing())return false;
        try{
            const auto report=read_json(profile/"operations"/"play.json");
            status=report.value("message","Game closed.");
        }catch(const std::exception&){
            status="Game closed without a report. See Help for session logs.";
        }
        reload();
        return true;
    }
};

void open_path(const fs::path& path,bool directory=false) {
    if(directory)fs::create_directories(path);
    std::unique_ptr<char,decltype(&g_free)> uri(g_filename_to_uri(path.c_str(),nullptr,nullptr),g_free);
    if(!uri || SDL_OpenURL(uri.get())!=0)throw std::runtime_error("Cannot open the selected file or folder.");
}

struct Window {
    SDL_Window* window=nullptr;
    SDL_GLContext context=nullptr;
    Window() {
        linux_window::set_identity();
        if(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMECONTROLLER)!=0)throw std::runtime_error(SDL_GetError());
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK,SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION,3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION,3);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER,1);
        SDL_Rect area{0,0,1280,744};
        SDL_GetDisplayUsableBounds(0,&area);
        window=SDL_CreateWindow("Caper64",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,
            std::min(1280,area.w),std::min(744,area.h-42),SDL_WINDOW_HIDDEN|SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE);
        if(!window)throw std::runtime_error(SDL_GetError());
        context=SDL_GL_CreateContext(window);
        if(!context)throw std::runtime_error(SDL_GetError());
        linux_window::set_icon(window);
        SDL_SetWindowMinimumSize(window,800,500);
        SDL_GL_SetSwapInterval(0);
        if(!RmlGL3::Initialize())throw std::runtime_error("Caper64 requires OpenGL 3.3 for the launcher.");
        SDL_StopTextInput();
    }
    ~Window(){
        RmlGL3::Shutdown();
        SDL_GL_DeleteContext(context);
        SDL_DestroyWindow(window);
        SDL_Quit();
    }
};

std::string key_name(int key) {
    if(!key)return "Unbound";
    if(auto symbol=frontend::key_symbol(key))return SDL_GetKeyName(symbol);
    return "Key "+std::to_string(key);
}

// One RmlUi document and draft per modeless settings window. Use the same
// logical sizes as Windows, rasterizing text and artwork at the actual size.
struct Panel {
    const std::string name;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window{nullptr,SDL_DestroyWindow};
    SvgRenderer renderer;
    Rml::Context* context=nullptr;
    Rml::ElementDocument* document=nullptr;
    Rml::Element* body=nullptr;
    Preferences draft;
    int width=0,height=0;
    bool open=false,dirty=true,building=false;
    bool keyboard_tab=false,controller_diagram=false,licenses=false;
    int selected_control=0,selected_license=0;

    Panel(const std::string& name,const fs::path& root,SDL_Window* parent):name(name){
        if(!renderer)throw std::runtime_error("Cannot create settings renderer");
        const int screen=std::max(0,SDL_GetWindowDisplayIndex(parent));
        SDL_Rect area{0,0,1280,744};
        SDL_GetDisplayUsableBounds(screen,&area);
        std::tie(width,height)=desktop::size(name=="controls"?"controllers":name,root);
        if(name=="rom")height=540;
        float dpi=96.f;
        SDL_GetDisplayDPI(screen,&dpi,nullptr,nullptr);
        const float scale=std::clamp(std::round(dpi/24.f)*.25f,1.25f,2.5f);
        const int w=std::min(int(std::round(width*scale)),area.w);
        const int h=std::min(int(std::round(height*scale)),area.h-42);
        SDL_Rect center;
        SDL_GetWindowPosition(parent,&center.x,&center.y);
        SDL_GetWindowSize(parent,&center.w,&center.h);
        const int x=std::clamp(center.x+(center.w-w)/2,area.x,area.x+area.w-w);
        const int y=std::clamp(center.y+(center.h-h)/2,area.y,area.y+area.h-h);
        window.reset(SDL_CreateWindow("Caper64",x,y,w,h,SDL_WINDOW_HIDDEN|SDL_WINDOW_OPENGL|SDL_WINDOW_RESIZABLE));
        if(!window)throw std::runtime_error(SDL_GetError());
        linux_window::set_icon(window.get());
        SDL_SetWindowMinimumSize(window.get(),std::min(width,w),std::min(height,h));
        context=Rml::CreateContext("caper64-"+name,{1,1},&renderer);
        if(!context)throw std::runtime_error("Cannot create settings context");
        resize();
        document=context->LoadDocument((root/"ui/panel.rml").string());
        if(!document || !(body=document->GetElementById("dialog-body")))throw std::runtime_error("Missing settings view");
        document->Show();
    }
    Rml::Element* element(const std::string& id)const {return document->GetElementById(id);}
    void label(const std::string& id,const std::string& text){
        element(id)->SetInnerRML(escaped(text));
        dirty=true;
    }
    void resize(){
        int w,h;
        SDL_GetWindowSize(window.get(),&w,&h);
        if(w<=0 || h<=0)return;
        renderer.SetViewport(w,h);
        context->SetDimensions({w,h});
        context->SetDensityIndependentPixelRatio(std::min({2.5f,float(w)/width,float(h)/height}));
        dirty=true;
    }
    void present(SDL_GLContext gl){
        if(!open || !dirty || SDL_GetWindowFlags(window.get())&(SDL_WINDOW_HIDDEN|SDL_WINDOW_MINIMIZED))return;
        if(SDL_GL_MakeCurrent(window.get(),gl)!=0)throw std::runtime_error(SDL_GetError());
        context->Update();
        renderer.Clear();renderer.BeginFrame();
        context->Render();renderer.EndFrame();
        SDL_GL_SwapWindow(window.get());
        dirty=false;
    }
    void hide(){
        open=false;
        SDL_HideWindow(window.get());
    }
};

struct Command {
    Panel* panel;
    std::string name,value;
};

struct App final : Rml::EventListener {
    Session& session;
    SDL_Window* window;
    SDL_GLContext gl;
    SystemInterface_SDL system;
    SvgRenderer renderer;
    Rml::Context* context;
    Rml::ElementDocument* document;
    std::vector<std::unique_ptr<Panel>> panels;
    std::deque<Command> actions;
    std::string menu;
    fs::path folder;
    std::vector<fs::path> choices;
    std::unique_ptr<SDL_GameController,decltype(&SDL_GameControllerClose)> pad{nullptr,SDL_GameControllerClose};
    std::unique_ptr<PadMenu> pad_menu;
    float menu_wheel=0;
    bool running=true,binding_pad=false,binding_armed=false,arm_pad=false,arm_menu=false,awaiting_frame=false;
    int binding=-1;
    Uint32 binding_time=0,started=0,last_poll=0;

    explicit App(Session& session,Window& host):session(session),window(host.window),gl(host.context),system(window) {
        if(!renderer)throw std::runtime_error("Cannot create OpenGL launcher renderer");
        Rml::SetSystemInterface(&system);Rml::SetRenderInterface(&renderer);
        if(!Rml::Initialise())throw std::runtime_error("Cannot initialize RmlUi");
        const auto ui=session.root/"ui";
        for(const auto* file:{"Creepster-Regular.ttf","Fredoka[wdth,wght].ttf","JetBrainsMono[wght].ttf"})
            if(!Rml::LoadFontFace((ui/"fonts"/file).string()))throw std::runtime_error("Missing launcher font");
        context=Rml::CreateContext("caper64",{1,1});
        if(!context)throw std::runtime_error("Cannot create RmlUi context");
        resize();
        document=context->LoadDocument((ui/"main.rml").string());
        if(!document)throw std::runtime_error("Missing launcher interface");
        for(const auto* event:{"click","change","mouseover"})document->AddEventListener(event,this);
        document->Show();
        refresh();
        connect_pad();
    }
    ~App(){
        SDL_GL_MakeCurrent(window,gl);
        pad_menu.reset();
        for(const auto* event:{"click","change","mouseover"}){
            document->RemoveEventListener(event,this);
            for(const auto& p:panels)p->document->RemoveEventListener(event,this);
        }
        Rml::Shutdown();
    }
    void resize(){
        int w,h;
        SDL_GetWindowSize(window,&w,&h);
        if(w<=0 || h<=0)return;
        renderer.SetViewport(w,h);
        context->SetDimensions({w,h});
        context->SetDensityIndependentPixelRatio(std::min({1.f,w/960.f,h/600.f}));
    }
    Panel* find(const std::string& name) const {
        for(const auto& p:panels)if(p->name==name)return p.get();
        return nullptr;
    }
    void connect_pad(){
        pad.reset();
        arm_pad=arm_menu=false;
        if(session.playing())return;
        int connected=0;
        for(int i=0;i<SDL_NumJoysticks();i++){
            if(!SDL_IsGameController(i))continue;
            if(session.prefs.game.device>0 && ++connected!=session.prefs.game.device)continue;
            pad.reset(SDL_GameControllerOpen(i));
            if(pad)return;
        }
    }
    void refresh(){
        const bool active=session.playing();
        update_home(*document,session.catalog,session.prefs.revision,active);
        document->GetElementById("status")->SetInnerRML(escaped(session.status));
        for(auto id:{"swap-rom","footer-play"}){
            auto* element=document->GetElementById(id);
            if(active)element->SetProperty("display","none");
            else element->RemoveProperty("display");
        }
        if(active){
            document->SetClass("rom-ready",true);
            document->GetElementById("revision")->SetInnerRML(game_hint);
        }
        auto* play_button=document->GetElementById("play");
        play_button->SetClass("primary",!active);
        play_button->SetClass("selected",active);
        play_button->SetInnerRML(active?
            (awaiting_frame?"<span>Starting...</span>":"<span>In game</span>"):
            "<span class=\"play-icon\"/><span>Play</span>");
    }
    bool minimized() const {return SDL_GetWindowFlags(window)&SDL_WINDOW_MINIMIZED;}
    void sync_windows(bool visible){
        for(auto& p:panels)if(p->open){
            if(visible){SDL_ShowWindow(p->window.get());p->dirty=true;}
            else SDL_HideWindow(p->window.get());
        }
    }
    bool pad_visible() const {return pad_menu && pad_menu->visible();}
    void hide_pad(){
        if(pad_visible())pad_menu->hide();
        arm_menu=arm_pad=false;
        menu_wheel=0;
    }
    void show_pad(){
        if(session.playing())return;
        popup();
        arm_menu=arm_pad=false;
        menu_wheel=0;
        if(SDL_GL_MakeCurrent(window,gl)!=0)throw std::runtime_error(SDL_GetError());
        if(!pad_menu)pad_menu=std::make_unique<PadMenu>();
        pad_menu->show();
    }
    void menu_change(const Preferences& next){
        // Propagate just the changed values, preserving unrelated drafts.
        const auto changes=json::diff(serialize(session.prefs),serialize(next));
        if(changes.empty())return;
        const bool device_changed=next.game.device!=session.prefs.game.device;
        session.save(next);
        if(device_changed)connect_pad();
        for(auto& p:panels){
            if(!p->open || (p->name!="video" && p->name!="audio" && p->name!="controls"))continue;
            p->draft=deserialize(serialize(p->draft).patch(changes));
            populate(*p);
        }
        session.status="Settings saved. Changes apply the next time you play.";
        refresh();
    }
    void render_pad(){
        if(!pad_visible())return;
        if(session.playing() || SDL_GetKeyboardFocus()!=window){hide_pad();return;}
        std::array<bool,256> keys{};
        int count=0;
        const auto* keyboard=SDL_GetKeyboardState(&count);
        for(int scan=1;scan<count;++scan){
            if(!keyboard[scan])continue;
            const int code=frontend::key_code(SDL_GetKeyFromScancode(SDL_Scancode(scan)));
            if(code>0 && code<256)keys[code]=true;
        }
        int x,y,w,h;
        const bool down=SDL_GetMouseState(&x,&y)&SDL_BUTTON_LMASK;
        SDL_GetWindowSize(window,&w,&h);
        pad_menu->input(keys,frontend::poll_pad(pad.get()),pad && SDL_GameControllerGetAttached(pad.get()),x,y,down,menu_wheel);
        menu_wheel=0;
        auto next=session.prefs;
        switch(pad_menu->render(next,w,h)){
            case PadMenu::Result::changed: menu_change(next);break;
            case PadMenu::Result::resume: hide_pad();break;
            case PadMenu::Result::quit: hide_pad();running=false;break;
            default: break;
        }
    }
    void render(){
        if(minimized())return;
        for(auto& p:panels)p->present(gl);
        if(SDL_GL_MakeCurrent(window,gl)!=0)throw std::runtime_error(SDL_GetError());
        scene_motion::update(document,system.GetElapsedTime());
        context->Update();
        renderer.Clear();renderer.BeginFrame();
        context->Render();renderer.EndFrame();
        try {render_pad();}
        catch(const std::exception& error){
            hide_pad();session.status=error.what();refresh();
        }
        SDL_GL_SwapWindow(window);
    }
    void ProcessEvent(Rml::Event& event) override {
        if(pad_visible())return;
        auto* target=event.GetTargetElement();
        Panel* panel=nullptr;
        for(auto& p:panels)if(p->context==target->GetContext()){panel=p.get();break;}
        if(panel && panel->building)return;
        const bool change=event.GetType()=="change";
        const auto* attr=change?"data-setting":"data-action";
        while(target && !target->HasAttribute(attr))target=target->GetParentNode();
        if(!target){
            if(event.GetType()=="click" && !menu.empty() && !panel)actions.push_back({nullptr,"close",""});
            return;
        }
        if(target->HasAttribute("disabled"))return;
        const auto name=target->GetAttribute<Rml::String>(attr,"");
        if(change){
            if(auto* c=dynamic_cast<Rml::ElementFormControl*>(target))actions.push_back({panel,"set-"+name,c->GetValue()});
        }else if(event.GetType()=="mouseover"){
            if(!menu.empty() && name.starts_with("menu-") && menu!=name)actions.push_back({nullptr,name,"open"});
        }else actions.push_back({panel,name,""});
    }
    void popup(const std::string& next={}) {
        auto* list=document->GetElementById("popup");
        for(auto name:{"menu-game","menu-video","menu-audio","menu-controllers","menu-help"})
            document->GetElementById(name)->SetClass("selected",next==name);
        list->SetProperty("display","none");
        list->SetInnerRML("");
        menu=next;
        if(menu.empty())return;
        std::string items;
        const bool active=session.playing();
        if(menu=="menu-game")
            items=button("play","Play",!session.ready())+language_menu(session.root)+button("rom","Select ROM...",active)+
                  button("verify","Verify game files",active)+button("saves","Open save folder",active)+
                  button("quit",active?"Close launcher":"Quit");
        if(menu=="menu-video")items=button("video","Video settings...")+
            (active?"":menu_shortcut("fullscreen",session.prefs.fullscreen?"Windowed":"Fullscreen","F11"));
        if(menu=="menu-audio")items=button("audio","Audio settings...")+
            (active?"":menu_shortcut("mute",session.prefs.game.muted?"Unmute":"Mute","Ctrl+M"));
        if(menu=="menu-controllers")items=button("controls","Controller mapping...")+
            (active?"":menu_shortcut("pad-menu","Controller menu","Back+Start"));
        if(menu=="menu-help")items=button("logs","Open session logs")+button("support","Support report...",active)+button("about","About Caper64...");
        list->SetInnerRML(items);
        list->SetProperty("left",std::to_string(document->GetElementById(menu)->GetAbsoluteOffset(Rml::BoxArea::Border).x)+"px");
        list->SetProperty("display","block");
    }
    void show(const std::string& name){
        popup();
        auto* p=find(name);
        if(!p){
            auto panel=std::make_unique<Panel>(name,session.root,window);
            p=panel.get();
            for(const auto* event:{"click","change"})p->document->AddEventListener(event,this);
            panels.push_back(std::move(panel));
        }
        if(!p->open){
            p->draft=session.prefs;
            p->licenses=false;
            populate(*p);
            p->open=true;
        }
        SDL_ShowWindow(p->window.get());
        SDL_RestoreWindow(p->window.get());
        SDL_RaiseWindow(p->window.get());
        p->dirty=true;
    }
    void close_panel(Panel& p){
        if(p.name=="controls")cancel_binding(p);
        p.hide();
    }
    std::string controller_choices(int wanted)const {
        std::vector<std::pair<int,std::string>> devices{{-1,"First connected"},{0,"Keyboard only"}};
        int connected=0;
        for(int i=0;i<SDL_NumJoysticks() && connected<4;++i){
            if(!SDL_IsGameController(i))continue;
            const auto* name=SDL_GameControllerNameForIndex(i);
            ++connected;
            devices.emplace_back(connected,std::to_string(connected)+" - "+(name?name:"Gamepad"));
        }
        if(wanted>connected)devices.emplace_back(wanted,"Controller "+std::to_string(wanted)+" (offline)");
        return select("device",wanted,devices);
    }
    void controller_status(Panel& p)const {
        const bool disabled=p.draft.game.device==0;
        const bool connected=!disabled && pad && SDL_GameControllerGetAttached(pad.get());
        p.label("controller-status",p.keyboard_tab?"Keys stand in for the N64 controller":
            disabled?"Controller input disabled":connected?"Controller ready. Back+Start opens the menu.":
            "Connect a gamepad or use the keyboard.");
        p.label("device-state",p.keyboard_tab?"Ready":disabled?"Disabled":connected?"Connected":"Disconnected");
        p.element("device-pill")->SetClass("offline",!p.keyboard_tab && !connected);
    }
    // Merge only fields belonging to this window. A second open window, a
    // shortcut or a ROM import may have changed other preferences meanwhile.
    Preferences merged(const Panel& p)const {
        auto next=session.prefs;
        const auto& draft=p.draft;
        if(p.name=="video"){
            next.fullscreen=draft.fullscreen;
            next.width=draft.width;next.height=draft.height;
            next.pause_inactive=draft.pause_inactive;
            next.game.resolution=draft.game.resolution;
            next.game.filtering=draft.game.filtering;
        }else if(p.name=="audio"){
            next.game.volume=draft.game.volume;
            next.game.muted=draft.game.muted;
        }else if(p.name=="controls"){
            next.game.keys=draft.game.keys;
            next.game.pad=draft.game.pad;
            next.game.reverse_ab=draft.game.reverse_ab;
            next.game.device=draft.game.device;
            next.game.deadzone=draft.game.deadzone;
        }
        return next;
    }
    void update_draft(Panel& p,bool saved=false){
        const bool changed=serialize(merged(p))!=serialize(session.prefs);
        auto* apply=p.element("action-apply");
        if(changed)apply->RemoveAttribute("disabled");else apply->SetAttribute("disabled","");
        apply->SetClass("disabled",!changed);
        p.label("dialog-note",changed?"Changes not applied yet":saved?"Saved":"No changes");
        p.element("dialog-note")->SetClass("dirty",changed);
    }
    void populate(Panel& p){
        const auto& page=p.name;
        const auto& draft=p.draft;
        const auto& game=draft.game;
        const bool locked=session.playing() && page!="about";
        const bool apply=!locked && (page=="video" || page=="audio");
        const auto style=locked?"":page=="controls"?"controllers":page=="about" && p.licenses?"about-licenses":page;
        for(auto name:{"audio","video","controllers","language","about","about-licenses","rom","support"})
            p.document->SetClass(std::string("page-")+name,style==name);
        p.document->SetClass("capturing",false);
        std::string content,note;
        auto footer=button("close","Close");
        const char* title=page=="video"?"Video settings":page=="audio"?"Audio settings":page=="controls"?"Controls":
            page=="about"?"About":page=="language"?"Text language":page=="support"?"Support report":"Select your USA ROM";
        SDL_SetWindowTitle(p.window.get(),(std::string(title)+" - Caper64").c_str());
        if(locked){
            content="<div class=\"panel\"><div class=\"section-title\">GAME IN PROGRESS</div><p>"+std::string(game_hint)+"</p></div>";
            note="Settings refresh when the game closes.";
        }else if(page=="rom"){
            content=browser();
            note="Use your own USA 1.0 or 1.1 cartridge dump.";
        }else if(page=="language"){
            content=language_panel(session.root,session.profile);
            note="Saved automatically. Changes apply next time you play.";
        }else if(page=="video")content=desktop::video(draft);
        else if(page=="audio")content=desktop::audio(game);
        else if(page=="controls"){
            const auto device=p.keyboard_tab?std::string("<strong>Keyboard</strong>"):controller_choices(game.device);
            content=desktop::controllers(game,p.keyboard_tab,p.controller_diagram,p.selected_control,device,key_name);
            footer=desktop::controller_footer(p.keyboard_tab,game);
        }else if(page=="support"){
            content=desktop::support(false);
            note="Nothing is uploaded.";
        }else if(page=="about"){
            const auto& revision=session.prefs.revision;
            content=desktop::about(p.licenses,p.selected_license,session.root,
                ready_to_play(session.catalog,revision)?revision:"");
        }
        if(apply)footer=button("cancel","Cancel")+button("apply","Apply",true);
        // Initial select/range values can emit change events while parsing.
        p.building=true;
        p.body->SetInnerRML(content);
        p.body->SetScrollTop(0);
        p.element("dialog-footer-actions")->SetInnerRML(footer);
        p.building=false;
        p.label("dialog-note",note);
        p.element("dialog-note")->SetClass("dirty",false);
        if(locked)return;
        if(apply){
            p.element("action-apply")->SetClass("primary",true);
            update_draft(p);
        }
        if(page=="video"){
            p.element("action-windowed")->SetClass("selected",!draft.fullscreen);
            p.element("action-borderless")->SetClass("selected",draft.fullscreen);
            p.element("action-pause-inactive")->SetClass("selected",draft.pause_inactive);
            if(draft.fullscreen)p.element("setting-window-size")->SetAttribute("disabled","");
        }else if(page=="audio"){
            p.element("action-mute")->SetClass("selected",game.muted!=0);
            p.element("volume-value")->SetClass("muted",game.muted!=0);
            if(game.muted)p.label("volume-note","Volume stays at "+std::to_string(game.volume)+"% for when you unmute.");
        }else if(page=="controls"){
            p.element(p.keyboard_tab?"action-controls-keyboard":"action-controls-controller")->SetClass("selected",true);
            if(!p.keyboard_tab)p.element(p.controller_diagram?"action-controls-diagram":"action-controls-list")->SetClass("selected",true);
            p.element("action-close")->SetClass("primary",true);
            controller_status(p);
        }else if(page=="about"){
            p.element(p.licenses?"action-about-licenses":"action-about")->SetClass("selected",true);
            if(p.licenses)p.element("action-license-"+std::to_string(p.selected_license))->SetClass("selected",true);
        }
    }
    std::string browser(){
        choices.clear();
        std::error_code error;
        std::vector<fs::path> dirs,files;
        for(fs::directory_iterator it(folder,fs::directory_options::skip_permission_denied,error),end;
            !error && it!=end;it.increment(error)){
            auto path=it->path();
            if(path.filename().string().starts_with('.'))continue;
            std::error_code ec;
            if(it->is_directory(ec)){dirs.push_back(path);continue;}
            auto ext=path.extension().string();
            for(auto& c:ext)c=char(std::tolower(static_cast<unsigned char>(c)));
            if((ext==".n64" || ext==".z64" || ext==".v64") && it->is_regular_file(ec))files.push_back(path);
        }
        std::sort(dirs.begin(),dirs.end());
        std::sort(files.begin(),files.end());
        auto location=folder.string();
        if(const auto* home=std::getenv("HOME");home && *home){
            const auto relative=folder.lexically_relative(home);
            if(relative==".")location="~";
            else if(!relative.empty() && *relative.begin()!="..")location="~/"+relative.string();
        }
        std::string html=R"(<div class="panel"><div class="section-title">SELECT ROM</div><div class="linux-path">)";
        html+=button("up","Up",folder==folder.root_path())+button("home","Home")+"<span>"+escaped(location)+"</span></div>";
        html+=R"(<p class="panel-note">Choose a .z64, .n64 or .v64 file, or drop it onto this window.</p></div>)";
        if(error)html+="<p>Cannot read this folder.</p>";
        else if(dirs.empty() && files.empty())html+="<p>No ROM files here.</p>";
        for(auto* list : {&files,&dirs}) for(const auto& path:*list){
            html+="<button data-action=\"file-"+std::to_string(choices.size())+"\">";
            html+=list==&dirs?"<span class=\"type\">FOLDER</span>":"<span class=\"type cartridge\">ROM</span>";
            html+="<span class=\"entry\">"+escaped(path.filename().string())+"</span></button>";
            choices.push_back(path);
        }
        return "<div class=\"linux-files\">"+html+"</div>";
    }
    void apply(Panel& p){
        const auto next=merged(p);
        if(serialize(next)==serialize(session.prefs))return;
        const bool device_changed=next.game.device!=session.prefs.game.device;
        session.save(next);
        p.draft=next;
        if(device_changed)connect_pad();
        if(p.name!="controls")update_draft(p,true);
        session.status="Settings saved. Changes apply the next time you play.";
    }
    void set(Panel& p,const std::string& key,int value){
        auto& draft=p.draft;
        auto& game=draft.game;
        if(p.name=="controls"){
            if(key=="device")game.device=value;
            else if(key=="deadzone")game.deadzone=value;
            else return;
            apply(p);
            if(key=="device")controller_status(p);
            else p.label("deadzone-value",std::to_string(value)+"%");
            return;
        }
        if(key=="window-size"){draft.width=value;draft.height=value*9/16;}
        else if(key=="resolution")game.resolution=value;
        else if(key=="filtering")game.filtering=value;
        else if(key=="volume"){
            game.volume=value;
            if(game.muted)p.label("volume-note","Volume stays at "+std::to_string(value)+"% for when you unmute.");
            else p.label("volume-value",std::to_string(value)+"%");
        }else return;
        update_draft(p);
    }
    void cancel_binding(Panel& p){
        binding=-1;
        binding_armed=false;
        p.document->SetClass("capturing",false);
        p.dirty=true;
    }
    void begin_binding(Panel& p,int index,bool controller){
        const auto& game=p.draft.game;
        const auto name=controller?pad_name(game.face_button(game.pad.at(index))):key_name(game.keys.at(index));
        p.selected_control=binding=index;
        binding_pad=controller;
        binding_armed=false;
        binding_time=SDL_GetTicks();
        p.document->SetClass("capturing",true);
        p.label("capture-title","Bind N64 "+std::string(frontend::action_names.at(index)));
        p.label("capture-current","Current binding: "+name);
        p.label("capture-phase","RELEASE ALL INPUTS");
        p.label("capture-count","");
        p.element("capture-progress")->SetProperty("width","100%");
    }
    void set_binding(Panel& p,int code){
        auto& game=p.draft.game;
        if(binding_pad)game.pad.at(binding)=code;
        else game.keys.at(binding)=code;
        cancel_binding(p);
        apply(p);
        populate(p);
    }
    void controls(Panel& p,const std::string& action){
        auto& game=p.draft.game;
        if(action=="cancel-binding"){cancel_binding(p);return;}
        if(binding>=0)return;
        if(action=="controls-keyboard" || action=="controls-controller")p.keyboard_tab=action=="controls-keyboard";
        else if(action=="controls-list" || action=="controls-diagram")p.controller_diagram=action=="controls-diagram";
        else if(action=="reverse-ab"){
            game.reverse_ab=!game.reverse_ab;
            apply(p);
        }else if(action=="reset-controls"){
            if(p.keyboard_tab)game.keys=frontend::Settings{}.keys;
            else game.reset_pad();
            apply(p);
        }else if(action.starts_with("clear-")){
            const auto i=std::stoul(action.substr(6));
            if(p.keyboard_tab)game.keys.at(i)=0;
            else if(i<game.pad.size())game.pad[i]=0;
            apply(p);
        }else if(action.starts_with("select-pad-")){
            p.selected_control=std::stoi(action.substr(11));
        }else if(action.starts_with("diagram-input-")){
            const int code=std::stoi(action.substr(14));
            auto& current=p.selected_control;
            if(code==23)current=14+(current>=14?(current-13)%4:0);
            else for(int step=1;step<=14;++step){
                const int i=(current+step)%14;
                if(game.pad[i]==code || (code==19 && game.pad[i]>=19)){current=i;break;}
            }
        }else if(action.starts_with("key-") || action.starts_with("pad-")){
            begin_binding(p,std::stoi(action.substr(4)),action.starts_with("pad-"));
            return;
        }else return;
        populate(p);
    }
    void play(){
        if(!session.ready())return;
        hide_pad();popup();
        session.start();
        actions.clear();
        awaiting_frame=true;
        started=SDL_GetTicks();
        binding=-1;
        connect_pad();
        session.status="Starting the game in a separate window...";
        for(auto& p:panels)if(p->open){
            if(p->name=="rom")p->hide();
            else populate(*p);
        }
        refresh();
    }
    void poll_game(){
        if(!session.playing())return;
        const Uint32 now=SDL_GetTicks();
        if(now-last_poll<80)return;
        last_poll=now;
        if(session.finished()){
            awaiting_frame=false;
            actions.clear();
            popup();
            connect_pad();
            for(auto& p:panels)if(p->open){
                p->draft=session.prefs;
                populate(*p);
            }
            refresh();
            SDL_RestoreWindow(window);
            sync_windows(true);
            SDL_RaiseWindow(window);
            return;
        }
        if(!awaiting_frame)return;
        if(fs::is_regular_file(session.profile/"operations"/"game-ready")){
            awaiting_frame=false;
            session.status=active_status;
            refresh();
            SDL_MinimizeWindow(window);
        }else if(now-started>=15000 && session.status.starts_with("Starting")){
            session.status="Waiting for the game window. See Help for session logs.";
            refresh();
        }
    }
    void import_rom(const fs::path& path){
        if(session.playing())return;
        popup();
        if(auto* p=find("rom"))p->hide();
        session.run("import",fs::absolute(path));
        refresh();
    }
    void handle(Panel* panel,const std::string& action,const std::string& value){
        if(panel && !panel->open)return;
        if(action.starts_with("menu-")){popup(menu==action && value!="open"?"":action);return;}
        if(action=="close" || action=="cancel"){if(panel)close_panel(*panel);else popup();return;}
        if(action=="quit"){running=false;return;}
        if(action=="logs"){popup();open_path(session.profile/"operations",true);return;}
        if(panel && panel->name=="about" && action!="support"){
            if(action=="copy-build"){
                const auto& revision=session.prefs.revision;
                const auto info="Caper64 v" CAPER_VERSION "\nBuilt: "+std::string(__DATE__)+
                    "\nGame ROM: "+(ready_to_play(session.catalog,revision)?"USA "+revision:"No ROM selected");
                panel->label("action-copy-build",SDL_SetClipboardText(info.c_str())?"Copy failed":"Copied");
            }else if(action=="guide")open_path(session.root/"README.md");
            else if(action=="notices")open_path(session.root/"THIRD_PARTY_NOTICES.md");
            else{
                panel->licenses=action!="about";
                if(action.starts_with("license-"))panel->selected_license=std::clamp(std::stoi(action.substr(8)),0,7);
                populate(*panel);
            }
            return;
        }
        if(action=="video" || action=="audio" || action=="controls" || action=="about" || action=="language" || action=="support"){
            show(action);return;
        }
        if(session.playing())return;
        if(action=="pad-menu"){show_pad();return;}
        if(panel && action.starts_with("set-") && !value.empty()){
            panel->dirty=true;
            set(*panel,action.substr(4),std::stoi(value));
            return;
        }
        if(panel && panel->name=="controls")controls(*panel,action);
        else if(panel && action.starts_with("language-")){
            save_language(session.root,session.profile,action.substr(9));
            populate(*panel);
        }else if(action=="rom" || action=="home"){
            const auto* home=std::getenv("HOME");
            auto* browser_panel=find("rom");
            if(panel || !browser_panel || !browser_panel->open)folder=home && *home ? home : "/";
            if(panel)populate(*panel);else show("rom");
        }else if(panel && action=="up"){folder=folder.parent_path();populate(*panel);}
        else if(panel && action.starts_with("file-")){
            const auto entry=choices.at(std::stoul(action.substr(5)));
            if(fs::is_directory(entry)){folder=entry;populate(*panel);}else import_rom(entry);
        }else if(action=="play")play();
        else if(panel && action=="apply")apply(*panel);
        else if(panel && panel->name=="video"){
            if(action=="windowed" || action=="borderless")panel->draft.fullscreen=action=="borderless";
            if(action=="pause-inactive")panel->draft.pause_inactive=!panel->draft.pause_inactive;
            populate(*panel);
        }else if(panel && panel->name=="audio"){
            auto& game=panel->draft.game;
            if(action=="mute")game.muted=!game.muted;
            if(action=="volume-up" || action=="volume-down")game.volume=std::clamp(game.volume+(action=="volume-up"?5:-5),0,100);
            populate(*panel);
        }else if(action=="fullscreen" || action=="mute"){
            const bool video=action=="fullscreen";
            auto next=session.prefs;
            if(video)next.fullscreen=!next.fullscreen;
            else next.game.muted=!next.game.muted;
            session.save(next);
            if(auto* p=find(video?"video":"audio");p && p->open){
                if(video)p->draft.fullscreen=next.fullscreen;
                else p->draft.game.muted=next.game.muted;
                populate(*p);
            }
            session.status=video?(next.fullscreen?"The game will start in fullscreen.":"The game will start in a window."):
                (next.game.muted?"Audio muted.":"Audio enabled.");
            popup();
        }else if(panel && action=="export"){
            const bool ok=session.run("support");
            panel->label("dialog-note",ok?"Saved locally. Nothing was uploaded.":session.status);
        }else if(action=="exports")open_path(session.profile/"support",true);
        else if(action=="verify"){popup();session.run("catalog");}
        else if(action=="saves"){popup();open_path(session.profile/"saves"/("scooby-usa-"+session.prefs.revision),true);}
        refresh();
    }
    bool keydown(Panel* panel,SDL_Keycode key){
        if(panel && panel->name=="controls" && binding>=0 && !session.playing()){
            if(key==SDLK_ESCAPE){cancel_binding(*panel);return true;}
            const int code=frontend::key_code(key);
            if(key==SDLK_DELETE)set_binding(*panel,0);
            else if(binding_armed && !binding_pad && code && key!=SDLK_F10 && key!=SDLK_F11)set_binding(*panel,code);
            return true;
        }
        if(key==SDLK_ESCAPE || key==SDLK_F10){
            if(panel){
                Rml::ElementList selects;
                panel->body->QuerySelectorAll(selects,"select");
                for(auto* e:selects){
                    auto* control=dynamic_cast<Rml::ElementFormControlSelect*>(e);
                    if(control && control->IsSelectBoxVisible()){control->CancelSelectBox();return true;}
                }
                close_panel(*panel);
            }else popup(menu.empty()?"menu-game":"");
            return true;
        }
        if(!session.playing() && menu.empty()){
            if(!panel && key==SDLK_RETURN){
                if(session.ready())play();else handle(nullptr,"rom","");
                return true;
            }
            if(key==SDLK_F11){handle(nullptr,"fullscreen","");return true;}
            if(key==SDLK_m && SDL_GetModState()&KMOD_CTRL){handle(nullptr,"mute","");return true;}
        }
        return false;
    }
    void poll_binding(Panel& p){
        if(SDL_GetKeyboardFocus()!=p.window.get() || session.playing()){cancel_binding(p);return;}
        int code=0;
        if(binding_pad){
            const auto state=frontend::poll_pad(pad.get());
            for(int i=1;i<=22;++i)if(frontend::pad_pressed(state,i)){code=i;break;}
        }else{
            int count=0;
            const auto keys=SDL_GetKeyboardState(&count);
            if(std::any_of(keys,keys+count,[](Uint8 down){return down!=0;}))code=1;
        }
        const auto now=SDL_GetTicks();
        const auto elapsed=now-binding_time;
        if(!binding_armed){
            if(!code && elapsed>=400){
                binding_armed=true;
                binding_time=now;
                p.label("capture-phase","LISTENING");
            }else if(elapsed>=12000)cancel_binding(p);
        }else if(elapsed>=10000)cancel_binding(p);
        else if(binding_pad && code)set_binding(p,code);
        else{
            p.label("capture-count","Cancels in "+std::to_string((10000-elapsed+999)/1000)+" s");
            p.element("capture-progress")->SetProperty("width",std::to_string(100.-elapsed/100.)+"%");
        }
    }
    void poll_pad(){
        if(auto* controls=find("controls");controls && binding>=0){
            poll_binding(*controls);
            return;
        }
        if(!pad || session.playing() || pad_visible())return;
        auto focus=SDL_GetKeyboardFocus();
        auto state=frontend::poll_pad(pad.get());
        if(focus==window && menu.empty() && session.prefs.game.device!=0){
            const bool chord=frontend::pad_pressed(state,5) && frontend::pad_pressed(state,6);
            if(!chord)arm_menu=true;
            else if(arm_menu){show_pad();return;}
            if(!frontend::pad_pressed(state,session.prefs.game.face_button(13)))arm_pad=true;
            else if(arm_pad){arm_pad=false;play();}
        }else arm_menu=arm_pad=false;
    }
    void events(){
        SDL_Event event;
        while(SDL_PollEvent(&event)){
            if(event.type==SDL_QUIT){running=false;return;}
            if(event.type==SDL_DROPFILE || event.type==SDL_DROPTEXT){
                std::unique_ptr<char,decltype(&SDL_free)> path(event.drop.file,SDL_free);
                if(path && !pad_visible() && event.type==SDL_DROPFILE)import_rom(path.get());
                continue;
            }
            if(event.type==SDL_CONTROLLERDEVICEADDED || event.type==SDL_CONTROLLERDEVICEREMOVED){
                connect_pad();
                if(auto* p=find("controls");p && p->open){binding=-1;populate(*p);}
                continue;
            }
            // Window, keyboard, text, and mouse events share the window ID
            // field. Never route input from one window into another context.
            if(event.type!=SDL_WINDOWEVENT && event.type!=SDL_KEYDOWN && event.type!=SDL_KEYUP &&
                event.type!=SDL_MOUSEMOTION && event.type!=SDL_MOUSEBUTTONDOWN &&
                event.type!=SDL_MOUSEBUTTONUP && event.type!=SDL_MOUSEWHEEL)continue;
            SDL_Window* target=SDL_GetWindowFromID(event.window.windowID);
            Panel* panel=nullptr;
            if(target!=window){
                for(auto& p:panels)if(p->window.get()==target){panel=p.get();break;}
                if(!panel || !panel->open)continue;
                panel->dirty=true;
            }
            if(event.type==SDL_WINDOWEVENT){
                const auto kind=event.window.event;
                if(kind==SDL_WINDOWEVENT_CLOSE){
                    if(panel)close_panel(*panel);
                    else {running=false;return;}
                    continue;
                }
                if(kind==SDL_WINDOWEVENT_SIZE_CHANGED){
                    if(panel)panel->resize();else resize();
                }
                if(!panel && kind==SDL_WINDOWEVENT_MINIMIZED)sync_windows(false);
                if(!panel && kind==SDL_WINDOWEVENT_RESTORED)sync_windows(true);
                if(kind==SDL_WINDOWEVENT_FOCUS_LOST){
                    if(!panel){hide_pad();popup();}
                    else if(panel->name=="controls" && binding>=0){binding=-1;populate(*panel);}
                }
            }
            if(pad_visible() && event.type!=SDL_WINDOWEVENT){
                if(!panel && event.type==SDL_MOUSEWHEEL)
                    menu_wheel+=float(event.wheel.y)*(event.wheel.direction==SDL_MOUSEWHEEL_FLIPPED?-1.f:1.f);
                continue;
            }
            if(event.type==SDL_KEYDOWN && !event.key.repeat && keydown(panel,event.key.keysym.sym))continue;
            RmlSDL::InputEventHandler(panel?panel->context:context,target,event);
        }
        while(!actions.empty()){
            auto action=std::move(actions.front());actions.pop_front();
            handle(action.panel,action.name,action.value);
            if(!running)return;
        }
        poll_pad();
        poll_game();
    }
};
}

int main(int argc,char** argv) try {
    Session session(argc,argv);
    const bool launch=!session.playing() && (session.rom.empty()?session.run("catalog"):session.run("import",session.rom))
        && session.quick && session.ready();
    Window host;
    App app(session,host);
    SDL_ShowWindow(host.window);
    bool auto_play=launch;
    while(app.running){
        try {
            if(auto_play){auto_play=false;app.play();}
            app.events();
        }catch(const std::exception& e){
            app.actions.clear();app.popup();session.status=e.what();app.refresh();
        }
        if(app.running)app.render();
        SDL_Delay(app.minimized()?50:session.playing()?32:12);
    }
    return 0;
}catch(const std::exception& e){
    std::cerr<<"Caper64: "<<e.what()<<'\n';
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Caper64",e.what(),nullptr);
    return 1;
}
