#include "game_signatures.h"
#include "core/log.h"
#include <Windows.h>
#include <array>
#include <atomic>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <sstream>
#include <vector>

namespace hex {
namespace {
enum class Method{Code,Reference,Rtti,Optional,Slot};
enum class Expect{Code,ReadOnly,Writable};
struct Signature{
    const char* field;Method method;Expect expect;bool call;const char* pattern;
    int offset,disp,end;const char* rtti;uintptr_t sourceRva;
    int slot=0;                 // Method::Slot: byte offset of the function in the RTTI class's vtable
    const char* calls=nullptr;  // a call site: the field whose function the call before it must target
};
constexpr Signature signatures[]={
#include "game_signatures_table.inc"
};
constexpr uint32_t sourceStamp=0x6afdc0cf;  // the build the table was generated from

// 2.06 changes the appearance record ABI as well as the signatures below. A
// build uses them when its appearance record code matches every 2.06
// signature in recordCode; on the checked Steam 2.06 executable each one must
// also land on its checked address. Another link of the same code, such as a
// different store's executable, is recognised by its code and runs with the
// unverified game warning.
constexpr Signature expandedRecordSignatures[]={
    {"mergeAppearance",Method::Code,Expect::Code,false,"48 89 54 24 10 55 53 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 38 E2 FF FF B8 C8 1E 00 00",0,0,0,nullptr,0x30e2040},
    {"copyPart",Method::Code,Expect::Code,false,"48 89 5C 24 18 48 89 4C 24 08 55 56 57 41 56 41 57 48 83 EC 20 4C 8B F2 48 8B F1 45 33 FF 4C 89 39 48 8B 02",0,0,0,nullptr,0x578600},
    {"destroyRecord",Method::Code,Expect::Code,false,"48 89 5C 24 18 48 89 4C 24 08 57 48 83 EC 20 48 8B F9 48 83 C1 68 48 89 4C 24 38 48 8D 15",0,0,0,nullptr,0x567060},
    {"copyRecord",Method::Code,Expect::Code,false,"48 89 5C 24 18 48 89 4C 24 08 55 56 57 41 56 41 57 48 83 EC 20 4C 8B F2 48 8B F1 33 ED 48 89 29 48 8B 0A",0,0,0,nullptr,0x57a1c0},
    {"applyAppearance",Method::Code,Expect::Code,false,"48 89 5C 24 10 44 88 4C 24 20 4C 89 44 24 18 48 89 4C 24 08 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 90 E2 FF FF B8 70 1E 00 00",0,0,0,nullptr,0x30d9510},
    {"appearance",Method::Rtti,Expect::ReadOnly,false,nullptr,0,0,0,".?AVAppearanceTableData@pa@@",0},
    {"emptyWrapper",Method::Reference,Expect::Writable,false,"48 89 0E 4C 8D 3D ?? ?? ?? ?? 49 3B CF 74 0B 8B 41 10 85 C0 78 04 F0 FF 41 10",0,6,10,nullptr,0x70d4348},
    {"characterInfo",Method::Reference,Expect::Writable,false,"BE FF FF FF FF 45 8B 4E 04 4C 8B 15 ?? ?? ?? ?? 41 83 7A 4C 00 74 4A 41 8B 4A 48 85 C9 74 42 33 D2",0,12,16,nullptr,0x73f2178},
    {"ia_build",Method::Code,Expect::Code,false,"48 89 5C 24 08 48 89 74 24 10 48 89 7C 24 20 44 88 44 24 18 55 41 54 41 55 41 56 41 57 48 8D 6C 24 C9 48 81 EC E0 00 00 00",0,0,0,nullptr,0x2430620},
    {"ia_records",Method::Reference,Expect::Writable,false,"C6 45 17 00 EB 72 8B 0B 4C 8B 15 ?? ?? ?? ?? 41 83 7A 4C 00 74 52 45 8B 42 48 45 85 C0 74 49",0,11,15,nullptr,0x73f21f0},
    {"ia_reserve",Method::Reference,Expect::Code,false,"E8 ?? ?? ?? ?? 8B 47 08 48 6B C8 38 48 03 0F 48 8B D3 E8",0,1,5,nullptr,0xb455a0},
    {"ia_emptyLabel",Method::Reference,Expect::Writable,false,"48 89 0E 4C 8D 3D ?? ?? ?? ?? 49 3B CF 74 0B 8B 41 10 85 C0 78 04 F0 FF 41 10",0,6,10,nullptr,0x70d4348},
    {"ia_focus0",Method::Code,Expect::Code,false,"E8 ?? ?? ?? ?? 90 48 8B 8D 50 06 00 00 48 8B 01 B2 01 FF 50 20 45 32 FF 48 8B 7D 80",5,0,0,nullptr,0xb3e359},
    {"ia_focus1",Method::Code,Expect::Code,false,"E8 ?? ?? ?? ?? 90 48 8B 8D B0 0E 00 00 48 8B 01 B2 01 FF 50 20 83 7D 58 00 74 33 48 8D 45 50",5,0,0,nullptr,0xc5cec9},
    {"ia_focus2",Method::Code,Expect::Code,false,"E8 ?? ?? ?? ?? 90 48 8B 8D D0 0D 00 00 48 8B 01 B2 01 FF 50 20 83 7D 88 00 74 3E 48 8D 45 80",5,0,0,nullptr,0xc52761},
};

// Game build 6b196c20 (the 2026-12-10 update) compiled these anew: each is tried, on any build but the checked one,
// where the field's own signature finds nothing. Made against that build's executable on disk.
constexpr Signature laterRequiredSignatures[]={
    // The character table, read the way the build's code reads it for an actor's record (actor + 0x68, + 0x20, + 0x30).
    // Nine places read it so; a reference is accepted when every match names the same address. 1.2.1 told them apart by
    // the first byte of the next load's displacement, which only Steam's link has (the Epic Games Store's does not).
    {"characterInfo",Method::Reference,Expect::Writable,false,"48 8B 0D ?? ?? ?? ?? 48 8B 50 68 48 8B 42 20 0F B7 50 30 E8 ?? ?? ?? ?? 48 8B 0D ?? ?? ?? ?? 48 85 C0 48 0F 45 C8",0,3,7,nullptr,0},
    // The interaction records, by their keyed lookup (the table's index moved to + 0x58).
    {"ia_records",Method::Reference,Expect::Writable,false,"48 8B 1D ?? ?? ?? ?? 83 7B 5C 00 0F 84 ?? ?? ?? ?? 44 8B 43 58 45 85 C0 0F 84 ?? ?? ?? ?? 33 D2 8B 4C 24 60 8B C1 41 F7 F0 44 8B D2 49 C1 E2 08 4C 03 53 68",0,3,7,nullptr,0},
    {"ia_focus1",Method::Code,Expect::Code,false,"E8 ?? ?? ?? ?? 90 48 8B 8D D0 0E 00 00 48 8B 01 B2 01 FF 50 20 83 7D 68 00 74 31 48 8D 45 60",5,0,0,nullptr,0},
    // The skinned mesh's class, set by its constructor at + 0x28 as before (checked in game: control + 0x130 ->
    // renderer -> table + 8 is this class, its + 0x40 the skin global, its node + 0x50 back at the table).
    {"skinned",Method::Reference,Expect::ReadOnly,false,"48 8D 05 ?? ?? ?? ?? 48 89 41 28 48 8D 59 68 48 89 5C 24 68",0,3,7,nullptr,0},
};
// Classes with no RTTI on game build 6b196c20: when theirs is not found, every other required address still has to
// be, and these are learned from the live game (learnInGame).
constexpr const char* learnableClasses[]={"actor","control","controller","appearance","actorManager","actorContainer","playerActor"};
bool learnable(const char* field){
    for(const auto* name:learnableClasses)if(std::strcmp(name,field)==0)return true;
    return false;
}

// 2.06 addresses outside the required layout. Each one that does not resolve
// leaves only its own feature waiting (game_signatures_206.inc, from gen206.py).
constexpr Signature expandedExtraSignatures[]={
#include "game_signatures_206.inc"
};
// Later builds of the same code. Tried only when the pattern above is absent, and never on the checked build.
constexpr Signature expandedAlternateSignatures[]={
    // 2.06.01: the Interact row builder's stack frame is 16 bytes smaller.
    {"menuDisplay",Method::Code,Expect::Code,false,"48 8B C4 48 89 58 08 44 89 40 18 55 56 57 41 54 41 55 41 56 41 57 48 8D 68 B8 48 81 EC 10 01 00 00 C5 F8 29 70 B8 49 8B F1 45 8B E0 4C 8B F2 4C 8B F9",0,0,0,nullptr,0},
    // 6b196c20: new frames for the row builder and the commit; the choose caller reads its rows at + 0x218; the
    // commit's display call sets a flag at another offset; the second alternative builder's caller loops over the
    // result before its r8b=4 call.
    {"menuDisplay",Method::Code,Expect::Code,false,"48 8B C4 48 89 58 08 44 89 40 18 55 56 57 41 54 41 55 41 56 41 57 48 8D 68 ?? 48 81 EC ?? ?? 00 00",0,0,0,nullptr,0},
    {"menuCommit",Method::Code,Expect::Code,false,"48 89 4C 24 08 55 53 56 57 41 54 41 55 41 56 41 57 48 8D 6C 24 ?? 48 81 EC ?? ?? 00 00 48 8B F1 C7 44 24 ?? 00 00 00 00",0,0,0,nullptr,0},
    {"chooseCaller",Method::Code,Expect::Code,false,"E8 ?? ?? ?? ?? EB 2E 48 03 C0 48 8B 97 18 02 00 00",5,0,0,nullptr,0,0,"menuChoose"},
    {"commitDisplay",Method::Code,Expect::Code,false,"48 8B CB E8 ?? ?? ?? ?? C6 83 ?? ?? 00 00 01 B2 01 48 8B CB",8,0,0,nullptr,0,0,"menuDisplay"},
    {"ia_alt2",Method::Code,Expect::Code,false,"48 8B CB E8 ?? ?? ?? ?? 90 48 8B 4C 24 30 48 8B 01 B2 01 FF 50 20 4C 8B A5 90 06 00 00",8,0,0,nullptr,0,0,"ia_build"},
};
constexpr const char* recordCode[]={"mergeAppearance","copyPart","destroyRecord","copyRecord","applyAppearance"};

const Signature& signatureFor(const Signature& stock,bool expanded){
    if(expanded)for(const auto& sig:expandedRecordSignatures)
        if(std::strcmp(stock.field,sig.field)==0)return sig;
    return stock;
}

bool readRaw(const unsigned char* from,void* to,size_t size){
    __try{std::memcpy(to,from,size);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}

struct Section{uint32_t rva=0,size=0;bool code=false,readOnly=false,writable=false;};
struct Image{
    const unsigned char* base=nullptr;
    uintptr_t imageBase=0;
    uint32_t stamp=0,size=0,checksum=0;
    std::vector<Section> sections;
    const Section* at(uint32_t rva) const{
        for(const auto& s:sections)if(rva>=s.rva&&rva-s.rva<s.size)return &s;
        return nullptr;
    }
};
bool readImage(const unsigned char* base,Image& image){
    if(!base)return false;
    IMAGE_DOS_HEADER dos{};
    if(!readRaw(base,&dos,sizeof dos)||dos.e_magic!=IMAGE_DOS_SIGNATURE||dos.e_lfanew<=0||dos.e_lfanew>0xf00)return false;
    IMAGE_NT_HEADERS64 nt{};
    if(!readRaw(base+dos.e_lfanew,&nt,sizeof nt)||nt.Signature!=IMAGE_NT_SIGNATURE||
       nt.FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64||nt.OptionalHeader.Magic!=IMAGE_NT_OPTIONAL_HDR64_MAGIC||
       nt.FileHeader.SizeOfOptionalHeader<sizeof nt.OptionalHeader)return false;
    const auto sectionCount=nt.FileHeader.NumberOfSections;
    const auto sectionOffset=static_cast<size_t>(dos.e_lfanew)+offsetof(IMAGE_NT_HEADERS64,OptionalHeader)+nt.FileHeader.SizeOfOptionalHeader;
    if(!sectionCount||sectionCount>96||sectionOffset+sectionCount*sizeof(IMAGE_SECTION_HEADER)>nt.OptionalHeader.SizeOfHeaders||
       nt.OptionalHeader.SizeOfHeaders>nt.OptionalHeader.SizeOfImage)return false;
    image.base=base;image.imageBase=nt.OptionalHeader.ImageBase;image.stamp=nt.FileHeader.TimeDateStamp;
    image.size=nt.OptionalHeader.SizeOfImage;image.checksum=nt.OptionalHeader.CheckSum;
    for(unsigned i=0;i<sectionCount;++i){
        IMAGE_SECTION_HEADER section{};
        if(!readRaw(base+sectionOffset+i*sizeof section,&section,sizeof section))return false;
        const auto c=section.Characteristics;
        Section s;s.rva=section.VirtualAddress;s.size=section.Misc.VirtualSize;
        if(s.rva>image.size||s.size>image.size-s.rva)return false;
        const bool x=(c&IMAGE_SCN_MEM_EXECUTE)!=0,w=(c&IMAGE_SCN_MEM_WRITE)!=0,r=(c&IMAGE_SCN_MEM_READ)!=0;
        s.code=x&&!w;s.readOnly=r&&!w&&!x;s.writable=w&&!x;
        image.sections.push_back(s);
    }
    return true;
}

struct Pattern{unsigned char bytes[192]{};bool wild[192]{};size_t length=0,key=0;};
bool parse(const char* text,Pattern& p){
    std::istringstream in(text);std::string token;
    while(in>>token){
        if(p.length>=sizeof p.bytes)return false;
        if(token=="??")p.wild[p.length]=true;
        else{unsigned value=0;if(std::sscanf(token.c_str(),"%2x",&value)!=1)return false;p.bytes[p.length]=uint8_t(value);}
        ++p.length;
    }
    return p.length>0;
}
// The search keys on the pattern's rarest byte in the code being scanned.
void chooseKey(Pattern& p,const std::array<uint32_t,256>& frequency){
    uint32_t best=UINT32_MAX;
    for(size_t i=0;i<p.length;++i)if(!p.wild[i]&&frequency[p.bytes[i]]<best){best=frequency[p.bytes[i]];p.key=i;}
}
// Raw memory work stays in small functions so SEH can contain a fault.
// Counts matches up to 'limit'; 'at' receives the first.
int scanRaw(const unsigned char* begin,size_t size,const Pattern* p,size_t* at,int limit){
    __try{
        if(size<p->length)return 0;
        int found=0;const auto key=p->bytes[p->key];
        const unsigned char* cursor=begin+p->key;
        const unsigned char* last=begin+(size-p->length)+p->key;
        while(cursor<=last){
            cursor=static_cast<const unsigned char*>(std::memchr(cursor,key,size_t(last-cursor)+1));
            if(!cursor)break;
            const auto* start=cursor-p->key;bool ok=true;
            for(size_t i=0;i<p->length;++i)if(!p->wild[i]&&start[i]!=p->bytes[i]){ok=false;break;}
            if(ok){if(!found)*at=size_t(start-begin);if(++found>=limit)return found;}
            ++cursor;
        }
        return found;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
bool countBytes(const unsigned char* begin,size_t size,uint32_t* frequency){
    __try{for(size_t i=0;i<size;++i)++frequency[begin[i]];return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
// Complete object locator for 'descriptor' at offset 0: signature 1 and a self RVA.
int findLocator(const unsigned char* begin,uint32_t rva,size_t size,uint32_t descriptor,uint32_t* found){
    __try{
        int count=0;
        for(size_t i=0;i+24<=size;i+=4){
            uint32_t v[6];std::memcpy(v,begin+i,sizeof v);
            if(v[3]==descriptor&&v[0]==1&&v[1]==0&&v[5]==rva+uint32_t(i)){*found=rva+uint32_t(i);if(++count>1)return count;}
        }
        return count;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
int findPointer(const unsigned char* begin,uint32_t rva,size_t size,uint64_t value,uint32_t* found){
    __try{
        int count=0;
        for(size_t i=0;i+8<=size;i+=8){
            uint64_t v;std::memcpy(&v,begin+i,8);
            if(v==value){*found=rva+uint32_t(i);if(++count>1)return count;}
        }
        return count;
    }__except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}

struct Resolver{
    const Image& image;
    std::array<uint32_t,256> frequency{};
    bool counted=false;
    explicit Resolver(const Image& img):image(img){}
    // Exactly one match across the code sections; returns its RVA.
    bool unique(const char* text,uint32_t& rva,std::string& why){
        Pattern p;if(!parse(text,p)){why="malformed pattern";return false;}
        if(!counted){for(const auto& s:image.sections)if(s.code)countBytes(image.base+s.rva,s.size,frequency.data());counted=true;}
        chooseKey(p,frequency);
        int total=0;
        for(const auto& s:image.sections){
            if(!s.code)continue;
            size_t at=0;const int n=scanRaw(image.base+s.rva,s.size,&p,&at,2);
            if(n<0){why="unreadable code";return false;}
            if(n>0){total+=n;rva=s.rva+uint32_t(at);}
            if(total>1){why="pattern matches more than once";return false;}
        }
        if(total==0){why="pattern not found";return false;}
        return true;
    }
    // A reference may match in several places as long as every one names the same address: the same field read the same
    // way. One that names another address makes it ambiguous.
    bool reference(const Signature& sig,uint32_t& rva,std::string& why){
        Pattern p;if(!parse(sig.pattern,p)){why="malformed pattern";return false;}
        if(!counted){for(const auto& s:image.sections)if(s.code)countBytes(image.base+s.rva,s.size,frequency.data());counted=true;}
        chooseKey(p,frequency);
        int total=0;
        for(const auto& s:image.sections){
            if(!s.code)continue;
            size_t from=0;
            while(from<s.size){
                size_t at=0;const int n=scanRaw(image.base+s.rva+from,s.size-from,&p,&at,1);
                if(n<0){why="unreadable code";return false;}
                if(!n)break;
                const uint32_t match=s.rva+uint32_t(from+at);
                int32_t disp=0;if(!readRaw(image.base+match+sig.disp,&disp,4)){why="unreadable reference";return false;}
                const auto target=uint32_t(int64_t(match)+sig.end+disp);
                if(total&&target!=rva){why="pattern matches more than once and the matches disagree";return false;}
                rva=target;
                if(++total>64){why="pattern matches too often";return false;}
                from+=at+1;
            }
        }
        if(!total){why="pattern not found";return false;}
        return true;
    }
    bool rtti(const char* name,uint32_t& vtable,std::string& why){
        // Type descriptor: 16 bytes before its NUL-terminated name, first field in the image.
        Pattern p;const size_t length=std::strlen(name)+1;
        if(length>sizeof p.bytes){why="class name too long";return false;}
        std::memcpy(p.bytes,name,length);p.length=length;p.key=0;
        uint32_t descriptor=0;int count=0;
        for(const auto& s:image.sections){
            if(!s.readOnly&&!s.writable)continue;  // data only; never the protected code section
            size_t from=0;
            while(from<s.size){
                size_t at=0;const int n=scanRaw(image.base+s.rva+from,s.size-from,&p,&at,1);
                if(n<=0)break;
                const uint32_t candidate=s.rva+uint32_t(from+at);
                uint64_t vft=0;
                if(candidate>=16&&readRaw(image.base+candidate-16,&vft,8)&&vft-image.imageBase<image.size){
                    descriptor=candidate-16;if(++count>1){why="class name found more than once";return false;}
                }
                from+=at+1;
            }
        }
        if(count!=1){why="class name not found";return false;}
        uint32_t locator=0;count=0;
        for(const auto& s:image.sections){
            if(!s.readOnly)continue;
            uint32_t found=0;const int n=findLocator(image.base+s.rva,s.rva,s.size,descriptor,&found);
            if(n<0){why="unreadable data";return false;}
            if(n>0){count+=n;locator=found;}
        }
        if(count!=1){why=count?"more than one object locator":"object locator not found";return false;}
        uint32_t slot=0;count=0;
        for(const auto& s:image.sections){
            if(!s.readOnly)continue;
            uint32_t found=0;const int n=findPointer(image.base+s.rva,s.rva,s.size,image.imageBase+locator,&found);
            if(n<0){why="unreadable data";return false;}
            if(n>0){count+=n;slot=found;}
        }
        if(count!=1){why=count?"more than one vtable":"vtable not found";return false;}
        vtable=slot+8;return true;
    }
    bool placed(uint32_t rva,Expect expect) const{
        const auto* s=image.at(rva);if(!s)return false;
        return expect==Expect::Code?s->code:expect==Expect::ReadOnly?s->readOnly:s->writable;
    }
    bool resolve(const Signature& sig,uint32_t& rva,std::string& why){
        switch(sig.method){
        case Method::Code:{
            uint32_t match=0;if(!unique(sig.pattern,match,why))return false;
            rva=match+uint32_t(sig.offset);break;}
        case Method::Reference:
            if(!reference(sig,rva,why))return false;break;
        case Method::Rtti:
            if(!rtti(sig.rtti,rva,why))return false;break;
        case Method::Slot:{
            uint32_t vtable=0;if(!rtti(sig.rtti,vtable,why))return false;
            uint64_t function=0;
            if(!placed(vtable+uint32_t(sig.slot),Expect::ReadOnly)||!readRaw(image.base+vtable+sig.slot,&function,8)||
               function<image.imageBase||function-image.imageBase>=image.size){why="unreadable vtable slot";return false;}
            rva=uint32_t(function-image.imageBase);break;}
        case Method::Optional:
            rva=0;return true;
        }
        if(!placed(rva,sig.expect)){why="address is in the wrong kind of section";return false;}
        if(sig.call){uint8_t op=0;if(!readRaw(image.base+rva,&op,1)||op!=0xE8){why="not a call instruction";return false;}}
        return true;
    }
};

bool calls(const Image& image,uintptr_t site,uintptr_t target){
    unsigned char instruction[5]{};
    if(site>image.size||sizeof instruction>image.size-site||
       !readRaw(image.base+site,instruction,sizeof instruction)||instruction[0]!=0xe8)return false;
    int32_t displacement=0;
    std::memcpy(&displacement,instruction+1,sizeof displacement);
    return int64_t(site)+int64_t(sizeof instruction)+displacement==int64_t(target);
}

uintptr_t* slot(GameLayout& layout,InteractionAddresses& ia,const char* field){
    const std::pair<const char*,uintptr_t*> slots[]={
        {"frameDispatch",&layout.frameDispatch},{"visibilityObserver",&layout.visibilityObserver},
        {"visibilitySet",&layout.visibilitySet},{"visibilityGet",&layout.visibilityGet},{"internString",&layout.internString},
        {"rebuildAppearance",&layout.rebuildAppearance},{"mergeAppearance",&layout.mergeAppearance},{"copyPart",&layout.copyPart},
        {"releaseWrapper",&layout.releaseWrapper},{"destroyRecord",&layout.destroyRecord},{"copyRecord",&layout.copyRecord},
        {"applyAppearance",&layout.applyAppearance},{"actor",&layout.actor},{"control",&layout.control},{"skinned",&layout.skinned},
        {"skinGlobal",&layout.skinGlobal},{"node",&layout.node},{"controller",&layout.controller},{"loaderGlobal",&layout.loaderGlobal},
        {"appearance",&layout.appearance},{"emptyWrapper",&layout.emptyWrapper},{"emptyRecord",&layout.emptyRecord},
        {"actorManagerGlobal",&layout.actorManagerGlobal},{"actorManager",&layout.actorManager},{"actorContainer",&layout.actorContainer},
        {"playerActor",&layout.playerActor},{"frameCalls0",&layout.frameCalls[0]},{"frameCalls1",&layout.frameCalls[1]},
        {"hudCall",&layout.hudCall},{"hudSubmit",&layout.hudSubmit},{"characterInfo",&layout.characterInfo},
        {"ia_build",&ia.build},{"ia_evaluate",&ia.evaluate},{"ia_select",&ia.select},{"ia_records",&ia.records},
        {"ia_reserve",&ia.reserve},{"ia_copy",&ia.copy},{"ia_makeLabel",&ia.makeLabel},{"ia_copyLabel",&ia.copyLabel},
        {"ia_emptyLabel",&ia.emptyLabel},{"ia_focus0",&ia.focusLists[0]},{"ia_focus1",&ia.focusLists[1]},{"ia_focus2",&ia.focusLists[2]}};
    for(const auto& [name,pointer]:slots)if(std::strcmp(name,field)==0)return pointer;
    return nullptr;
}

uintptr_t* expandedSlot(SignatureResult& result,const char* field){
    auto& e=result.expanded;auto& ia=result.interaction;
    const std::pair<const char*,uintptr_t*> slots[]={
        {"poseUpload",&e.poseUpload},{"menuChoose",&e.menuChoose},{"menuCommit",&e.menuCommit},{"menuDisplay",&e.menuDisplay},
        {"menuRefresh",&e.menuRefresh},{"menuResolve",&e.menuResolve},{"menuRelease",&e.menuRelease},{"menuClose",&e.menuClose},
        {"widgetFind",&e.widgetFind},{"widgetResolve",&e.widgetResolve},{"widgetSet",&e.widgetSet},
        {"chooseCaller",&e.chooseCaller},{"commitDisplay",&e.commitDisplay},{"closeEvent",&e.closeEvent},{"cursorClass",&e.cursorClass},
        {"ia_alt0",&ia.alternateFocusLists[0]},{"ia_alt1",&ia.alternateFocusLists[1]},
        {"ia_alt2",&ia.alternateFocusLists[2]},{"ia_alt3",&ia.alternateFocusLists[3]},{"ia_build",&ia.build}};
    for(const auto& [name,pointer]:slots)if(std::strcmp(name,field)==0)return pointer;
    return nullptr;
}
// True when the build's appearance record code is 2.06's: every record function matches its 2.06 signature.
bool expandedRecordCode(Resolver& resolver){
    for(const auto* field:recordCode){
        bool matched=false;
        for(const auto& sig:expandedRecordSignatures){
            if(std::strcmp(sig.field,field)!=0)continue;
            uint32_t rva=0;std::string why;
            matched=resolver.resolve(sig,rva,why);
        }
        if(!matched)return false;
    }
    return true;
}
void resolveExpandedExtras(const Image& image,Resolver& resolver,SignatureResult& result){
    for(const auto& sig:expandedExtraSignatures){
        uint32_t rva=0;std::string why;
        bool ok=resolver.resolve(sig,rva,why);
        if(!ok&&!result.checkedBuild)for(const auto& alternate:expandedAlternateSignatures){
            if(std::strcmp(alternate.field,sig.field)!=0)continue;
            std::string ignored;
            ok=resolver.resolve(alternate,rva,ignored);
            if(ok)break;
        }
        if(ok&&sig.calls){
            const auto* target=expandedSlot(result,sig.calls);
            ok=target&&*target&&rva>=5&&calls(image,rva-5,*target);
            if(!ok)why=std::string("the call before it does not target ")+sig.calls;
        }
        if(ok&&result.checkedBuild&&rva!=sig.sourceRva){ok=false;why="signature differs from the checked 2.06 address";}
        if(!ok){
            if(!result.missing.empty())result.missing+="; ";
            result.missing+=std::string(sig.field)+" ("+why+")";
            continue;
        }
        *expandedSlot(result,sig.field)=rva;
    }
}

GameLayout resolvedLayout{};
InteractionAddresses resolvedInteraction{};
ExpandedAddresses resolvedExpanded{};

SignatureResult scanGameFile(const Image& loaded){
    SignatureResult result;
    wchar_t path[32768]{};
    const auto length=GetModuleFileNameW(nullptr,path,32768);
    if(!length||length>=32768){
        result.detail="the game executable path is unavailable";
        return result;
    }
    const HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);
    if(file==INVALID_HANDLE_VALUE){
        result.detail="the game executable could not be opened";
        return result;
    }
    // A read-only image view excludes runtime modifications from other plugins.
    constexpr DWORD imageNoExecute=0x11000000;
    HANDLE section=CreateFileMappingW(file,nullptr,PAGE_READONLY|imageNoExecute,0,0,nullptr);
    if(!section)section=CreateFileMappingW(file,nullptr,PAGE_READONLY|SEC_IMAGE,0,0,nullptr);
    const auto* view=section?static_cast<const unsigned char*>(MapViewOfFile(section,FILE_MAP_READ,0,0,0)):nullptr;
    try{
        Image onDisk;
        if(!readImage(view,onDisk))result.detail="the game executable could not be mapped";
        else if(onDisk.stamp!=loaded.stamp||onDisk.size!=loaded.size||onDisk.checksum!=loaded.checksum)
            result.detail="the game executable on disk is a different build from the running game";
        else result=resolveBySignature(view);
    }catch(...){
        if(view)UnmapViewOfFile(view);
        if(section)CloseHandle(section);
        CloseHandle(file);
        throw;
    }
    if(view)UnmapViewOfFile(view);
    if(section)CloseHandle(section);
    CloseHandle(file);
    return result;
}

// From game build 6b196c20 on these classes have no RTTI, so each is read from the live game, every one checked through
// the pointers between its objects:
// - the actor manager and its container from the manager's global;
// - a character from its drawn body: actor + 0x68 -> + 0x40 is its control and points back at it, and control + 0x130
//   -> the renderer -> its table -> the skinned mesh and the node, whose classes and globals are known by signature and
//   which name the character's appearance file. One such character settles the control's class;
// - the class of everyone but the player from the drawn people: NPCs (an appearance under 3_npc) and the two-legged
//   family under 2_mon, which has the human enemies, White Crow and Hexe Marie. Animals and machines don't count;
// - the player's class from the manager's player slot or, when that is empty (the slot stays Kliff's while Damiane or
//   Oongka is played), from the drawn playable character the player steers;
// - the customization controller of those people at [control + 0xb8] + 0x20 and its appearance at + 0x138.
// Nothing is kept until two looks in a row agree, or three characters do. Returns true once all are known.
uintptr_t livePointer(uintptr_t at){uintptr_t value=0;return at>=0x10000&&readRaw(reinterpret_cast<const unsigned char*>(at),&value,sizeof value)?value:0;}
uint32_t liveNumber(uintptr_t at){uint32_t value=0;return at>=0x10000&&readRaw(reinterpret_cast<const unsigned char*>(at),&value,sizeof value)?value:0;}
struct Candidate{
    uintptr_t type=0;int looks=0;
    // The type to keep: the one most objects have in this look, seen on three of them or in two looks running.
    uintptr_t settle(const std::vector<std::pair<uintptr_t,int>>& seen){
        uintptr_t best=0;int most=0;bool tie=false;
        for(const auto& [kind,count]:seen){if(count>most){best=kind;most=count;tie=false;}else if(count==most)tie=true;}
        if(!best||tie){type=0;looks=0;return 0;}
        looks=best==type?looks+1:1;type=best;
        return most>=3||looks>=2?best:0;
    }
};
struct LearnState{Candidate control,actor,player,controller,appearance;int listed=0,drawn=0,people=0;};
bool learnInGame(GameLayout& layout,LearnState& state,std::string& learnedNow){
    const auto base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    const auto own=[&](uintptr_t type){return type>=base+0x1000&&type<base+layout.imageSize;};
    const auto note=[&](uintptr_t& slot,uintptr_t type,const char* name){
        if(slot||!own(type))return;
        slot=type-base;
        char text[96];std::snprintf(text,sizeof text,"%s%s (%llx)",learnedNow.empty()?"":", ",name,static_cast<unsigned long long>(slot));
        learnedNow+=text;
    };
    const auto tally=[&](std::vector<std::pair<uintptr_t,int>>& list,uintptr_t type){
        if(!own(type))return;
        for(auto& [known,seen]:list)if(known==type){++seen;return;}
        list.push_back({type,1});
    };
    // The appearance file a character is drawn with, read only through objects whose classes are known; empty otherwise.
    const auto drawnAs=[&](uintptr_t control)->std::string{
        const auto renderer=livePointer(control+0x130),table=livePointer(renderer),skinned=livePointer(table+8);
        if(!skinned||livePointer(skinned)!=base+layout.skinned||livePointer(skinned+0x40)!=base+layout.skinGlobal)return {};
        const auto node=livePointer(skinned+0xb0);
        if(!node||livePointer(node)!=base+layout.node||livePointer(node+0x50)!=table)return {};
        const auto wrapper=livePointer(node+0x18);const auto length=liveNumber(wrapper+8);
        char path[200]{};
        if(!wrapper||!length||length>=sizeof path||!readRaw(reinterpret_cast<const unsigned char*>(livePointer(wrapper)),path,length))return {};
        return std::strncmp(path,"character/appearance/",21)==0?std::string(path,length):std::string{};
    };
    const auto manager=livePointer(base+layout.actorManagerGlobal);
    const auto container=manager?livePointer(manager+8):0;
    if(manager&&container&&livePointer(container+0x58)&&liveNumber(container+0x60)<=liveNumber(container+0x64)&&
       own(livePointer(manager))&&own(livePointer(container))&&livePointer(manager)!=livePointer(container)){
        note(layout.actorManager,livePointer(manager),"actor manager");
        note(layout.actorContainer,livePointer(container),"actor container");
    }
    state.listed=state.drawn=state.people=0;
    if(!layout.actorManager||!layout.actorContainer||!manager||livePointer(manager)!=base+layout.actorManager||
       livePointer(container)!=base+layout.actorContainer)return false;
    const auto slotted=livePointer(manager+0x50);
    const auto entries=livePointer(container+0x58);const auto count=liveNumber(container+0x60);
    std::vector<std::pair<uintptr_t,int>> controls,actors,players,controllers,appearances;
    for(uint32_t i=0;entries&&i<count&&i<8192;++i){
        const auto actor=livePointer(entries+i*8u);
        const auto components=actor?livePointer(actor+0x68):0,control=components?livePointer(components+0x40):0;
        if(!control||livePointer(control+8)!=actor||livePointer(control)==livePointer(actor))continue;
        ++state.listed;
        const auto path=drawnAs(control);
        if(path.empty())continue;
        ++state.drawn;
        const auto type=livePointer(actor);
        tally(controls,livePointer(control));
        const bool steered=liveNumber(control+0x1f8)==1&&(liveNumber(control+0x238)&0xff00)==0x100;
        if(path.find("/1_pc/")!=std::string::npos&&steered)tally(players,type);
        const bool person=path.find("/3_npc/")!=std::string::npos||path.find("/2_mon/cd_m0001_00_twofeet/")!=std::string::npos;
        if(!person||steered||actor==slotted)continue;
        ++state.people;tally(actors,type);
        const auto customization=livePointer(livePointer(control+0xb8)+0x20),appearance=livePointer(customization+0x138);
        if(customization&&appearance&&livePointer(customization)!=livePointer(appearance)){
            tally(controllers,livePointer(customization));tally(appearances,livePointer(appearance));
        }
    }
    note(layout.control,state.control.settle(controls),"character control");
    if(!layout.control)return false;
    if(!layout.playerActor){
        const auto components=slotted?livePointer(slotted+0x68):0,control=components?livePointer(components+0x40):0;
        if(control&&livePointer(control)==base+layout.control&&livePointer(control+8)==slotted)note(layout.playerActor,livePointer(slotted),"player");
        else note(layout.playerActor,state.player.settle(players),"player");
    }
    // NPCs drawn with the player's own class (companions) never stand for everyone else.
    if(layout.playerActor)for(auto& [type,seen]:actors)if(type==base+layout.playerActor)seen=0;
    if(layout.playerActor)note(layout.actor,state.actor.settle(actors),"character");
    note(layout.controller,state.controller.settle(controllers),"customization controller");
    note(layout.appearance,state.appearance.settle(appearances),"appearance");
    return layout.actor&&layout.control&&layout.controller&&layout.appearance&&layout.actorManager&&layout.actorContainer&&
        layout.playerActor;
}

DWORD WINAPI resolveRunningGame(LPVOID){
    try{
        Image image;
        if(!readImage(reinterpret_cast<const unsigned char*>(GetModuleHandleW(nullptr)),image)){
            LOG_ERR("[layout] The game image could not be read; game addresses stay unavailable.");
        }else{
            LOG("[layout] Checking game addresses by code signature for build %08X.",image.stamp);
            const auto started=std::chrono::steady_clock::now();
            gameLayoutStage()=1;
            auto result=scanGameFile(image);
            if(!result.ok&&result.deferred){
                // Everything else was found by signature: the classes this build has no RTTI for are read from the
                // live game, every 2 s until the world has shown them, however long the player takes to load in.
                LOG("[layout] Build %08X has no RTTI for: %s. They are learned from the live game once the world is up.",
                    image.stamp,result.learn.c_str());
                gameLayoutStage()=2;
                LearnState state;
                uint64_t wait=60000,nextNote=GetTickCount64()+wait;
                int crowded=0;  // looks with characters around that still didn't finish
                const auto learningSince=GetTickCount64();bool unreadable=false;
                const auto missingClasses=[&]{
                    const auto& l=result.layout;std::string missing;
                    const std::pair<const char*,uintptr_t> all[]={{"actor manager",l.actorManager},{"actor container",l.actorContainer},
                        {"character control",l.control},{"player",l.playerActor},{"character",l.actor},{"customization controller",l.controller},{"appearance",l.appearance}};
                    for(const auto& [name,value]:all)if(!value)missing+=(missing.empty()?"":", ")+std::string(name);
                    return missing;
                };
                while(!result.ok){
                    std::string learnedNow;
                    try{result.ok=learnInGame(result.layout,state,learnedNow);}catch(...){}
                    if(!learnedNow.empty())LOG("[layout] Learned from the live game: %s.",learnedNow.c_str());
                    if(result.ok)break;
                    // Three minutes with characters around should have been enough: the menu then says what is missing.
                    if(state.listed>=3&&++crowded>=90&&crowded%15==0)
                        setGameLearningNote(missingClasses()+" ("+std::to_string(state.listed)+" characters loaded, "+std::to_string(state.drawn)+" drawn, "+
                            std::to_string(state.people)+" of them people)");
                    // No character readable at all after ten minutes: normal at the title screen, not in the world.
                    else if(!unreadable&&!crowded&&GetTickCount64()-learningSince>=600000){
                        unreadable=true;
                        setGameLearningNote(missingClasses()+" (no characters could be read so far, which is normal until you load into the world)");
                    }
                    if(GetTickCount64()>=nextNote){
                        LOG("[layout] Still learning: %s. Characters loaded %d, drawn %d, people among them %d.",missingClasses().c_str(),state.listed,state.drawn,state.people);
                        wait*=2;nextNote=GetTickCount64()+wait;
                    }
                    Sleep(2000);
                }
                for(const auto* name:learnableClasses)if(result.learn.find(name)!=std::string::npos)++result.found;
                result.detail="all required addresses found";
            }
            const double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count();
            if(result.ok){
                resolvedLayout=result.layout;
                resolvedInteraction=result.interaction;
                resolvedExpanded=result.expanded;
                if(result.layout.expandedRecords){
                    const auto& e=result.expanded;std::string preview;
                    const std::pair<const char*,uintptr_t> menu[]={{"menuChoose",e.menuChoose},{"menuCommit",e.menuCommit},{"menuDisplay",e.menuDisplay},
                        {"menuRefresh",e.menuRefresh},{"menuResolve",e.menuResolve},{"menuRelease",e.menuRelease},{"menuClose",e.menuClose},
                        {"chooseCaller",e.chooseCaller},{"commitDisplay",e.commitDisplay},{"closeEvent",e.closeEvent}};
                    for(const auto& [name,value]:menu)if(!value)preview+=(preview.empty()?"":", ")+std::string(name);
                    if(!e.poseUpload)setGameFeatureMissing("Shape and Weight","poseUpload not found");
                    if(!preview.empty())setGameFeatureMissing("the [HA] Wardrobe preview",preview+" not found");
                }
                poseUploadAddress().store(result.expanded.poseUpload,std::memory_order_release);
                signatureGameLayout().store(&resolvedLayout,std::memory_order_release);
                LOG_OK("[layout] Found %zu of %zu game addresses by code signature in %.1f s.",result.found,result.total,seconds);
                if(steam20601(image.stamp,image.size,image.checksum))
                    LOG("[layout] Steam 2.06.01 was recognised by signature.");
                else if(steamUpdate20261210(image.stamp,image.size,image.checksum))
                    LOG("[layout] Steam's 10 December 2026 update was recognised by signature.");
                else if(steam20701(image.stamp,image.size,image.checksum))
                    LOG("[layout] Steam 2.07.01 was recognised by signature.");
                else if(steam20703(image.stamp,image.size,image.checksum))
                    LOG("[layout] Steam 2.07.03 was recognised by signature.");
                else if(!gameLayoutMissing().empty())
                    LOG_ERR("[layout] Build %08X isn't one Hex Appeal was checked on, and these features can't work on it: %s.",image.stamp,gameLayoutMissing().c_str());
                else if(result.layout.expandedRecords&&!result.checkedBuild)
                    LOG("[layout] Build %08X is newer than Hex Appeal's own list. Every address it needs was found and checked by "
                        "signature, so it counts as verified.",image.stamp);
                // From the 10 December 2026 update on, two of 2.06's alternative Interact builders sit in the protector's
                // mutated code; the [HA] Wardrobe row and the preview are routed without them. Those builds are the ones
                // whose classes are learned in game.
                const auto knownGaps="ia_alt0 (pattern not found); ia_alt3 (pattern not found)";
                if(!result.learn.empty()&&result.missing==knownGaps)
                    LOG("[layout] Two of 2.06's alternative Interact builders aren't on this build (ia_alt0, ia_alt3); nothing needs them.");
                else if(!result.missing.empty())
                    LOG_ERR("[layout] Some 2.06 addresses were not found: %s. Only the features that need them wait.",result.missing.c_str());
            }else{
                gameLayoutIssue()=result.detail;
                LOG_ERR("[layout] Signature lookup stopped at %s. Features that need game addresses stay unavailable on this build.",result.detail.c_str());
            }
        }
    }catch(...){
        gameLayoutSettled().store(true,std::memory_order_release);
        LOG_ERR("[layout] Signature lookup could not complete. Game addresses stay unavailable.");
        return 0;
    }
    gameLayoutSettled().store(true,std::memory_order_release);
    return 0;
}

}

std::vector<SignaturePattern> signaturePatterns(){
    std::vector<SignaturePattern> rows;
    const auto add=[&](const char* table,const auto& list){
        for(const auto& sig:list)if(sig.pattern)rows.push_back({table,sig.field,sig.pattern});
    };
    add("table",signatures);add("2.06 records",expandedRecordSignatures);add("later",laterRequiredSignatures);
    add("2.06 extras",expandedExtraSignatures);add("alternates",expandedAlternateSignatures);
    return rows;
}

SignatureResult resolveBySignature(const unsigned char* base){
    SignatureResult result;Image image;
    if(!readImage(base,image)){result.detail="not a 64-bit PE image";return result;}
    Resolver resolver(image);
    result.checkedBuild=image.stamp==expandedRecordBuild&&image.size==expandedRecordImageSize&&image.checksum==expandedRecordChecksum;
    const bool expanded=expandedRecordCode(resolver);
    for(const auto& stock:signatures){
        const auto& sig=signatureFor(stock,expanded);
        ++result.total;
        uint32_t rva=0;std::string why;
        bool resolved=resolver.resolve(sig,rva,why);
        // A later build's form of the same code (never on the checked build).
        if(!resolved&&!result.checkedBuild)for(const auto& later:laterRequiredSignatures){
            if(std::strcmp(later.field,sig.field)!=0)continue;
            std::string ignored;
            if((resolved=resolver.resolve(later,rva,ignored)))break;
        }
        if(!resolved){
            if(sig.method==Method::Optional)continue;
            // A class this build has no RTTI for is learned in game, once everything else is found.
            if(sig.method==Method::Rtti&&learnable(sig.field)){
                result.learn+=(result.learn.empty()?"":", ")+std::string(sig.field);
                continue;
            }
            result.detail=std::string(sig.field)+" ("+why+")";
            return result;
        }
        if(sig.method!=Method::Optional)++result.found;
        if(result.checkedBuild&&sig.sourceRva&& &sig!=&stock&&rva!=sig.sourceRva){
            result.detail=std::string(sig.field)+" (signature differs from the checked 2.06 address)";
            return result;
        }
        *slot(result.layout,result.interaction,sig.field)=rva;
    }
    result.layout.timeStamp=image.stamp;result.layout.imageSize=image.size;result.layout.checkSum=image.checksum;
    result.layout.digest="";
    result.layout.expandedRecords=expanded;
    if(!calls(image,result.layout.frameCalls[0],result.layout.frameDispatch)||
       !calls(image,result.layout.frameCalls[1],result.layout.frameDispatch)||
       !calls(image,result.layout.hudCall,result.layout.hudSubmit)){
        result.detail="the resolved frame or HUD call does not target its checked function";
        return result;
    }
    if(expanded)for(const auto site:result.interaction.focusLists){
        if(site<5||!calls(image,site-5,result.interaction.build)){
            result.detail="a 2.06 interaction caller does not target the checked builder";
            return result;
        }
    }
    // The alternative builders (ia_alt*) feed the focus result list and the visible action picker.
    if(expanded)resolveExpandedExtras(image,resolver,result);
    bool compared=false;
    if(!signaturesMatchSource(result,compared,result.detail))return result;
    if(compared)
        if(const auto* known=findGameLayout(image.stamp,image.size,image.checksum))
            result.layout.appearance=known->appearance;
    if(!result.learn.empty()){
        // Everything found but these classes: the running game learns them (resolveRunningGame).
        result.deferred=true;
        result.detail="every address found but the classes to learn in game: "+result.learn;
        return result;
    }
    result.ok=true;
    result.detail="all required addresses found";
    return result;
}

bool signaturesMatchSource(const SignatureResult& result,bool& compared,std::string& detail){
    compared=result.layout.timeStamp==sourceStamp;
    if(!compared)return true;
    auto layout=result.layout;auto interaction=result.interaction;
    for(const auto& sig:signatures){
        const auto value=*slot(layout,interaction,sig.field);
        if(sig.method==Method::Optional&&value==0)continue;
        if(value!=sig.sourceRva){
            char text[160];std::snprintf(text,sizeof text,"%s resolved to %llx, expected %llx",sig.field,
                static_cast<unsigned long long>(value),static_cast<unsigned long long>(sig.sourceRva));
            detail=text;return false;
        }
    }
    return true;
}

void startGameLayoutResolution(const std::filesystem::path& ini){
    const bool force=GetPrivateProfileIntW(L"Development",L"ForceSignatureLayout",0,ini.c_str())!=0;
    ignoreGameLayoutTable().store(force,std::memory_order_release);
    if(!force&&tableGameLayout())return;
    gameLayoutSettled().store(false,std::memory_order_release);
    if(const auto thread=CreateThread(nullptr,0,resolveRunningGame,nullptr,0,nullptr))CloseHandle(thread);
    else{gameLayoutSettled().store(true,std::memory_order_release);LOG_ERR("[layout] Windows could not start the address lookup.");}
}

const InteractionAddresses* signatureInteraction(){
    return signatureGameLayout().load(std::memory_order_acquire)?&resolvedInteraction:nullptr;
}
const ExpandedAddresses* signatureExpanded(){
    const auto* layout=signatureGameLayout().load(std::memory_order_acquire);
    return layout&&layout->expandedRecords?&resolvedExpanded:nullptr;

}
}
