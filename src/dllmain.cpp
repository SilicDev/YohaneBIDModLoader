# pragma comment(lib, "winmm.lib")

#include <filesystem>
#include <memory>
#include <windows.h>
#include <string>
#include <fstream>
#include <iostream>
#include <conio.h>
#include <vector>
#include <unordered_map>

#include "Events.h"
#include "CrashDump.h"
#include "Patches.h"
#include "logging/logger.h"
#include "ModLoader/IniFile.h"
#include "ModLoader/FunctionHook.h"
#include "ModLoader/Memory.h"
#include "ModLoader/ModInfo.h"
#include "ModLoader/string.h"
#include "dinput8/dinput8.h"
#include "YOHANE_BID/Enums.h"
#include "YOHANE_BID/Functions.h"
#include "YOHANE_BID/HelperFunctions.h"
#include "YOHANE_BID/Structs.h"
#include "YOHANE_BID/Variables.h"

HINSTANCE mHinst = 0;
bool modloaderInitialised = false;

extern HelperFunctions helperFunctions;

static bool debug_log = false;
static bool debug_console = false;
static bool create_crash_reports = false;
static std::string save_redirect_path;

std::vector<Mod> modlist;
std::unordered_map<std::string, std::string> file_map;

constexpr int modLoaderVersion[3] = { 0, 0, 5 };

std::shared_ptr<FunctionHook<FILE**, FILE**, char*, int32_t, int32_t>> on_file_open;
FILE** __fastcall OnFileOpen(FILE** _file, char* path, int32_t param_3, int32_t mode)
{
    std::string file_path = path;
    if (file_path.find("yhnGame") != std::string::npos && !save_redirect_path.empty())
    {
        std::string file = file_path.substr(file_path.find("yhnGame"));
        file_path = save_redirect_path + "\\" + file;
        return on_file_open->CallOriginal(_file, (char*)file_path.c_str(), param_3, mode);
    }
    if (file_map.find(file_path) != file_map.end())
    {
        return on_file_open->CallOriginal(_file, (char*)file_map[file_path].c_str(), param_3, mode);
    }
    return on_file_open->CallOriginal(_file, path, param_3, mode);
}

FuncPointer(void, Exit, (uint32_t, int, int), (0x0c99370 + base));
std::shared_ptr<FunctionHook<void, uint32_t, int, int>> on_exit;
void __cdecl OnExitHook(uint32_t exitcode, int param_1, int param_2)
{
    onExitEvent.Raise();
    on_exit->CallOriginal(exitcode, param_1, param_2);
}

FuncPointer(void, SetupTitleScreen, (void* uiTitle), (0x09961b0 + base));
std::shared_ptr<FunctionHook<void, void*>> setup_title_screen;
FuncPointer(void, SetTextParamsToRender, (uint64_t obj, char* text, uint32_t*, uint32_t, HorizontalAlignment h_align, VerticalAlignment v_align, float size, uint32_t font), (0x0472870 + base));
FuncPointer(void, SetStringToRender, (uint64_t obj, char* text, uint64_t*), (0x0472a80 + base));
DataPointer(uint64_t, DAT_1416619a0, (0x16619a0 + base)); // TextHelper?
DataPointer(uint32_t, DAT_1416b25f0, (0x16b25f0 + base)); // FontHelper?
FuncPointer(void, SetTextToRender, (void* _unused, uint64_t obj, char* text, HorizontalAlignment h_align, float size, float red, float green, float blue), (0x0996e70 + base));
void SetupTitleScreenOverride(void* uiTitle)
{

    setup_title_screen->CallOriginal(uiTitle);

    IceVariant variant = IceVariant();
    CreateVariantFromFormat(&variant, "Mod Loader ver %d.%d.%d", modLoaderVersion[0], modLoaderVersion[1], modLoaderVersion[2]);
    SetTextToRender(nullptr, (uint64_t)uiTitle + 0x750, VariantGetCStr(&variant), HorizontalAlignment::RIGHT, 37.0, 0.0, 31.0, 67.0);
    ClearVariant(&variant);
}

