// Caper64 local cartridge import and runtime selection.
#include <json.hpp>
#include "scooby/game_exit.hpp"
#include <algorithm>
#include <array>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#include <bcrypt.h>
#else
#include <glib.h>
#include <memory>
#include <fcntl.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;
using json = nlohmann::json;
using Bytes = std::vector<unsigned char>;
using std::string;
using std::runtime_error;

namespace {
constexpr size_t rom_size = 16 * 1024 * 1024;
#ifdef _WIN32
const char* engine = "caper-game.exe";
const char* renderer = "caper64_renderer.dll";
unsigned long process_id() { return GetCurrentProcessId(); }
#else
const char* engine = "caper-game";
const char* renderer = "libcaper64_renderer.so";
unsigned long process_id() { return getpid(); }
#endif

string sha256(const Bytes& data) {
#ifdef _WIN32
    std::array<unsigned char,32> digest{};
    BCRYPT_ALG_HANDLE alg = nullptr;
    if (BCryptOpenAlgorithmProvider(&alg, BCRYPT_SHA256_ALGORITHM, nullptr, 0) < 0)
        throw runtime_error("SHA-256 is unavailable.");
    auto result = BCryptHash(alg, nullptr, 0, const_cast<PUCHAR>(data.data()),
                             ULONG(data.size()), digest.data(), ULONG(digest.size()));
    BCryptCloseAlgorithmProvider(alg, 0);
    if (result < 0) throw runtime_error("ROM verification failed.");
    string text;
    for (auto byte : digest) {
        constexpr char hex[] = "0123456789abcdef";
        text += hex[byte >> 4];
        text += hex[byte & 15];
    }
    return text;
#else
    // GLib is already used by the launcher. Avoid tying ROM imports to a
    // distribution's OpenSSL major version.
    const std::unique_ptr<gchar,decltype(&g_free)> text(
        g_compute_checksum_for_data(G_CHECKSUM_SHA256,data.data(),data.size()),g_free);
    if(!text) throw runtime_error("ROM verification failed.");
    return text.get();
#endif
}

struct Cartridge {
    Bytes bytes;
    string revision;
    explicit Cartridge(const fs::path& path, bool allow_swap = true) {
        if (!fs::is_regular_file(path)) throw runtime_error("Please select a local ROM file.");
        if (fs::file_size(path) != rom_size)
            throw runtime_error("Expected a 16 MiB Nintendo 64 ROM. Extract archives before importing.");
        bytes.resize(rom_size);
        std::ifstream stream(path, std::ios::binary);
        if (!stream.read(reinterpret_cast<char*>(bytes.data()), bytes.size()) || stream.peek() != EOF)
            throw runtime_error("Unable to read the selected ROM.");
        // Identify byte order by signature, independently of file extension.
        if (allow_swap && bytes[0] == 0x37 && bytes[1] == 0x80) {
            for (size_t i = 0; i < bytes.size(); i += 2) std::swap(bytes[i], bytes[i+1]);
        } else if (allow_swap && bytes[0] == 0x40 && bytes[1] == 0x12) {
            for (size_t i = 0; i < bytes.size(); i += 4)
                std::reverse(bytes.begin()+i, bytes.begin()+i+4);
        }
        auto hash = sha256(bytes);
        if (hash == CAPER_SHA_0) revision = "1.0";
        else if (hash == CAPER_SHA_1) revision = "1.1";
        else throw runtime_error("Choose an unmodified USA 1.0 or 1.1 copy of Classic Creep Capers.");
    }
};

// Finish the write before making the file visible. Never replace an imported ROM.
void publish(const fs::path& path, const char* bytes, size_t size, bool replace) {
    fs::create_directories(path.parent_path());
    auto temp = path;
    temp += "." + std::to_string(process_id()) + ".tmp";
    try {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        out.write(bytes, size);
        out.close();
        if (!out) throw runtime_error("Cannot write to the data directory.");
#ifdef _WIN32
        if (!MoveFileExW(temp.c_str(), path.c_str(), MOVEFILE_WRITE_THROUGH |
                         (replace ? MOVEFILE_REPLACE_EXISTING : 0)))
            throw runtime_error("Cannot save the file. Check free space and permissions.");
#else
        if (replace) fs::rename(temp, path);
        else {
            if (link(temp.c_str(), path.c_str()) != 0)
                throw runtime_error("Cannot save the imported ROM in this folder.");
            fs::remove(temp);
        }
#endif
    } catch (...) {
        std::error_code ec;
        fs::remove(temp, ec);
        throw;
    }
}

void write_json(const fs::path& path, const json& obj) {
    auto text = obj.dump(2) + "\n";
    publish(path, text.data(), text.size(), true);
}

struct Installation {
    fs::path bin, profile;
    fs::path rom(const string& rev) const { return profile / "roms" / ("scooby-usa-"+rev+".z64"); }
    fs::path pak(const string& rev) const { return profile / "saves" / ("scooby-usa-"+rev) / "controller-1.mpk"; }
    void verify(const string& rev) const {
        if (Cartridge(rom(rev), false).revision != rev)
            throw runtime_error("The selected revision differs from the imported cartridge.");
        if (!fs::is_regular_file(bin/rev/engine) || !fs::is_regular_file(bin/renderer))
            throw runtime_error("Missing runtime. Extract the entire Caper64 package.");
    }
    json catalog() const {
        json entries = json::array();
        for (string rev : {"1.1", "1.0"}) {
            bool available = fs::is_regular_file(rom(rev));
            json entry{{"id","scooby-usa-"+rev},{"revision",rev},{"available",available},
                       {"ready",false},{"message","Select your USA ROM to play"}};
            if (available) {
                try {
                    verify(rev);
                    entry["ready"] = true;
                    entry["message"] = "Ready to play";
                } catch (const std::exception& e) { entry["message"] = e.what(); }
            }
            entries.push_back(entry);
        }
        json result{{"schema",1},{"roms",entries}};
        write_json(profile/"catalog.json", result);
        return result;
    }
    json import_rom(const fs::path& source) const {
        Cartridge c(source);
        auto target = rom(c.revision);
        if (!fs::exists(target)) {
            publish(target, reinterpret_cast<const char*>(c.bytes.data()), c.bytes.size(), false);
        } else if (Cartridge(target,false).revision != c.revision) {
            throw runtime_error("Existing local copy differs. Back it up before importing.");
        }
        catalog();
        return {{"revision",c.revision},{"message","USA "+c.revision+" verified and imported locally."}};
    }
    json support() const {
        json report{{"version",CAPER_VERSION},{"system",engine},{"cartridges",json::array()}};
        for (string rev : {"1.1", "1.0"}) {
            report["cartridges"].push_back({{"revision",rev},{"imported",fs::is_regular_file(rom(rev))},
                {"runtime",fs::is_regular_file(bin/rev/engine)},{"save_present",fs::is_regular_file(pak(rev))}});
        }
        auto path = profile/"support"/"Caper64-report.json";
        write_json(path,report);
        return {{"file",path.u8string()},{"message","Local report created. Nothing was uploaded."}};
    }

