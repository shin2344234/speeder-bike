#pragma once

// Crimson Mod Menu integration layer; the code lives in this directory.
// Runtime detection of CrimsonModMenu.asi determines whether this mod is registered; settings always stay in the mod's own SpeederBike.ini.

namespace bm::cmm
{
    // Called once from Mod::Initialize: detects the host, negotiates the API table through the SDK and registers this mod.
    // Logs and returns when the host is not detected or the API is unavailable.
    void Initialize();
    void Shutdown(bool processExiting = false);
}
