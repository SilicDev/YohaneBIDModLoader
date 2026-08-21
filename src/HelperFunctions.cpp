#include <memory>
#include <unordered_map>
#include <vector>
#include <string>

#include "Modloader/FunctionHook.h"
#include "Modloader/ModInfo.h"
#include "logging/logger.h"
#include <filesystem>


static void log_debug(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int result = vsnprintf(nullptr, 0, fmt, ap) + 1;
    va_end(ap);
    char* buf = new char[result + 1];
    va_start(ap, fmt);
    result = vsnprintf_s(buf, result + 1, result + 2, fmt, ap);
    va_end(ap);
    logging::debug("{}", buf);
    delete[] buf;
}

static void log_info(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int result = vsnprintf(nullptr, 0, fmt, ap) + 1;
    va_end(ap);
    char* buf = new char[result + 1];
    va_start(ap, fmt);
    result = vsnprintf_s(buf, result + 1, result + 2, fmt, ap);
    va_end(ap);
    logging::info("{}", buf);
    delete[] buf;
}

static void log_warn(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int result = vsnprintf(nullptr, 0, fmt, ap) + 1;
    va_end(ap);
    char* buf = new char[result + 1];
    va_start(ap, fmt);
    result = vsnprintf_s(buf, result + 1, result + 2, fmt, ap);
    va_end(ap);
    logging::warn("{}", buf);
    delete[] buf;
}

static void log_error(const char* fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int result = vsnprintf(nullptr, 0, fmt, ap) + 1;
    va_end(ap);
    char* buf = new char[result + 1];
    va_start(ap, fmt);
    result = vsnprintf_s(buf, result + 1, result + 2, fmt, ap);
    va_end(ap);
    logging::error("{}", buf);
    delete[] buf;
}


extern std::unordered_map<std::string, CommandHandler> command_handlers;
extern console_text_handler unhandled_text_handler;

static void RegisterCommand(CommandHandler& command)
{
    if (command_handlers.find(command.Name) != command_handlers.end())
    {
        throw std::exception(std::format("Command with name '{}' already registered!", command.Name).c_str());
    }
    command_handlers[command.Name] = command;
}

static console_text_handler SetUnhandledTextHandler(console_text_handler text_handler)
{
    console_text_handler old = unhandled_text_handler;
    unhandled_text_handler = text_handler;
    return old;
}


extern std::unordered_map<std::string, std::string> file_map;

static void ReplaceGameFile(const char* orig, const char* replace)
{
    std::string orig_path = orig;
    std::string new_path = replace;
    if (std::filesystem::is_regular_file(new_path))
    {
        if (std::filesystem::exists(orig_path))
        {
            file_map[orig_path] = new_path;
        }
    }
}


extern std::vector<Mod> modlist;

namespace ModListImpl
{
    using value_type = Mod;
    using size_type = size_t;
    using difference_type = ptrdiff_t;
    using pointer = Mod*;
    using const_pointer = const Mod*;
    using reference = Mod&;
    using const_reference = const Mod&;

    pointer begin()
    {
        return &*modlist.begin();
    }
    pointer end()
    {
        return &*modlist.end();
    }
    reference at(size_type pos)
    {
        return modlist[pos];
    }
    pointer data()
    {
        return modlist.data();
    }
    size_type size()
    {
        return modlist.size();
    }
    pointer find(const char* id)
    {
        for (auto& mod : modlist)
        {
            if (!strcmp(mod.ID, id))
                return &mod;
        }
        return nullptr;
    }
    pointer find_by_name(const char* name)
    {
        for (auto& mod : modlist)
        {
            if (!strcmp(mod.Name, name))
                return &mod;
        }
        return nullptr;
    }
    pointer find_by_directory(const char* dir)
    {
        for (auto& mod : modlist)
        {
            if (!strcmp(mod.Directory, dir))
                return &mod;
        }
        return nullptr;
    }
    pointer find_by_dll(HMODULE dll)
    {
        if (dll == nullptr)
            return nullptr;
        for (auto& mod : modlist)
        {
            if (mod.DLLHandle == dll)
                return &mod;
        }
        return nullptr;
    }
}

ModList modList = {
    ModListImpl::begin,
    ModListImpl::end,
    ModListImpl::at,
    ModListImpl::data,
    ModListImpl::size,
    ModListImpl::find,
    ModListImpl::find_by_name,
    ModListImpl::find_by_directory,
    ModListImpl::find_by_dll
};


class FunctionHookManager
{
    class FunctionHookWriter : FunctionHookBase
    {
        friend class FunctionHookManager;
        void Hook(uintptr_t hook)
        {
            if (hookaddr != NULL)
            {
                char buffer[0x100] = { 0 };
                const char* fmt = "Already hooked function at 0x%016llX!";
                sprintf_s(buffer, 0x100, fmt, origaddr);
                throw new std::exception(buffer);
            }
            memcpy(origbytes, (void*)origaddr, 12);
            hookaddr = hook;
            WriteLongJump((void*)origaddr, (void*)hook);
        }

        void Unhook()
        {
            if (hookaddr == NULL)
                return;
            WriteData((void*)origaddr, (void*)origbytes, 12);
            hookaddr = NULL;
        }
    };
public:
    static void RegisterHook(FunctionHookBase* hook, uintptr_t hook_addr)
    {
        FunctionHookWriter* writer = (FunctionHookWriter*)hook;
        function_hooks[writer->origaddr].push_back(hook);
        writer->Hook(hook_addr);
    }
    static void UnregisterHook(FunctionHookBase* hook)
    {
        FunctionHookWriter* writer = (FunctionHookWriter*)hook;
    }
private:
    static void UnregisterHook(FunctionHookBase* hook, uintptr_t orig_addr)
    {
        FunctionHookWriter* writer = (FunctionHookWriter*)function_hooks[orig_addr].back();
        if (hook != writer)
        {
            uintptr_t hook_addr = writer->hookaddr;
            writer->Unhook();
            function_hooks[orig_addr].pop_back();
            UnregisterHook(hook, orig_addr);
            RegisterHook(writer, hook_addr);
        }
        else {
            writer->Unhook();
        }
    }

    static inline std::unordered_map<uint64_t, std::vector<FunctionHookBase*>> function_hooks;
};


HelperFunctions helperFunctions = {
    ModLoaderVer,
    log_debug,
    log_info,
    log_warn,
    log_error,
    FunctionHookManager::RegisterHook,
    FunctionHookManager::UnregisterHook,
    RegisterCommand,
    SetUnhandledTextHandler,
    ReplaceGameFile,
    &modList,
};
