# YOHANE THE PARHELION -BLAZE in the DEEPBLUE- Mod Loader

A simple modloader for YOHANE THE PARHELION -BLAZE in the DEEPBLUE-
Heavily inspired by the SA2 Mod Loader due to my prior experience with it and similar loading mechanism.

### User Setup

**Automatic install**

Install the [HanamaruModManager](https://github.com/SilicDev/HanamaruModManager/tree/master) as it will install the mod loader for you.

**Manual install**

Rename the mod loader dll to `dinput8.dll` and place it next to the game.exe.
Launch the game and the dll will finish the rest of the setup.
The mod loader settings will then be found in `.mods/.modloader/config.ini`

### Mod Setup

First complete the User Setup.
Add the folders `ModLoader` and `YOHANE_BID` into your own project, these contain most of the interface with the game.
The modloader looks for a `YHNModInfo` C export of type `ModInfo` to identify mods, most values outside of the modloader version are optional.
The modloader calls certain functions at certain times to allow mods to work. Export these functions to expose them to the modloader
```C++
// Supplies the path the mod was loaded from, API functions provided by the mod loader and the load index
void Init(const char* path, HelperFunctions& helperfunctions, uint32_t modIndex)
{
    // Use this function to initialise mod data like loading additional mod files
}

void Exit()
{
    // Use this function to cleanup mod data
}

// Called every frame
void OnFrame(double delta)
{
    // Use this function for features that require regular updates
}
```
Additionally the modloader supplies a function hook mechanism to modify vanilla behaviour

### Build

Use Cmake to generate the needed project files and build the project

```console
cmake .
cmake --build .
```