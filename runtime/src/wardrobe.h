#pragma once
#include <Windows.h>
#include <string>
#include "pose_access.h"
namespace hex {
bool initializeWardrobeObservation(std::string& error);
void startWardrobeRuntime();
bool outfitRangeAvailable();
// The character the player opened [HA] Wardrobe on. She keeps getting outfit updates while she is loaded,
// whether or not the loaded-actor scan lists her.
void trackWardrobeTarget(uintptr_t actor,int target) noexcept;
// A supported character the game is animating, from any thread. Lets Wardrobe update it
// when the game's loaded-actor list leaves it out.
void noteRenderedWardrobeActor(uintptr_t actor,int target) noexcept;
struct WardrobeProbeStatus {bool ready=false,pending=false;std::string detail,versionWarning;};
WardrobeProbeStatus wardrobeProbeStatus();
bool requestWardrobeRefresh(int target,std::string& error);
}
