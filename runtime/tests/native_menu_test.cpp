#include "runtime.h"
#include "shaping.h"
#include <cstddef>
#include <cstring>
#include <iostream>
#include <stdexcept>

static void checkStatureInPlace(){
    hex::Profile profile;
    profile.height=.7f;
    const hex::PoseMatrix matrix{1,0,0,0,0,1,0,0,0,0,1,0,3,2,1,1};
    const std::vector<hex::PoseMatrix> base{matrix,matrix};
    auto inPlace=base;
    std::vector<hex::PoseMatrix> separate;
    std::string error;
    if(!hex::applyStature(profile,base,separate,error)||!hex::applyStature(profile,inPlace,inPlace,error)||
       inPlace!=separate||inPlace==base)throw std::runtime_error("in-place stature differs from the checked pose");
    inPlace[1][3]=1.0f;
    const auto before=inPlace;
    if(hex::applyStature(profile,inPlace,inPlace,error)||inPlace!=before)
        throw std::runtime_error("a rejected stature pose partially changed its input");
}

// Each inspected build: the interface addresses Hex Appeal must find, and the menu flags only the test reads
// (the plugin uses the export).
struct InspectedBuild {const char* digest;const char* name;hex::SurgeryLayout layout;size_t initialized,window,visible;};
constexpr InspectedBuild inspected[]={
    {"92d7cab4e244004ea433d1079c42288a985627fce9cb585844030282e591f009","Instant Surgery 0.9.6",
     {0x11E90,0x18D70,0xE960,0x12A80,0x13140,0x17D30,0x17FB0,0xC4900,0x129B70,0x129A80,0x12A730,false},0x1CD4A0,0x1CD5E0,0x1CD028},
    {"4be9e97f9c8c01e7927893f82d0d69c1072c0b79ab77d27de2f898a0601277ae","Instant Surgery Remake 1.0.1",
     {0x12370,0x19460,0xEE00,0x130A0,0x13760,0x183B0,0x18630,0xC9900,0x132BB0,0x132AC0,0x133780,true},0x1D64F0,0x1D6630,0x1D6078},
    {"76cd53464b3fea89addc45312029de4d42c1c3155b20c1e3c17f2a8c85ebda45","Instant Surgery Remake 1.0.2",
     {0x12370,0x194A0,0xEE00,0x130D0,0x13790,0x183F0,0x18670,0xC9900,0x132BB0,0x132AC0,0x133780,true},0x1D64F0,0x1D6630,0x1D6078}};
static void checkLayout(const InspectedBuild& build){
    const auto& found=hex::surgeryLayout();
    if(found.discovered!=build.layout.discovered)throw std::runtime_error("the wrong interface table was selected");
    if(std::memcmp(&found,&build.layout,offsetof(hex::SurgeryLayout,discovered))!=0)throw std::runtime_error("an interface address differs from the inspected build");
}
// For a build not listed above: the addresses the signature probe found, to inspect and list it.
static void printLayout(){
    const auto& l=hex::surgeryLayout();
    std::cout<<std::hex<<std::uppercase<<"Found layout: {0x"<<l.identity<<",0x"<<l.update<<",0x"<<l.deform<<",0x"<<l.resolve<<",0x"<<
        l.contextActor<<",0x"<<l.convert<<",0x"<<l.resolveProfile<<",0x"<<l.names<<",0x"<<l.macros<<",0x"<<l.minimumScale<<",0x"<<
        l.lock<<","<<(l.discovered?"true":"false")<<"}\n"<<std::dec<<std::nouppercase;
}

int wmain(int argc,wchar_t** argv){try{
    if(argc!=2&&argc!=3)throw std::runtime_error("dependency-copy path required");
    const bool onlyProbe=argc==3&&std::wstring_view(argv[2])==L"--probe-only";
    checkStatureInPlace();
    const auto digest=hex::sha256(argv[1]);
    const InspectedBuild* build=nullptr;
    for(const auto& candidate:inspected)if(digest==candidate.digest)build=&candidate;
    HMODULE m=LoadLibraryExW(argv[1],nullptr,DONT_RESOLVE_DLL_REFERENCES);
    if(!m)throw std::runtime_error("test image mapping failed");
    std::string error;
    if(!hex::probeSurgeryObserver(m,error)||!hex::probeSurgeryShaping(m,error))throw std::runtime_error(error);
    if(!onlyProbe&&!build){printLayout();throw std::runtime_error("unrecognized dependency");}
    if(onlyProbe){
        auto* instruction=reinterpret_cast<unsigned char*>(m)+hex::surgeryLayout().deform;
        DWORD protection=0;
        if(!VirtualProtect(instruction,1,PAGE_EXECUTE_READWRITE,&protection))throw std::runtime_error("fixture page could not be written");
        const auto original=*instruction;
        *instruction=static_cast<unsigned char>(original^1);
        // A build found by signature is refused whole; 0.9.6 keeps its separately checked observer.
        const bool isolated=hex::surgeryLayout().discovered?!hex::probeSurgeryObserver(m,error):
            hex::probeSurgeryObserver(m,error)&&!hex::probeSurgeryShaping(m,error);
        *instruction=original;
        DWORD unused=0;
        VirtualProtect(instruction,1,protection,&unused);
        FreeLibrary(m);
        if(!isolated)throw std::runtime_error("a changed shaping interface was handled incorrectly");
        std::cout<<"PASS: unknown checksum accepted with compatible native signatures; a changed shaping signature is refused"<<
            (hex::surgeryLayout().discovered?"":" and leaves the observer usable")<<". No plugin code executed.\n";
        return 0;
    }
    checkLayout(*build);
    auto fn=reinterpret_cast<void*>(GetProcAddress(m,"ModHubMenuV1"));
    if(!fn)throw std::runtime_error("menu export absent");
    auto base=reinterpret_cast<unsigned char*>(m);
    auto& initialized=*reinterpret_cast<unsigned char*>(base+build->initialized);
    auto& window=*reinterpret_cast<uintptr_t*>(base+build->window);
    auto& visible=*reinterpret_cast<unsigned char*>(base+build->visible);
    initialized=0;window=0;visible=0;
    if(hex::callMenu(fn,0,0)!=0||hex::callMenu(fn,3,0)!=0||visible!=0)throw std::runtime_error("not-ready guard failed");
    initialized=1;window=1;
    if(hex::callMenu(fn,0,0)!=1)throw std::runtime_error("ready command failed");
    if(hex::callMenu(fn,3,0)!=1||visible!=1)throw std::runtime_error("open command failed");
    if(hex::callMenu(fn,4,0)!=1||visible!=0)throw std::runtime_error("close command failed");
    FreeLibrary(m);
    std::cout<<"PASS: actual "<<build->name<<" interface addresses, menu export ABI and ready/open/close behavior in an isolated image.\nDllMain, game hooks, editor rendering and body deformation were not executed.\n";
    return 0;
}catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}}
