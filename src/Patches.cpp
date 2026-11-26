#include "Patches.h"

#include <memory>

#include "ModLoader/FunctionHook.h"
#include "ModLoader/IniFile.h"
#include "ModLoader/Memory.h"

#include "YOHANE_BID/HelperFunctions.h"

std::shared_ptr<FunctionHook<void, uint8_t>> set_master_volume;
std::shared_ptr<FunctionHook<void, uint8_t>> set_bgm_volume;
std::shared_ptr<FunctionHook<void, uint8_t>> set_se_volume;
std::shared_ptr<FunctionHook<void, uint8_t>> set_voices_volume;

FuncPointer(bool, Supports120FPS, (), (0x0a887a0 + base));
std::shared_ptr<FunctionHook<bool>> supports_120_fps;

std::shared_ptr<IniFile> patches_config;

void SetMasterVolumeOverride(uint8_t volume)
{
    if (patches_config->getBool("allowmutesound", "Enabled"))
    {
        float actual_volume = ((float)volume * 0.6f) / 10.0f + 0.3f;
        if (volume == 0)
        {
            actual_volume = 0.00001f;
        }
        void* flags = GetFlagsStructBase();
        void* flags_data = (int64_t*)((int64_t)flags + 8);
        int64_t unkwnll1 = *(int64_t*)((*(int64_t*)((int64_t)flags_data + 0x20)) + 0x508);
        *(float*)(unkwnll1 + 0xd4) = actual_volume;
        void* unknwnV1 = (uint64_t*)IceSSoundEng->data.field_0x0[3];
        if (unknwnV1 != nullptr)
        {
            typedef void(__cdecl* volume_func)(void*, float, uint8_t);
            ((volume_func) * (int64_t*)((int64_t) * (uint64_t*)unknwnV1 + 0x60))(unknwnV1, actual_volume * *(float*)(unkwnll1 + 0xd0), 0);
        }
    }
    else
    {
        set_master_volume->CallOriginal(volume);
    }
}

void SetBGMVolumeOverride(uint8_t volume)
{
    if (patches_config->getBool("allowmutesound", "Enabled"))
    {
        float actual_volume = ((float)volume * 0.6f) / 10.0f + 0.4f;
        if (volume == 0)
        {
            actual_volume = 0.00001f;
        }
        void* flags = GetFlagsStructBase();
        void* flags_data = (int64_t*)((int64_t)flags + 8);
        int64_t unkwnll1 = *(int64_t*)((*(int64_t*)((int64_t)flags_data + 0x20)) + 0x508);
        float unkwnf1 = *(float*)(unkwnll1 + 0xf4);
        *(float*)(unkwnll1 + 0xd8) = actual_volume;
        IceSSoundEng->data.field_0xb8 = 0;
        IceSSoundEng->data.field_0xac = actual_volume * unkwnf1;

        *(float*)(unkwnll1 + 0xf0) = actual_volume;
        unkwnf1 = *(float*)(unkwnll1 + 0x10c);
        IceSSoundEng->data.field_0x160 = 0;
        IceSSoundEng->data.field_0x154 = actual_volume * unkwnf1;
    }
    else
    {
        set_bgm_volume->CallOriginal(volume);
    }
}

void SetSEVolumeOverride(uint8_t volume)
{
    if (patches_config->getBool("allowmutesound", "Enabled"))
    {
        float actual_volume = ((float)volume * 0.6f) / 10.0f + 0.4f;
        if (volume == 0)
        {
            actual_volume = 0.00001f;
        }
        void* flags = GetFlagsStructBase();
        void* flags_data = (int64_t*)((int64_t)flags + 8);
        int64_t unkwnll1 = *(int64_t*)((*(int64_t*)((int64_t)flags_data + 0x20)) + 0x508);
        float unkwnf1 = *(float*)(unkwnll1 + 0xfc);
        *(float*)(unkwnll1 + 0xe0) = actual_volume;
        IceSSoundEng->data.field_0xf0 = 0;
        IceSSoundEng->data.field_0xe4 = actual_volume * unkwnf1;

        *(float*)(unkwnll1 + 0xe8) = actual_volume;
        unkwnf1 = *(float*)(unkwnll1 + 0x104);
        IceSSoundEng->data.field_0x128 = 0;
        IceSSoundEng->data.field_0x11c = actual_volume * unkwnf1;
    }
    else
    {
        set_se_volume->CallOriginal(volume);
    }
}

void SetVoicesVolumeOverride(uint8_t volume)
{
    if (patches_config->getBool("allowmutesound", "Enabled"))
    {
        float actual_volume = ((float)volume * 0.6f) / 10.0f + 0.4f;
        if (volume == 0)
        {
            actual_volume = 0.00001f;
        }
        void* flags = GetFlagsStructBase();
        void* flags_data = (int64_t*)((int64_t)flags + 8);
        int64_t unkwnll1 = *(int64_t*)((*(int64_t*)((int64_t)flags_data + 0x20)) + 0x508);
        float unkwnf1 = *(float*)(unkwnll1 + 0x100);
        *(float*)(unkwnll1 + 0xe4) = actual_volume;
        IceSSoundEng->data.field_0x10c = 0;
        IceSSoundEng->data.field_0x100 = actual_volume * unkwnf1;

        *(float*)(unkwnll1 + 0xec) = actual_volume;
        unkwnf1 = *(float*)(unkwnll1 + 0x108);
        IceSSoundEng->data.field_0x144 = 0;
        IceSSoundEng->data.field_0x138 = actual_volume * unkwnf1;
    }
    else
    {
        set_voices_volume->CallOriginal(volume);
    }
}

bool Supports120FPSOverride()
{
    if (patches_config->getBool("forceallow120fps", "Enabled"))
        return true;
    return supports_120_fps->CallOriginal();
}

void setupPatches()
{
    patches_config = std::make_shared<IniFile>(".mods/.modloader/patches.ini");

    set_master_volume = std::make_shared<FunctionHook<void, uint8_t>>(SetMasterVolume);
    set_master_volume->Hook(SetMasterVolumeOverride);

    set_bgm_volume = std::make_shared<FunctionHook<void, uint8_t>>(SetBGMVolume);
    set_bgm_volume->Hook(SetBGMVolumeOverride);

    set_se_volume = std::make_shared<FunctionHook<void, uint8_t>>(SetSEVolume);
    set_se_volume->Hook(SetSEVolumeOverride);

    set_voices_volume = std::make_shared<FunctionHook<void, uint8_t>>(SetVoicesVolume);
    set_voices_volume->Hook(SetVoicesVolumeOverride);

    supports_120_fps = std::make_shared<FunctionHook<bool>>(Supports120FPS);
    supports_120_fps->Hook(Supports120FPSOverride);
}