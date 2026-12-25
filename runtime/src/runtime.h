#pragma once
#include <Windows.h>
#include <filesystem>
#include <string>
#include <atomic>
#include <mutex>
#include <map>
#include <memory>
#include "model.h"
#include "mounted_dependencies.h"
#include "compatibility.h"
#include "graphics_diagnostics.h"
#include "wardrobe_range.h"

namespace hex {
inline constexpr int minimumUiScalePercent=80,maximumUiScalePercent=130;

enum QuickPin : uint32_t {
    PinTop=1u<<0,PinBottom=1u<<1,PinPad=1u<<2,PinHeight=1u<<3,PinWeight=1u<<4,
    PinUnderwear=1u<<5,PinOutfit=1u<<6,PinCopy=1u<<7,PinPaste=1u<<8,PinReset=1u<<9,
    PinHideOutfit=1u<<10,AllQuickPins=(1u<<11)-1
};
struct NativeState {
    bool instantLoaded=false;
    bool instantSupported=false;
    bool instantReady=false;
    const HexAppealBackendV1* backend=nullptr;
    std::string detail="Checking the installed editor.";
    std::string shapingDetail;
};
struct Runtime {
    using BackendFactory=const HexAppealBackendV1*(*)(std::string&);
    std::atomic<BackendFactory> providerFactory{nullptr};
    Model model;
    NativeState native;
    std::filesystem::path folder;   // where HexAppeal.asi is: bin64, or a plugin folder under it
    std::filesystem::path bin;      // the running game's own folder (bin64); empty outside the game
    const std::filesystem::path& binFolder() const {return bin.empty()?folder:bin;}
    std::filesystem::path ini;      // HexAppeal.ini beside the plugin, else the one in bin64
    std::filesystem::path iniFile() const {return ini.empty()?folder/L"HexAppeal.ini":ini;}
    std::filesystem::path profiles;
    int key=VK_F9;
    bool control=false,alt=false,shift=false;
    bool compact=false,livePreview=false;
    bool blockGameInput=true;
    bool skinToneEnabled=false,skinToneAtStartup=false;
    std::atomic<unsigned> skinTonePrepared{0},skinToneApplied{0};
    std::atomic<bool> skinToneFailed{false};
    uint32_t quickPins=PinUnderwear|PinOutfit;
    int uiScalePercent=100;
    Profile copied{};
    bool hasCopied=false;
    std::atomic<uint32_t> underwearHiddenMask{0};
    std::atomic<bool> allowExternalUnderwear{true};
    std::atomic<uint32_t> underwearObservedExternalMask{0},underwearMountedExternalMask{0},underwearMissingMeshMask{0};
    std::atomic<uint64_t> underwearVersion{1};
    std::atomic<uint32_t> outfitHiddenMask{0};
    std::atomic<uint64_t> outfitHiddenVersion{1};
    std::atomic<int> outfitRangeMeters{defaultOutfitRange};
    std::atomic<uint64_t> wardrobeTickAt{0},wardrobeScanAt{0};
    std::atomic<uint32_t> wardrobeScanActors{0};
    std::atomic<bool> weightAvailable{false};
    std::atomic<bool> shapingAvailable{false},hexAvailable{false};
    std::atomic<uint32_t> unavailableBodyWitches{0};
    std::atomic<bool> dependencyScanned{false};
    std::atomic<uint64_t> dependencyRevision{1};
    std::mutex dependencyMutex;
    DependencyPaths dependencyPaths;
    std::shared_ptr<const DependencyStatus> dependencies=std::make_shared<const DependencyStatus>();
    std::mutex compatibilityMutex;
    CompatibilitySnapshot compatibility;
    std::string skinToneError;
    std::map<std::string,std::string> reportNotes;
    bool preview=false;
    uint32_t queuedMask=0;
    std::atomic<uint32_t> requestedRefitMask{0};
    std::atomic<bool> presetChanged{false};
    bool savePending=false,autoError=false;
    uint64_t nextSaveAt=0,nextApplyAt=0;
    static Runtime& get();
    void initialize(HMODULE self);
    void refreshNative();
    bool openInstant();
    bool save();
    bool saveInterface();
    bool saveUnderwearPreference(uint32_t mask,std::string& error);
    bool saveOutfitHiddenPreference(uint32_t mask,std::string& error);
    bool saveVisibilityPreference(const char* key,uint32_t mask,std::string& error);
    void loadInterface(const std::filesystem::path& file);
    DependencyPaths configuredDependencyPaths();
    std::shared_ptr<const DependencyStatus> dependencyStatus();
    bool setDependencyPaths(const DependencyPaths& paths,std::string& error);
    void publishDependencies(const DependencyStatus& status);
    FeatureCompatibility featureCompatibility(Feature feature);
    CompatibilitySnapshot compatibilityStatus();
    void reportCompatibility(Feature feature,CompatibilityState state,const std::string& detail);
    // A line for Save report; an empty detail takes it out again.
    void reportNote(const std::string& title,const std::string& detail);
    void reportSkinToneFailure(const std::string& detail);
    std::string skinToneFailure();
    std::string diagnosticReport(const std::string& graphics={});
    // Why the [HA] Wardrobe option can't be in the Interact menu, in words for the player; empty when it can.
    std::atomic<bool> wardrobeOptionMissing{false};
    std::string wardrobeOptionIssue() const;
    std::string recentLog();
    bool saveDiagnosticReport(std::filesystem::path& path,std::string& error,const GraphicsReportSource& graphics={});
    void selectionChanged();
    void requestShapeReapply(int witch);
    void tickAuto(uint64_t now=GetTickCount64(),bool flush=false);
};
std::string sha256(const std::filesystem::path& file,bool reuseUnchanged=false);
int callMenu(void* fn,unsigned command,unsigned key);
}
