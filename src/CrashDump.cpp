#include "CrashDump.h"

#include <Windows.h>
#include <DbgHelp.h>
#include <shlwapi.h>
#include <string>
#include <filesystem>
#include <eh.h>

#include "logging/logger.h"

#include "ModLoader/ModInfo.h"
#include "YOHANE_BID/Variables.h"

extern HelperFunctions helperFunctions;

std::string BuildErrorMessage(const std::string address, const std::string dllName, const std::string modName, const uint64_t crash_addr, const std::string exception)
{
    std::string error_msg = "";
    if (crash_addr == -1)
    {
        error_msg = "The game has crashed, but the mod loader was unable to recover crash information.\n\n";
        if (exception != "")
            error_msg += "Additionally the following error occured while trying to write the dump:\n" + exception;
        return error_msg;
    }
    error_msg = "The game has crased at " + address + " (" + dllName + ").\n";
    if (modName != "")
    {
        error_msg += "\nThe following mod likely caused the crash: '" + modName + "'.";
    }
    return error_msg;
}

static std::wstring getTimeStampFile()
{
    auto now = std::chrono::system_clock::now();
    std::time_t time = std::chrono::system_clock::to_time_t(now);
    std::tm tm;
    localtime_s(&tm, &time);
    wchar_t buf[0x200] = { 0 };
    swprintf_s(buf, 0x200, L"%4d_%02d_%02d-%02d_%02d_%02d", tm.tm_year + 1900, tm.tm_mon, tm.tm_mday, tm.tm_hour, tm.tm_min, tm.tm_sec);
    return std::wstring(buf);
}

#pragma comment(lib, "DbgHelp.lib") 
#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "Psapi.lib")
LONG WINAPI HandleException(struct _EXCEPTION_POINTERS* apExceptionInfo)
{
    std::filesystem::create_directory("CrashDumps");
    std::wstring time_str = getTimeStampFile();
    std::wstring dmp_path = L"CrashDumps\\" + time_str  + L".dmp";

    MINIDUMP_EXCEPTION_INFORMATION info = { NULL, NULL, NULL };
    std::string exception = "";
    try {
        logging::fatal("An exception caused the game to crash!");
        HANDLE dump = CreateFileW(dmp_path.c_str(), GENERIC_WRITE | GENERIC_READ, 0, NULL, CREATE_ALWAYS, 0, NULL);
        HANDLE process = GetCurrentProcess();
        if (dump != nullptr)
        {
            logging::debug("Generating Crash Dump...");
            info = {
                GetCurrentThreadId(),
                apExceptionInfo,
                TRUE
            };
            MiniDumpWriteDump(process, GetCurrentProcessId(), dump, MiniDumpWithIndirectlyReferencedMemory, &info, NULL, NULL);
            CloseHandle(dump);
            logging::debug("Done!");
        }
    }
    catch (std::exception& e)
    {
        logging::fatal("Failed to write Crash Dump...\n\t{}", e.what());
        exception = e.what();
    }

    uint64_t crash_addr = -1;
    std::string address = "";
    std::string dllName = "";
    std::string modName = "";

    if (info.ThreadId != NULL)
        crash_addr = (uint64_t)info.ExceptionPointers->ExceptionRecord->ExceptionAddress;
    if (crash_addr != -1)
    {
        char buf[0x20] = { 0 };
        snprintf(buf, sizeof(buf), "%llX", crash_addr);
        address = buf;
        HMODULE handle;
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCSTR)crash_addr, &handle))
        {
            char path[MAX_PATH];
            if (GetModuleFileNameA(handle, path, MAX_PATH))
            {
                auto filename = PathFindFileNameA(path);
                dllName = filename;
                Mod* mod = helperFunctions.mods->find_by_dll(handle);
                if (mod != nullptr)
                {
                    modName = mod->Name;
                }
            }
        }
    }
    std::string msg = BuildErrorMessage(address, dllName, modName, crash_addr, exception);
    MessageBoxA(MainWindowHandle, msg.c_str(), "Yohane BID Error", MB_ICONERROR);
    return EXCEPTION_EXECUTE_HANDLER;
}

static void __cdecl SE_Translator(unsigned int u, EXCEPTION_POINTERS* apExceptionInfo)
{
    // Hopefully this catches a few more exceptions in the base game. It's very hard to catch errors in the base code.
    std::string error = "CPU Exception: ";
    switch (u)
    {
    case EXCEPTION_ACCESS_VIOLATION:
        error += "Access Violation";
        break;
    case EXCEPTION_STACK_OVERFLOW:
        error += "Stack Overflow";
        break;
    case EXCEPTION_INT_DIVIDE_BY_ZERO:
        error += "Integer Division By Zero";
        break;
    default:
        char err_code[11];
        sprintf_s(err_code, 11, "0x%08X", u);
        error += err_code;
    }
    throw SE_Exception(error.c_str(), u);
}

void initCrashDump()
{
    _set_se_translator(SE_Translator);
    SetUnhandledExceptionFilter(HandleException);
}