static std::string line;
std::unordered_map<std::string, CommandHandler> command_handlers;
std::vector<std::string> command_history;
size_t command_history_pos = 0;
console_text_handler unhandled_text_handler = nullptr;
static void HandleConsoleInput()
{
    if (!debug_console) // no input without console
        return;
    while (_kbhit())
    {
        char c = _getch();
        if (c == '\r') // enter hit -> process message
        {
            std::cout << std::endl;
            if (line.find("/") == 0) // local command
            {
                std::string command = line.substr(1, line.find(" "));
                std::string args;
                if (line.find(" ") != std::string::npos)
                {
                    args = line.substr(line.find(" ") + 1);
                }
                if (command == "help")
                {
                    logging::info("The following commands are available:");
                    for (auto& cmd : command_handlers)
                    {
                        logging::info("\t/{} {}", cmd.first, cmd.second.ArgsText);
                        logging::info("\t\t{}", cmd.second.HelpText);
                    }
                }
                else if (command_handlers.find(command) != command_handlers.end())
                {
                    command_handlers[command].ProcessCommand(args.c_str());
                }
                else
                {
                    logging::info("Couldn't find handler for command '/{}'", command);
                    logging::info("Use /help to see the list of available commands");
                }
            }
            else
            {
                // Unknown
                if (unhandled_text_handler != nullptr)
                {
                    unhandled_text_handler(line.c_str());
                }
            }
            command_history.emplace_back(std::move(line));
            command_history_pos = command_history.size();
            line.clear();
        }
        else if (c == '\b')
        {
            if (!line.empty())
            {
                line.pop_back();
                std::cout << "\b \b";
            }
        }
        else if (c == -32)
        {
            c = _getch();
            if (c == 'H')
            {
                if (command_history_pos > 0)
                {
                    std::cout << "\r";
                    for (size_t i = 0; i < line.length(); i++)
                        std::cout << " ";
                    std::cout << "\r";
                    line = command_history.at(command_history_pos - 1);
                    std::cout << line;
                    command_history_pos--;
                }
            }
            else if (c == 'P')
            {
                if (command_history_pos < command_history.size() - 1)
                {
                    std::cout << "\r";
                    for (size_t i = 0; i < line.length(); i++)
                        std::cout << " ";
                    std::cout << "\r";
                    command_history_pos++;
                    line = command_history.at(command_history_pos);
                    std::cout << line;
                }
                else if (command_history_pos == command_history.size() - 1)
                {
                    std::cout << "\r";
                    for (size_t i = 0; i < line.length(); i++)
                        std::cout << " ";
                    std::cout << "\r";
                    command_history_pos++;
                }
            }
        }
        else
        {
            line.push_back(c);
            std::cout << c;
        }
    }
}

FuncPointer(void, Update, (void*), (0x09ebc50 + base));
std::shared_ptr<FunctionHook<void, void*>> on_frame;
static DWORD last_time = 0;
void __cdecl OnFrameHook(void* window)
{
    DWORD time = timeGetTime();
    if (last_time != 0)
    {
        double delta = ((time - last_time) / 1000.0);
        onFrameEvent.Raise(delta);
    }

    HandleConsoleInput();
    on_frame->CallOriginal(window);
    last_time = time;
}

