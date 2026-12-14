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
        cSoundManager* snd_mgr = GetApplication()->data.data->soundManager;
        snd_mgr->data.master_volume = actual_volume;
        void* unknwnV1 = IceSSoundEng->data.impl->data.field_0x10;
        if (unknwnV1 != nullptr)
        {
            typedef void(__cdecl* volume_func)(void*, float, uint8_t);
            volume_func* func = (volume_func*)(*(uint64_t*)unknwnV1 + 0x60);
            (*func)(unknwnV1, actual_volume * snd_mgr->data.master_volume_factor, 0);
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
        cSoundManager* snd_mgr = GetApplication()->data.data->soundManager;
        float factor = snd_mgr->data.bgm_volume_factor1;
        snd_mgr->data.bgm_volume1 = actual_volume;
        IceSSoundEng->data.bgm_volume_flag1 = 0;
        IceSSoundEng->data.bgm_volume1 = actual_volume * factor;

        snd_mgr->data.bgm_volume2 = actual_volume;
        factor = snd_mgr->data.bgm_volume_factor2;
        IceSSoundEng->data.bgm_volume_flag2 = 0;
        IceSSoundEng->data.bgm_volume2 = actual_volume * factor;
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
        cSoundManager* snd_mgr = GetApplication()->data.data->soundManager;
        float factor = snd_mgr->data.se_volume_factor1;
        snd_mgr->data.se_volume1 = actual_volume;
        IceSSoundEng->data.se_volume_flag1 = 0;
        IceSSoundEng->data.se_volume1 = actual_volume * factor;

        snd_mgr->data.se_volume2 = actual_volume;
        factor = snd_mgr->data.se_volume_factor2;
        IceSSoundEng->data.se_volume_flag2 = 0;
        IceSSoundEng->data.se_volume2 = actual_volume * factor;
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
        cSoundManager* snd_mgr = GetApplication()->data.data->soundManager;
        float factor = snd_mgr->data.voices_volume_factor1;
        snd_mgr->data.voices_volume1 = actual_volume;
        IceSSoundEng->data.voices_volume_flag1 = 0;
        IceSSoundEng->data.voices_volume1 = actual_volume * factor;

        snd_mgr->data.voices_volume2 = actual_volume;
        factor = snd_mgr->data.voices_volume_factor2;
        IceSSoundEng->data.voices_volume_flag2 = 0;
        IceSSoundEng->data.voices_volume2 = actual_volume * factor;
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