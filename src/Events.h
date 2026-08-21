#pragma once

#include <vector>
#include <unordered_set>
#include <Windows.h>

#include "ModLoader/ModInfo.h"

enum class ModEventReturnType
{
    LAST,
    ANY_TRUE,
    ALL_TRUE,
};

template<ModEventReturnType type, typename TRet, typename... TArgs>
struct ModEventImpl
{
    ModEventImpl() = delete;

    typedef TRet(*EventHandler)(TArgs... args);

    void RegisterHandler(EventHandler& handler)
    {
        event_handlers.insert(handler);
    }

    TRet Raise(TArgs... args)
    {
        for (auto& e : event_handlers)
        {
            e(args...);
        }
        return NULL;
    }

    std::unordered_set<EventHandler> event_handlers;
};

template<typename TRet, typename... TArgs>
struct ModEventImpl<ModEventReturnType::LAST, TRet, TArgs...>
{
    typedef TRet(*EventHandler)(TArgs... args);

    void RegisterHandler(EventHandler& handler)
    {
        event_handlers.insert(handler);
    }

    TRet Raise(TArgs... args)
    {
        TRet ret = nullptr;
        for (const auto& e : event_handlers)
        {
            TRet temp = e(args...);
            if (temp != nullptr)
                ret = temp;
        }
        return ret;
    }

    std::unordered_set<EventHandler> event_handlers;
};

template<typename... TArgs>
struct ModEventImpl<ModEventReturnType::LAST, void, TArgs...>
{
    typedef void(*EventHandler)(TArgs... args);

    void RegisterHandler(EventHandler& handler)
    {
        event_handlers.insert(handler);
    }

    void Raise(TArgs... args)
    {
        for (const auto& e : event_handlers)
        {
            e(args...);
        }
    }

    std::unordered_set<EventHandler> event_handlers;
};

template<ModEventReturnType type, typename... TArgs>
struct ModEventImpl<type, bool, TArgs...>
{
    typedef bool(*EventHandler)(TArgs... args);

    void RegisterHandler(EventHandler& handler)
    {
        event_handlers.insert(handler);
    }

    bool Raise(TArgs... args)
    {
        bool ret = false;
        if (type == ModEventReturnType::ALL_TRUE)
            ret = true;
        for (const auto& e : event_handlers)
        {
            bool temp = e(args...);
            switch (type)
            {
            case ModEventReturnType::LAST:
                if (temp != nullptr)
                    ret = temp;
                break;
            case ModEventReturnType::ANY_TRUE:
                if (temp == true)
                    ret = temp;
                break;
            case ModEventReturnType::ALL_TRUE:
                if (temp == false)
                    ret = temp;
                break;
            }
        }
        return ret;
    }

    std::unordered_set<EventHandler> event_handlers;
};

ModEventImpl<ModEventReturnType::LAST, void, double> onFrameEvent = ModEventImpl<ModEventReturnType::LAST, void, double>();
ModEventImpl<ModEventReturnType::LAST, void> onInputEvent = ModEventImpl<ModEventReturnType::LAST, void>();
ModEventImpl<ModEventReturnType::LAST, void> onExitEvent = ModEventImpl<ModEventReturnType::LAST, void>();

template<ModEventReturnType type, typename TRet, typename... TArgs>
void RegisterEvent(ModEventImpl<type, TRet, TArgs...> &event, HMODULE mod, const char* name)
{
    typedef TRet(*EventHandler)(TArgs... args);
    EventHandler func = (EventHandler)GetProcAddress(mod, name);
    if (func != nullptr)
        event.RegisterHandler(func);
}

inline void OnFrame(double delta)
{
    onFrameEvent.Raise(delta);
}
