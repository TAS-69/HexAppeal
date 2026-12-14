#pragma once
// Finds bytes of a code signature that the linker chose: a RIP-relative displacement or a rel32 branch. The same code
// linked again (another store's executable) has other values there, so a signature must leave them open. 1.2.1's
// characterInfo fixed one such byte; it matched on Steam and stopped every feature on the Epic Games Store build.
#include "../vendor/minhook/src/hde/hde64.h"
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace linkbytes {
struct Instruction{size_t length=0,field=0,width=0;};  // 'field': offset of the link-dependent bytes, 'width' of them
// VEX-encoded instructions, which hde64 does not read: the opcode map, ModRM, SIB, displacement and any imm8.
inline bool vex(const unsigned char* p,Instruction& out){
    size_t at=0;unsigned map=1;
    if(p[0]==0xc5)at=2;
    else if(p[0]==0xc4){at=3;map=p[1]&0x1f;}
    else return false;
    const unsigned char op=p[at++];
    if(map==1&&op==0x77){out={at,0,0};return true;}  // vzeroupper, vzeroall
    const unsigned char modrm=p[at++];const unsigned mod=modrm>>6,rm=modrm&7;
    if(mod!=3&&rm==4){const unsigned char sib=p[at++];if(mod==0&&(sib&7)==5)at+=4;}
    if(mod==0&&rm==5){out.field=at;out.width=4;at+=4;}
    else if(mod==1)at+=1;
    else if(mod==2)at+=4;
    const bool imm=map==3||(map==1&&(op==0x70||op==0x71||op==0x72||op==0x73||op==0xc2||op==0xc4||op==0xc5||op==0xc6));
    out.length=at+(imm?1:0);
    return true;
}
inline bool decode(const unsigned char* p,Instruction& out){
    out={};
    if(p[0]==0xc5||p[0]==0xc4)return vex(p,out);
    hde64s s{};
    const unsigned length=hde64_disasm(p,&s);
    if(!length||(s.flags&F_ERROR))return false;
    out.length=length;
    const size_t immediate=(s.flags&F_IMM8?1:0)+(s.flags&F_IMM16?2:0)+(s.flags&F_IMM32?4:0)+(s.flags&F_IMM64?8:0);
    if((s.flags&F_RELATIVE)&&(s.flags&F_IMM32)){out.field=length-4;out.width=4;}
    else if((s.flags&F_MODRM)&&s.modrm_mod==0&&s.modrm_rm==5&&(s.flags&F_DISP32)){out.field=length-immediate-4;out.width=4;}
    return true;
}
inline std::vector<int> tokens(const char* text){
    std::vector<int> out;
    for(const char* c=text;*c;){
        while(*c==' ')++c;
        if(!*c)break;
        unsigned value=0;
        out.push_back(c[0]=='?'?-1:(std::sscanf(c,"%2x",&value)==1?int(value):-2));
        while(*c&&*c!=' ')++c;
    }
    return out;
}
// Positions in the pattern that are fixed although the linker chose them; 'why' is set when the code at the match cannot
// be read as instructions from the pattern's first byte on.
inline std::vector<size_t> fixedLinkBytes(const unsigned char* match,const std::vector<int>& pattern,std::string& why){
    std::vector<size_t> bad;
    for(size_t at=0;at<pattern.size();){
        Instruction one;
        if(!decode(match+at,one)||!one.length){why="undecodable at +"+std::to_string(at);return bad;}
        for(size_t i=0;i<one.width;++i){
            const size_t byte=at+one.field+i;
            if(byte<pattern.size()&&pattern[byte]>=0)bad.push_back(byte);
        }
        at+=one.length;
    }
    return bad;
}
}
