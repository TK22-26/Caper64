// Linux launcher. The native game owns its own SDL window until it exits.
#include "home.hpp"
#include "scene_motion.hpp"
#include "scooby/frontend_input.hpp"
#include "svg_linux.hpp"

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
#include <deque>
#include <iostream>
#include <memory>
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

struct Session {
    const fs::path root=fs::canonical("/proc/self/exe").parent_path();
    fs::path profile,rom;
    Preferences prefs;
    json catalog;
    bool quick=false;
    int lock=-1;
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
        lock=open((profile/"launcher.lock").c_str(),O_CLOEXEC|O_CREAT|O_RDWR,0600);
        if(lock<0)throw std::runtime_error("Cannot access the launcher profile");
        if(flock(lock,LOCK_EX|LOCK_NB)<0)throw std::runtime_error("Caper64 is already open in this profile");
        if(fs::exists(profile/"settings.json")) {
            try { prefs=deserialize(read_json(profile/"settings.json")); }
            catch(const std::exception&) {
                fs::copy_file(profile/"settings.json",profile/("settings-invalid-"+std::to_string(getpid())+".json"));
                status="Preferences couldn't be read. A backup was saved.";
            }
        }
        prefs.renderer=0;
    }
    ~Session(){ if(lock>=0)close(lock); }
    void save() const {atomic_json(profile/"settings.json",serialize(prefs));}
    bool ready() const {return ready_to_play(catalog,prefs.revision);}

    // Launch the packaged service directly. Never interpret a user path as shell code.
    bool run(const std::string& action,const fs::path& source={}) {
        const auto result=profile/"operations"/(action+".json");
        fs::remove(result);
        std::vector<std::string> args{(root/"bin/CaperService").string(),action,"--profile",profile.string(),
            "--revision",prefs.revision,"--result-file",result.string()};
        if(!source.empty()){args.push_back("--rom");args.push_back(source.string());}
        std::vector<char*> argv;
        for(auto& arg:args)argv.push_back(arg.data());
        argv.push_back(nullptr);
        pid_t pid;
        const int error=posix_spawn(&pid,argv[0],nullptr,nullptr,argv.data(),environ);
        if(error)throw std::system_error(error,std::generic_category(),"Cannot start bin/CaperService");
        int code=0;
        while(waitpid(pid,&code,0)<0)
            if(errno!=EINTR)throw std::system_error(errno,std::generic_category(),"Cannot wait for CaperService");
        if(!fs::exists(result))throw std::runtime_error("CaperService closed without a result");
        auto report=read_json(result);
        const bool ok=report.value("ok",false) && WIFEXITED(code) && WEXITSTATUS(code)==0;
        if(ok && action=="catalog")catalog=report;
        if(ok && action=="import"){
            catalog=read_json(profile/"catalog.json");
            prefs.revision=report.at("revision").get<std::string>();
            save();
        }
        status=report.value("message",ok ? (ready()?"Ready":"Select your supported USA ROM.") : "Operation failed.");
        return ok;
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
        SDL_SetWindowMinimumSize(window,800,500);
        SDL_GL_SetSwapInterval(1);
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

struct App final : Rml::EventListener {
    Session& session;
    SDL_Window* window;
    SystemInterface_SDL system;
    SvgRenderer renderer;
    Rml::Context* context;
    Rml::ElementDocument* document;
    Rml::Element* panel;
    std::deque<std::pair<std::string,std::string>> actions;
    std::string page;
    fs::path folder;
    std::vector<fs::path> choices;
    std::unique_ptr<SDL_GameController,decltype(&SDL_GameControllerClose)> pad{nullptr,SDL_GameControllerClose};
    bool running=true,binding_pad=false,arm_pad=false;
    int binding=-1;
    Preferences draft;

    explicit App(Session& session,SDL_Window* window):session(session),window(window),system(window) {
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
        panel=document->AppendChild(document->CreateElement("div"));
        panel->SetId("linux-panel");
        panel->SetProperty("display","none");
        document->Show();
        refresh();
        connect_pad();
    }
    ~App(){
        for(const auto* event:{"click","change","mouseover"})document->RemoveEventListener(event,this);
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
    void connect_pad(){
        pad.reset();
        int connected=0;
        for(int i=0;i<SDL_NumJoysticks();i++){
            if(!SDL_IsGameController(i))continue;
            if(session.prefs.game.device>0 && ++connected!=session.prefs.game.device)continue;
            pad.reset(SDL_GameControllerOpen(i));
            if(pad)return;
        }
    }
    void refresh(){
        update_home(*document,session.catalog,session.prefs.revision,false);
        document->GetElementById("status")->SetInnerRML(escaped(session.status));
    }
    void render(){
        scene_motion::update(document,system.GetElapsedTime());
        context->Update();
        renderer.Clear();renderer.BeginFrame();
        context->Render();renderer.EndFrame();
        SDL_GL_SwapWindow(window);
    }
    void ProcessEvent(Rml::Event& event) override {
        auto* target=event.GetTargetElement();
        const bool change=event.GetType()=="change";
        const auto* attr=change?"data-setting":"data-action";
        while(target && !target->HasAttribute(attr))target=target->GetParentNode();
        if(!target){
            if(event.GetType()=="click" && page.starts_with("menu-"))actions.emplace_back("close","");
            return;
        }
        if(target->HasAttribute("disabled"))return;
        const auto name=target->GetAttribute<Rml::String>(attr,"");
        if(change){
            if(auto* c=dynamic_cast<Rml::ElementFormControl*>(target))actions.emplace_back("set-"+name,c->GetValue());
        }else if(event.GetType()=="mouseover"){
            if(page.starts_with("menu-") && name.starts_with("menu-") && page!=name)actions.emplace_back(name,"open");
        }else actions.emplace_back(name,"");
    }
    void show(const std::string& next) {
        auto* popup=document->GetElementById("popup");
        for(auto menu:{"menu-game","menu-video","menu-audio","menu-controllers","menu-help"})
            document->GetElementById(menu)->SetClass("selected",next==menu);
        popup->SetProperty("display","none");popup->SetInnerRML("");
        panel->SetProperty("display","none");panel->SetInnerRML("");
        if(next!=page){binding=-1;draft=session.prefs;}
        page=next;
        if(page.empty())return;
        if(page.starts_with("menu-")){
            std::string items;
            if(page=="menu-game")
                items=button("play","Play",!session.ready())+language_menu(session.root)+button("rom","Select ROM...")+button("verify","Verify game files")+
                      button("saves","Open save folder")+button("quit","Quit");
            if(page=="menu-video")items=button("video","Video settings...")+menu_shortcut("fullscreen",session.prefs.fullscreen?"Windowed":"Fullscreen","F11");
            if(page=="menu-audio")items=button("audio","Audio settings...")+menu_shortcut("mute",session.prefs.game.muted?"Unmute":"Mute","Ctrl+M");
            if(page=="menu-controllers")items=button("controls","Controller mapping...");
            if(page=="menu-help")items=button("logs","Open session logs")+button("support","Create support report")+button("about","About Caper64...");
            popup->SetInnerRML(items);
            popup->SetProperty("left",std::to_string(document->GetElementById(page)->GetAbsoluteOffset(Rml::BoxArea::Border).x)+"px");
            popup->SetProperty("display","block");
            return;
        }
        std::string title,content;
        auto footer=button("close","Close");
        if(page=="rom"){
            title="Select your USA ROM";
            content=browser();
        }else if(page=="language"){
            title="Text language";
            content=language_panel(session.root,session.profile);
            footer="<span class=\"language-note\">Saved automatically. Changes apply next time you play.</span>"+footer;
        }else if(page=="video"){
            title="Video settings";
            content=row("Window mode",select("fullscreen",draft.fullscreen,{{0,"Windowed"},{1,"Fullscreen"}}))+
                row("Window size",select("width",draft.width,{{1280,"1280 x 720"},{1600,"1600 x 900"},{1920,"1920 x 1080"},{2560,"2560 x 1440"}}))+
                row("Pause when inactive",select("pause",draft.pause_inactive,{{0,"Off"},{1,"On"}}))+
                row("Resolution",select("resolution",draft.game.resolution,{{1,"Window"},{0,"1x"},{2,"2x"},{4,"4x"}}))+
                row("Output filtering",select("filtering",draft.game.filtering,{{0,"Smooth pixel scaling"},{1,"Bilinear"},{2,"Nearest"}}));
        }else if(page=="audio"){
            title="Audio settings";
            content=row("Master volume","<input type=\"range\" class=\"volume\" min=\"0\" max=\"100\" step=\"1\" value=\""+
                std::to_string(draft.game.volume)+"\" data-setting=\"volume\"/><span id=\"volume-value\">"+
                std::to_string(draft.game.volume)+"%</span>")+
                row("Mute",select("muted",draft.game.muted,{{0,"Off"},{1,"On"}}));
        }else if(page=="controls"){
            title="Controls";
            content=controls();
        }else if(page=="about"){
            title="Caper64 v" CAPER_VERSION;
            content="<p>An independent native PC recompilation of Scooby-Doo! Classic Creep Capers for Nintendo 64.</p>"
                "<p>Use your own USA cartridge dump. This unofficial project is unaffiliated with the game's rights holders.</p>"+
                button("guide","Project guide")+button("notices","Third-party notices");
        }
        if(page=="video" || page=="audio" || page=="controls")footer=button("close","Cancel")+button("apply","Apply");
        panel->SetInnerRML("<div class=\"linux-dialog\"><h2>"+title+"</h2><div class=\"linux-content\">"+
            content+"</div><div class=\"linux-actions\">"+footer+"</div></div>");
        if(auto* apply=panel->GetElementById("action-apply"))apply->SetClass("primary",true);
        panel->SetProperty("display","flex");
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
        auto html="<div class=\"linux-path\">"+button("up","Up",folder==folder.root_path())+
            button("home","Home")+"<span>"+escaped(folder.string())+"</span></div>"+
            "<p class=\"muted\">Choose a .z64, .n64 or .v64 file. You can also drop it onto the window.</p>";
        if(error)html+="<p>Cannot read this folder.</p>";
        if(dirs.empty() && files.empty())html+="<p>No ROM files here.</p>";
        for(auto* list : {&files,&dirs}) for(const auto& path:*list){
            html+=button("file-"+std::to_string(choices.size()),path.filename().string()+(list==&dirs?"/":""));
            choices.push_back(path);
        }
        return "<div class=\"linux-files\">"+html+"</div>";
    }
    std::string controls(){
        auto& game=draft.game;
        if(binding>=0){
            const auto message=binding_pad?"Press a controller button":"Press a key";
            return "<h3>"+std::string(message)+" for N64 "+frontend::action_names[binding]+
                   "</h3><p>Esc cancels. Delete clears this binding.</p>"+button("cancel-binding","Cancel binding");
        }
        std::vector<std::pair<int,std::string>> devices{{-1,"First controller"},{0,"Keyboard only"}};
        for(int i=0;i<SDL_NumJoysticks() && devices.size()<6;++i){
            if(!SDL_IsGameController(i))continue;
            const auto* name=SDL_GameControllerNameForIndex(i);
            devices.emplace_back(int(devices.size()-1),name?name:"Gamepad");
        }
        auto html=row("Device",select("device",game.device,devices))+
            row("Stick dead zone",select("deadzone",game.deadzone,{{5,"5%"},{10,"10%"},{15,"15%"},{20,"20%"},{25,"25%"},{30,"30%"},{35,"35%"},{40,"40%"}}));
        html+="<p class=\"muted\">Choose a keyboard or controller binding to change it.</p>";
        for(size_t i=0;i<game.keys.size();++i){
            const auto key=frontend::key_symbol(game.keys[i]);
            const auto id=std::to_string(i);
            html+=row(frontend::action_names[i],button("key-"+id,key?SDL_GetKeyName(key):"Unbound")+
                (i<game.pad.size()?button("pad-"+id,pad_name(game.pad[i])):button("stick-"+id,"Left stick",true)));
        }
        return "<div class=\"linux-controls\">"+html+button("reset","Restore defaults")+"</div>";
    }
    void set(const std::string& key,int value){
        if(key=="fullscreen")draft.fullscreen=value!=0;
        if(key=="width"){draft.width=value;draft.height=value*9/16;}
        if(key=="pause")draft.pause_inactive=value!=0;
        if(key=="resolution")draft.game.resolution=value;
        if(key=="filtering")draft.game.filtering=value;
        if(key=="volume"){
            draft.game.volume=value;
            if(auto* label=panel->GetElementById("volume-value"))label->SetInnerRML(std::to_string(value)+"%");
        }
        if(key=="muted")draft.game.muted=value;
        if(key=="device")draft.game.device=value;
        if(key=="deadzone")draft.game.deadzone=value;
    }
    void play(){
        if(!session.ready())return;
        show("");
        session.save();
        SDL_HideWindow(window);
        try{session.run("play");}
        catch(...){SDL_ShowWindow(window);throw;}
        SDL_ShowWindow(window);SDL_RaiseWindow(window);
        refresh();
    }
    void import_rom(const fs::path& path){
        show("");
        session.run("import",fs::absolute(path));
        refresh();
    }
    void open_home(){
        const auto* home=std::getenv("HOME");
        folder=home && *home ? home : "/";
        show("rom");
    }
    void handle(const std::string& action,const std::string& value){
        if(action.starts_with("menu-"))show(page==action && value!="open"?"":action);
        else if(action.starts_with("set-") && !value.empty())set(action.substr(4),std::stoi(value));
        else if(action=="close")show("");
        else if(action=="language")show("language");
        else if(action.starts_with("language-")){
            save_language(session.root,session.profile,action.substr(9));
            show("language");
        }
        else if(action=="rom" || action=="home")open_home();
        else if(action=="up"){folder=folder.parent_path();show("rom");}
        else if(action.starts_with("file-")){
            const auto entry=choices.at(std::stoul(action.substr(5)));
            if(fs::is_directory(entry)){folder=entry;show("rom");}else import_rom(entry);
        }else if(action=="play")play();
        else if(action=="quit")running=false;
        else if(action=="video" || action=="audio" || action=="controls" || action=="about")show(action);
        else if(action=="apply"){
            if(!frontend::valid(draft.game))throw std::runtime_error("Invalid controller or display settings");
            session.prefs=draft;session.save();connect_pad();show("");
            session.status="Settings saved. Changes apply the next time you play.";
        }else if(action=="fullscreen" || action=="mute"){
            if(action=="fullscreen"){
                session.prefs.fullscreen=!session.prefs.fullscreen;
                session.status=session.prefs.fullscreen?"The game will start in fullscreen.":"The game will start in a window.";
            }else{
                session.prefs.game.muted=!session.prefs.game.muted;
                session.status=session.prefs.game.muted?"Audio muted.":"Audio enabled.";
            }
            session.save();show("");
        }else if(action=="support"){
            show("");
            if(session.run("support"))open_path(session.profile/"support",true);
        }else if(action=="verify"){show("");session.run("catalog");}
        else if(action=="saves"){show("");open_path(session.profile/"saves"/("scooby-usa-"+session.prefs.revision),true);}
        else if(action=="logs"){show("");open_path(session.profile/"operations",true);}
        else if(action=="guide")open_path(session.root/"README.md");
        else if(action=="notices")open_path(session.root/"THIRD_PARTY_NOTICES.md");
        else if(action=="reset"){
            frontend::Settings defaults;
            draft.game.keys=defaults.keys;draft.game.pad=defaults.pad;
            draft.game.deadzone=defaults.deadzone;draft.game.device=defaults.device;show("controls");
        }else if(action.starts_with("key-") || action.starts_with("pad-")){
            binding=std::stoi(action.substr(4));binding_pad=action.starts_with("pad-");
            arm_pad=false;show("controls");
        }else if(action=="cancel-binding"){binding=-1;show("controls");}
        refresh();
    }
    bool keydown(SDL_Keycode key){
        if(binding>=0){
            if(key==SDLK_ESCAPE){binding=-1;show("controls");return true;}
            const int code=frontend::key_code(key);
            if(key==SDLK_DELETE || (!binding_pad && code && key!=SDLK_F10 && key!=SDLK_F11)){
                if(binding_pad)draft.game.pad.at(binding)=0;
                else draft.game.keys.at(binding)=key==SDLK_DELETE?0:code;
                binding=-1;show("controls");
            }
            return true;
        }
        if(key==SDLK_ESCAPE || key==SDLK_F10){
            Rml::ElementList selects;
            panel->QuerySelectorAll(selects,"select");
            for(auto* e:selects){
                auto* control=dynamic_cast<Rml::ElementFormControlSelect*>(e);
                if(control && control->IsSelectBoxVisible()){control->CancelSelectBox();return true;}
            }
            show(page.empty()?"menu-game":"");
            return true;
        }
        if(page.empty()){
            if(key==SDLK_RETURN){if(session.ready())play();else open_home();return true;}
            if(key==SDLK_F11){handle("fullscreen","");return true;}
            if(key==SDLK_m && SDL_GetModState()&KMOD_CTRL){handle("mute","");return true;}
        }
        return false;
    }
    void events(){
        SDL_Event event;
        while(SDL_PollEvent(&event)){
            if(event.type==SDL_QUIT){running=false;return;}
            if(event.type==SDL_DROPFILE){
                std::unique_ptr<char,decltype(&SDL_free)> path(event.drop.file,SDL_free);
                if(path)import_rom(path.get());
                continue;
            }
            if(event.type==SDL_CONTROLLERDEVICEADDED || event.type==SDL_CONTROLLERDEVICEREMOVED)connect_pad();
            if(event.type==SDL_WINDOWEVENT && event.window.event==SDL_WINDOWEVENT_SIZE_CHANGED)resize();
            if(event.type==SDL_KEYDOWN && !event.key.repeat && keydown(event.key.keysym.sym))continue;
            RmlSDL::InputEventHandler(context,window,event);
        }
        while(!actions.empty()){
            auto action=actions.front();actions.pop_front();
            handle(action.first,action.second);
            if(!running)return;
        }
        if(!pad || SDL_GetKeyboardFocus()!=window){arm_pad=false;return;}
        auto state=frontend::poll_pad(pad.get());
        if(binding>=0 && binding_pad){
            int code=0;
            for(int i=1;i<=22;++i)if(frontend::pad_pressed(state,i)){code=i;break;}
            if(!code)arm_pad=true;
            else if(arm_pad){draft.game.pad.at(binding)=code;binding=-1;arm_pad=false;show("controls");}
        }else if(page.empty() && session.prefs.game.device!=0){
            if(!frontend::pad_pressed(state,13))arm_pad=true;
            else if(arm_pad){arm_pad=false;play();}
        }else arm_pad=false;
    }
};
}

int main(int argc,char** argv) try {
    Session session(argc,argv);
    const bool ok=session.rom.empty()?session.run("catalog"):session.run("import",session.rom);
    if(session.quick && ok && session.ready()){
        session.save();
        if(session.run("play"))return 0;
    }
    Window host;
    App app(session,host.window);
    SDL_ShowWindow(host.window);
    while(app.running){
        try {app.events();}
        catch(const std::exception& e){app.show("");session.status=e.what();app.refresh();}
        if(app.running)app.render();
        SDL_Delay(4);
    }
    return 0;
}catch(const std::exception& e){
    std::cerr<<"Caper64: "<<e.what()<<'\n';
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR,"Caper64",e.what(),nullptr);
    return 1;
}
