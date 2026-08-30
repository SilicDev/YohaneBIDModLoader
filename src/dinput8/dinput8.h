#pragma once

#include <windows.h>
#include "../logging/logger.h"

HINSTANCE mHinstDll = 0;
extern "C" UINT_PTR mProcs[6] = { 0 };

LPCSTR mImportNames[] = { "DirectInput8Create", "DllCanUnloadNow", "DllGetClassObject", "DllRegisterServer", "DllUnregisterServer", "GetdfDIJoystick" };

void LoadOriginalDll()
{
    char buffer[MAX_PATH];

    GetSystemDirectoryA(buffer, MAX_PATH);

    strcat_s(buffer, "\\dinput8.dll");

    if (!mHinstDll)
        mHinstDll = LoadLibraryA(buffer);
    if (!mHinstDll)
    {
        logging::warn("Failed to load system version.dll. Attempting to load backup.");
        mHinstDll = LoadLibraryA("real_dinput8.dll"); // Backup
    }

    if (!mHinstDll)
    {
        logging::fatal("ERROR: MODLOADERDLL: Couldn't load original dinput8.dll");
        OutputDebugStringA("ERROR: MODLOADERDLL: Couldn't load original dinput8.dll\r\n");
        ExitProcess(0);
    }

    for (int i = 0; i < 6; i++)
    {
        mProcs[i] = (UINT_PTR)GetProcAddress(mHinstDll, mImportNames[i]);
    }
}

void FreeOriginalDll() {
    FreeLibrary(mHinstDll);
}

extern "C" void DirectInput8Create_wrapper();
extern "C" void DllCanUnloadNow_wrapper();
extern "C" void DllGetClassObject_wrapper();
extern "C" void DllRegisterServer_wrapper();
extern "C" void DllUnregisterServer_wrapper();
extern "C" void GetdfDIJoystick_wrapper();
