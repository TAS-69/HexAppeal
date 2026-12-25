#include "wardrobe.h"
#include "game_layout.h"
#include "wardrobe_snapshot.h"
#include "wardrobe_native.h"
#include "wardrobe_transport.h"
#include "runtime.h"
#include "underwear.h"
#include "core/log.h"
#include "hooks/frame_dispatch.h"
#include "appearance_hooks.h"
#include "spouse_interaction.h"
#include "character_addons.h"
#include <MinHook.h>
#include <array>
#include <atomic>
#include <algorithm>
#include <cstring>
#include <mutex>
#include <set>
#include <map>
#include <string>
#include <vector>

namespace hex {
namespace {
using Merge=intptr_t(*)(uintptr_t,uintptr_t,uintptr_t);
using Copy=intptr_t(*)(uintptr_t,uintptr_t);
Merge originalMerge=nullptr;Copy originalCopy=nullptr;
thread_local int currentWitch=-1;
thread_local uintptr_t currentNode=0;
std::mutex mutex;
std::set<std::string> observedParts;
std::set<uintptr_t> observedActors;
struct ActorRef {int witch=-1;uintptr_t control=0,controller=0,appearance=0;uint64_t seen=0,snapshotAt=0;uintptr_t node=0;bool snapshotValid=false,defaultGarment=false,customGarment=false;};
std::map<uintptr_t,ActorRef> actorRefs;
std::vector<std::pair<uintptr_t,ActorRef>> observedActorRefs(){
    const std::lock_guard<std::mutex> guard(mutex);
    return {actorRefs.begin(),actorRefs.end()};
}
std::atomic<bool> refreshReady{false};
std::atomic<uint32_t> refreshMask{0};
std::array<std::atomic<uint64_t>,6> assemblyGeneration{};
std::string refreshStatus="Outfit refresh diagnostics are disabled.";
std::string appearanceWarning;
bool textGuard(uintptr_t wrapper,char* output,size_t capacity) {
    __try {
        if(!wrapper)return false;const auto* text=*reinterpret_cast<const char*const*>(wrapper);const auto length=*reinterpret_cast<const uint32_t*>(wrapper+8);
        if(!text||!length||length>=capacity)return false;
        for(size_t i=0;i<length;++i){const unsigned char c=text[i];if(c<32||c>126)return false;output[i]=char(c);}output[length]=0;return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
uintptr_t pointerGuard(uintptr_t address){__try{return address?*reinterpret_cast<const uintptr_t*>(address):0;}__except(EXCEPTION_EXECUTE_HANDLER){return 0;}}
uint32_t wordGuard(uintptr_t address){__try{return address?*reinterpret_cast<const uint32_t*>(address):0;}__except(EXCEPTION_EXECUTE_HANDLER){return 0;}}
struct LoadedActorList {
    uintptr_t entries=0;
    uint32_t size=0,capacity=0;
};
struct WardrobeTarget {
    uintptr_t actor=0;
    int target=-1;
    uint64_t confirmed=0;
};
constexpr uint64_t wardrobeTargetLifetime=5000;
std::array<WardrobeTarget,8> wardrobeTargets{};
std::mutex targetMutex;
std::set<uintptr_t> updatedThisTick;  // game thread only
const char* scanIssue=nullptr;        // game thread only
// How plainly the player steers this character: the game marks the played character's control with two fields set on
// it alone (control +0x1f8 is 1, and +0x238 has 0x100 in its second byte), as F.A.P.S found. Two marks, one, or none.
int playedMarks(uintptr_t actor,uintptr_t controlType){
    const auto components=actor?pointerGuard(actor+0x68):0;
    const auto control=components?pointerGuard(components+0x40):0;
    if(!control||pointerGuard(control)!=controlType||pointerGuard(control+8)!=actor)return 0;
    const auto steered=wordGuard(control+0x1f8),flags=wordGuard(control+0x238);
    return int(steered==1)+int((flags&0xff00)==0x100);
}
bool readPosition(uintptr_t actor,uintptr_t controlType,WardrobePosition& position){
    if(!actor)return false;
    const auto components=pointerGuard(actor+0x68);
    const auto control=components?pointerGuard(components+0x40):0;
    return control&&pointerGuard(control)==controlType&&pointerGuard(control+8)==actor&&
        creation::Read(reinterpret_cast<const void*>(control+0x168),position.data(),sizeof position)&&validWardrobePosition(position);
}
bool updateWardrobeActor(uintptr_t actor,uint64_t observed,int expected=-1){
    try{
        ActorIdentity identity;
        if(!readWardrobeIdentity(reinterpret_cast<void*>(actor),identity)||
           (expected>=0&&expected!=identity.witch))return false;
        updatedThisTick.insert(actor);
        if(identity.witch<firstAddonCharacter){
            if(!identity.recordKey){
                static uint32_t appearanceIdentified=0;
                const auto bit=1u<<identity.witch;
                if(!(appearanceIdentified&bit)){
                    appearanceIdentified|=bit;
                    LOG("Wardrobe identified %s through the live witch appearance.",identity.name);
                }
            }
            tickNativeWardrobe(actor,identity.witch,observed);
        }else tickAddonWardrobe(actor,identity.witch,observed);
        const auto game=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        const auto* addon=characterAddon(identity.witch);
        if(identity.witch<firstAddonCharacter||(addon&&addonVenusBodyActive(identity.witch))){
            const auto renderer=checkedWardrobeRenderer(actor,identity.witch,game,addon?addon->appearance.c_str():nullptr);
            if(renderer)updateUnderwear(reinterpret_cast<void*>(actor),identity,renderer);
        }
        return true;
    }catch(...){LOG_ERR("Wardrobe update could not finish for the selected character.");}
    return false;
}
void updateWardrobeTargets(uint64_t now,uintptr_t preview){
    std::array<WardrobeTarget,8> targets;
    {const std::lock_guard<std::mutex> guard(targetMutex);targets=wardrobeTargets;}
    for(const auto& entry:targets){
        if(!entry.actor||entry.actor==preview)continue;
        const bool live=updatedThisTick.count(entry.actor)||updateWardrobeActor(entry.actor,now,entry.target);
        if(!live&&now-entry.confirmed<wardrobeTargetLifetime)continue;
        const std::lock_guard<std::mutex> guard(targetMutex);
        for(auto& stored:wardrobeTargets)if(stored.actor==entry.actor&&stored.target==entry.target){
            if(live)stored.confirmed=now;
            else if(stored.confirmed==entry.confirmed)stored={};
        }
    }
}
bool updateWardrobeInRange(uint64_t now,int meters,uintptr_t preview){
    const auto& layout=gameLayout();
    const auto game=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    scanIssue="the game's actor manager was not recognised";
    if(!game)return false;
    const auto manager=pointerGuard(game+layout.actorManagerGlobal);
    if(!manager||pointerGuard(manager)!=game+layout.actorManager)return false;
    scanIssue="the player or the actor list was not recognised";
    const auto container=pointerGuard(manager+8),player=pointerGuard(manager+0x50);
    if(!container||pointerGuard(container)!=game+layout.actorContainer||
       !player||pointerGuard(player)!=game+layout.playerActor)return false;
    WardrobePosition origin;
    scanIssue="the player's position could not be read";
    if(!readPosition(player,game+layout.control,origin))return false;
    scanIssue="the actor list changed or could not be read";

    constexpr uint32_t maxActors=4096;
    static std::array<uintptr_t,maxActors> actors;
    LoadedActorList list,confirmed;
    const auto* rows=reinterpret_cast<const void*>(container+0x58);
    if(!creation::Read(rows,&list,sizeof list)||!list.entries||!list.size||list.size>list.capacity||
       list.size>maxActors||!creation::Read(reinterpret_cast<const void*>(list.entries),actors.data(),list.size*sizeof actors[0])||
       !creation::Read(rows,&confirmed,sizeof confirmed)||confirmed.entries!=list.entries||confirmed.size!=list.size||
       confirmed.capacity!=list.capacity||pointerGuard(manager+8)!=container||pointerGuard(manager+0x50)!=player)return false;
    const auto end=actors.begin()+list.size;
    scanIssue="the player is not in the actor list";
    if(std::find(actors.begin(),end,player)==end)return false;
    scanIssue=nullptr;
    // Game build 6b196c20 keeps Kliff in the manager's player slot while the player steers Damiane or Oongka, who
    // can be far away. Range is measured from the one character marked as steered, when exactly one is.
    // The game clears those marks for a moment in menus and interactions, so the last character found steered is kept
    // while it is still loaded and no other one is marked; Kliff in the slot being marked ends that.
    static uintptr_t steeredBefore=0;
    uintptr_t played=player;
    if(playedMarks(player,game+layout.control)<2){
        uintptr_t marked=0;unsigned markedCount=0;bool keptLoaded=false;
        for(auto entry=actors.begin();entry!=end;++entry){
            if(*entry==player||pointerGuard(*entry)!=game+layout.playerActor)continue;
            if(*entry==steeredBefore)keptLoaded=true;
            if(playedMarks(*entry,game+layout.control)==2){marked=*entry;++markedCount;}
        }
        const auto candidate=markedCount==1?marked:markedCount==0&&keptLoaded?steeredBefore:0;
        WardrobePosition steered;
        if(candidate&&readPosition(candidate,game+layout.control,steered)){played=candidate;origin=steered;}
        steeredBefore=played!=player?played:markedCount==0&&!keptLoaded?0:steeredBefore;
    }else steeredBefore=0;
    static uintptr_t reportedPlayed=0;
    if(played!=reportedPlayed){
        reportedPlayed=played;
        LOG(played==player?"Wardrobe measures outfit range from the player.":
            "Wardrobe measures outfit range from the character the player steers, not the game's main player slot.");
    }
    Runtime::get().wardrobeScanAt=now;
    Runtime::get().wardrobeScanActors=list.size;
    // Classes Wardrobe skips near the player, logged once each, so a live log shows the class
    // of a character that Wardrobe can't see.
    static std::set<uintptr_t> skippedClasses;
    for(auto entry=actors.begin();entry!=end;++entry){
        const auto actor=*entry;
        if(actor==player||actor==played||actor==preview)continue;
        WardrobePosition position;
        if(isWardrobeNpc(actor,game)){
            if(readPosition(actor,game+layout.control,position)&&inOutfitRange(origin,position,meters))
                updateWardrobeActor(actor,now);
            continue;
        }
        const auto type=pointerGuard(actor);
        if(skippedClasses.size()>=8||!type||skippedClasses.count(type)||
           !readPosition(actor,game+layout.control,position)||!inOutfitRange(origin,position,meters))continue;
        skippedClasses.insert(type);
        LOG("Wardrobe skips nearby actors of class rva=0x%llx.",static_cast<unsigned long long>(type-game));
    }
    // Some characters the game draws, such as hired workers, are missing from the loaded-actor
    // list. The renderer still reports them, so those within range are updated from that record.
    static std::set<int> reportedUnlisted;
    const auto observed=observedActorRefs();
    for(const auto& [actor,ref]:observed){
        const bool fresh=wardrobeActorRecentlySeen(now,ref.seen);
        WardrobePosition position;
        const bool positioned=fresh&&readPosition(actor,game+layout.control,position);
        const bool listed=fresh&&std::find(actors.begin(),end,actor)!=end;
        const bool inRange=positioned&&inOutfitRange(origin,position,meters);
        const bool already=updatedThisTick.count(actor)!=0;
        const bool wanted=actor!=preview&&fresh&&needsObservedWardrobeUpdate(positioned,inRange,listed)&&!already;
        const bool updated=wanted&&updateWardrobeActor(actor,now,ref.witch);
        if(!updated||listed)continue;
        if(reportedUnlisted.size()<64&&reportedUnlisted.insert(ref.witch).second)
            LOG("Wardrobe is updating character %d from the renderer; the game's loaded-actor list doesn't include it.",ref.witch);
    }
    return true;
}
int classify(uintptr_t node) {
    char path[512]{};if(!textGuard(pointerGuard(node+0x18),path,sizeof(path)))return -1;
    struct Row{const char* suffix;int witch;};
    const Row rows[]={{"cd_nhw_south_20166.app_xml",0},{"cd_nhw_north_20026.app_xml",1},{"cd_nhw_south_20167.app_xml",1},{"cd_nhw_south_20165.app_xml",2},{"cd_nhw_south_20168.app_xml",3},{"cd_nhw_south_20169.app_xml",4},{"cd_m0001_00_phw_north_44001.app_xml",5}};
    const std::string value=path;for(const auto& row:rows){const auto n=strlen(row.suffix);if(value.size()>=n&&value.compare(value.size()-n,n,row.suffix)==0)return row.witch;}return -1;
}
intptr_t merge(uintptr_t node,uintptr_t input,uintptr_t output) {
    const auto previous=currentWitch;const auto previousNode=currentNode;currentWitch=classify(node);currentNode=node;
    if(currentWitch>=0)++assemblyGeneration[currentWitch];
    intptr_t result=0;
    __try {result=originalMerge(node,input,output);}
    __finally {currentWitch=previous;currentNode=previousNode;}
    return result;
}
intptr_t copy(uintptr_t destination,uintptr_t source) {
    if(currentWitch>=0){
        char name[192]{};
        if(textGuard(pointerGuard(source),name,sizeof(name))){
            const auto key=std::to_string(currentWitch)+":"+name;
            std::lock_guard<std::mutex> guard(mutex);
            if(observedParts.size()<128&&observedParts.insert(key).second)LOG("Wardrobe observed witch=%d node=%p prefab=%s wrapper=%p.",currentWitch,reinterpret_cast<void*>(currentNode),name,reinterpret_cast<void*>(pointerGuard(source)));
        }
    }
    return originalCopy(destination,source);
}
bool bytesGuard(void* address,const unsigned char* bytes,size_t size){__try{return memcmp(address,bytes,size)==0;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
void registry() {
    const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));const auto loader=pointerGuard(base+gameLayout().loaderGlobal);if(!loader)return;
    const auto table=loader+0x50;const auto count=wordGuard(table+4),capacity=wordGuard(table+8);const auto entries=pointerGuard(table+0x18);
    if(!entries||count>capacity||count>100000)return;
    unsigned printed=0;
    for(uint32_t i=0;i<count&&printed<24;++i){const auto row=pointerGuard(entries+i*8),wrapper=pointerGuard(row+0x08);char name[192]{};
        if(textGuard(wrapper,name,sizeof(name))&&(strstr(name,"0191")||strstr(name,"uw_00_0001")||strstr(name,"uw_0001"))){LOG("Wardrobe registry prefab=%s wrapper=%p.",name,reinterpret_cast<void*>(wrapper));++printed;}}
}
bool rebuildGuard(uintptr_t controller,uintptr_t appearance) {
    __try {
        if(!controller||!appearance||pointerGuard(controller+0x138)!=appearance)return false;
        const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        if(pointerGuard(controller)!=base+gameLayout().controller||pointerGuard(appearance)!=base+gameLayout().appearance)return false;
        reinterpret_cast<void(*)(void*,void*)>(base+gameLayout().rebuildAppearance)(reinterpret_cast<void*>(controller),reinterpret_cast<void*>(appearance));return true;
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
void refreshFrame() noexcept {
    tickWardrobeInteraction();
    static uint64_t lastTick=0;const auto tickNow=GetTickCount64();
    if(tickNow-lastTick>=150){lastTick=tickNow;try{
        tickNativeWardrobePipeline();
        initializeWardrobeInteraction();
        const auto meters=Runtime::get().outfitRangeMeters.load();
        const auto preview=wardrobePreviewActor();
        updatedThisTick.clear();
        Runtime::get().wardrobeTickAt=tickNow;
        const bool updatedInRange=meters>0&&outfitRangeAvailable()&&updateWardrobeInRange(tickNow,meters,preview);
        if(preview)updateWardrobeActor(preview,tickNow);
        static int reportedRange=-1;
        if(updatedInRange&&reportedRange!=meters){
            reportedRange=meters;
            LOG("Wardrobe is checking loaded actors within %d m of the player.",meters);
        }
        if(!updatedInRange){
            if(meters==0&&reportedRange!=0){
                reportedRange=0;
                LOG("Wardrobe is using game-driven actor updates.");
            }
            const auto instances=observedActorRefs();
            for(const auto& row:instances)if(row.first!=preview&&wardrobeActorRecentlySeen(tickNow,row.second.seen))
                updateWardrobeActor(row.first,row.second.seen,row.second.witch);
        }
        updateWardrobeTargets(tickNow,preview);
        // Loading screens and menus stop the scan for a moment, so only a lasting stop is reported.
        static uint64_t scanStoppedAt=0;
        static bool reportedStop=false;
        if(updatedInRange||!meters||!outfitRangeAvailable()||!Runtime::get().wardrobeScanAt.load()){
            if(reportedStop&&updatedInRange)LOG("Wardrobe is checking loaded actors again.");
            scanStoppedAt=0;reportedStop=false;
        }else if(!scanStoppedAt)scanStoppedAt=tickNow;
        else if(!reportedStop&&tickNow-scanStoppedAt>=30000){
            reportedStop=true;
            LOG("Wardrobe's loaded-actor scan has stopped: %s. Using the game's own actor updates.",scanIssue?scanIssue:"unknown reason");
        }
    }catch(...){LOG_ERR("Wardrobe update could not finish.");}}
    if(!refreshMask.load(std::memory_order_relaxed))return;
    const auto requested=refreshMask.exchange(0);if(!requested)return;
    try {
        const auto now=GetTickCount64();
        const auto candidates=observedActorRefs();
        unsigned attempted=0,done=0,assembled=0;
        for(const auto& row:candidates){const auto actor=row.first;const auto& ref=row.second;
            if(ref.witch<0||ref.witch>5||!(requested&(1u<<ref.witch))||!wardrobeActorRecentlySeen(now,ref.seen))continue;
            ActorIdentity identity;
            if(!readWardrobeIdentity(reinterpret_cast<void*>(actor),identity)||identity.witch!=ref.witch)continue;
            const auto components=pointerGuard(actor+0x68),control=pointerGuard(components+0x40);
            const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
            if(pointerGuard(actor)!=base+gameLayout().actor||pointerGuard(control)!=base+gameLayout().control)continue;
            if(control!=ref.control||pointerGuard(control+8)!=actor||pointerGuard(pointerGuard(control+0xb8)+0x20)!=ref.controller||pointerGuard(ref.controller+0x138)!=ref.appearance)continue;
            const auto before=assemblyGeneration[ref.witch].load();
            ++attempted;const auto success=rebuildGuard(ref.controller,ref.appearance);if(success)++done;
            const bool rebuilt=assemblyGeneration[ref.witch].load()!=before;if(rebuilt)++assembled;
            LOG("Wardrobe refresh call witch=%d actor=%p controller=%p thread=%u call_completed=%d assembly_observed=%d. Shared appearance data was not changed.",ref.witch,reinterpret_cast<void*>(actor),reinterpret_cast<void*>(ref.controller),GetCurrentThreadId(),success,rebuilt);
        }
        {std::lock_guard<std::mutex> guard(mutex);refreshStatus=done==attempted&&done?(assembled?"Refresh call completed; outfit assembly observed.":"Refresh call completed; no outfit assembly requested."):attempted?"A refresh call failed. Check the log before retrying.":"No recently visible selected witch was available.";}
    }catch(...){std::lock_guard<std::mutex> guard(mutex);refreshStatus="Outfit refresh could not finish.";}
}
}
bool initializeWardrobeObservation(std::string& error) {
    auto* game=reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
    const auto spouse=GetModuleHandleW(L"SpouseOverhaul.asi"),creator=GetModuleHandleW(L"CharacterCreator.asi");
    std::string warnings;
    // This is tried every two seconds until the hooks are in; each plugin is read and logged once.
    static std::map<HMODULE,std::string> digests;
    for(const auto mod:{spouse,creator})if(mod){
        const auto [known,first]=digests.try_emplace(mod);
        if(first){wchar_t path[32768]{};GetModuleFileNameW(mod,path,32768);known->second=sha256(path);}
        const auto warning=appearance::versionWarning(mod==spouse?"Spouse Overhaul":"Character Creator",known->second);
        if(warning.empty())continue;
        if(!warnings.empty())warnings+='\n';
        warnings+=warning;
        if(first)LOG("%s: this version isn't on Hex Appeal's tested list. Checking outfits with it. SHA256=%s",
            mod==spouse?"Spouse Overhaul":"Character Creator",known->second.c_str());
    }
    {std::lock_guard<std::mutex> guard(mutex);appearanceWarning=warnings;}
    if(!initializeFrameDispatch(refreshFrame,error)){error="Outfit frame dispatch unavailable: "+error;return false;}
    if(!initializeNativeWardrobe(error))return false;
    const auto ini=Runtime::get().iniFile();
    if(!GetPrivateProfileIntW(L"Development",L"TraceWardrobeAssembly",0,ini.c_str()))return true;
    const auto skipDiagnostics=[](const char* reason){LOG("Outfit refresh diagnostics skipped: %s. Native Wardrobe remains available.",reason);return true;};
    if(!gameLayout().appearance)return skipDiagnostics("no checked appearance type");
    static const unsigned char mergeBytes[]={0x48,0x89,0x54,0x24,0x10,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57};
    static const unsigned char copyBytes[]={0x48,0x89,0x5c,0x24,0x18,0x48,0x89,0x6c,0x24,0x20,0x48,0x89,0x4c,0x24,0x08};
    auto* mergeTarget=game+gameLayout().mergeAppearance;auto* copyTarget=game+gameLayout().copyPart;
    if(!bytesGuard(mergeTarget,mergeBytes,sizeof(mergeBytes))||!bytesGuard(copyTarget,copyBytes,sizeof(copyBytes)))return skipDiagnostics("appearance assembly signatures differ");
    if(MH_CreateHook(mergeTarget,reinterpret_cast<void*>(&merge),reinterpret_cast<void**>(&originalMerge))!=MH_OK)return skipDiagnostics("appearance observer unavailable");
    if(MH_CreateHook(copyTarget,reinterpret_cast<void*>(&copy),reinterpret_cast<void**>(&originalCopy))!=MH_OK){MH_RemoveHook(mergeTarget);return skipDiagnostics("part observer unavailable");}
    if(MH_QueueEnableHook(mergeTarget)!=MH_OK||MH_QueueEnableHook(copyTarget)!=MH_OK||MH_ApplyQueued()!=MH_OK){MH_DisableHook(mergeTarget);MH_DisableHook(copyTarget);MH_RemoveHook(mergeTarget);MH_RemoveHook(copyTarget);return skipDiagnostics("appearance observer could not start");}
    registry();LOG("Wardrobe observation installed. Outfit writes use a separate development gate; source records are not modified.");
    static const unsigned char rebuildBytes[]={0x48,0x89,0x5c,0x24,0x10,0x55,0x56,0x57,0x48,0x8b,0xec,0x48,0x81,0xec,0x80,0x00,0x00,0x00};
    if(!bytesGuard(game+gameLayout().rebuildAppearance,rebuildBytes,sizeof(rebuildBytes)))return skipDiagnostics("outfit rebuild entry differs");
    refreshReady=true;{std::lock_guard<std::mutex> guard(mutex);refreshStatus="Read-only assembly observation and checked game-thread refresh are ready.";}
    return true;
}
bool outfitRangeAvailable(){
    const auto* layout=loadedGameLayout();
    return layout&&layout->actorManagerGlobal;
}
void trackWardrobeTarget(uintptr_t actor,int target) noexcept{
    if(!actor||target<0)return;
    try{
        const auto now=GetTickCount64();
        {
            const std::lock_guard<std::mutex> guard(targetMutex);
            auto slot=std::find_if(wardrobeTargets.begin(),wardrobeTargets.end(),[&](const auto& entry){return entry.actor==actor;});
            if(slot==wardrobeTargets.end())slot=std::min_element(wardrobeTargets.begin(),wardrobeTargets.end(),
                [](const auto& a,const auto& b){return a.confirmed<b.confirmed;});
            *slot={actor,target,now};
        }
        const auto& runtime=Runtime::get();
        const auto age=[&](uint64_t at){return at&&now>=at?double(now-at)/1000.0:-1.0;};
        LOG("[HA] Wardrobe target %d: game-thread updates %.1f s ago, loaded-actor scan %.1f s ago (%u actors).",target,
            age(runtime.wardrobeTickAt.load()),age(runtime.wardrobeScanAt.load()),runtime.wardrobeScanActors.load());
    }catch(...){}
}
void noteRenderedWardrobeActor(uintptr_t actor,int target) noexcept{
    if(!actor||target<0)return;
    try{
        struct Sample {uintptr_t actor=0;uint64_t at=0;};
        static thread_local std::array<Sample,64> samples{};
        auto& sample=samples[(actor>>4)%samples.size()];
        const auto now=GetTickCount64();
        if(sample.actor==actor&&now-sample.at<200)return;
        sample={actor,now};
        std::unique_lock<std::mutex> guard(mutex,std::try_to_lock);
        if(!guard)return;
        auto& ref=actorRefs[actor];
        if(ref.witch!=target)ref=ActorRef{};
        ref.witch=target;ref.seen=now;
        static uint64_t prunedAt=0;
        if(now-prunedAt>=5000){
            prunedAt=now;
            for(auto i=actorRefs.begin();i!=actorRefs.end();)if(now-i->second.seen>10000)i=actorRefs.erase(i);else++i;
        }
    }catch(...){}
}
static void observeWardrobeActor(void* actor) noexcept;
void startWardrobeRuntime(){
    if(!GetPrivateProfileIntW(L"Development",L"ObserveWardrobe",1,Runtime::get().iniFile().c_str())){
        for(const auto feature:{Feature::Wardrobe,Feature::Underwear})
            Runtime::get().reportCompatibility(feature,CompatibilityState::Blocked,"HexAppeal.ini has [Development] ObserveWardrobe=0.");
        return;
    }
    const auto worker=[](LPVOID) -> DWORD {
        waitForGameLayout();  // on a build missing from the table, until signature lookup finishes
        bool wardrobeReady=false,underwearReady=false;
        do{
            std::string issue;
            if(!underwearReady)underwearReady=initializeUnderwear(observeWardrobeActor,issue);
            if(!wardrobeReady){
                wardrobeReady=initializeWardrobeObservation(issue);
                if(!wardrobeReady){
                    noteOutfitFailure();
                    const auto unsupported=gameFeatureIssue();
                    Runtime::get().reportCompatibility(Feature::Wardrobe,unsupported.empty()?CompatibilityState::Waiting:CompatibilityState::Blocked,
                        unsupported.empty()?issue:unsupported+" ("+issue+")");
                }
            }
            if(underwearReady&&wardrobeReady)return 0;
            Sleep(2000);
        }while(loadedGameLayout());
        return 0;
    };
    if(const auto thread=CreateThread(nullptr,0,worker,nullptr,0,nullptr))CloseHandle(thread);
    else reportWardrobeUnavailable("Windows could not start the native Wardrobe worker.");
}
// Runs during the loaded-actor scan too, so characters missing from that list are still recorded.
static void observeWardrobeActor(void* actor) noexcept {
    if(!loadedGameLayout())return;
    try{
    ActorIdentity identity;
    if(!readWardrobeIdentity(actor,identity))return;
    const auto address=reinterpret_cast<uintptr_t>(actor);
    std::unique_lock<std::mutex> guard(mutex,std::try_to_lock);
    if(!guard)return;
    const auto components=pointerGuard(address+0x68),control=pointerGuard(components+0x40);
    if(!control||pointerGuard(control+8)!=address)return;
    const auto holder=pointerGuard(control+0xb8),customization=pointerGuard(holder+0x20);
    auto& ref=actorRefs[address];const auto now=GetTickCount64();
    ref.witch=identity.witch;ref.control=control;ref.controller=customization;ref.appearance=customization?pointerGuard(customization+0x138):0;ref.seen=now;
    if(!ref.snapshotAt||now-ref.snapshotAt>=500){
        const auto* addon=characterAddon(identity.witch);
        WardrobeSnapshot snapshot;const bool captured=captureWardrobeSnapshot(address,identity.witch,
            reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)),snapshot,addon?addon->appearance.c_str():nullptr);
        const bool changed=captured&&(!ref.snapshotValid||ref.node!=snapshot.node||ref.defaultGarment!=snapshot.defaultGarment||ref.customGarment!=snapshot.customGarment);
        ref.snapshotAt=now;ref.snapshotValid=captured;
        if(captured){ref.node=snapshot.node;ref.defaultGarment=snapshot.defaultGarment;ref.customGarment=snapshot.customGarment;
            if(changed)LOG("Wardrobe instance witch=%d actor=%p node=%p claims=%u ready=%u default=%d custom=%d. Read-only ownership verified.",identity.witch,actor,reinterpret_cast<void*>(snapshot.node),snapshot.claimCount,snapshot.readyCount,snapshot.defaultGarment,snapshot.customGarment);
        }
    }
    for(auto i=actorRefs.begin();i!=actorRefs.end();)if(now-i->second.seen>10000)i=actorRefs.erase(i);else++i;
    if(observedActors.size()>=32||observedActors.count(address))return;
    observedActors.insert(address);
    LOG("Wardrobe actor witch=%d actor=%p control=%p customization=%p appearance_table=%p renderer=%p.",identity.witch,actor,reinterpret_cast<void*>(control),reinterpret_cast<void*>(customization),reinterpret_cast<void*>(pointerGuard(customization+0x138)),reinterpret_cast<void*>(pointerGuard(control+0x130)));
    }catch(...){LOG_ERR("Wardrobe could not record an active game renderer.");}
}
LiveCheck loadedOutfitCheck(){
    auto& runtime=Runtime::get();
    return outfitCheck(runtime.featureCompatibility(Feature::Wardrobe).state,runtime.featureCompatibility(Feature::Underwear).state,outfitFunctionsFailing());
}
WardrobeProbeStatus wardrobeProbeStatus(){
    // An unlisted Spouse Overhaul or Character Creator needs a warning only when the outfit or underwear checks fail with it.
    const bool failed=loadedOutfitCheck()==LiveCheck::Failed;
    std::lock_guard<std::mutex> guard(mutex);
    return {refreshReady.load(),refreshMask.load()!=0,refreshStatus,failed?appearanceWarning:std::string{}};
}
bool requestWardrobeRefresh(int target,std::string& error){
    if(!refreshReady||target< -1||target>5){error="Outfit refresh is unavailable.";return false;}
    refreshMask.fetch_or(target<0?63u:1u<<target);return true;
}
}
