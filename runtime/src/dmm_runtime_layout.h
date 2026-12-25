#pragma once
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iterator>
#include <vector>

namespace hex {
// Where DMM's runtime (DmmRuntime.asi) keeps its mounted file lookup and the tables it reads.
struct DmmLayout {
    const char* digest;
    size_t lookup,pathReturn,fileCount,looseReader,looseTable;
    unsigned char lookupPrefix[16];
    // The 16 bytes after them. The call in it is a distance the linker chose, so an unknown version brings its own.
    unsigned char lookupTail[16]={0xc4,0x48,0x89,0x44,0x24,0x50,0xe8,0x05,0x06,0,0,0x48,0x85,0xc0,0x0f,0x84};
};

// DMM reads its file list and finds the game's own code on a thread of its own, and only then serves files. That takes a
// second or two, or longer on a busy PC, and the game asks for its first character files several seconds later. Files that
// are being served but don't match, or a lookup that can't be used, won't change, so those end the wait early.
enum class MountedFiles{Loading,Refused,Ready};
inline constexpr unsigned mountedFilesLimit=120000,mountedFilesRefusedLimit=1500;
template<class Check,class Pause>
MountedFiles waitForMountedFiles(Check&& check,Pause&& pause){
    for(unsigned waited=0,refused=0;;){
        const auto state=check();
        if(state==MountedFiles::Ready||waited>=mountedFilesLimit||refused>=mountedFilesRefusedLimit)return state;
        const unsigned step=waited<3000?15:100;
        pause(step);
        waited+=step;
        refused=state==MountedFiles::Refused?refused+step:0;
    }
}

// The same positions read from a runtime's file by its code, for versions Hex Appeal hasn't seen. Every one must be
// found exactly once, and the caller still compares the lookup's live answers with the mounted files before using it.
inline bool findDmmLayout(const std::vector<unsigned char>& file,DmmLayout& out){
    const auto number=[&](size_t at){uint32_t value=0;if(at+4<=file.size())std::memcpy(&value,file.data()+at,4);return value;};
    const auto half=[&](size_t at){uint16_t value=0;if(at+2<=file.size())std::memcpy(&value,file.data()+at,2);return value;};
    if(file.size()<0x200||half(0)!=0x5a4d)return false;
    const size_t pe=number(0x3c);
    if(pe+0x200>file.size()||number(pe)!=0x4550||half(pe+4)!=0x8664)return false;
    const size_t sections=pe+24+half(pe+20);
    size_t text=0,size=0,rva=0;
    for(size_t i=0;i<half(pe+6)&&sections+40*i+40<=file.size();++i){
        const auto row=sections+40*i;
        if(!(number(row+36)&0x20000000))continue;
        if(size)return false;
        rva=number(row+12);size=number(row+16);text=number(row+20);
    }
    if(!size||text+size>file.size())return false;
    const auto* code=file.data()+text;
    const auto target=[&](size_t operand){int32_t disp=0;std::memcpy(&disp,code+operand,4);return size_t(int64_t(rva+operand+4)+disp);};
    const auto matches=[&](size_t at,const int* pattern,size_t length){
        if(at+length>size)return false;
        for(size_t i=0;i<length;++i)if(pattern[i]>=0&&code[at+i]!=pattern[i])return false;
        return true;
    };
    constexpr int any=-1;
    // The lookup: its stack guard, the route taken from the request, and the early return without one.
    constexpr int lookup[]{0x48,0x81,0xec,0x88,0,0,0,0x48,0x8b,0x05,any,any,any,any,0x48,0x33,
        0xc4,0x48,0x89,0x44,0x24,0x50,0xe8,any,any,any,any,0x48,0x85,0xc0,0x0f,0x84};
    // In the lookup: the hash bucket, then the file list's end, whose count follows it.
    constexpr int bucket[]{0x48,0x23,0xca,0x4c,0x8b,0x3d,any,any,any,any,0x48,0x03,0xc9};
    // The path request: it calls the lookup and hands back the record's first field. Its neighbour starts the same way but copies something else.
    constexpr int request[]{0x40,0x53,0x48,0x83,0xec,0x20,0x48,0x8b,0xca,0x49,0x8b,0xd8,0xe8,any,any,any,any,
        0x48,0x85,0xc0,0x74,any,0x48,0x8b,0x00};
    // The loose file reader is pointed at its table, 0x168 bytes before it.
    constexpr int reader[]{0x48,0x8d,0x05,any,any,any,any,0x48,0x89,0x05,any,any,any,any};
    size_t entry=0,found=0,paths=0,readers=0,counts=0;
    for(size_t i=0;i<size;++i)if(matches(i,lookup,std::size(lookup))){entry=i;++found;}
    if(found!=1)return false;
    out={};
    out.lookup=rva+entry;
    std::memcpy(out.lookupPrefix,code+entry,sizeof out.lookupPrefix);
    std::memcpy(out.lookupTail,code+entry+sizeof out.lookupPrefix,sizeof out.lookupTail);
    for(size_t i=entry;i<entry+0x140;++i)if(matches(i,bucket,std::size(bucket))){out.fileCount=target(i+6)+8;++counts;}
    for(size_t i=0;i<size;++i){
        if(matches(i,request,std::size(request))&&target(i+13)==out.lookup){out.pathReturn=rva+i+17;++paths;}
        if(matches(i,reader,std::size(reader))&&target(i+10)==target(i+3)+0x168){
            out.looseTable=target(i+3);out.looseReader=target(i+10);++readers;
        }
    }
    return counts==1&&paths==1&&readers==1;
}
}
