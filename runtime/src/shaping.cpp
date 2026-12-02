#include "shaping.h"
#include "runtime.h"
#include "hex_presets.h"
#include "native_interface.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <fstream>
#include <locale>
#include <sstream>
#include <Psapi.h>

namespace hex {
bool applyStature(const Profile& profile,const std::vector<PoseMatrix>& input,std::vector<PoseMatrix>& output,std::string& error) {
    if(!profile.valid()||input.empty()){error="Invalid stature input";return false;}
    const float amount=linkedStature(profile);
    for(const auto& matrix:input) {
        for(float value:matrix)if(!std::isfinite(value)){error="Non-finite stature pose";return false;}
        if(std::fabs(matrix[3])>.0001f||std::fabs(matrix[7])>.0001f||std::fabs(matrix[11])>.0001f||std::fabs(matrix[15]-1.f)>.0001f){error="Unsupported stature matrix";return false;}
    }
    if(&output!=&input)output=input;
    if(amount!=0.f){
        const float scale=1.f+.10f*amount;
        for(auto& matrix:output)
            for(size_t row=0;row<4;++row)
                for(size_t axis=0;axis<3;++axis)matrix[row*4+axis]*=scale;
    }
    return true;
}
uint64_t statureStamp(uint64_t value,const Profile& profile) {
    const auto amount=linkedStature(profile);if(amount==0.f)return value;
    uint32_t bits=0;memcpy(&bits,&amount,sizeof(bits));
    value^=0x4845585354415455ull;
    for(unsigned i=0;i<4;++i){value^=(bits>>(i*8))&255u;value*=1099511628211ull;}
    return value?value:1;
}
namespace {
// Instant Surgery 0.9.6.
SurgeryLayout activeLayout{0x11E90,0x18D70,0xE960,0x12A80,0x13140,0x17D30,0x17FB0,0xC4900,0x129B70,0x129A80,0x12A730,false};
struct Lock {
    PSRWLOCK value;
    explicit Lock(unsigned char* base):value(reinterpret_cast<PSRWLOCK>(base+activeLayout.lock)){AcquireSRWLockExclusive(value);}
    ~Lock(){ReleaseSRWLockExclusive(value);}
};
struct NativeVector {const unsigned char* first;const unsigned char* end;const unsigned char* capacity;};
std::string nativeString(const unsigned char* p) {
    const auto size=*reinterpret_cast<const size_t*>(p+16),capacity=*reinterpret_cast<const size_t*>(p+24);
    if(size>128||capacity<size)return {};
    return std::string(capacity>15?*reinterpret_cast<const char*const*>(p):reinterpret_cast<const char*>(p),size);
}
bool number(const std::string& text,float& result){std::istringstream in(text);in.imbue(std::locale::classic());char tail;return bool(in>>result)&&!(in>>tail)&&std::isfinite(result);}
bool bytesMatch(const unsigned char* input,const unsigned char* expected,size_t count){__try{return !std::memcmp(input,expected,count);}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
template<size_t Length> struct SurgeryEntry {size_t offset;unsigned char bytes[Length];};
constexpr SurgeryEntry<48> observerEntries[]={
    {0x11e90,{0x48,0x89,0x4c,0x24,0x08,0x53,0x48,0x81,0xec,0x90,0x00,0x00,0x00,0x48,0x8b,0xd9,
              0x48,0x8d,0x4c,0x24,0x20,0xe8,0xe6,0x00,0x00,0x00,0x0f,0x10,0x00,0x0f,0x11,0x03,
              0x0f,0x10,0x48,0x10,0x0f,0x11,0x4b,0x10,0x0f,0x10,0x40,0x20,0x0f,0x11,0x43,0x20}},
    {0x18d70,{0x48,0x89,0x5c,0x24,0x20,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,
              0x48,0x8d,0xac,0x24,0x90,0xfb,0xff,0xff,0x48,0x81,0xec,0x70,0x05,0x00,0x00,0x48,
              0x8b,0x05,0xea,0xf8,0x10,0x00,0x48,0x33,0xc4,0x48,0x89,0x85,0x60,0x04,0x00,0x00}}};
constexpr SurgeryEntry<16> shapingEntries[]={
    {0xe960,{0x40,0x55,0x53,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8d,0xac}},
    {0x12a80,{0x48,0x89,0x5c,0x24,0x18,0x55,0x56,0x41,0x57,0x48,0x83,0xec,0x70,0x80,0xb9,0x40}},
    {0x13140,{0x48,0x83,0xec,0x28,0xe8,0xd7,0x59,0x00,0x00,0xeb,0x02,0x33,0xc0,0x48,0x83,0xc4}},
    {0x17d30,{0x48,0x83,0xec,0x58,0x0f,0x29,0x7c,0x24,0x40,0x0f,0x28,0xf9,0x44,0x0f,0x29,0x44}},
    {0x17fb0,{0x48,0x89,0x5c,0x24,0x08,0x48,0x89,0x6c,0x24,0x18,0x48,0x89,0x74,0x24,0x20,0x57}}};
template<size_t Length,size_t N>
bool hasSurgeryEntries(HMODULE module,const SurgeryEntry<Length> (&entries)[N],size_t minimumSize){
    MODULEINFO info{};
    if(!module||!GetModuleInformation(GetCurrentProcess(),module,&info,sizeof info)||info.SizeOfImage<minimumSize)return false;
    const auto* image=reinterpret_cast<const unsigned char*>(module);
    for(const auto& entry:entries){
        if(entry.offset+sizeof entry.bytes>info.SizeOfImage)return false;
        const auto* address=image+entry.offset;
        if(!executablePluginFunction(module,address)||!bytesMatch(address,entry.bytes,sizeof entry.bytes))return false;
    }
    return true;
}
// Other builds of the same code, such as Instant Surgery Remake, keep these functions elsewhere.
// Each pattern must match once. A non-zero 'end' reads the RIP-relative operand instead.
struct SurgeryPattern {uint32_t SurgeryLayout::*field;const char* text;size_t operand,end;};
constexpr SurgeryPattern surgeryPatterns[]={
    {&SurgeryLayout::identity,"48 89 4C 24 08 53 48 81 EC 90 00 00 00 48 8B D9 48 8D 4C 24 20 E8 ?? ?? ?? ?? 0F 10 00 0F 11 03",0,0},
    {&SurgeryLayout::update,"48 89 5C 24 20 55 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 90 FB FF FF 48 81 EC 70 05 00 00",0,0},
    {&SurgeryLayout::deform,"40 55 53 56 57 41 54 41 55 41 56 41 57 48 8D AC 24 ?? 61 FF FF B8 ?? 9F 00 00 E8 ?? ?? ?? ?? 48 2B E0",0,0},
    {&SurgeryLayout::resolve,"48 89 5C 24 18 55 56 41 57 48 83 EC 70 80 B9 40 03 00 00 00 4C 8D 3D ?? ?? ?? ?? 41 8B E8 48 63 DA",0,0},
    {&SurgeryLayout::contextActor,"48 83 EC 28 E8 ?? ?? ?? ?? EB 02 33 C0 48 83 C4 28 C3",0,0},
    {&SurgeryLayout::convert,"48 83 EC 58 0F 29 7C 24 40 0F 28 F9 44 0F 29 44 24 30 44 0F 29 4C 24 20 E8 ?? ?? ?? ?? F3 0F 59 05",0,0},
    {&SurgeryLayout::resolveProfile,"48 89 5C 24 08 48 89 6C 24 18 48 89 74 24 20 57 41 54 41 55 41 56 41 57 48 81 EC D0 03 00 00",0,0},
    {&SurgeryLayout::names,"4C 8D 25 ?? ?? ?? ?? F3 44 0F 10 25 ?? ?? ?? ?? 33 F6 F3 44 0F 10 35 ?? ?? ?? ?? F3 44 0F 10 0D",3,7},
    {&SurgeryLayout::macros,"4C 8B 05 ?? ?? ?? ?? 45 0F 57 C9 F3 44 0F 10 15 ?? ?? ?? ?? 49 2B C8 48 F7 E9",3,7},
    {&SurgeryLayout::minimumScale,"F3 0F 11 05 ?? ?? ?? ?? 48 83 C4 28 C3",4,8},
    {&SurgeryLayout::lock,"48 8D 0D ?? ?? ?? ?? FF 15 ?? ?? ?? ?? 4C 8B C3 48 8B D7 48 8B CE E8 ?? ?? ?? ?? 48 8D 0D",3,7}};
int findPattern(const unsigned char* first,size_t size,const int* pattern,size_t length,size_t* found) {
    __try {
        int count=0;
        for(size_t i=0;i+length<=size;++i) {
            size_t j=0;
            while(j<length&&(pattern[j]<0||first[i+j]==pattern[j]))++j;
            if(j==length){*found=i;if(++count>1)break;}
        }
        return count;
    } __except(EXCEPTION_EXECUTE_HANDLER){return -1;}
}
bool discoverSurgeryLayout(HMODULE module,SurgeryLayout& output) {
    MODULEINFO info{};
    if(!module||!GetModuleInformation(GetCurrentProcess(),module,&info,sizeof info)||info.SizeOfImage<0x1000)return false;
    const auto* image=reinterpret_cast<const unsigned char*>(module);
    const auto* dos=reinterpret_cast<const IMAGE_DOS_HEADER*>(image);
    if(dos->e_lfanew<=0||dos->e_lfanew>0xc00)return false;
    const auto* nt=reinterpret_cast<const IMAGE_NT_HEADERS64*>(image+dos->e_lfanew);
    const auto* sections=IMAGE_FIRST_SECTION(nt);
    const auto section=[&](size_t rva)->const IMAGE_SECTION_HEADER* {
        for(unsigned i=0;i<nt->FileHeader.NumberOfSections&&i<32;++i)
            if(rva>=sections[i].VirtualAddress&&rva-sections[i].VirtualAddress<sections[i].Misc.VirtualSize)return &sections[i];
        return nullptr;
    };
    const auto* code=section(nt->OptionalHeader.BaseOfCode);
    if(!code||!(code->Characteristics&IMAGE_SCN_MEM_EXECUTE)||size_t(code->VirtualAddress)+code->Misc.VirtualSize>info.SizeOfImage)return false;
    SurgeryLayout next{};next.discovered=true;
    for(const auto& entry:surgeryPatterns) {
        std::vector<int> pattern;std::istringstream in(entry.text);std::string token;
        while(in>>token)pattern.push_back(token=="??"?-1:std::stoi(token,nullptr,16));
        size_t at=0;
        if(findPattern(image+code->VirtualAddress,code->Misc.VirtualSize,pattern.data(),pattern.size(),&at)!=1)return false;
        at+=code->VirtualAddress;
        if(entry.end) {
            int32_t displacement=0;std::memcpy(&displacement,image+at+entry.operand,sizeof displacement);
            const auto target=int64_t(at+entry.end)+displacement;
            const auto* data=target>0&&target+8<=int64_t(info.SizeOfImage)?section(size_t(target)):nullptr;
            const bool writable=data&&(data->Characteristics&IMAGE_SCN_MEM_WRITE);
            if(!data||(data->Characteristics&IMAGE_SCN_MEM_EXECUTE)||(entry.field!=&SurgeryLayout::names&&!writable))return false;
            at=size_t(target);
        }
        else if(!executablePluginFunction(module,image+at))return false;
        next.*entry.field=uint32_t(at);
    }
    output=next;return true;
}
SurgeryProfile identity(){SurgeryProfile p{};p.scale.fill(1.f);p.symmetry=1;return p;}
bool resolveGuard(unsigned char* base,const SurgeryProfile* p,float* out) {
    __try {
        const auto fn=reinterpret_cast<float(*)(const SurgeryProfile*,int,int)>(base+activeLayout.resolve);
        for(int i=0;i<64;++i)out[i]=fn(p,i,0);
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool deformGuard(unsigned char* base,const ShapeBone* bones,const PoseMatrix* src,PoseMatrix* dst,
                 int count,const SurgeryProfile* p,void* scratch,bool* changed) {
    __try {
        *changed=reinterpret_cast<bool(*)(const ShapeBone*,const PoseMatrix*,PoseMatrix*,int,const SurgeryProfile*,void*)>(base+activeLayout.deform)(bones,src,dst,count,p,scratch);
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
}
const SurgeryLayout& surgeryLayout(){return activeLayout;}
bool probeSurgeryObserver(HMODULE module,std::string& error){
    if(hasSurgeryEntries(module,observerEntries,0x18d80))return true;
    if(discoverSurgeryLayout(module,activeLayout))return true;
    error="Instant Surgery's actor observer or identity function differs from the checked interface.";
    return false;
}
bool probeSurgeryShaping(HMODULE module,std::string& error){
    if(activeLayout.discovered||hasSurgeryEntries(module,shapingEntries,0x12A738))return true;
    error="Instant Surgery's shaping functions differ from the checked interface.";
    return false;
}
bool NativeShapeEngine::initialiseMetadata() {
    for(size_t i=0;i<names.size();++i) {
        const auto name=*reinterpret_cast<const char*const*>(base+activeLayout.names+i*72);
        if(!name||strnlen(name,96)>80)return false;
        names[i]=name;
    }
    const auto macros=reinterpret_cast<const NativeVector*>(base+activeLayout.macros);
    const auto bytes=macros->end-macros->first;
    if(bytes<7*88||bytes>16*88||bytes%88)return false;
    macroCount=size_t(bytes/88);
    for(size_t i=0;i<macroCount;++i)macroNames[i]=nativeString(macros->first+i*88);
    return names[8]=="BreastSize"&&names[18]=="ButtockFullness"&&macroNames[0]=="BreastShape"&&macroNames[6]=="LowerCurveRaisedTip";
}
bool NativeShapeEngine::initialiseMetadataGuard(){__try{return initialiseMetadata();}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
bool NativeShapeEngine::bind(HMODULE module,std::string& error) {
    base=nullptr;hasHex=false;
    if(!probeSurgeryShaping(module,error))return false;
    base=reinterpret_cast<unsigned char*>(module);
    if(!initialiseMetadataGuard()||!std::isfinite(minimumScale())||minimumScale()<.1f||minimumScale()>=1.f) {
        base=nullptr;error="Instant Surgery shaping metadata is not initialized or has changed.";return false;
    }
    if(activeLayout.discovered&&!neutralShapeHolds()) {
        base=nullptr;error="Instant Surgery's shaping functions returned unexpected values.";return false;
    }
    return true;
}
static bool neutralConversion(unsigned char* base) {
    __try {
        const auto convert=reinterpret_cast<float(*)(int,float)>(base+activeLayout.convert);
        for(int i=0;i<64;++i)if(std::fabs(convert(i,0.f)-1.f)>.0001f)return false;
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
// A build found by signature must resolve a neutral shape to zero and convert zero to full scale.
bool NativeShapeEngine::neutralShapeHolds() const {
    const auto neutral=identity();std::array<float,64> percent{};
    Lock lock(base);
    return resolveGuard(base,&neutral,percent.data())&&neutralConversion(base)&&
        std::all_of(percent.begin(),percent.end(),[](float n){return std::fabs(n)<=.0001f;});
}
float NativeShapeEngine::minimumScale() const{__try{return base?*reinterpret_cast<const float*>(base+activeLayout.minimumScale):0.f;}__except(EXCEPTION_EXECUTE_HANDLER){return 0.f;}}
bool NativeShapeEngine::readHex(const std::filesystem::path& path,std::string& error,std::string* warning) {
    if(!base){error="The native shaping engine is unavailable.";return false;}
    hasHex=false;std::error_code ec;const auto size=std::filesystem::file_size(path,ec);
    if(ec||size>1024*1024){error="The external preset is unreadable or exceeds the supported 1 MB limit.";return false;}
    SurgeryProfile next=identity();std::ifstream in(path);if(!in){error="The external preset could not be opened.";return false;}
    std::string line,section;
    bool marker=false,first=true,hasShape=false,savedProfile=false,symmetric=true;
    unsigned ignored=0;
    const auto trim=[](const std::string& value){const auto begin=value.find_first_not_of(" \t\r");return begin==std::string::npos?std::string{}:value.substr(begin,value.find_last_not_of(" \t\r")-begin+1);};
    while(std::getline(in,line)) {
        if(first&&line.rfind("\xef\xbb\xbf",0)==0)line.erase(0,3);first=false;line=trim(line);
        if(line.empty()||line[0]=='#'||line[0]==';')continue;
        if(line.front()=='['&&line.back()==']'){
            section=line.substr(1,line.size()-2);
            savedProfile|=section=="General";
            continue;
        }
        const auto eq=line.find('=');if(eq==std::string::npos){error="Malformed Instant Surgery profile.";return false;}
        auto key=trim(line.substr(0,eq));const auto text=trim(line.substr(eq+1));float value;
        if(key=="InstantSurgeryOutfit"){marker=!text.empty();continue;}
        if(section=="General"&&key!="Symmetry")continue;
        if(section=="Shape")key="Shape."+key;
        else if(section=="LeftOffsets")key="Left."+key;
        else if(section=="RightOffsets")key="Right."+key;
        else if(section=="Macros")key="Macro."+key;
        else if(section=="Silhouette")key="Contour."+key;
        float* destination=key=="BreastTeardropCurve"?&next.teardrop:nullptr;
        for(size_t i=0;i<names.size();++i) {
            if(key=="Shape."+names[i]){destination=&next.scale[i];hasShape=true;break;}
            if(key=="Left."+names[i]){destination=&next.left[i];break;}
            if(key=="Right."+names[i]){destination=&next.right[i];break;}
        }
        for(size_t i=0;i<macroCount;++i)if(key=="Macro."+macroNames[i]){destination=&next.macros[i];break;}
        const char* contourNames[]={"RoundedBreastProfile","LowerSeatFullness","HipThighTransition","SoftAbdominalContour"};
        for(size_t i=0;i<4;++i)if(key==std::string("Contour.")+contourNames[i]){destination=&next.contours[i];break;}
        if(!destination&&key!="Symmetry"){++ignored;continue;}
        if(!number(text,value)){error="Invalid preset value: "+key;return false;}
        if(destination)*destination=value;
        else symmetric=value==1;
    }
    if(in.bad()){error="The external preset could not be read completely.";return false;}
    if((!marker&&!savedProfile)||!hasShape){error="An Instant Surgery preset with body shape values is required.";return false;}
    if(!symmetric&&(std::any_of(next.left.begin(),next.left.end(),[](float n){return n!=0.f;})||std::any_of(next.right.begin(),next.right.end(),[](float n){return n!=0.f;}))){
        error="This preset has independent left and right shapes. Choose a symmetric preset for the shape pad.";
        return false;
    }
    std::array<float,64> checked{};
    if(!resolve(next,checked,error))return false;
    if(warning)*warning=ignored?"Preset loaded with "+std::to_string(ignored)+" unrecognised settings skipped.":"";
    originalHex=next;hasHex=true;return true;
}
bool NativeShapeEngine::bottomParameter(size_t i) {
    return (i>=16&&i<=27)||i==42||i==43||i==46||i==47||i==57||i==58;
}
bool NativeShapeEngine::resolve(const SurgeryProfile& shape,std::array<float,64>& percent,std::string& error) {
    if(!base){error="The native shaping engine is unavailable.";return false;}
    Lock lock(base);
    if(!resolveGuard(base,&shape,percent.data())||!std::all_of(percent.begin(),percent.end(),[](float n){return std::isfinite(n)&&n>=-150.001f&&n<=400.001f;})) {
        error="Instant Surgery could not resolve the shape.";return false;
    }
    return true;
}
bool NativeShapeEngine::compose(const Profile& choice,ResolvedShape& output,std::string& error) {
    if(!base||!choice.valid()){error="The shape selection is invalid or the engine is unavailable.";return false;}
    if(((choice.top==Preset::Hex&&choice.topBlend>0)||(choice.bottom==Preset::Hex&&choice.bottomBlend>0))&&!hasHex){error="The selected preset could not be loaded.";return false;}
    std::array<float,64> hex{};
    if(hasHex&&!resolve(originalHex,hex,error))return false;
    ResolvedShape next;next.native=identity();
    const auto convert=reinterpret_cast<float(*)(int,float)>(base+activeLayout.convert);
    Lock lock(base);
    const auto weight=choice.weight;
    const std::array<std::pair<size_t,float>,17> fullness={{{1,8},{2,10},{22,18},{23,6},{24,8},{25,8},{26,10},{27,5},{28,10},{29,4},{30,4},{31,8},{35,2},{40,4},{41,4},{59,4},{60,4}}};
    for(size_t i=0;i<64;++i) {
        const bool bottom=bottomParameter(i);const auto selected=bottom?choice.bottom:choice.top;
        float percent=selected==Preset::Hex?hex[i]:0.f;
        if(selected==Preset::Flat&&(i==8||i==18))percent=-150.f;
        percent*=bottom?choice.bottomBlend:choice.topBlend;
        for(const auto& item:fullness)if(item.first==i)percent=std::clamp(percent+item.second*weight,-150.f,400.f);
        next.percent[i]=percent;next.native.scale[i]=convert(int(i),percent);
        if(!std::isfinite(next.native.scale[i])||next.native.scale[i]<minimumScale()-.00001f){error="Resolved scale is invalid.";return false;}
    }
    output=next;return true;
}
bool NativeShapeEngine::deform(const std::vector<ShapeBone>& bones,const std::vector<PoseMatrix>& input,
        const SurgeryProfile& shape,std::vector<PoseMatrix>& output,std::string& error,bool callerOwnsSurgeryLock) {
    if(!base||bones.empty()||bones.size()!=input.size()||bones.size()>2048){error="Invalid pose input.";return false;}
    for(size_t i=0;i<bones.size();++i) {
        if(bones[i].parent< -1||bones[i].parent>=int(bones.size())||bones[i].parent==int(i)){error="Invalid bone parent.";return false;}
        for(float x:input[i])if(!std::isfinite(x)){error="Non-finite input pose.";return false;}
    }
    auto next=input;
    bool changed=false;
    // The caller or Lock owns the same native lock for this workspace.
    const auto deform=[&]{
        deformationScratch.assign(0x70000,0);
        return deformGuard(base,bones.data(),input.data(),next.data(),int(bones.size()),&shape,deformationScratch.data(),&changed);
    };
    bool success;
    if(callerOwnsSurgeryLock)success=deform();
    else {Lock lock(base);success=deform();}
    if(!success) {error="The native pose calculation faulted.";return false;}
    if(!changed){error="The native pose calculation rejected this rig or profile.";return false;}
    for(const auto& matrix:next)for(float x:matrix)if(!std::isfinite(x)){error="The native pose calculation returned invalid values.";return false;}
    output=std::move(next);return true;
}
}