void __cdecl InitModLoaderEarly(void)
{
    std::filesystem::create_directories(".mods/.modloader");
    FILE* f = nullptr;
    errno_t err = fopen_s(&f, ".mods/.modloader/config.ini", "r");
    if (err)
    {
        errno_t err = fopen_s(&f, ".mods/.modloader/config.ini", "w");
        if (err == 0)
        {
            IniFile loader_config = IniFile(f);
            loader_config.createSection("DEBUG");
            loader_config.setBool("DEBUG", "console", true);
            loader_config.setBool("DEBUG", "log", true);
            loader_config.createSection("Profile");
            loader_config.setString("Profile", "active_mods", "");
            loader_config.save(f);
            fclose(f);
        }
    }
    IniFile loader_config = IniFile(".mods/.modloader/config.ini");
    auto writers = std::vector<std::shared_ptr<logging::LogWriter>>();
    if (loader_config.getBool("DEBUG", "log"))
    {
        auto file_writer = std::make_shared<logging::FileLogWriter>(".mods/.modloader/modloader.log", true);
        file_writer->set_level(logging::LogLevel::debug);
        file_writer->set_pattern("[%Y-%m-%d %H:%M:%S] [%l] %v");
        writers.push_back(file_writer);
        debug_log = true;
    }
    if (loader_config.getBool("DEBUG", "console"))
    {
        AllocConsole();
        SetConsoleTitle("Yohane BID Mod Loader output");
        freopen_s((FILE**)stdout, "CONOUT$", "w", stdout);
        freopen_s((FILE**)stdin, "CONIN$", "r", stdin);

        auto console_writer = std::make_shared<logging::WinConsoleLogWriter>();
        console_writer->set_level(logging::LogLevel::debug);
        console_writer->flush();
#ifdef NDEBUG
        console_writer->set_level(logging::LogLevel::info);
#endif
        console_writer->set_pattern("[%Y-%m-%d %H:%M:%S] [%^%l%$] %v");
        writers.push_back(console_writer);
        SetForegroundWindow(MainWindowHandle);
        debug_console = true;
    }
    auto logger = std::make_shared<logging::Logger>("YOHANE BID Mod Loader", writers.begin(), writers.end());
    logging::registerLogger(logger);
    logging::Logger::setDefaultLogger(logger);
    logging::set_level(logging::LogLevel::debug);
    logging::info("<color/cyan>####################################</color>");
    logging::info("<color/cyan>####################################</color>");
    logging::info("<color/pink>####################################</color>");
    logging::info("<color/pink>####################################</color>");
    logging::info("<color/white>####################################</color>");
    logging::info("<color/white>####################################</color>");
    logging::info("<color/pink>####################################</color>");
    logging::info("<color/pink>####################################</color>");
    logging::info("<color/cyan>####################################</color>");
    logging::info("<color/cyan>####################################</color>");
    logging::info("");
    logging::info("");
    logging::info("Initialising Mod Loader...");

    create_crash_reports = loader_config.getBool("DEBUG", "crash");
    if (create_crash_reports)
        initCrashDump();
}

void __cdecl InitModLoader(void)
{
    logging::info("Initialising Patches...");
    setupPatches();

    IniFile loader_config = IniFile(".mods/.modloader/config.ini");
    logging::info("Loading mods...");
    std::string active_mods = loader_config.getString("Profile", "active_mods", "");
    std::vector<std::pair<const std::string, const std::string>> errors;
    std::vector<std::pair<const std::string, const ModInitFunc>> init_funcs;
    std::vector<std::string> mods = split(active_mods, ",");
    for (size_t i = 0; i < mods.size(); i++)
    {
        std::string mod_name = trim(mods[i]);
        if (mod_name.empty())
            continue;
        std::string mod_dir = ".mods\\" + mod_name;
        std::string mod_ini_file_path = mod_dir + "\\mod.ini";
        FILE* mod_ini_file = nullptr;
        errno_t err = fopen_s(&mod_ini_file, mod_ini_file_path.c_str(), "r");
        if (err)
        {
            logging::error("Could not open mod.ini for \"{}\".", mod_dir.c_str());
            errors.emplace_back(mod_dir, "mod.ini is missing");
            continue;
        }
        IniFile mod_ini = IniFile(mod_ini_file);
        fclose(mod_ini_file);
        const IniSection* modinfo = mod_ini.getSection("");
        Mod mod = {
            _strdup(modinfo->getString("Name").c_str()),
            _strdup(modinfo->getString("Author").c_str()),
            _strdup(modinfo->getString("Description").c_str()),
            _strdup(modinfo->getString("Version").c_str()),
            _strdup(mod_dir.c_str()),
            _strdup(modinfo->getString("ModID").c_str()),
            nullptr,
            modinfo->getBool("RedirectSave")
        };
        if (mod.SaveRedirect)
        {
            save_redirect_path = mod_dir + "\\SAVEDATA";
            std::filesystem::create_directories(save_redirect_path.c_str());
        }

        std::string data_folder = mod_dir + "\\Data";
        if (std::filesystem::exists(data_folder))
        {
            for (const auto& entry : std::filesystem::recursive_directory_iterator(data_folder))
            {
                if (std::filesystem::is_regular_file(entry.path()))
                {
                    std::string entry_path = entry.path().string();
                    std::string game_path = entry_path.substr(mod_dir.size() + 1);
                    if (std::filesystem::exists(game_path))
                    {
                        file_map[game_path] = entry_path;
                    }
                }
            }
        }

        if (mod_ini.hasKey("", "Dll") && !mod_ini.isEmpty("", "Dll"))
        {
            std::string dll_path = mod_dir + "\\" + mod_ini.getString("", "Dll");
            HMODULE mod_dll = LoadLibraryA(dll_path.c_str());
            if (mod_dll == nullptr)
            {
                logging::error("Could not find dll \"{}\".", dll_path.c_str());
                errors.emplace_back(mod_dir, "No dll");
                continue;
            }
            const ModInfo* mod_info = (ModInfo*)GetProcAddress(mod_dll, "YHNModInfo");
            if (mod_info != nullptr)
            {
                mod.DLLHandle = mod_dll;
                if (mod_info->Init != nullptr)
                {
                    init_funcs.emplace_back(mod_dir, mod_info->Init);
                }
                const ModInitFunc init = (const ModInitFunc)GetProcAddress(mod_dll, "Init");
                if (init)
                {
                    init_funcs.emplace_back(mod_dir, init);
                }
                RegisterEvent(onFrameEvent, mod_dll, "OnFrame");
                RegisterEvent(onInputEvent, mod_dll, "OnInput"); // Not implemented
                RegisterEvent(onExitEvent, mod_dll, "OnExit");
            }
            else
            {
                logging::error("DLL \"{}\" is not a valid mod.", dll_path.c_str());
                errors.emplace_back(mod_dir, "Not a valid mod file.");
                continue;
            }
        }
        modlist.push_back(mod);
    }

    if (!errors.empty())
    {
        std::string error_msg = "Errors during mod loading:\n";
        for (auto& error : errors)
        {
            error_msg += "\"" + error.first + "\": " + error.second + "\n";
        }
        MessageBox(MainWindowHandle, error_msg.c_str(), "ERROR", MB_OK | MB_ICONERROR | MB_SYSTEMMODAL);
        ExitProcess(1);
    }
    logging::info("Initialising Mods...");
    int i = 0;
    for (auto& func : init_funcs)
        func.second(func.first.c_str(), helperFunctions, i++);
    logging::info("Finished setting up Mods!");
    logging::debug("Hooking Update for OnFrameHook");
    on_frame = std::make_shared<FunctionHook<void, void*>>(Update);
    on_frame->Hook(OnFrameHook);
    logging::debug("Hooking Exit for OnExitHook");
    on_exit = std::make_shared<FunctionHook<void, uint32_t, int, int>>(Exit);
    on_exit->Hook(OnExitHook);
    setup_title_screen = std::make_shared<FunctionHook<void, void*>>(SetupTitleScreen);
    setup_title_screen->Hook(SetupTitleScreenOverride);

    modloaderInitialised = true;
}

