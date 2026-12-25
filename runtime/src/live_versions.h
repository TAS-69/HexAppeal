#pragma once
#include "mounted_dependencies.h"
#include "runtime.h"
#include <tuple>

namespace hex {
// What Hex Appeal has tried itself since the game started. A version that isn't on a tested list is shown as Verified once
// its own check passes, as Checking until then, and keeps its version warning only when the check fails or can't be done.
enum class LiveCheck {Pending,Passed,Failed,NotLoaded};
struct LiveChecks {
    LiveCheck instant=LiveCheck::Pending;  // Instant Surgery's shaping functions were found and passed their self-check
    LiveCheck physics=LiveCheck::Pending;  // Two Reasons Body Physics took a shape before physics
    LiveCheck creator=LiveCheck::Pending;  // the outfit and underwear checks passed with Character Creator loaded
    LiveCheck spouse=LiveCheck::Pending;   // the same with Spouse Overhaul
    LiveCheck preset=LiveCheck::Pending;   // Instant Surgery's adapter read the preset
    // By body slot. A shape was applied to the live character: Instant Surgery accepted her skeleton and changed the pose.
    uint32_t shapedBodies=0;
    uint32_t refusedBodies=0;              // Instant Surgery refused her skeleton
    bool shapedVenusAddon=false;           // a shape was applied to an add-on character with the mounted VENUS body
    bool remounted=false;                  // other bodies were mounted after the game started, so nothing here is about them
    bool operator==(const LiveChecks& other) const {
        const auto all=[](const LiveChecks& c){return std::tie(c.instant,c.physics,c.creator,c.spouse,c.preset,c.shapedBodies,c.refusedBodies,c.shapedVenusAddon,c.remounted);};
        return all(*this)==all(other);
    }
};
// elapsed: milliseconds since Hex Appeal began looking for Instant Surgery. observing: it settled for what it had by then.
inline LiveCheck surgeryCheck(bool bound,bool observing,bool loaded,bool problem,uint32_t elapsed){
    if(bound)return LiveCheck::Passed;
    if(!observing&&(elapsed<15000||(loaded&&!problem)))return LiveCheck::Pending;
    return loaded?LiveCheck::Failed:LiveCheck::NotLoaded;
}
// failing: the outfit functions have been unusable for a while. Wardrobe itself keeps waiting then, as another mod may let go.
inline LiveCheck outfitCheck(CompatibilityState wardrobe,CompatibilityState underwear,bool failing){
    if(failing||wardrobe==CompatibilityState::Blocked||underwear==CompatibilityState::Blocked)return LiveCheck::Failed;
    return wardrobe==CompatibilityState::Ready&&underwear==CompatibilityState::Ready?LiveCheck::Passed:LiveCheck::Pending;
}
// Body results belong to the files that were mounted when the game started: it doesn't load others until the next launch.
// No list at first can also mean that it wasn't found or read yet. When one turns up, writtenLater decides: a list written
// before the game started was there all along. A list that can't be read later changes nothing.
inline void keepBodyResults(LiveChecks& live,std::string& atStart,const std::string& mounted,bool writtenLater){
    if(atStart.empty()||(atStart=="none"&&!writtenLater))atStart=mounted.empty()?"none":mounted;
    if(atStart==mounted||mounted.empty())return;
    live.shapedBodies=live.refusedBodies=0;live.shapedVenusAddon=false;live.remounted=true;
}
// Takes one notice out of a list of them separated by empty lines.
inline void dropNotice(std::string& notices,const std::string& notice){
    const auto at=notice.empty()?std::string::npos:notices.find(notice);
    if(at==std::string::npos)return;
    notices.erase(at,notice.size());
    if(notices.compare(at,2,"\n\n")==0)notices.erase(at,2);
    else if(at>=2&&notices.compare(at-2,2,"\n\n")==0)notices.erase(at-2,2);
}
inline void settleVersion(DependencyFile& file,LiveCheck check,const char* passed,const char* pending){
    if(!file.valid||file.verified||check==LiveCheck::Failed)return;
    file.verified=file.liveChecked=check==LiveCheck::Passed;
    file.checking=!file.verified;file.loaded=check!=LiveCheck::NotLoaded;
    const auto text=check==LiveCheck::NotLoaded?std::string("Not checked: this version is installed, but the game hasn't loaded it."):
        std::string(file.verified?"Verified by Hex Appeal's own checks: ":"Checking this version: ")+(file.verified?passed:pending);
    // Anything after the version warning, such as how the preset is used, stays.
    static const std::string last="You can still use these controls.";
    const auto start=file.detail.find("This version of "),end=file.detail.find(last);
    if(start==std::string::npos||end==std::string::npos||end<start)file.detail=text;
    else file.detail.replace(start,end+last.size()-start,text);
}
inline void applyLiveChecks(DependencyStatus& status,const LiveChecks& live){
    // The preset, the bodies and the physics handoff are all tried through Instant Surgery.
    const bool untestable=live.instant==LiveCheck::Failed||live.instant==LiveCheck::NotLoaded;
    const auto throughSurgery=[&](LiveCheck check){return check==LiveCheck::Pending&&untestable?LiveCheck::Failed:check;};
    settleVersion(status.instant,live.instant,"Instant Surgery's shaping functions work in this version.",
        "Hex Appeal tries Instant Surgery's shaping functions once it has started.");
    settleVersion(status.physics,throughSurgery(live.physics),"it takes Hex Appeal's shapes before physics.",
        "Hex Appeal checks this once Two Reasons Body Physics simulates a character with a shape.");
    settleVersion(status.creator,live.creator,"outfits and underwear work with this version loaded.",
        "Hex Appeal checks outfits and underwear with it once you're in the world.");
    settleVersion(status.spouse,live.spouse,"outfits and underwear work with this version loaded.",
        "Hex Appeal checks outfits and underwear with it once you're in the world.");
    settleVersion(status.hex,throughSurgery(live.preset),"Instant Surgery's adapter read this preset.",
        "Hex Appeal reads this preset once Instant Surgery has started.");
    const auto bodyCheck=[&](uint32_t slots,bool addon=false){
        return (live.shapedBodies&slots)||addon?LiveCheck::Passed:live.refusedBodies&slots?LiveCheck::Failed:throughSurgery(LiveCheck::Pending);
    };
    status.bodiesRemounted=live.remounted;
    const char* waiting=live.remounted?"it was mounted while the game was running. Restart the game, and Hex Appeal checks it when a character that uses it takes a shape.":
        "Hex Appeal checks this body when a character that uses it takes a shape.";
    if(status.bodyMode!=BodyMode::Vanilla){
        const auto body=bodyCheck(status.venusBodySlots,live.shapedVenusAddon);
        // A body file picked by hand may not be the one the game draws.
        if(status.venusMounted)settleVersion(status.venus,body,"a character with this body took a shape. How skin and outfits fit on it isn't checked.",waiting);
        const auto notice=unverifiedDependency("Venus Body for Damiane");
        // Dropped only where something else says how far the check is: the row above, or the witches who draw this body.
        if(body!=LiveCheck::Failed&&(body==LiveCheck::Passed||status.venus.checking||status.venusBodySlots)&&status.bodyWarning.find(notice)!=std::string::npos){
            dropNotice(status.bodyWarning,notice);
            // With no row of its own to say so, the mounted body is listed with the witches who draw it.
            if(body!=LiveCheck::Passed&&!status.venus.checking)
                for(size_t slot=0;slot<bodySlotCount;++slot)if(status.venusBodySlots&(1u<<slot))status.checkingBodyWitches|=1u<<slotWitch(slot);
        }
    }
    // Every file this list names was found and read.
    if(status.bodyVerified)dropNotice(status.bodyWarning,unverifiedDependency("DMM's active file-list format"));
    for(size_t slot=0;slot<bodySlotCount;++slot){
        auto& warning=status.slotBodyWarnings[slot];
        const auto check=warning.empty()?LiveCheck::Failed:bodyCheck(1u<<slot);
        if(check==LiveCheck::Failed)continue;
        warning.clear();
        if(check!=LiveCheck::Passed)status.checkingBodyWitches|=1u<<slotWitch(slot);
    }
    status.gatherBodyWarnings();
    if(status.bodyVerified&&status.bodyDetail.find("has not been verified")!=std::string::npos)
        status.bodyDetail=!status.bodyWarning.empty()?status.bodyWarning:
            status.venus.liveChecked||status.venus.checking?status.venus.detail:"All seven witch body routes were found and read.";
}
}
