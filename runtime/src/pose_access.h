#pragma once
#include "shaping.h"
#include <cstdint>
#include <string>
#include <string_view>
#include <vector>
namespace hex {
// Where the game's animation upload reads a model's parts: the model's palette index, the upload's matrix stream,
// and the sizes of a mesh record and of a part's skinning record. Game build 6b196c20 moved the first two and grew
// the mesh record, so they are read out of the upload's own first instructions once its address is known (as
// F.A.P.S does); until then, and where the code differs, 2.06's values.
struct UploadLayout{uint32_t modelPalette=0x2bc,uploadStream=0x3e8,meshRecord=0x80,partRecord=0x7c;};
UploadLayout uploadLayout();
struct ActorIdentity {int witch=-1;uint32_t recordKey=0;char name[96]{};uintptr_t actor=0;bool northernLook=false;};  // northernLook: Bari in the north, who has a body of her own
struct PosePart {
    uintptr_t part=0;
    uintptr_t skeleton=0;
    std::vector<uintptr_t> renderParts;
    PoseMatrix* destination=nullptr;
    std::vector<ShapeBone> bones;
    std::vector<PoseMatrix> source;
    std::vector<PoseMatrix> animation;
};
bool readWitchIdentity(HMODULE surgery,void* actor,ActorIdentity& identity,int (*addonLookup)(std::string_view)=nullptr);
bool readWardrobeIdentity(void* actor,ActorIdentity& identity);
bool readContextWitchIdentity(HMODULE surgery,void* context,ActorIdentity& identity,int (*addonLookup)(std::string_view)=nullptr);
bool capturePoseParts(void* upload,void* model,std::vector<PosePart>& parts,std::string& error);
bool poseBytesEqual(const PoseMatrix* address,const std::vector<PoseMatrix>& expected);
bool readPoseBytes(const PoseMatrix* address,size_t count,std::vector<PoseMatrix>& output);
bool writePoseBytes(PoseMatrix* address,const std::vector<PoseMatrix>& value);
bool capturePhysicsSource(void* skeleton,const PoseMatrix* source,uint32_t count,
                          std::vector<ShapeBone>& bones,std::vector<PoseMatrix>& pose);
}
