// Signature lookup against the installed CrimsonDesert.exe, mapped as an image.
// On the build the signatures were made from, every address must match the
// address table exactly; on another build, every required address must resolve.
// On the checked Steam 2.06 build, every 2.06 address must also be the checked
// one, and a copy with another build identity must resolve the same addresses
// as an unverified 2.06 build.
#include "game_signatures.h"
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
int wmain(int argc,wchar_t** argv){
    check(argc==2,"the test needs CrimsonDesert.exe");
    const HMODULE mapped=LoadLibraryExW(argv[1],nullptr,LOAD_LIBRARY_AS_IMAGE_RESOURCE);
    check(mapped!=nullptr,"map the game executable as an image");
    const auto* image=reinterpret_cast<const unsigned char*>(reinterpret_cast<uintptr_t>(mapped)&~uintptr_t(3));
    const auto started=std::chrono::steady_clock::now();
    const auto result=hex::resolveBySignature(image);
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
        // 6b196c20 no longer has the first and fourth alternative focus callers as calls to the builder; only the
        // features that use them wait.
        const bool knownGaps=build6b196c20&&result.missing.find("ia_alt1")==std::string::npos&&
            result.missing.find("ia_alt2")==std::string::npos&&result.missing.find("menu")==std::string::npos&&
            result.missing.find("Caller")==std::string::npos&&result.missing.find("Display")==std::string::npos;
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
