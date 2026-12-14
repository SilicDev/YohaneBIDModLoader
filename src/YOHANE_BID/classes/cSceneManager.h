#pragma once

#include "../../Modloader/Memory.h"
#include "../Structs.h"

struct cSceneManager_data
{
};

struct cSceneManager //: IceTask
{
    struct cSceneManager_vftable* vptr;
    cSceneManager_data data;
};

struct cSceneManager_vftable
{
    cSceneManager* (*destructor)(cSceneManager*, uint32_t flags);
};
