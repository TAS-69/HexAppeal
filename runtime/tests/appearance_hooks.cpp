#include "appearance_hooks.h"
#include "dmm_runtime_layout.h"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <vector>
#include <cstdio>
#include <cstdlib>

static void check(bool condition,const char* name){if(!condition){std::fprintf(stderr,"FAIL: %s\n",name);std::exit(1);}}
__declspec(noinline) static int destination(int value){return value+37;}
static void jump(unsigned char* from,const void* target){std::memset(from,0x90,16);from[0]=0xff;from[1]=0x25;std::memset(from+2,0,4);std::memcpy(from+6,&target,sizeof target);}
// A runtime file with the lookup, its caller and the reader's setup at given places, the way DMM's compiler writes them.
static std::vector<unsigned char> dmmFile(uint32_t lookup,uint32_t caller,uint32_t setup,uint32_t tables){
    std::vector<unsigned char> file(0x400+0x4000,0xcc);
    const auto put=[&](size_t at,std::initializer_list<int> bytes){for(const int b:bytes)file[at++]=static_cast<unsigned char>(b);};
    const auto word=[&](size_t at,uint32_t value){std::memcpy(file.data()+at,&value,4);};
    const auto code=[](uint32_t rva){return size_t(rva)-0x1000+0x400;};
    const auto disp=[&](uint32_t operand,uint32_t target){word(code(operand),target-(operand+4));};
    std::fill(file.begin(),file.begin()+0x400,static_cast<unsigned char>(0));
    put(0,{0x4d,0x5a});word(0x3c,0x80);word(0x80,0x4550);put(0x84,{0x64,0x86,1,0});put(0x94,{0xf0,0});
    const size_t row=0x80+24+0xf0;word(row+8,0x4000);word(row+12,0x1000);word(row+16,0x4000);word(row+20,0x400);word(row+36,0x60000020);
    put(code(lookup),{0x48,0x81,0xec,0x88,0,0,0,0x48,0x8b,0x05,1,2,3,4,0x48,0x33,0xc4,0x48,0x89,0x44,0x24,0x50,0xe8,5,6,0,0,0x48,0x85,0xc0,0x0f,0x84});
    put(code(lookup+0xc2),{0x48,0x23,0xca,0x4c,0x8b,0x3d,0,0,0,0,0x48,0x03,0xc9});disp(lookup+0xc8,tables+0x430);
    put(code(caller),{0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xca,0x49,0x8b,0xd8,0xe8,0,0,0,0,0x48,0x85,0xc0,0x74,0x18,0x48,0x8b,0x00});disp(caller+13,lookup);
    put(code(caller+0x40),{0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xca,0x49,0x8b,0xd8,0xe8,0,0,0,0,0x48,0x85,0xc0,0x74,0x18,0x48,0x8b,0x40,0x08});disp(caller+0x4d,lookup);
    put(code(setup),{0x48,0x8d,0x05,0,0,0,0,0x48,0x89,0x05,0,0,0,0});disp(setup+3,tables);disp(setup+10,tables+0x168);
    return file;
}
static void checkDmmLayout(){
    hex::DmmLayout layout{};
    auto file=dmmFile(0x2240,0x24a0,0x3300,0x9000);
    check(hex::findDmmLayout(file,layout),"DMM's file lookup is found by its code");
    check(layout.lookup==0x2240&&layout.pathReturn==0x24b1&&layout.fileCount==0x9438&&layout.looseReader==0x9168&&layout.looseTable==0x9000&&
        layout.lookupPrefix[0]==0x48&&layout.lookupPrefix[10]==1,"every position is read from the code around it");
    file[size_t(0x2240)-0x1000+0x400]=0x90;
    check(!hex::findDmmLayout(file,layout),"a runtime without the known lookup is refused");
    file=dmmFile(0x2240,0x24a0,0x3300,0x9000);
    std::copy_n(file.begin()+0x1640,32,file.begin()+0x3400);
    check(!hex::findDmmLayout(file,layout),"two lookups are refused");
    file=dmmFile(0x2240,0x24a0,0x3300,0x9000);
    file[0x1640+23]=0x35;  // the helper it calls moved
    check(hex::findDmmLayout(file,layout)&&layout.lookupTail[7]==0x35&&layout.lookupTail[8]==6&&layout.lookupTail[15]==0x84,"the call inside the lookup may change its distance");
    check(!hex::findDmmLayout({},layout)&&!hex::findDmmLayout(std::vector<unsigned char>(0x300,0x4d),layout),"a file that isn't a plugin is refused");
}
static void checkApplyEntry(){
    using namespace hex::appearance;
    auto* page=static_cast<unsigned char*>(VirtualAlloc(nullptr,4096,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));check(page!=nullptr,"allocate the outfit fixture");
    const unsigned char older[]={0x48,0x8d,0xac,0x24,0x90,0xe4,0xff,0xff,0xb8,0x70,0x1c,0,0,0xe8},newer[]={0x48,0x8d,0xac,0x24,0x90,0xe2,0xff,0xff,0xb8,0x70,0x1e,0,0,0xe8};
    check(!std::memcmp(ApplyPrologue(false).bytes+31,older,sizeof older)&&!std::memcmp(ApplyPrologue(true).bytes+31,newer,sizeof newer),"both known stack frames are written as the game writes them");
    unsigned char* relay=page+2048;jump(relay,reinterpret_cast<const void*>(&destination));
    const unsigned char stackCheck[]={0x48,0x83,0xec,0x10,0x4c,0x89,0x14,0x24,0x4c,0x89,0x5c,0x24,0x08,0x4d,0x33,0xdb,0x4c,0x8d,0x54,0x24,0x18};
    std::memcpy(page+3072,stackCheck,sizeof stackCheck);
    const auto callTo=[&](const unsigned char* target){const auto distance=int32_t(target-(page+49));const unsigned char after[]={0x48,0x2b,0xe0,0x4d,0x8b,0xe8};page[44]=0xe8;std::memcpy(page+45,&distance,4);std::memcpy(page+49,after,sizeof after);};
    for(const bool expanded:{false,true}){
        const ApplyPrologue stock(expanded);
        const auto reset=[&]{std::memcpy(page,stock.bytes,sizeof stock.bytes);callTo(page+3072);};
        const auto shortJump=[&](size_t at,size_t covered){std::memset(page+at,0x90,covered);page[at]=0xe9;const auto distance=int32_t(relay-(page+at+5));std::memcpy(page+at+1,&distance,4);};
        const auto longJump=[&](size_t at,size_t covered){const void* target=relay;std::memset(page+at,0x90,covered);page[at]=0xff;page[at+1]=0x25;std::memset(page+at+2,0,4);std::memcpy(page+at+6,&target,8);};
        const auto resume=[&]{return inspectApplyEntry(page,stock).resume;};
        reset();check(resume()==15&&inspectApplyEntry(page,stock).found.empty(),"the game's own outfit code is used as before");
        shortJump(0,5);check(resume()==15,"a short hook on the entry is used as before");
        reset();longJump(0,15);check(resume()==15,"a long hook on the entry is used as before");
        const size_t covered[][2]={{16,20},{20,20},{25,31},{31,31},{39,39},{40,44},{44,44}};
        for(const auto& [size,next]:covered){reset();longJump(0,size);check(resume()==next,"a longer hook on the entry is continued after");}
        const void* direct=relay;reset();page[0]=0x48;page[1]=0xb8;std::memcpy(page+2,&direct,8);page[10]=0xff;page[11]=0xe0;
        check(resume()==15,"a register jump on the entry is used as before");
        reset();longJump(10,14);check(resume()==31,"a hook that begins before +15 and covers it is continued after");
        shortJump(27,5);check(resume()==39,"and so is one that begins among the register saves before the next joining point");
        reset();longJump(0,14);shortJump(15,5);const auto beside=inspectApplyEntry(page,stock);
        check(beside.resume==20&&beside.found.find("+0 jumps to")==0&&beside.found.find(", +15 jumps to")!=std::string::npos,"two hooks side by side are both named and continued after");
        // Whatever the hook's address is, no byte of it is taken for the game's own.
        for(int value=0;value<256;++value){
            reset();const unsigned char target[]={0xff,0x25,0,0,0,0,0,0,0x34,0x12,(unsigned char)value,1,0,0};std::memcpy(page+10,target,sizeof target);
            check(resume()==31,"a hook from +10 is never joined halfway");
            reset();longJump(0,14);const unsigned char load[]={0x48,0xb8,0x40,0x30,0x20,(unsigned char)value,0xfb,0x7f,0,0,0xff,0xe0};std::memcpy(page+15,load,sizeof load);
            check(resume()==31,"nor is one that follows another");
        }
        reset();const unsigned char twice[]={0xff,0x25,0,0,0,0,0,0,0x34,0x12,0x55,0x56,0,0};std::memcpy(page+10,twice,sizeof twice);
        check(resume()==31,"even when two bytes of it match");
        // A hook that begins close behind a longer one is passed over with it, one with enough of the game's code before it isn't.
        reset();longJump(0,20);shortJump(27,12);check(resume()==39,"a hook close behind a longer one is continued after as well");
        reset();longJump(0,31);shortJump(39,5);check(resume()==44,"up to the game's stack check");
        const size_t apart[][3]={{10,20,15},{10,23,15},{15,31,15},{15,39,15},{15,44,15},{20,31,20},{20,44,20},{31,44,31}};
        for(const auto& [size,later,next]:apart){reset();shortJump(0,size);shortJump(later,5);check(resume()==next,"a hook further from the entry's is left to run");}
        // A hook is never joined inside when its address or distance is made of the game's own bytes (-1 here): one hook, one
        // that follows another, or one written over another. No address a program uses has anything in its top two bytes.
        const std::vector<int> forms[]={{0xe9,-1,-1,-1,-1},{0xff,0x25,-1,-1,-1,-1},{0xff,0x25,0,0,0,0,-1,-1,-1,-1,-1,-1,0,0},
            {0xff,0x15,2,0,0,0,0xeb,8,-1,-1,-1,-1,-1,-1,0,0},{0x48,0xb8,-1,-1,-1,-1,-1,-1,0,0,0xff,0xe0},
            {0x49,0xbb,-1,-1,-1,-1,-1,-1,0,0,0x41,0xff,0xe3},{0x50,0x48,0xb8,-1,-1,-1,-1,-1,-1,0,0,0x48,0x87,4,0x24,0xc3},
            {0x68,-1,-1,-1,-1,0xc7,0x44,0x24,4,-1,-1,0,0,0xc3},{0x41,0x53,0x49,0xbb,-1,-1,-1,-1,-1,-1,0,0,0x4c,0x87,0x1c,0x24,0xc3},
            {0x9c,0x50,0x48,0xb8,-1,-1,-1,-1,-1,-1,0,0,0x48,0x87,4,0x24,0xc3},{0x50,0x50,0x48,0xb8,0,-1,-1,-1,-1,-1,0,0,0x48,0x89,0x44,0x24,8,0x58,0xc3}};
        reset();unsigned char game[64];std::memcpy(game,page,sizeof game);
        for(const auto& first:forms)for(const size_t a:applyInstructions)for(const auto& second:forms)for(const size_t b:applyInstructions){
            if(a>applyPrologueSize||b>applyPrologueSize||(b!=a&&b<a+first.size()))continue;
            reset();
            for(const auto& [form,at]:{std::pair(&first,a),std::pair(&second,b)})
                for(size_t i=0;i<form->size()&&at+i<sizeof game;++i)page[at+i]=(*form)[i]<0?game[at+i]:static_cast<unsigned char>((*form)[i]);
            // From where it's joined, only the game's code runs until a hook begins or the stack check is done.
            const auto joined=resume();size_t end=applyPrologueSize+8;
            for(const auto start:{a,b})if(start>=joined)end=(std::min)(end,start);
            check(!joined||std::memcmp(page+joined,game+joined,end-joined)==0,"a hook whose address looks like the game's code is never joined inside");
        }
        reset();longJump(0,44);callTo(relay);check(!resume(),"a call that isn't the game's stack check is not taken for it");
        callTo(page+8192);check(!resume(),"nor is one that goes nowhere");
        std::memcpy(page+3200,stackCheck,sizeof stackCheck);page[3215]^=1;callTo(page+3200);check(!resume(),"nor one to code that only starts like it");
        callTo(page+3072);check(resume()==44,"the game's own call is");for(size_t at=49;at<52;++at){page[at]^=1;check(!resume(),"unless what follows it was changed");page[at]^=1;}
        reset();longJump(0,40);callTo(relay);const auto moved=inspectApplyEntry(page,stock);
        check(!moved.resume&&moved.bytes.size()==52*3-1&&moved.bytes.compare(44*3,2,"e8")==0&&moved.bytes.substr(45*3)!=std::string("cf 0b 00 00 48 2b e0"),"and the bytes in the report show the call");
        const void* owned=reinterpret_cast<void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"GetTickCount64"));
        reset();page[0]=0xff;page[1]=0x25;std::memset(page+2,0,4);std::memcpy(page+6,&owned,8);
        const auto named=inspectApplyEntry(page,stock);
        check(!hookOwnerName(page).empty()&&named.found.find("+0 jumps to "+hookOwnerName(page))==0,"the hook's own module is named");
        reset();longJump(0,45);const auto full=inspectApplyEntry(page,stock);
        check(!full.resume&&full.blocker.find("further than")!=std::string::npos&&!full.bytes.empty(),"a hook over everything Hex Appeal can run itself is refused, with the bytes");
        // What begins at +15 or later is the game's path too: any form is left to run.
        const unsigned char call[]={0xe8,0,1,0,0},push[]={0x50,0x48,0xb8,1,2,3,4,5,6,7,8,0x48,0x87,4,0x24,0xc3},other[]={0x49,0xbb,1,2,3,4,5,6,7,8,0x41,0xff,0xe3};
        for(const size_t at:applyInstructions)if(at>=15&&at<=applyPrologueSize)for(const bool below:{false,true}){
            const auto name="+"+std::to_string(at);
            const auto joined=[&](const char* what){
                if(below)shortJump(0,5);
                const auto live=inspectApplyEntry(page,stock);
                check(live.resume==15&&live.found.find(name+what)!=std::string::npos&&(live.found.find("+0 jumps to")==0)==below&&live.blocker.empty(),"a hook further in is named and left to run");
            };
            reset();shortJump(at,5);joined(" jumps to");reset();longJump(at,14);joined(" jumps to");
            reset();std::memcpy(page+at,call,sizeof call);if(at==applyPrologueSize)page[at]=0xcc;joined(" changed");
            reset();std::memcpy(page+at,push,sizeof push);joined(" changed");
            reset();std::memcpy(page+at,other,sizeof other);joined(" changed");
        }
        reset();shortJump(0,5);shortJump(31,8);
        const auto both=inspectApplyEntry(page,stock);
        check(both.found.find("+0 jumps to")!=std::string::npos&&both.found.find(", +31 jumps to")!=std::string::npos&&both.bytes.compare(0,3,"e9 ")==0&&both.bytes.size()==52*3-1,"every hook is named with the bytes found");
    }
    std::memcpy(page,ApplyPrologue(true).bytes,45);page[0]=0xe9;DWORD old{};
    check(VirtualProtect(page,4096,PAGE_READWRITE,&old)&&!inspectApplyEntry(page,ApplyPrologue(true)).resume,"code that can't run is refused");
    check(inspectApplyEntry(page,ApplyPrologue(true)).bytes.empty(),"and no bytes are claimed for it");
    VirtualFree(page,0,MEM_RELEASE);
}
static void checkMountedFilesWait(){
    using hex::MountedFiles;
    unsigned clock=0,checks=0;
    const auto pause=[&](unsigned milliseconds){check(milliseconds>0&&milliseconds<=100,"DMM is checked often enough");clock+=milliseconds;};
    const auto wait=[&](auto state){clock=checks=0;return hex::waitForMountedFiles([&]{++checks;return state();},pause);};
    check(wait([]{return MountedFiles::Ready;})==MountedFiles::Ready&&!clock&&checks==1,"files that are ready are used at once");
    for(const unsigned ready:{1000u,1600u,5000u,60000u,119000u})
        check(wait([&]{return clock<ready?MountedFiles::Loading:MountedFiles::Ready;})==MountedFiles::Ready&&clock>=ready&&clock<ready+101,"files that are ready late are used soon after");
    check(wait([]{return MountedFiles::Loading;})==MountedFiles::Loading&&clock>=hex::mountedFilesLimit&&clock<hex::mountedFilesLimit+101,"files that never come end the wait");
    check(wait([]{return MountedFiles::Refused;})==MountedFiles::Refused&&clock>=hex::mountedFilesRefusedLimit&&clock<hex::mountedFilesRefusedLimit+101,"files that don't match end it early");
    check(wait([&]{return clock<20000?MountedFiles::Loading:clock<21000?MountedFiles::Refused:MountedFiles::Ready;})==MountedFiles::Ready,"a late start gets the same tries as an early one");
    check(wait([&]{return clock>=6000?MountedFiles::Ready:clock%1200<900?MountedFiles::Refused:MountedFiles::Loading;})==MountedFiles::Ready,"short spells of files that don't match aren't added up");
    check(wait([&]{return checks%2?MountedFiles::Refused:MountedFiles::Loading;})!=MountedFiles::Ready&&clock<hex::mountedFilesLimit+101,"and a state that keeps changing still ends");
}
int main(int argc,char** argv){
    checkDmmLayout();
    checkMountedFilesWait();
    checkApplyEntry();
    if(argc>1){
        std::ifstream input(argv[1],std::ios::binary);
        const std::vector<unsigned char> file((std::istreambuf_iterator<char>(input)),std::istreambuf_iterator<char>());
        hex::DmmLayout found{};
        check(hex::findDmmLayout(file,found),"the given DmmRuntime.asi has the known lookup code");
        std::printf("DmmRuntime: lookup %zx, path return %zx, files %zx, reader %zx, table %zx.\n",
            found.lookup,found.pathReturn,found.fileCount,found.looseReader,found.looseTable);
    }
    using namespace hex::appearance;
    check(versionWarning("Character Creator","de9b8b3acf79dce35d219cc9daf2f1daf7f6e482950cab389fc2dd4b8f236b32").empty(),"previously verified Character Creator remains recognized");
    check(versionWarning("Character Creator","9d78133641350e0776667efba765538c72cf37620a69f58cd8d9f8c44843f42b").empty(),"live-checked Character Creator 9.1.41 is recognized");
    check(versionWarning("Character Creator","331b0e06c89b347bfd08f83e88e83c2f8ba02c7c358dee36199410dd91cffe71").empty(),"live-checked Character Creator 9.1.42 is recognized");
    check(versionWarning("Character Creator","866a89c16e435eb767e03cc07e22120d599a6f4589fa393cbc1043497848fd35").empty(),"live-checked Character Creator 9.1.51 is recognized");
    check(versionWarning("Spouse Overhaul","a03f7fc4d41153f17b6b9dfddfd6025e2780bd6d30ca26de73975f4ebab7cf25").empty(),"live-checked Spouse Overhaul 0.7.1 is recognized");
    check(versionWarning("Character Creator","new").find("Character Creator has not been verified")!=std::string::npos,"unknown Character Creator warns with mod name");
    check(versionWarning("Spouse Overhaul","653a650945ee0fcfd5e3c70bf584b27a860bda88098e58e44abd4715b8df4513").empty(),"Spouse Overhaul 0.5.0 remains recognized");
    check(versionWarning("Spouse Overhaul","d0e4ee5165becebe75bcb24d253de4eef5b8b67ab1444e8420d82b8cc07f75da").empty(),"live-checked Spouse Overhaul 0.6.0 is recognized");
    check(versionWarning("Spouse Overhaul","new").find("Spouse Overhaul has not been verified")!=std::string::npos,"unknown Spouse Overhaul warns with mod name");
    auto* page=static_cast<unsigned char*>(VirtualAlloc(nullptr,4096,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));check(page!=nullptr,"allocate fixture");
    const auto owner=GetModuleHandleW(nullptr);const auto target=reinterpret_cast<void*>(&destination);
    jump(page,page+64);jump(page+64,target);
    const unsigned char stock[]{0x48,0x89,0x5c,0x24};
    std::memcpy(page+32,stock,sizeof stock);
    check(checkedEntry(page+32,stock),"stock write entry remains available");
    check(checkedEntry(page,stock,owner),"known appearance detour preserves a checked write entry");
    check(!checkedEntry(page,stock,GetModuleHandleW(L"kernel32.dll")),"unknown detour cannot enable writes");
    const unsigned char gameTail[]{0x48,0x8b,0xcf,0x45,0x33,0xc0,0x90};
    std::memcpy(page+16,gameTail,sizeof gameTail);
    check(checkedGameEntry(page,stock,16,gameTail)==GameEntry::Detoured,"an unlisted module can share the same callable game entry");
    page[16]=0x90;
    check(checkedGameEntry(page,stock,16,gameTail)==GameEntry::Unavailable,"a changed native continuation is not a compatible hook");
    check(entryIssue(page,"Outfit application").find("Outfit application failed the live instruction check.")!=std::string::npos,
          "a rejected entry reports the exact check");
    jump(page+64,reinterpret_cast<const void*>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"),"GetTickCount64")));
    const auto diagnosticOwner=hookOwnerName(page);
    check(!diagnosticOwner.empty()&&entryIssue(page,"Outfit application").find(diagnosticOwner)!=std::string::npos,
          "a rejected entry names the observed hook destination module");
    jump(page+64,target);
    std::memcpy(page+16,gameTail,sizeof gameTail);
    check(checkedGameEntry(page,stock,16,gameTail)==GameEntry::Detoured,"an executable hook is usable after the route recovers");
    check(knownJump(page,owner,nullptr),"bounded relay to recognized executable module");
    wchar_t image[1024]{};
    check(GetModuleFileNameW(owner,image,_countof(image))>0,"resolve the fixture module image name");
    const auto leaf=std::wcsrchr(image,L'\\');
    check(knownJumpTo(page,leaf?leaf+1:image)&&!knownJumpTo(page,L"unknown.asi"),"bind a relay to the expected image name only");
    check(knownJump(page,nullptr,owner),"second recognized module");
    check(!knownJump(page,GetModuleHandleW(L"kernel32.dll"),nullptr),"unrecognized module rejected");
    check(!knownJump(target,owner,nullptr),"unchanged entry is not accepted as a detour");
    jump(page+64,page);check(!knownJump(page,owner,nullptr),"cyclic relay rejected");
    check(entryIssue(page,"Outfit application").find("circular hook chain")!=std::string::npos,"a rejected chain reports the cycle");
    check(checkedGameEntry(page,stock,16,gameTail)==GameEntry::Unavailable,"an executable cycle is unusable");
    jump(page+64,reinterpret_cast<void*>(1));check(!knownJump(page,owner,nullptr),"invalid destination rejected");
    static unsigned char data[32]{};jump(page,data);check(!knownJump(page,owner,nullptr),"non-executable module data rejected");
    check(checkedGameEntry(page,stock,16,gameTail)==GameEntry::Unavailable,"a relay into non-executable data is rejected");
    jump(page,target);DWORD old{};check(VirtualProtect(page,4096,PAGE_NOACCESS,&old)!=FALSE,"protect fixture");
    check(!knownJump(page,owner,nullptr),"inaccessible entry rejected");VirtualFree(page,0,MEM_RELEASE);
    std::puts("PASS: informational version warnings, executable hooks without a name allowlist, rejection of changed native code, and route recovery.");
}
