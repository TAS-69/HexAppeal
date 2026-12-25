#pragma once
#include <array>
#include <cstdint>
#include <filesystem>
#include <map>
#include <string>
#include <vector>
#include "skin_tone.h"
namespace hex {
struct Profile;
enum class BodyMode {Venus,Vanilla,Invalid,Live};
struct DependencyPaths {
    std::filesystem::path managerConfig,modsDirectory,manifest,hexPreset,venusBody,legacyOutfitSource;
};
// liveChecked: not a checked file, but its interface passed Hex Appeal's live checks on this install.
// Where a plugin is: its loaded file, else bin64 or one of the folders ASI loaders also read, else where it would be.
std::filesystem::path pluginFile(const std::filesystem::path& bin,const wchar_t* name);
struct DependencyFile {bool valid=false;std::filesystem::path path;std::string detail;bool verified=false,liveChecked=false;bool checking=false,loaded=true;};  // checking: still being worked out, no warning
struct MountedRoute {std::string resource,sourceName;std::filesystem::path sourceFile;};
struct MountedBodyIssue {int witch;std::string resource,reason;bool knownBody=false;};
// Each witch has one body slot, except Bari: her northern look and her shop look are separate bodies.
constexpr size_t bodySlotCount=7;
constexpr int slotWitch(size_t slot){return slot==6?1:int(slot);}
constexpr uint32_t bodySlot(int witch,bool northernLook){return witch==1&&!northernLook?6u:uint32_t(witch);}
struct DependencyStatus {
    bool scanned=false,bodyVerified=false,customPreset=false;
    BodyMode bodyMode=BodyMode::Venus;
    DependencyFile manager,manifest,venus,hex,game,instant,physics,creator,spouse;
    SkinToneSource skinTone;
    std::filesystem::path barberMeshDefinition;
    std::array<std::string,6> underwearSources;
    std::array<std::string,6> unavailableBodyDetails;
    uint32_t missingUnderwearMeshMask=0;
    uint32_t confirmedUnderwearRules=0;
    uint32_t unavailableBodyWitches=0;
    uint32_t checkingBodyWitches=0;  // witches with an unlisted body or appearance that hasn't been tried yet
    uint32_t venusBodySlots=0;       // body slots that draw the shared Venus model
    bool venusMounted=false;         // the checked Venus file is the one the game draws
    bool bodiesRemounted=false;      // these aren't the bodies the running game started with
    std::string mountedBodyFiles;    // what the witches' bodies are made of, to tell one mount from another
    std::vector<std::filesystem::path> searchRoots;
    std::vector<std::filesystem::path> surgeryPresets;
    // bodyWarning covers every character (an unverified shared body, for example). A witch's own
    // appearance or body replacement is reported only for her; bodySkipped names witches Shape skips.
    std::string bodyDetail,bodyWarning,bodyNote,bodySkipped;
    std::array<std::string,bodySlotCount> slotBodyWarnings;
    std::array<std::string,6> witchBodyWarnings;  // the same by witch
    void gatherBodyWarnings();
    std::map<std::string,unsigned> mountedMods;
    std::vector<MountedRoute> relevantRoutes;
    std::filesystem::path managerMountLog;
    std::vector<std::string> managerFindings;
    bool bodySourceReady() const {return bodyMode==BodyMode::Vanilla||(bodyMode==BodyMode::Venus&&venus.valid);}
    bool canShapeBody() const {return bodyVerified||bodyMode==BodyMode::Live;}
};
BodyMode mountedBodyMode(const std::filesystem::path& manifest,uint32_t* cloneWitches=nullptr,uint32_t* unavailableWitches=nullptr);
BodyMode mountedBodyMode(const std::map<std::string,std::filesystem::path>& routes,uint32_t* cloneWitches,uint32_t* unavailableWitches,
                         std::vector<MountedBodyIssue>* issues=nullptr,const std::filesystem::path& game={});
struct MountedBodies {uint32_t venusSlots=0;std::string files;};
MountedBodies mountedWitchBodies(const std::map<std::string,std::filesystem::path>& routes,const std::filesystem::path& game={});
bool mountedDamianeVenus(const std::map<std::string,std::filesystem::path>& routes);
std::map<std::string,std::filesystem::path> readMountedRoutes(const std::filesystem::path& manifest,
    bool* supported=nullptr,std::string* formatWarning=nullptr);
uint32_t mountedNpcUnderwearWitches(const std::map<std::string,std::filesystem::path>& routes,bool& meshRemoved);
std::array<std::filesystem::path,6> mountedBodyUnderwearRemovers(const std::map<std::string,std::filesystem::path>& routes);
DependencyStatus inspectDependencies(const std::filesystem::path& game,const DependencyPaths& paths);
bool loadDependencyPaths(const std::filesystem::path& file,DependencyPaths& paths,std::string& error);
bool saveDependencyPaths(const std::filesystem::path& file,const DependencyPaths& paths,std::string& error);
bool isOwnModContent(const std::filesystem::path& path);
bool verifyMountedDependencies(const std::filesystem::path& game,std::string& error);
bool verifyMountedDependencies(const std::filesystem::path& game,const std::filesystem::path& manifest,std::string& error);
bool verifyMountedDependencies(const std::filesystem::path& game,const std::filesystem::path& manifest,std::string& error,std::string& warning,uint32_t* unavailableWitches=nullptr,std::string* note=nullptr,
                               std::array<std::string,bodySlotCount>* slotWarnings=nullptr,std::string* skipped=nullptr);
bool readableDependency(const std::filesystem::path& path,const char* signature=nullptr);
std::string witchNames(uint32_t mask);
std::string unverifiedDependency(const char* name);
std::string profileDependencyIssue(const Profile& profile,bool shaping,bool hex,bool weight);
}
