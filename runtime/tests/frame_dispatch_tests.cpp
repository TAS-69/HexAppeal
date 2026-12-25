#include <cstdint>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <intrin.h>
#include <Windows.h>
#include <MinHook.h>
#include "hooks/frame_dispatch.h"
#include "appearance_hooks.h"
extern "C" {
void* HexFrameOriginal=nullptr;
void* HexFrameCallOriginalA=nullptr;
void* HexFrameCallOriginalB=nullptr;
void* HexWardrobeHudOriginal=nullptr;
void* HexWardrobeApplyContinuation=nullptr;
uint32_t HexWardrobeApplyReplay=15,HexWardrobeApplyFrame=0;
alignas(4) volatile LONG HexWardrobeHideHud=0;
void HexFrameEntry();
void HexFrameCallA();
void HexFrameCallB();
void HexWardrobeHudEntry();
uint64_t HexWardrobeApplyStock(uint64_t node,uint64_t removals,uint64_t additions,uint8_t flag);
}
volatile uint64_t calls=0;
volatile double sideEffect=0;
extern "C" __declspec(noinline) void HexFrameCallback() noexcept {
    ++calls;sideEffect=std::sqrt(double(calls)+.125)*1.23456;
    const auto value=_mm_set1_ps(float(sideEffect));
    volatile float buffer[4];_mm_storeu_ps(const_cast<float*>(buffer),value);
    _ReadWriteBarrier();
}
__declspec(noinline) uint64_t integers(uint64_t a,double b,float c,uint64_t d,uint64_t fifth,uint64_t sixth) {
    return a^uint64_t(b*1000)^uint64_t(c*10000)^(d<<7)^(fifth<<17)^(sixth<<33);
}
__declspec(noinline) double floats(double a,float b,double c,float d,double fifth) {
    return a+double(b)*3+c*5+double(d)*7+fifth*11;
}
static bool checkedCallSites(){
    auto* page=static_cast<unsigned char*>(VirtualAlloc(nullptr,4096,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));
    if(!page)return false;
    const unsigned char function[]={0x48,0x8d,0x41,0x25,0xc3}; // return first argument + 37
    std::memcpy(page+128,function,sizeof function);
    const unsigned char caller[]={0x48,0x83,0xec,0x28,0xe8,0,0,0,0,0x48,0x83,0xc4,0x28,0xc3};
    const auto writeCaller=[&](int offset,int target){
        std::memcpy(page+offset,caller,sizeof caller);
        const int32_t distance=target-offset-9;
        std::memcpy(page+offset+5,&distance,sizeof distance);
    };
    writeCaller(0,128);
    writeCaller(64,128);
    const unsigned char hudFunction[]={0x44,0x89,0xc8,0x44,0x29,0xc0,0xc3}; // return last - first
    std::memcpy(page+256,hudFunction,sizeof hudFunction);
    const unsigned char outfitContinuation[]={0x48,0x8b,0x44,0x24,0x18,0x4c,0x0f,0xb6,0x54,0x24,0x20,
        0x4c,0x31,0xd0,0x48,0x31,0xc8,0x48,0x31,0xd0,0xc3};
    std::memcpy(page+320,outfitContinuation,sizeof outfitContinuation);
    HexWardrobeApplyContinuation=page+320;
    writeCaller(192,256);
    FlushInstructionCache(GetCurrentProcess(),page,4096);
    using Caller=uint64_t(*)(uint64_t);
    const auto first=reinterpret_cast<Caller>(page);
    const auto second=reinterpret_cast<Caller>(page+64);
    const auto hud=reinterpret_cast<unsigned(*)(void*,void*,unsigned,unsigned)>(page+192);
    unsigned char firstCall[5],secondCall[5];
    std::memcpy(firstCall,page+4,sizeof firstCall);
    std::memcpy(secondCall,page+68,sizeof secondCall);
    bool passed=first(5)==42&&second(10)==47&&hud(nullptr,nullptr,3,9)==6&&
        HexWardrobeApplyStock(0x102030405ull,0x794260125ull,0x12278fa13ull,0xa9)==
            (0x102030405ull^0x794260125ull^0x12278fa13ull^0xa9)&&MH_Initialize()==MH_OK;
    if(passed){
        passed=MH_CreateHook(page+9,reinterpret_cast<void*>(&HexFrameCallA),&HexFrameCallOriginalA)==MH_OK&&
            MH_CreateHook(page+73,reinterpret_cast<void*>(&HexFrameCallB),&HexFrameCallOriginalB)==MH_OK&&
            MH_QueueEnableHook(page+9)==MH_OK&&MH_QueueEnableHook(page+73)==MH_OK&&MH_ApplyQueued()==MH_OK&&
            std::memcmp(page+4,firstCall,sizeof firstCall)==0&&std::memcmp(page+68,secondCall,sizeof secondCall)==0&&
            first(5)==42&&second(10)==47&&calls==20002&&std::isfinite(sideEffect);
        if(passed)passed=MH_CreateHook(page+196,reinterpret_cast<void*>(&HexWardrobeHudEntry),&HexWardrobeHudOriginal)==MH_OK&&
            MH_EnableHook(page+196)==MH_OK&&hud(nullptr,nullptr,3,9)==6;
        InterlockedExchange(&HexWardrobeHideHud,1);
        if(passed)passed=hud(nullptr,nullptr,3,9)==0;
        InterlockedExchange(&HexWardrobeHideHud,0);
        if(passed)passed=MH_DisableHook(page+196)==MH_OK&&hud(nullptr,nullptr,3,9)==6;
        MH_Uninitialize();
    }
    HexWardrobeApplyContinuation=nullptr;
    VirtualFree(page,0,MEM_RELEASE);
    return passed;
}
// What the game's outfit function has at +44, where its stack check runs, for each way in.
struct ApplyState{uint64_t rax,rbp,rcx,rdx,r8,r9,saved[7],returns,homeRcx,homeRbx,homeR8,homeR9;};
static ApplyState seen{};static uint64_t seenAt=0;
extern "C" __declspec(noinline) void captureApply(const ApplyState* state){seen=*state;seenAt=reinterpret_cast<uint64_t>(state);}
using ApplyCall=uint64_t(*)(uint64_t,uint64_t,uint64_t,uint8_t);
__declspec(noinline) static bool applyAs(ApplyCall call,uint32_t frame){
    // New arguments each time: the stack still holds the last call's, which would hide one that isn't stored.
    static uint64_t turn=0;++turn;
    const uint64_t node=0x102030405ull*turn,removals=0x794260125ull*turn,additions=0x12278fa13ull*turn;const auto flag=uint8_t(0xa9+turn);
    seen={};call(node,removals,additions,flag);
    // The saved registers end 56 bytes below the return address and RBP is set from there; 48 bytes are the capture's own.
    const bool ok=seen.rax==frame&&seen.rbp==seenAt+48+0x100-frame&&seen.rcx==node&&seen.rdx==removals&&
        seen.r8==additions&&uint8_t(seen.r9)==flag&&seen.homeR8==additions&&uint8_t(seen.homeR9)==flag;
    return ok&&seen.homeRcx==node;
}
// Another mod's hook at each later instruction runs on the way, whether or not one covers the entry.
static bool laterHooksRun(unsigned char* page,const hex::appearance::ApplyPrologue& stock){
    using namespace hex::appearance;
    auto* relay=page+512;auto* count=reinterpret_cast<uint32_t*>(page+1024);
    unsigned char original[64];std::memcpy(original,page,sizeof original);
    bool passed=true;
    for(const bool below:{false,true})for(const size_t at:applyInstructions){
        if(at<15||at>applyPrologueSize)continue;
        size_t end=applyPrologueSize+5;for(const auto next:applyInstructions)if(next>=at+5&&next<=applyPrologueSize){end=next;break;}
        std::memcpy(page,original,sizeof original);*count=0;
        const auto jump=[](unsigned char* from,const unsigned char* to){*from=0xe9;const auto distance=int32_t(to-(from+5));std::memcpy(from+1,&distance,4);};
        relay[0]=0xff;relay[1]=0x05;const auto counter=int32_t(reinterpret_cast<unsigned char*>(count)-(relay+6));std::memcpy(relay+2,&counter,4);
        std::memcpy(relay+6,original+at,end-at);jump(relay+6+end-at,page+end);
        std::memset(page+at,0xcc,end-at);jump(page+at,relay);
        if(below)std::memset(page,0xcc,5);  // the entry's own hook is never run
        const auto live=inspectApplyEntry(page,stock);
        FlushInstructionCache(GetCurrentProcess(),page,4096);
        joinApplyEntry(page,stock,live);
        passed=passed&&live.resume==15&&applyAs(&HexWardrobeApplyStock,stock.frame)&&*count==1;
    }
    std::memcpy(page,original,sizeof original);
    return passed;
}
static bool replayedApplyEntry(){
    auto* page=static_cast<unsigned char*>(VirtualAlloc(nullptr,4096,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));
    if(!page)return false;
    unsigned char tail[]={0x41,0x51,0x41,0x50,0x52,0x51,0x55,0x50,0x48,0x89,0xe1,0x48,0x83,0xec,0x20,0x48,0xb8,0,0,0,0,0,0,0,0,0xff,0xd0,
        0x48,0x83,0xc4,0x50,0x41,0x5f,0x41,0x5e,0x41,0x5d,0x41,0x5c,0x5f,0x5e,0x5d,0xc3};
    const auto capture=&captureApply;std::memcpy(tail+17,&capture,sizeof capture);
    using namespace hex::appearance;
    bool passed=true;
    for(const bool expanded:{false,true}){
        const ApplyPrologue stock(expanded);
        std::memcpy(page,stock.bytes,applyPrologueSize);std::memcpy(page+applyPrologueSize,tail,sizeof tail);
        FlushInstructionCache(GetCurrentProcess(),page,4096);
        passed=passed&&applyAs(reinterpret_cast<ApplyCall>(page),stock.frame)&&laterHooksRun(page,stock);
        for(const size_t resume:{15,20,31,39,44}){
            std::memset(page,0xcc,resume);  // running any byte a hook may cover stops the test
            FlushInstructionCache(GetCurrentProcess(),page,4096);
            // The game's call to its stack check stands in for the capture: joining at +39 and +44 depends on it.
            const unsigned char call[]={0xe8,0xcf,3,0,0,0x48,0x2b,0xe0},stackCheck[]={0x48,0x83,0xec,0x10,0x4c,0x89,0x14,0x24,0x4c,0x89,0x5c,0x24,0x08,0x4d,0x33,0xdb};
            std::memcpy(page+1024,stackCheck,sizeof stackCheck);std::memcpy(page+applyPrologueSize,call,sizeof call);
            const auto live=inspectApplyEntry(page,stock);std::memcpy(page+applyPrologueSize,tail,sizeof call);
            HexWardrobeApplyReplay=HexWardrobeApplyFrame=0;joinApplyEntry(page,stock,live);
            passed=passed&&live.resume==resume;
            passed=passed&&applyAs(&HexWardrobeApplyStock,stock.frame);
        }
        // The register saves are the game's own, in its order.
        const auto* code=reinterpret_cast<const unsigned char*>(&HexWardrobeApplyStock);bool same=false;
        if(code[0]==0xe9){int32_t distance;std::memcpy(&distance,code+1,4);code+=5+distance;}
        for(size_t i=0;i<64;++i)same=same||!std::memcmp(code+i,stock.bytes+20,11);
        passed=passed&&same&&!std::memcmp(code,stock.bytes,5);
    }
    HexWardrobeApplyContinuation=nullptr;HexWardrobeApplyReplay=15;
    VirtualFree(page,0,MEM_RELEASE);
    return passed;
}
int main() {
    for(uint64_t i=1;i<10001;++i){
        HexFrameOriginal=reinterpret_cast<void*>(&integers);
        const auto invoke=reinterpret_cast<decltype(&integers)>(&HexFrameEntry);
        if(invoke(i,2.125f,3.625f,i+12,0x123456789,i*101)!=integers(i,2.125f,3.625f,i+12,0x123456789,i*101))return 1;
        HexFrameOriginal=reinterpret_cast<void*>(&floats);
        const auto invokeFloat=reinterpret_cast<decltype(&floats)>(&HexFrameEntry);
        if(invokeFloat(i*.25f,2.5f,3.75,4.125f,7.25)!=floats(i*.25f,2.5f,3.75,4.125f,7.25))return 2;
    }
    if(calls!=20000||!std::isfinite(sideEffect))return 3;
    if(!checkedCallSites())return 4;
    if(!replayedApplyEntry())return 5;
    using hex::moveFrameJob;
    constexpr auto idle=hex::frameIdleHandover;
    static_assert(moveFrameJob(true,false,100,100)&&moveFrameJob(true,true,100,100));
    static_assert(!moveFrameJob(false,false,100+idle-1,100)&&moveFrameJob(false,false,100+idle,100));
    static_assert(!moveFrameJob(false,true,100+idle*10,100)&&!moveFrameJob(false,false,99,100));
    puts("PASS: frame dispatch and outfit application preserve native arguments, from every place the outfit function can be joined. HUD suppression affects only the selected call.");
}