HWND WINAPI CreateWindowExAHook(
    _In_ DWORD dwExStyle,
    _In_opt_ LPCSTR lpClassName,
    _In_opt_ LPCSTR lpWindowName,
    _In_ DWORD dwStyle,
    _In_ int X,
    _In_ int Y,
    _In_ int nWidth,
    _In_ int nHeight,
    _In_opt_ HWND hWndParent,
    _In_opt_ HMENU hMenu,
    _In_opt_ HINSTANCE hInstance,
    _In_opt_ LPVOID lpParam)
{
    MainWindowHandle = CreateWindowExA(dwExStyle, lpClassName, lpWindowName, dwStyle, X, Y, nWidth, nHeight, hWndParent, hMenu, hInstance, lpParam);
    if (!modloaderInitialised)
        InitModLoader();
    return MainWindowHandle;
}

HRESULT WINAPI OleInitializeHook(LPVOID lpReseverd)
{
    logging::debug("Hooking FileOpen for OnFileOpen");
    on_file_open = std::make_shared<FunctionHook<FILE**, FILE**, char*, int32_t, int32_t>>(FileOpen);
    on_file_open->Hook(OnFileOpen);
    return OleInitialize(lpReseverd);
}

BOOL WINAPI DllMain(HINSTANCE hinstDLL, DWORD fdwReason, LPVOID lpvReserved) {
    mHinst = hinstDLL;
    switch (fdwReason) {
        case DLL_PROCESS_ATTACH:
            InitModLoaderEarly();

            LoadOriginalDll();

            // Hook External functions to inject modloader
            WriteData((uint64_t*)(0xd0f900 + base), (uint64_t)OleInitializeHook);
            WriteData((uint64_t*)(0xd0f6b8 + base), (uint64_t)CreateWindowExAHook);
            break;
        case DLL_THREAD_ATTACH:
        case DLL_THREAD_DETACH:
            break;
        case DLL_PROCESS_DETACH:
            FreeOriginalDll();
            break;
    }
    return TRUE;
}
