#pragma once

#include <windows.h>

HINSTANCE mHinstDll = 0;
extern "C" UINT_PTR mProcs[17] = { 0 };

LPCSTR mImportNames[] = {
  "GetFileVersionInfoA",
  "GetFileVersionInfoByHandle",
  "GetFileVersionInfoExA",
  "GetFileVersionInfoExW",
  "GetFileVersionInfoSizeA",
  "GetFileVersionInfoSizeExA",
  "GetFileVersionInfoSizeExW",
  "GetFileVersionInfoSizeW",
  "GetFileVersionInfoW",
  "VerFindFileA",
  "VerFindFileW",
  "VerInstallFileA",
  "VerInstallFileW",
  "VerLanguageNameA",
  "VerLanguageNameW",
  "VerQueryValueA",
  "VerQueryValueW",
};

void LoadOriginalDll()
{
    char buffer[MAX_PATH];

    GetSystemDirectoryA(buffer, MAX_PATH);

    strcat_s(buffer, "\\version.dll");

    if (!mHinstDll)
        mHinstDll = LoadLibraryA(buffer);
    if (!mHinstDll)
        mHinstDll = LoadLibraryA("real_version.dll"); // Backup

    if (!mHinstDll)
    {
        OutputDebugStringA("ERROR: MODLOADERDLL: Couldn't load original version.dll\r\n");
        ExitProcess(0);
    }

    for (int i = 0; i < 17; i++)
    {
        mProcs[i] = (UINT_PTR)GetProcAddress(mHinstDll, mImportNames[i]);
    }
}

void FreeOriginalDll() {
    FreeLibrary(mHinstDll);
}

extern "C" void GetFileVersionInfoA_wrapper();
extern "C" void GetFileVersionInfoByHandle_wrapper();
extern "C" void GetFileVersionInfoExA_wrapper();
extern "C" void GetFileVersionInfoExW_wrapper();
extern "C" void GetFileVersionInfoSizeA_wrapper();
extern "C" void GetFileVersionInfoSizeExA_wrapper();
extern "C" void GetFileVersionInfoSizeExW_wrapper();
extern "C" void GetFileVersionInfoSizeW_wrapper();
extern "C" void GetFileVersionInfoW_wrapper();
extern "C" void VerFindFileA_wrapper();
extern "C" void VerFindFileW_wrapper();
extern "C" void VerInstallFileA_wrapper();
extern "C" void VerInstallFileW_wrapper();
extern "C" void VerLanguageNameA_wrapper();
extern "C" void VerLanguageNameW_wrapper();
extern "C" void VerQueryValueA_wrapper();
extern "C" void VerQueryValueW_wrapper();
