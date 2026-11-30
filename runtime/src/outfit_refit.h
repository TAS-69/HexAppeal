#pragma once
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace hex {
// Fits a character's worn outfit pieces to Venus Body for Damiane with the local refit helper,
// writing a local DMM mod. Results take effect after remounting in DMM and restarting.
struct OutfitRefitSettings {
    int rangeCm=18;        // how far from the skin the outfit follows the body change
    int gapMm=3;           // clearance kept between outfit and skin
    bool tighten=false;    // also pull in snug torso/leg areas made for a bigger body that is not installed
    int tightenMaxMm=20;   // most an area may be pulled in
    bool operator==(const OutfitRefitSettings& o) const{return rangeCm==o.rangeCm&&gapMm==o.gapMm&&tighten==o.tighten&&tightenMaxMm==o.tightenMaxMm;}
    bool operator!=(const OutfitRefitSettings& o) const{return !(*this==o);}
};
// One mesh of a worn part. state: refit, needs, fits, loose, unsupported, kept, missing or error.
// installed: none, enabled or disabled (a refit of this mesh is in the Venus Fits mod).
// current: "1" made with the current settings, "0" with other settings, "" unknown or not installed.
struct OutfitRefitLine {std::string part,model,state,madeFor,source,detail,installed,current;};
enum class OutfitRefitMode {Check,Refit,RefitAll};
struct OutfitRefitResult {
    bool finished=false,failed=false,outputEnabled=false;
    int written=0,removed=0,total=0,seconds=0;
    uint64_t finishedAt=0;
    std::string witch,key,output,error;
    std::vector<OutfitRefitLine> lines;
};
struct OutfitRefitStatus {
    bool helperReady=false,running=false;
    OutfitRefitMode runningMode=OutfitRefitMode::Check;
    std::string helperDetail,runningWitch,runningKey;
    OutfitRefitResult check,refit,all;   // the last run of each kind
};
constexpr int minimumRefitRangeCm=5,maximumRefitRangeCm=40,maximumRefitGapMm=10,maximumRefitTightenMm=40;
OutfitRefitSettings outfitRefitSettings();
bool saveOutfitRefitSettings(const OutfitRefitSettings& settings,std::string& error);
OutfitRefitStatus outfitRefitStatus();
// key identifies the character, outfit and settings a run is for. RefitAll ignores parts and redoes
// every refit already in the Venus Fits mod with the current settings.
bool startOutfitRefit(const std::string& witchName,const std::string& key,const std::vector<std::string>& parts,
                      OutfitRefitMode mode,std::string& error);
// The refit itself, run synchronously (the menu runs it on a background thread).
struct OutfitRefitJob {
    std::filesystem::path game;             // Crimson Desert folder
    std::filesystem::path output;           // empty: "Hex Appeal - Venus Fits (local)" in DMM's mods folder
    std::filesystem::path records;          // empty: %LOCALAPPDATA%\HexAppeal\Refit
    std::vector<std::string> parts,ignoreMods;
    OutfitRefitSettings settings;
    OutfitRefitMode mode=OutfitRefitMode::Check;
};
bool runOutfitRefit(const OutfitRefitJob& job,OutfitRefitResult& result);
}