    void play(const string& rev, const fs::path& channel) const {
        verify(rev);
        auto game = bin/rev/engine, cartridge = rom(rev), save = pak(rev);
        fs::create_directories(save.parent_path());
        fs::create_directories(profile/"operations");
        const auto log = profile/"operations"/("game-"+rev+".log");
#ifdef _WIN32
        if (channel.empty()) throw runtime_error("Start the game from Caper64.");
        const auto configure = [](const wchar_t* key,const fs::path& value) {
            if (!SetEnvironmentVariableW(key,value.c_str())) throw runtime_error("Failed to configure runtime.");
        };
        configure(L"CAPER64_DATA",profile);
        configure(L"CAPER64_RENDERER",bin/renderer);
        configure(L"CAPER64_RENDERER_API",L"257");
        configure(L"CAPER64_LAUNCHER_CHANNEL",channel);
        SECURITY_ATTRIBUTES attributes{sizeof(SECURITY_ATTRIBUTES),nullptr,TRUE};
        HANDLE out = CreateFileW(log.c_str(),GENERIC_WRITE,FILE_SHARE_READ,&attributes,
                                 CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
        if (out==INVALID_HANDLE_VALUE) throw runtime_error("Cannot open the game log. Another session may be running.");
        STARTUPINFOW si{sizeof(STARTUPINFOW)};
        si.dwFlags=STARTF_USESTDHANDLES;
        si.hStdOutput=si.hStdError=out;
        si.hStdInput=GetStdHandle(STD_INPUT_HANDLE);
        PROCESS_INFORMATION pi{};
        std::wstring args=L"\""+game.wstring()+L"\" --boot \""+cartridge.wstring()+L"\" \""+save.wstring()+L"\"";
        BOOL started=CreateProcessW(game.c_str(),args.data(),nullptr,nullptr,TRUE,
                                    CREATE_NO_WINDOW,nullptr,bin.c_str(),&si,&pi);
        CloseHandle(out);
        if (!started) throw runtime_error("Unable to start the game runtime.");
        AllowSetForegroundWindow(pi.dwProcessId);
        CloseHandle(pi.hThread);
        WaitForSingleObject(pi.hProcess,INFINITE);
        DWORD status=1;
        GetExitCodeProcess(pi.hProcess,&status);
        CloseHandle(pi.hProcess);
        const auto code=status;
#else
        pid_t pid=fork();
        if (pid < 0) throw runtime_error("Unable to start the game runtime.");
        if (pid==0) {
            int out=open(log.c_str(),O_CREAT|O_TRUNC|O_WRONLY,0600);
            if (out<0 || dup2(out,1)<0 || dup2(out,2)<0) _exit(126);
            if (out>2) close(out);
            if (setenv("CAPER64_DATA",profile.c_str(),1) ||
                setenv("CAPER64_RENDERER",(bin/renderer).c_str(),1) ||
                setenv("CAPER64_RENDERER_API","257",1) || chdir(bin.c_str())) _exit(126);
            execl(game.c_str(),game.c_str(),"--boot",cartridge.c_str(),save.c_str(),nullptr);
            _exit(127);
        }
        int status=0;
        while (waitpid(pid,&status,0)<0)
            if (errno!=EINTR) throw runtime_error("Lost the game process.");
        const auto code=WIFEXITED(status) ? WEXITSTATUS(status) : -1;
#endif
        if (code==scooby::graphics_startup_failed)
            throw runtime_error("Graphics startup failed. Update your Vulkan driver or try another GPU.");
        if (code!=0) throw runtime_error("Game stopped unexpectedly. Check the game log in Help.");
    }
};
} // namespace

#ifdef _WIN32
int wmain(int argc,wchar_t** argv)
#else
int main(int argc,char** argv)
#endif
try {
    if (argc<2 || argc%2) throw runtime_error("Expected an action and option pairs.");
    string action=fs::path(argv[1]).u8string();
    std::map<string,fs::path> args;
    for (int i=2;i<argc;i+=2) args[fs::path(argv[i]).u8string()]=argv[i+1];
    if (args["--profile"].empty()) throw runtime_error("A profile directory is required.");
    Installation app{fs::absolute(argv[0]).parent_path(),fs::absolute(args["--profile"])};
    auto result=args["--result-file"].empty()?app.profile/"operation.json":fs::absolute(args["--result-file"]);
    try {
        json value=json::object();
        const auto rev=args.count("--revision")?args["--revision"].string():"1.1";
        if (rev!="1.0" && rev!="1.1") throw runtime_error("Unsupported revision.");
        if (action=="catalog") value=app.catalog();
        else if (action=="import") value=app.import_rom(args.at("--rom"));
        else if (action=="support") value=app.support();
        else if (action=="play") {
            app.play(rev,args["--channel"]);
            value["message"]="Game closed.";
        } else throw runtime_error("Unknown service operation.");
        value["ok"]=true;
        write_json(result,value);
        return 0;
    } catch (const std::exception& e) {
        write_json(result,{{"ok",false},{"message",e.what()}});
        return 1;
    }
} catch (const std::exception& e) {
    std::cerr<<e.what()<<'\n';
    return 1;
}
