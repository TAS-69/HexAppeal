// Signature lookup against the installed CrimsonDesert.exe, mapped as an image.
// On the build the signatures were made from, every address must match the
// address table exactly; on another build, every required address must resolve.
// On the checked Steam 2.06 build, every 2.06 address must also be the checked
// one, and a copy with another build identity must resolve the same addresses
// as an unverified 2.06 build.
#include "game_signatures.h"
#include "link_bytes.h"
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace ml::Log { void Write(const char*,const char*,...){} }

static void check(bool condition,const char* message){
    if(!condition){std::fprintf(stderr,"FAIL: %s\n",message);std::exit(1);}
}
// Copies a mapped image page by page; pages that cannot be read stay zero.
static bool copyImage(const unsigned char* image,unsigned char* copy,size_t size){
    for(size_t at=0;at<size;at+=4096){
        __try{std::memcpy(copy+at,image+at,size-at<4096?size-at:4096);}
        __except(EXCEPTION_EXECUTE_HANDLER){}
    }
    return true;
}
// The addresses checked in game on the Steam 2.06 executable.
static void checkSteam206(const hex::SignatureResult& result,const char* label){
    char message[256];
    const auto expect=[&](uintptr_t value,uintptr_t checked,const char* field){
        std::snprintf(message,sizeof message,"%s: %s resolves to the checked 2.06 address (%llx, expected %llx)",label,field,
            static_cast<unsigned long long>(value),static_cast<unsigned long long>(checked));
        check(value==checked,message);
    };
    const auto& e=result.expanded;
    expect(e.poseUpload,0x324fd80,"poseUpload");
    expect(e.menuChoose,0x1325f40,"menuChoose");expect(e.menuCommit,0x1326390,"menuCommit");
    expect(e.menuDisplay,0x131dd80,"menuDisplay");expect(e.menuRefresh,0x131da90,"menuRefresh");
    expect(e.menuResolve,0x7819d0,"menuResolve");expect(e.menuRelease,0x16e3b60,"menuRelease");expect(e.menuClose,0x131bac0,"menuClose");
    expect(e.widgetFind,0x3a75cf0,"widgetFind");expect(e.widgetResolve,0x738010,"widgetResolve");expect(e.widgetSet,0x777a70,"widgetSet");
    expect(e.chooseCaller,0x131b192,"chooseCaller");expect(e.commitDisplay,0x1326eb1,"commitDisplay");
    expect(e.closeEvent,0x734fdd4,"closeEvent");expect(e.cursorClass,0x5c7f9d8,"cursorClass");
    const uintptr_t alternate[]{0xb3e5a5,0xb3e7bc,0xb3f655,0xc5de0d};
    for(size_t i=0;i<4;++i)expect(result.interaction.alternateFocusLists[i],alternate[i],"alternate focus caller");
    expect(result.layout.mergeAppearance,0x30e2040,"mergeAppearance");expect(result.layout.applyAppearance,0x30d9510,"applyAppearance");
    expect(result.interaction.build,0x2430620,"ia_build");expect(result.interaction.records,0x73f21f0,"ia_records");
}
// Every signature that matches here must leave the linker's bytes open, or it would miss the same code in another store's
// executable. Those that match nothing on this build are reported as unchecked.
static void checkLinkBytes(const unsigned char* image){
    IMAGE_DOS_HEADER dos{};std::memcpy(&dos,image,sizeof dos);
    IMAGE_NT_HEADERS64 nt{};std::memcpy(&nt,image+dos.e_lfanew,sizeof nt);
    const auto* sections=reinterpret_cast<const IMAGE_SECTION_HEADER*>(image+dos.e_lfanew+offsetof(IMAGE_NT_HEADERS64,OptionalHeader)+nt.FileHeader.SizeOfOptionalHeader);
    size_t checked=0,bad=0,absent=0;
    for(const auto& row:hex::signaturePatterns()){
        const auto pattern=linkbytes::tokens(row.pattern);
        bool matched=false;
        for(unsigned i=0;i<nt.FileHeader.NumberOfSections&&!matched;++i){
            const auto c=sections[i].Characteristics;
            if(!(c&IMAGE_SCN_MEM_EXECUTE)||(c&IMAGE_SCN_MEM_WRITE)||sections[i].Misc.VirtualSize<pattern.size()+16)continue;
            const auto* begin=image+sections[i].VirtualAddress;const size_t last=sections[i].Misc.VirtualSize-pattern.size()-16;
            for(size_t at=0;at<=last&&!matched;++at){
                bool same=true;
                for(size_t k=0;k<pattern.size()&&same;++k)same=pattern[k]<0||begin[at+k]==pattern[k];
                if(!same)continue;
                matched=true;++checked;
                std::string why;const auto fixed=linkbytes::fixedLinkBytes(begin+at,pattern,why);
                if(!why.empty()){++bad;std::fprintf(stderr,"%s/%s: %s\n",row.table,row.field,why.c_str());}
                for(const auto byte:fixed){++bad;std::fprintf(stderr,"%s/%s fixes byte +%zu, which the linker chose\n",row.table,row.field,byte);}
            }
        }
        if(!matched)++absent;
    }
    std::printf("Link bytes: %zu signatures checked, %zu not on this build.\n",checked,absent);
    check(checked>30&&!bad,"no signature holds a byte the linker chose (another store's executable would not match)");
}
// The Epic Games Store build is the same code linked again: its data sits elsewhere, so every RIP-relative load has other
// bytes. 1.2.1 fixed one such byte (the next load after characterInfo's) and found nothing there. Here that load is given
// another displacement at every place 1.2.1's pattern matches, and the lookup must not care; 1.2.1's pattern must be one
// the link-byte check refuses.
static void relinkedCopy(const unsigned char* image,const hex::SignatureResult& original){
    const auto old=linkbytes::tokens("48 8B 0D ?? ?? ?? ?? 48 8B 50 68 48 8B 42 20 0F B7 50 30 E8 ?? ?? ?? ?? 48 8B 0D 00");
    IMAGE_DOS_HEADER dos{};std::memcpy(&dos,image,sizeof dos);
    IMAGE_NT_HEADERS64 nt{};std::memcpy(&nt,image+dos.e_lfanew,sizeof nt);
    const size_t size=nt.OptionalHeader.SizeOfImage;
    auto* copy=static_cast<unsigned char*>(VirtualAlloc(nullptr,size,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    check(copy&&copyImage(image,copy,size),"copy the mapped game image");
    size_t changed=0;
    for(size_t at=0x1000;at+old.size()<0x57f0000&&at+old.size()<size;++at){
        bool same=true;
        for(size_t k=0;k<old.size()&&same;++k)same=old[k]<0||copy[at+k]==old[k];
        if(!same)continue;
        if(!changed){std::string why;check(linkbytes::fixedLinkBytes(copy+at,old,why).size()==1&&why.empty(),"the link-byte check refuses 1.2.1's characterInfo pattern");}
        copy[at+old.size()-1]=0x40;++changed;
    }
    check(changed==1,"1.2.1's characterInfo pattern matches this build once");
    const auto other=hex::resolveBySignature(copy);
    if(!other.deferred&&!other.ok)std::fprintf(stderr,"relinked lookup stopped at %s\n",other.detail.c_str());
    check(other.deferred==original.deferred&&other.layout.characterInfo==original.layout.characterInfo&&
          std::memcmp(&other.interaction,&original.interaction,sizeof other.interaction)==0,"a relinked copy resolves the same addresses");
    VirtualFree(copy,0,MEM_RELEASE);
    std::printf("A relinked copy (1.2.1 stopped at characterInfo there) resolves the same addresses.\n");
}
int wmain(int argc,wchar_t** argv){
    check(argc==2,"the test needs CrimsonDesert.exe");
    const HMODULE mapped=LoadLibraryExW(argv[1],nullptr,LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    check(mapped!=nullptr,"map the game executable as an image");
    const auto* image=reinterpret_cast<const unsigned char*>(reinterpret_cast<uintptr_t>(mapped)&~uintptr_t(3));
    const auto started=std::chrono::steady_clock::now();
    const auto result=hex::resolveBySignature(image);
    checkLinkBytes(image);
    const double seconds=std::chrono::duration<double>(std::chrono::steady_clock::now()-started).count();
    // Game build 6b196c20 has no RTTI for a few classes: every other required address must resolve, and those are
    // learned from the live game (resolveRunningGame), which this offline test cannot do.
    const bool learnsInGame=!result.ok&&result.deferred;
    // HEX_DUMP_ADDRESSES=1 prints the 2.06 menu and upload addresses found, for checking a new build by hand.
    if(_wgetenv(L"HEX_DUMP_ADDRESSES")){
        const auto& e=result.expanded;
        std::printf("poseUpload %llx menuChoose %llx menuCommit %llx menuDisplay %llx menuRefresh %llx menuResolve %llx "
            "menuRelease %llx menuClose %llx widgetFind %llx widgetResolve %llx widgetSet %llx chooseCaller %llx "
            "commitDisplay %llx closeEvent %llx cursorClass %llx\n",
            (unsigned long long)e.poseUpload,(unsigned long long)e.menuChoose,(unsigned long long)e.menuCommit,
            (unsigned long long)e.menuDisplay,(unsigned long long)e.menuRefresh,(unsigned long long)e.menuResolve,
            (unsigned long long)e.menuRelease,(unsigned long long)e.menuClose,(unsigned long long)e.widgetFind,
            (unsigned long long)e.widgetResolve,(unsigned long long)e.widgetSet,(unsigned long long)e.chooseCaller,
            (unsigned long long)e.commitDisplay,(unsigned long long)e.closeEvent,(unsigned long long)e.cursorClass);
    }
    if(!result.ok&&!learnsInGame)std::fprintf(stderr,"lookup stopped at %s\n",result.detail.c_str());
    check(result.ok||learnsInGame,"every required game address resolves by signature, but the classes learned in game");
    const bool build6b196c20=result.layout.timeStamp==0x6b196c20;
    if(build6b196c20){
        // The 2026-12-10 build: the later forms and the in-game reads were checked against it in game.
        const auto& e=result.expanded;const auto& ia=result.interaction;const auto& l=result.layout;
        check(learnsInGame&&result.learn=="actor, control, controller, appearance, actorManager, actorContainer, playerActor",
              "6b196c20 learns exactly its classes without RTTI in game");
        check(l.skinned==0x60f69f8&&l.node==0x60ed3a0&&l.characterInfo==0x70a7050&&ia.records==0x70a70c8&&
              ia.focusLists[1]==0xc7d9c9&&ia.build==0x244d380,"6b196c20 resolves its later forms (checked in game)");
        check(e.menuDisplay==0x133e140&&e.menuCommit==0x1346830&&e.chooseCaller==0x133af61&&e.commitDisplay==0x1347391&&
              ia.alternateFocusLists[2]==0xb5e439,"6b196c20 resolves its Interact addresses");
    }
    const bool build20701=hex::steam20701(result.layout.timeStamp,result.layout.imageSize,result.layout.checkSum);
    if(build20701){
        // Steam 2.07.01: the same code a little further on; these are the addresses it ran with in game.
        const auto& e=result.expanded;const auto& ia=result.interaction;const auto& l=result.layout;
        check(learnsInGame&&l.characterInfo==0x70a7050&&ia.records==0x70a70c8&&ia.build==0x244d450&&ia.focusLists[1]==0xc7da99&&
              e.poseUpload==0x326e1e0&&e.menuDisplay==0x133e210&&e.menuCommit==0x1346900&&e.chooseCaller==0x133b031&&
              e.commitDisplay==0x1347461&&ia.alternateFocusLists[2]==0xb5e509,"Steam 2.07.01 resolves its addresses");
        relinkedCopy(image,result);
    }
    if(hex::steam20703(result.layout.timeStamp,result.layout.imageSize,result.layout.checkSum)){
        // Steam 2.07.03: the addresses it ran with in game.
        const auto& e=result.expanded;
        check(learnsInGame&&e.poseUpload==0x3270aa0&&e.menuDisplay==0x1340530&&e.menuCommit==0x1348c20&&
              e.chooseCaller==0x133d351&&e.commitDisplay==0x1349781,"Steam 2.07.03 resolves its addresses");
    }
    bool compared=false;std::string detail;
    const bool same=hex::signaturesMatchSource(result,compared,detail);
    if(!same)std::fprintf(stderr,"%s\n",detail.c_str());
    check(same,"signature lookup reproduces the address table");
    if(compared){
        // The address table and the signatures must describe the same build.
        const auto* known=hex::findGameLayout(result.layout.timeStamp,result.layout.imageSize,result.layout.checkSum);
        check(known!=nullptr,"the source build is in the address table");
        check(known->frameDispatch==result.layout.frameDispatch&&known->actor==result.layout.actor&&
              known->loaderGlobal==result.layout.loaderGlobal&&known->frameCalls[1]==result.layout.frameCalls[1]&&
              known->characterInfo==result.layout.characterInfo&&known->appearance==result.layout.appearance,
              "table and signature layouts agree, including the checked appearance type");
    }
    if(result.layout.expandedRecords){
        if(!result.missing.empty())std::fprintf(stderr,"missing: %s\n",result.missing.c_str());
        // Since 6b196c20 the first and fourth alternative focus callers are no longer calls to the builder, whichever
        // store the game is from, and nothing needs them.
        const bool knownGaps=learnsInGame&&result.missing.find("ia_alt1")==std::string::npos&&
            result.missing.find("ia_alt2")==std::string::npos&&result.missing.find("menu")==std::string::npos&&
            result.missing.find("Caller")==std::string::npos&&result.missing.find("Display")==std::string::npos;
        if(knownGaps&&!result.missing.empty())std::printf("ia_alt0 and ia_alt3 are gone since the 10 December 2026 update; nothing needs them.\n");
        check(result.missing.empty()||knownGaps,"every 2.06 address resolves by signature");
    }
    if(hex::steam20601(result.layout.timeStamp,result.layout.imageSize,result.layout.checkSum)){
        // Steam 2.06.01: menuDisplay is found by its alternate pattern, and the row call still targets it.
        const auto& e=result.expanded;
        check(!result.checkedBuild&&result.layout.expandedRecords,"Steam 2.06.01 is recognised as another 2.06 build");
        check(e.menuDisplay==0x131dd80&&e.commitDisplay==0x1326d11&&e.menuChoose==0x1325da0&&e.menuCommit==0x13261f0&&
              e.menuRefresh==0x131da90&&e.menuClose==0x131bac0&&e.poseUpload==0x324fcb0&&e.closeEvent==0x734fd50,
              "Steam 2.06.01 resolves its native Interact addresses");
        check(result.layout.actorManagerGlobal==0x73f17b0&&result.layout.applyAppearance==0x30d9420&&result.interaction.build==0x2430510,
              "Steam 2.06.01 resolves its outfit addresses");
    }
    bool restamped=false;
    if(result.checkedBuild){
        check(result.layout.expandedRecords,"the checked Steam 2.06 build uses the 2.06 record layout");
        checkSteam206(result,"Steam 2.06");
        // Another store's link of the same code has another stamp and checksum. It must be
        // recognised as 2.06 by its code, resolve the same addresses, and not count as checked.
        IMAGE_DOS_HEADER dos{};std::memcpy(&dos,image,sizeof dos);
        IMAGE_NT_HEADERS64 nt{};std::memcpy(&nt,image+dos.e_lfanew,sizeof nt);
        const size_t size=nt.OptionalHeader.SizeOfImage;
        auto* copy=static_cast<unsigned char*>(VirtualAlloc(nullptr,size,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
        check(copy&&copyImage(image,copy,size),"copy the mapped game image");
        auto* header=reinterpret_cast<IMAGE_NT_HEADERS64*>(copy+dos.e_lfanew);
        header->FileHeader.TimeDateStamp=0x6b07e5c4;header->OptionalHeader.CheckSum^=0x5a5a5a5a;
        const auto other=hex::resolveBySignature(copy);
        if(!other.ok)std::fprintf(stderr,"restamped lookup stopped at %s\n",other.detail.c_str());
        check(other.ok,"a 2.06 build with another identity resolves every required address");
        check(other.layout.expandedRecords&&!other.checkedBuild,"a 2.06 build with another identity is recognised by code and is not the checked build");
        if(!other.missing.empty())std::fprintf(stderr,"missing: %s\n",other.missing.c_str());
        check(other.missing.empty(),"a 2.06 build with another identity resolves every 2.06 address");
        checkSteam206(other,"restamped 2.06");
        check(std::memcmp(&other.interaction,&result.interaction,sizeof other.interaction)==0&&
              other.layout.frameDispatch==result.layout.frameDispatch&&other.layout.actor==result.layout.actor&&
              other.layout.characterInfo==result.layout.characterInfo&&other.layout.hudCall==result.layout.hudCall,
              "a 2.06 build with another identity resolves the same layout");
        VirtualFree(copy,0,MEM_RELEASE);
        restamped=true;
    }
    // Garbage is not an image.
    static const unsigned char junk[4096]{};
    check(!hex::resolveBySignature(junk).ok,"a buffer that is not a PE image is refused");
    std::printf("PASS: %zu of %zu game addresses resolved by signature in %.2f s%s%s.\n",result.found,result.total,seconds,
                compared?" and match the address table":result.checkedBuild?"; every 2.06 address is the checked Steam one":" (different game build: table comparison skipped)",
                restamped?"; a restamped copy resolves the same addresses as an unverified 2.06 build":"");
    FreeLibrary(mapped);
    return 0;
}
