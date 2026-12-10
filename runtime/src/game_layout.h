#pragma once
#include <Windows.h>
#include <atomic>
#include <cstdint>
#include <string_view>

namespace hex {
struct GameLayout {
    uint32_t timeStamp,imageSize,checkSum;
    const char* digest;
    uintptr_t frameDispatch,visibilityObserver,visibilitySet,visibilityGet,internString;
    uintptr_t rebuildAppearance,mergeAppearance,copyPart,releaseWrapper,destroyRecord,copyRecord,applyAppearance;
    uintptr_t actor,control,skinned,skinGlobal,node,controller,loaderGlobal,appearance,emptyWrapper,emptyRecord;
    uintptr_t actorManagerGlobal=0,actorManager=0,actorContainer=0,playerActor=0;
    uintptr_t frameCalls[2]{};
    uintptr_t hudCall=0,hudSubmit=0;
    uintptr_t characterInfo=0;
    bool expandedRecords=false;
};

inline constexpr uint32_t expandedRecordBuild=0x6b07e5e9;
inline constexpr uint32_t expandedRecordImageSize=0x13d05000;
inline constexpr uint32_t expandedRecordChecksum=0x1380bc2b;

inline constexpr GameLayout layouts[]={
    {0x6af5d198,0x144e9000,0x13ff2bd0,"8be67178d9b9a149c361a731051665e0ba4d441e250ae1dfe645bd6e524345c8",
     0x414c490,0xb9bf80,0x3043cf0,0x3043da0,0x14de770,
     0x82d7f0,0x2f94ce0,0x5477a0,0x3e6f50,0x536660,0x549710,0x2f8c200,
     0x5991108,0x59c1660,0x5f850f0,0x7246a40,0x5f7be58,0x59a9548,0x7160288,0x5dff260,0x6f29f48,0x6f14108,
     0,0,0,0,{0xb4a0c9,0xb4b747},0x390610e,0x42811b0},
    {0x6afdc0cf,0x13c7e000,0x13787b92,"dfcf5c507d09aa0e09cf9766db866fd1e7cf513b9dd7fdc72a8f121ba2d9a9d5",
     0x4150980,0xb9c9d0,0x3048240,0x30482f0,0x14e02f0,
     0x82df10,0x2f99230,0x547bb0,0x3e7360,0x536a70,0x549b20,0x2f90750,
     0x5995cb8,0x59c6748,0x5f8a010,0x724cbe0,0x5f80df0,0x59ae640,0x7166348,0x5e047f8,0x6f2ff48,0x6f1a108,
     0x724be30,0x59c7a08,0x598cb20,0x59961d0,{0xb4aa09,0xb4c087},0x390a65e,0x4285750,0x724c4b0}
};

constexpr const GameLayout* findGameLayout(uint32_t stamp,uint32_t size,uint32_t checksum){
    for(const auto& layout:layouts)if(layout.timeStamp==stamp&&layout.imageSize==size&&layout.checkSum==checksum)return &layout;
    return nullptr;
}

// Offline tests run outside the game and select a checked layout here.
// The game never sets it.
inline const GameLayout*& testGameLayout(){static const GameLayout* layout=nullptr;return layout;}

// A build missing from the table can still be served by code-signature
// lookup (game_signatures.cpp). Its layout is published here once found.
inline std::atomic<const GameLayout*>& signatureGameLayout(){static std::atomic<const GameLayout*> layout{nullptr};return layout;}
// False while signature lookup runs; background workers wait for it.
// The animation upload's RVA once signature lookup found it (0 until then): pose_access.cpp reads from its code
// where a model's parts are (uploadLayout).
inline std::atomic<uintptr_t>& poseUploadAddress(){static std::atomic<uintptr_t> address{0};return address;}
inline std::atomic<bool>& gameLayoutSettled(){static std::atomic<bool> settled{true};return settled;}
// [Development] ForceSignatureLayout=1: ignore the table to test the lookup on a known build.
inline std::atomic<bool>& ignoreGameLayoutTable(){static std::atomic<bool> ignore{false};return ignore;}
inline void waitForGameLayout(){while(!gameLayoutSettled().load(std::memory_order_acquire))Sleep(50);}

inline const GameLayout* tableGameLayout(){
    static const auto* layout=[]() -> const GameLayout* {
        const auto* game=reinterpret_cast<const unsigned char*>(GetModuleHandleW(nullptr));
        if(!game)return nullptr;
        const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(game);
        if(dos->e_magic!=IMAGE_DOS_SIGNATURE||dos->e_lfanew<=0||dos->e_lfanew>0xf00)return nullptr;
        const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(game+dos->e_lfanew);
        if(nt->Signature!=IMAGE_NT_SIGNATURE||nt->FileHeader.Machine!=IMAGE_FILE_MACHINE_AMD64)return nullptr;
        return findGameLayout(nt->FileHeader.TimeDateStamp,nt->OptionalHeader.SizeOfImage,nt->OptionalHeader.CheckSum);
    }();
    return layout;
}

inline const GameLayout* loadedGameLayout(){
    if(const auto* selected=testGameLayout())return selected;
    if(!ignoreGameLayoutTable().load(std::memory_order_acquire))
        if(const auto* known=tableGameLayout())return known;
    return signatureGameLayout().load(std::memory_order_acquire);
}

// An unrecognised build gets an empty layout, never another build's
// addresses: every address is 0, so identity checks fail and callers that
// would call game code check loadedGameLayout() first.
inline constexpr GameLayout noGameLayout{};
inline const GameLayout& gameLayout(){
    const auto* layout=loadedGameLayout();
    return layout?*layout:noGameLayout;
}

inline bool checkedGameDigest(std::string_view digest){
    for(const auto& layout:layouts)if(digest==layout.digest)return true;
    return digest=="ea2d84d947521332b002359818960ffd97765f37b447503d8a1efad4040269c8"||  // Steam 2.06.00
        digest=="08d72c2b1a7c938c50ff17b328b7f6719ccf84cefd58c67ae8d0e68676a4f954"||         // Steam 2.06.01
        digest=="9a3c2ea9edebd115a3bbeb5691d335d47c82fb864f604b0ed93129cf2b3acfe3";          // Steam, 10 December 2026 update
}
// Steam 2.06.01 is found by code signature and was checked in game.
inline constexpr bool steam20601(uint32_t stamp,uint32_t imageSize,uint32_t checksum){
    return stamp==0x6b0d18e9&&imageSize==0x142f3000&&checksum==0x13def4e8;
}
// Steam's 10 December 2026 update (build 6b196c20) is found by code signature plus classes learned in game, and was
// checked in game with 1.2.1.
inline constexpr bool steamUpdate20261210(uint32_t stamp,uint32_t imageSize,uint32_t checksum){
    return stamp==0x6b196c20&&imageSize==0x13ba7000&&checksum==0x136a3117;
}

// These accessors are used inside callers' guarded reads. Both formats store
// a pointer to the decoded record, which can be null before the game loads it.
inline uint32_t databaseRecordCount(uintptr_t table){
    return table?*reinterpret_cast<const uint32_t*>(table+(gameLayout().expandedRecords?0x20:0x28)):0;
}
inline uintptr_t databaseRecordStorage(uintptr_t table){
    return table?*reinterpret_cast<const uintptr_t*>(table+(gameLayout().expandedRecords?0x18:0x20)):0;
}
inline uintptr_t databaseRecordAt(uintptr_t storage,uint32_t index){
    if(!storage)return 0;
    const auto offset=gameLayout().expandedRecords?size_t(index)*0x30+0x20:size_t(index)*0x18+8;
    return *reinterpret_cast<const uintptr_t*>(storage+offset);
}
}
