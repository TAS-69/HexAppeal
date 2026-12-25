#pragma once
#include "hooks/dx12/creation_chain.h"
#include "creator_versions.h"
#include <cstdio>
#include <cwchar>
#include <string>
#include <string_view>
#include <utility>

extern "C" {
extern void* HexWardrobeApplyContinuation;
extern uint32_t HexWardrobeApplyReplay,HexWardrobeApplyFrame;
}
namespace hex::appearance {
inline std::string versionWarning(const char* name,const std::string& digest){
    const std::string mod=name;
    const bool verified=(mod=="Character Creator"&&verifiedCreatorVersion(digest))||
        (mod=="Spouse Overhaul"&&verifiedSpouseVersion(digest));
    if(verified)return {};
    return "This version of "+mod+" has not been verified. Functionality is not guaranteed. Outfit hooks are checked separately.";
}
inline HMODULE jumpImage(void* address){
    const auto observed=creation::Observe(address,nullptr);
    if(observed.state!=creation::EntryState::Other||observed.destination==address)return nullptr;
    MEMORY_BASIC_INFORMATION memory{};
    if(!VirtualQuery(observed.destination,&memory,sizeof memory)||memory.State!=MEM_COMMIT||memory.Type!=MEM_IMAGE||
        (memory.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return nullptr;
    const auto protection=memory.Protect&0xff;
    if(protection!=PAGE_EXECUTE&&protection!=PAGE_EXECUTE_READ&&protection!=PAGE_EXECUTE_READWRITE&&protection!=PAGE_EXECUTE_WRITECOPY)return nullptr;
    return static_cast<HMODULE>(memory.AllocationBase);
}
inline std::string hookOwnerName(void* address){
    const auto owner=jumpImage(address);
    if(!owner||owner==GetModuleHandleW(nullptr))return {};
    wchar_t path[32768]{};
    const auto size=GetModuleFileNameW(owner,path,_countof(path));
    if(!size||size>=_countof(path))return {};
    const auto slash=std::wcsrchr(path,L'\\');
    const auto* file=slash?slash+1:path;
    const std::pair<const wchar_t*,const char*> names[]={
        {L"HeroineOfPywel.asi","Heroine of Pywel"},
        {L"CharacterCreator.asi","Character Creator"},
        {L"SpouseOverhaul.asi","Spouse Overhaul"},
        {L"CrimsonDesertLiveTransmog.asi","Live Transmog"},
        {L"PywelWardrobe.asi","Pywel Wardrobe"},
        {L"FAPS.asi","Framework for Animation and Posing Systems"},
        {L"BodyPhysics.asi","Two Reasons Body Physics"},
        {L"InstantSurgery.asi","Instant Surgery"},
        {L"DmmRuntime.asi","Definitive Mod Manager"}
    };
    for(const auto& [asi,title]:names)
        if(_wcsicmp(asi,file)==0)return std::string(title)+" ("+std::string(asi,asi+std::wcslen(asi))+")";
    char utf8[1024]{};
    if(!WideCharToMultiByte(CP_UTF8,0,file,-1,utf8,sizeof utf8,nullptr,nullptr))return {};
    return utf8;
}
inline std::string entryIssue(void* address,std::string_view operation){
    std::string detail(operation);
    const auto observed=creation::Observe(address,nullptr,true);
    switch(observed.state){
        case creation::EntryState::Unreadable: detail+=" has an unreadable or non-executable entry.";break;
        case creation::EntryState::Cycle: detail+=" has a circular hook chain.";break;
        case creation::EntryState::HopLimit: detail+=" has more redirects than the hook check can follow.";break;
        default: detail+=" failed the live instruction check.";break;
    }
    const auto owner=hookOwnerName(address);
    if(!owner.empty())detail+=" The entry currently routes into "+owner+".";
    else if(observed.destination!=address)detail+=" The hook owner could not be identified.";
    return detail;
}
inline bool knownJump(void* address,HMODULE first,HMODULE second){
    if(!first&&!second)return false;
    const auto owner=jumpImage(address);
    return owner&&(owner==first||owner==second);
}
inline bool knownJumpTo(void* address,const wchar_t* module){
    const auto owner=jumpImage(address);
    if(!owner)return false;
    if(owner==GetModuleHandleW(module))return true;
    wchar_t filename[32768]{};
    const auto size=GetModuleFileNameW(owner,filename,_countof(filename));
    if(!size||size>=_countof(filename))return false;
    const auto leaf=std::wcsrchr(filename,L'\\');
    return _wcsicmp(leaf?leaf+1:filename,module)==0;
}
template<size_t N>
bool checkedEntry(void* address,const unsigned char (&expected)[N],HMODULE first=nullptr,HMODULE second=nullptr){
    unsigned char actual[N]{};
    if(creation::Read(address,actual,N)&&std::memcmp(actual,expected,N)==0)return true;
    return (first||second)&&knownJump(address,first,second);
}
enum class GameEntry { Unavailable, Stock, Detoured };

// The start of the game's outfit application function, up to its stack check call at +44. These instructions do the same
// wherever they run, so HexWardrobeApplyStock runs the ones a hook on the entry covers and joins the game's code after
// them, at +15, +20, +31, +39 or +44. It runs the seven register saves (+20 to +31) together.
inline constexpr size_t applyPrologueSize=44;
inline constexpr size_t applyInstructions[]={0,5,10,15,20,21,22,23,25,27,29,31,39,applyPrologueSize,applyPrologueSize+1};
struct ApplyPrologue{
    uint32_t frame;
    unsigned char bytes[applyPrologueSize+1]={0x48,0x89,0x5c,0x24,0x10,0x44,0x88,0x4c,0x24,0x20,0x4c,0x89,0x44,0x24,0x18,
        0x48,0x89,0x4c,0x24,0x08,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,
        0x48,0x8d,0xac,0x24,0,0,0,0,0xb8,0,0,0,0,0xe8};
    explicit ApplyPrologue(bool expanded):frame(expanded?0x1e70:0x1c70){
        const int32_t local=0x100-static_cast<int32_t>(frame);
        std::memcpy(bytes+35,&local,sizeof local);std::memcpy(bytes+40,&frame,sizeof frame);
    }
};
// Whether the eight bytes found at an address are the game's code from +44 on: the call to its stack check (__chkstk),
// then sub rsp,rax.
inline bool stockStackCheck(const unsigned char* found,const unsigned char* address){
    constexpr unsigned char stackCheck[]={0x48,0x83,0xec,0x10,0x4c,0x89,0x14,0x24,0x4c,0x89,0x5c,0x24,0x08,0x4d,0x33,0xdb};
    if(found[0]!=0xe8||found[5]!=0x48||found[6]!=0x2b||found[7]!=0xe0)return false;
    int32_t distance;unsigned char code[sizeof stackCheck];
    std::memcpy(&distance,found+1,sizeof distance);
    const auto* target=address+5+distance;
    return creation::ExecutableAddress(target)&&creation::Read(target,code,sizeof code)&&std::memcmp(code,stackCheck,sizeof code)==0;
}
struct ApplyEntry{
    size_t resume=0;    // where to join the game's code; 0 when the function can't be used
    std::string found;  // what differs from the game's own code; empty when nothing does
    std::string bytes;  // the code found there, when something differs
    std::string blocker;  // why the function can't be used, for the player
};
// The function's address and frame belong to the game's exe, so a difference here is another mod's work. Hooks on the
// entry are passed over: the game's code is joined at +15, or after a hook that began earlier and covers more. A hook that
// begins there or later runs as it does when the game calls the function, whatever its form.
// An address inside a hook can look like the game's code: six of its bytes can be anything, and a distance in another
// hook right before it adds four. So a joining point needs at least ten bytes of the game's code next to it, or eight at
// +44; otherwise the next one is tried. One or two hooks of the usual forms can't imitate those where they begin, and
// three on top of each other only when ten bytes match by chance.
inline ApplyEntry inspectApplyEntry(unsigned char* entry,const ApplyPrologue& stock){
    ApplyEntry result;
    unsigned char actual[applyPrologueSize+8]{};
    if(!creation::ExecutableAddress(entry)||!creation::Read(entry,actual,sizeof actual)){
        result.found=result.blocker="can't be read or run at the moment";
        return result;
    }
    bool previous=false;
    for(size_t i=0;i+1<_countof(applyInstructions);++i){
        const auto from=applyInstructions[i],to=applyInstructions[i+1];
        const bool changed=std::memcmp(actual+from,stock.bytes+from,to-from)!=0;
        if(changed){
            const auto target=creation::Observe(entry+from,nullptr,true);
            const bool jump=target.state==creation::EntryState::Other&&target.destination!=entry+from;
            const auto owner=hookOwnerName(entry+from);
            if(!previous||(jump&&actual[from]!=0xeb))result.found+=(result.found.empty()?"+":", +")+std::to_string(from)+
                (!jump?" changed":owner.empty()?" jumps to code no mod file owns":" jumps to "+owner);
        }
        previous=changed;
    }
    const auto stockCode=[&](size_t from,size_t to){return std::memcmp(actual+from,stock.bytes+from,to-from)==0;};
    const size_t resume=stockCode(5,15)||stockCode(10,20)||stockCode(15,31)?15:stockCode(20,31)?20:
        stockCode(31,applyPrologueSize)?31:!stockStackCheck(actual+applyPrologueSize,entry+applyPrologueSize)?0:
        stockCode(39,applyPrologueSize)?39:applyPrologueSize;
    if(!result.found.empty())for(const auto value:actual){
        char text[8];
        std::snprintf(text,sizeof text,result.bytes.empty()?"%02x":" %02x",value);
        result.bytes+=text;
    }
    if(!resume)result.blocker="is covered by another mod's hook further than Hex Appeal can continue after";
    else if(!creation::ExecutableAddress(entry+resume))result.blocker="can't be read or run at the moment";
    else result.resume=resume;
    return result;
}
// Tells HexWardrobeApplyStock where to join the game's code, or that it can't.
inline void joinApplyEntry(unsigned char* entry,const ApplyPrologue& stock,const ApplyEntry& live){
    HexWardrobeApplyReplay=static_cast<uint32_t>(live.resume);
    HexWardrobeApplyFrame=stock.frame;
    HexWardrobeApplyContinuation=live.resume?entry+live.resume:nullptr;
}

template<size_t N,size_t M>
GameEntry checkedGameEntry(void* address,const unsigned char (&head)[N],size_t tailOffset,
                           const unsigned char (&tail)[M]){
    if(!creation::ExecutableAddress(address))return GameEntry::Unavailable;
    unsigned char actual[M]{};
    const auto* suffix=static_cast<const unsigned char*>(address)+tailOffset;
    if(!creation::Read(suffix,actual,M)||std::memcmp(tail,actual,M)!=0)return GameEntry::Unavailable;
    if(checkedEntry(address,head))return GameEntry::Stock;
    const auto entry=creation::Observe(address,nullptr,true);
    return entry.state==creation::EntryState::Other&&entry.destination!=address?
        GameEntry::Detoured:GameEntry::Unavailable;
}
}
