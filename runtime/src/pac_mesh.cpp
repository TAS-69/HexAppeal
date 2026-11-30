#include "pac_mesh.h"
#include "game_archive.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>
#include <set>

namespace hex::pac {
namespace {
uint32_t u32(std::string_view d,size_t at){uint32_t v=0;if(at+4<=d.size())std::memcpy(&v,d.data()+at,4);return v;}
uint16_t u16(std::string_view d,size_t at){uint16_t v=0;if(at+2<=d.size())std::memcpy(&v,d.data()+at,2);return v;}
float f32(std::string_view d,size_t at){float v=0;if(at+4<=d.size())std::memcpy(&v,d.data()+at,4);return v;}
void putU32(std::string& d,size_t at,uint32_t v){std::memcpy(d.data()+at,&v,4);}
void putU16(std::string& d,size_t at,uint16_t v){std::memcpy(d.data()+at,&v,2);}
void putI16(std::string& d,size_t at,int16_t v){std::memcpy(d.data()+at,&v,2);}
void putF32(std::string& d,size_t at,float v){std::memcpy(d.data()+at,&v,4);}
double half(uint16_t h){
    const int sign=h>>15,exp=(h>>10)&31,mant=h&1023;
    double v;
    if(exp==0)v=std::ldexp(mant,-24);
    else if(exp==31)return std::numeric_limits<double>::quiet_NaN();
    else v=std::ldexp(mant+1024,exp-25);
    return sign?-v:v;
}
// Python's round(): half to even.
long long roundEven(double v){return static_cast<long long>(std::nearbyint(v));}

struct Section {int index;size_t offset,size;};
std::vector<Section> sections(std::string_view d){
    std::vector<Section> out;
    if(d.size()<0x50||d.substr(0,4)!="PAR ")return out;
    size_t offset=0x50;
    for(int i=0;i<8;++i){
        const auto comp=u32(d,0x10+i*8),decomp=u32(d,0x14+i*8);
        const size_t stored=comp?comp:decomp;
        if(!decomp)continue;
        if(offset+stored>d.size())return {};
        out.push_back({i,offset,decomp});
        offset+=stored;
    }
    return out;
}
bool decompress(std::string_view file,std::string& out){
    if(file.size()<0x50||file.substr(0,4)!="PAR ")return false;
    out.assign(file.substr(0,0x50));
    size_t offset=0x50;bool compressed=false;
    for(int i=0;i<8;++i){
        const auto comp=u32(file,0x10+i*8),decomp=u32(file,0x14+i*8);
        if(!decomp)continue;
        if(comp){
            if(offset+comp>file.size())return false;
            const auto block=decodeGameArchiveBlock(file.substr(offset,comp),decomp);
            if(block.size()!=decomp)return false;
            out+=block;offset+=comp;compressed=true;
        }else{
            if(offset+decomp>file.size())return false;
            out.append(file.substr(offset,decomp));offset+=decomp;
        }
    }
    if(!compressed){out.assign(file);return true;}
    for(int i=0;i<8;++i)putU32(out,0x10+i*8,0);
    return true;
}
std::vector<Descriptor> descriptors(std::string_view d,size_t sectionOffset,size_t sectionSize,int lods){
    const auto region=d.substr(sectionOffset,sectionSize);
    std::vector<std::pair<size_t,Descriptor>> found;std::set<size_t> seen;
    const size_t pad=size_t(std::max(4,lods));
    const auto add=[&](size_t idx,int count,size_t vcOff,size_t icOff){
        if(idx<35)return;
        const size_t start=idx-35;
        if(seen.count(start)||start+icOff+size_t(count)*4>region.size()||uint8_t(region[start])!=0x01)return;
        if(start+3+32>region.size())return;
        Descriptor desc;
        for(int k=0;k<3;++k){desc.boundsMin[k]=f32(region,start+3+(2+k)*4);desc.boundsExtent[k]=f32(region,start+3+(5+k)*4);}
        bool any=false;
        for(int i=0;i<count;++i){
            const uint32_t v=u16(region,start+vcOff+i*2),c=u32(region,start+icOff+i*4);
            if(v>200000||c>20000000)return;
            any|=v>0;desc.vertexCounts.push_back(v);desc.indexCounts.push_back(c);
        }
        if(!any)return;
        desc.vertexCounts.resize(std::max(pad,desc.vertexCounts.size()),0);desc.indexCounts.resize(std::max(pad,desc.indexCounts.size()),0);
        desc.offset=sectionOffset+start;
        found.push_back({start,desc});seen.insert(start);
    };
    struct Pattern {std::string bytes;int count;size_t vc,ic;int rule;};
    const Pattern patterns[]={{std::string("\x04\x00\x01\x02\x03",5),4,40,48,0},{std::string("\x03\x00\x01\x01\x02",5),3,40,46,0},
                              {std::string("\x03\x00\x01\x02",4),3,40,46,1},{std::string("\x02\x00\x01",3),2,40,44,2}};
    for(const auto& p:patterns){
        size_t pos=0;
        for(;;){
            const auto idx=region.find(p.bytes,pos);
            if(idx==std::string_view::npos)break;
            const uint8_t before=idx?uint8_t(region[idx-1]):0;
            const bool accept=p.rule==0||(p.rule==1&&(idx<1||before!=0x04))||(p.rule==2&&(idx<1||(before!=0x03&&before!=0x04)));
            if(accept)add(idx,p.count,p.vc,p.ic);
            pos=idx+p.bytes.size();
        }
    }
    std::sort(found.begin(),found.end(),[](const auto& a,const auto& b){return a.first<b.first;});
    std::vector<Descriptor> out;for(auto& f:found)out.push_back(std::move(f.second));
    return out;
}
int detectStride(std::string_view d,size_t start,size_t split){
    if(split<=start)return 40;
    const size_t region=split-start;
    int best=40,bestHits=-1;
    for(const int stride:{40,36,32,44,48,52,56,60,64,28,24,20,16,12,8,6}){
        const size_t samples=std::min<size_t>(64,region/stride);
        if(samples<4)continue;
        int hits=0;
        for(size_t i=0;i<samples;++i){const size_t at=start+i*stride;if(at+16>split)break;if(u32(d,at+12)==0x3C000000)++hits;}
        if(hits>bestHits||(hits==bestHits&&std::abs(stride-40)<std::abs(best-40))){best=stride;bestHits=hits;}
    }
    return best;
}
double position(uint16_t v,float mn,float ext){return std::fabs(ext)<1e-8?double(mn):double(mn)+(v/32767.0)*double(ext);}
std::pair<size_t,size_t> sectionLayout(std::string_view d,const Section& sec,const std::vector<Descriptor>& descs,int lod,size_t totalIndices,int stride){
    const size_t off=sec.offset,size=sec.size;
    size_t totalVerts=0;for(const auto& x:descs)totalVerts+=x.vertexCounts[lod];
    const size_t primary=totalVerts*stride,indexBytes=totalIndices*2;
    if(primary+indexBytes>=size)return {0,primary};
    const size_t gap=size-primary-indexBytes;
    const Descriptor* first=nullptr;for(const auto& x:descs)if(x.vertexCounts[lod]>0){first=&x;break;}
    if(!first)return {0,primary};
    const size_t firstVc=first->vertexCounts[lod];
    const auto available=[&](size_t v,size_t i)->size_t{return i<=v?0:(i-v)/stride;};
    const auto scan=[&](size_t after,size_t& result)->bool{
        for(size_t adj=0;adj+after<size;adj+=2){
            const size_t trial=after+adj;
            if(trial+6>size)break;
            const auto v0=u16(d,off+trial),v1=u16(d,off+trial+2),v2=u16(d,off+trial+4);
            if(v0==0&&v1<firstVc&&v2<firstVc){result=trial;return true;}
        }
        return false;
    };
    const auto quality=[&](size_t vStart,size_t iStart)->double{
        if(iStart+totalIndices*2>size)return std::numeric_limits<double>::infinity();
        size_t firstIc=0;for(const auto& x:descs)if(x.indexCounts[lod]>0){firstIc=x.indexCounts[lod];break;}
        const size_t tris=firstIc/3;
        if(!tris)return 0.0;
        const size_t step=std::max<size_t>(1,tris/30);
        std::set<size_t> sample;for(size_t i=0;i<std::min<size_t>(12,tris);++i)sample.insert(i);
        for(size_t i=0;i<tris;i+=step)sample.insert(i);
        std::vector<std::array<uint16_t,3>> picked;int maxIndex=-1;
        for(const auto t:sample){
            const size_t base=off+iStart+t*6;
            if(base+6>d.size())return std::numeric_limits<double>::infinity();
            const std::array<uint16_t,3> f{u16(d,base),u16(d,base+2),u16(d,base+4)};
            picked.push_back(f);maxIndex=std::max({maxIndex,int(f[0]),int(f[1]),int(f[2])});
        }
        const size_t needed=std::max<size_t>(firstVc,size_t(maxIndex+1));
        if(!needed||needed>available(vStart,iStart))return std::numeric_limits<double>::infinity();
        std::vector<Vec3> preview(needed);
        for(size_t i=0;i<needed;++i){
            const size_t at=off+vStart+i*stride;
            if(at+stride>d.size())return std::numeric_limits<double>::infinity();
            for(int k=0;k<3;++k)preview[i][k]=position(u16(d,at+2*k),first->boundsMin[k],first->boundsExtent[k]);
        }
        const auto dist=[](const Vec3& a,const Vec3& b){return std::sqrt((a[0]-b[0])*(a[0]-b[0])+(a[1]-b[1])*(a[1]-b[1])+(a[2]-b[2])*(a[2]-b[2]));};
        double total=0;
        for(const auto& f:picked){
            if(std::max({f[0],f[1],f[2]})>=preview.size())return std::numeric_limits<double>::infinity();
            const auto &p0=preview[f[0]],&p1=preview[f[1]],&p2=preview[f[2]];
            total+=std::max({dist(p0,p1),dist(p1,p2),dist(p2,p0)});
        }
        return total;
    };
    const size_t secondary=(gap/stride)*stride;
    size_t bestV=0,bestI=primary+secondary;double bestQ=quality(bestV,bestI);
    for(size_t n=0;n<=gap/stride;++n){
        const size_t vStart=n*stride,end=vStart+primary;
        if(end>=size)break;
        size_t iStart=0;
        if(!scan(end,iStart)||iStart+totalIndices*2>size)continue;
        const double q=quality(vStart,iStart);
        if(q<bestQ){bestQ=q;bestV=vStart;bestI=iStart;}
    }
    return {bestV,bestI};
}
bool layoutOf(std::string_view d,std::vector<Descriptor>& descs,std::vector<Layout>& layouts,std::string& error){
    const auto secs=sections(d);
    const Section* sec0=nullptr;for(const auto& s:secs)if(s.index==0){sec0=&s;break;}
    if(!sec0){error="no section 0";return false;}
    const int lods=uint8_t(d[sec0->offset+4]);
    descs=descriptors(d,sec0->offset,sec0->size,lods);
    if(descs.empty()){error="no mesh descriptors";return false;}
    const Section* geom=nullptr;
    for(const int i:{4,3,2,1}){for(const auto& s:secs)if(s.index==i){geom=&s;break;}if(geom)break;}
    if(!geom){error="no geometry section";return false;}
    int stride=detectStride(d,geom->offset,geom->offset+geom->size);if(!stride)stride=40;
    layouts.clear();
    for(const auto& sec:secs){
        if(sec.index<1||sec.index>4)continue;
        const int lod=4-sec.index;
        size_t vertices=0,indices=0;
        for(const auto& x:descs){vertices+=lod<int(x.vertexCounts.size())?x.vertexCounts[lod]:0;indices+=lod<int(x.indexCounts.size())?x.indexCounts[lod]:0;}
        if(!vertices)continue;
        if(stride!=40){error="unsupported vertex layout (stride "+std::to_string(stride)+")";return false;}
        auto [start,ioff]=sectionLayout(d,sec,descs,lod,indices,stride);
        if(start+vertices*stride>ioff||ioff+indices*2>sec.size){error="vertex and index ranges overlap";return false;}
        size_t voff=start;
        for(size_t di=0;di<descs.size();++di){
            const uint32_t vc=lod<int(descs[di].vertexCounts.size())?descs[di].vertexCounts[lod]:0;
            const uint32_t ic=lod<int(descs[di].indexCounts.size())?descs[di].indexCounts[lod]:0;
            for(uint32_t i=0;i<ic;++i)if(u16(d,sec.offset+ioff+i*2)>=vc){error="index out of range";return false;}
            layouts.push_back({lod,int(di),vc,ic,sec.offset+voff,sec.offset+ioff,stride});
            voff+=size_t(vc)*stride;ioff+=size_t(ic)*2;
        }
    }
    return true;
}
Vec3 sub(const Vec3& a,const Vec3& b){return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};}
Vec3 cross(const Vec3& a,const Vec3& b){return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};}
double dot(const Vec3& a,const Vec3& b){return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];}
double norm(const Vec3& a){return std::sqrt(dot(a,a));}
std::vector<Vec3> smoothNormals(const std::vector<Vec3>& v,const std::vector<Face>& f){
    std::vector<Vec3> n(v.size(),Vec3{0,0,0});
    for(const auto& t:f){
        if(t[0]>=v.size()||t[1]>=v.size()||t[2]>=v.size())continue;
        auto fn=cross(sub(v[t[1]],v[t[0]]),sub(v[t[2]],v[t[0]]));
        const double l=norm(fn);
        fn=l>1e-8?Vec3{fn[0]/l,fn[1]/l,fn[2]/l}:Vec3{0,1,0};
        for(const auto i:t)for(int k=0;k<3;++k)n[i][k]+=fn[k];
    }
    for(auto& x:n){const double l=norm(x);x=l>1e-8?Vec3{x[0]/l,x[1]/l,x[2]/l}:Vec3{0,1,0};}
    return n;
}
bool perpendicular(const Vec3& n,Vec3& out){
    const double ax=std::fabs(n[0]),ay=std::fabs(n[1]),az=std::fabs(n[2]);
    const Vec3 ref=ax<=ay&&ax<=az?Vec3{1,0,0}:ay<=az?Vec3{0,1,0}:Vec3{0,0,1};
    const double d=dot(ref,n);
    Vec3 o{ref[0]-d*n[0],ref[1]-d*n[1],ref[2]-d*n[2]};
    const double l=norm(o);
    if(l<1e-10)return false;
    out={o[0]/l,o[1]/l,o[2]/l};return true;
}
bool tangents(const std::vector<Vec3>& v,const std::vector<std::array<double,2>>& uv,const std::vector<Vec3>& n,const std::vector<Face>& f,
              std::vector<Vec3>& t,std::vector<double>& sign,std::vector<char>& valid,std::string& error){
    const size_t count=v.size();
    std::vector<Vec3> ta(count,Vec3{0,0,0}),ba(count,Vec3{0,0,0});std::vector<int> contrib(count,0);
    for(const auto& face:f){
        if(face[0]>=count||face[1]>=count||face[2]>=count){error="face out of range";return false;}
        const auto e1=sub(v[face[1]],v[face[0]]),e2=sub(v[face[2]],v[face[0]]);
        const double du1=uv[face[1]][0]-uv[face[0]][0],dv1=uv[face[1]][1]-uv[face[0]][1];
        const double du2=uv[face[2]][0]-uv[face[0]][0],dv2=uv[face[2]][1]-uv[face[0]][1];
        const double det=du1*dv2-du2*dv1;
        if(std::fabs(det)<1e-10)continue;
        const double inv=1.0/det;
        const Vec3 tt{(e1[0]*dv2-e2[0]*dv1)*inv,(e1[1]*dv2-e2[1]*dv1)*inv,(e1[2]*dv2-e2[2]*dv1)*inv};
        const Vec3 bb{(e2[0]*du1-e1[0]*du2)*inv,(e2[1]*du1-e1[1]*du2)*inv,(e2[2]*du1-e1[2]*du2)*inv};
        for(const auto i:face){for(int k=0;k<3;++k){ta[i][k]+=tt[k];ba[i][k]+=bb[k];}++contrib[i];}
    }
    t.assign(count,Vec3{0,0,0});sign.assign(count,1.0);valid.assign(count,0);
    for(size_t i=0;i<count;++i){
        const auto& N=n[i];
        if(!contrib[i]){if(!perpendicular(N,t[i])){error="degenerate normal";return false;}continue;}
        const double d=dot(ta[i],N);
        Vec3 o{ta[i][0]-d*N[0],ta[i][1]-d*N[1],ta[i][2]-d*N[2]};
        const double l=norm(o);
        if(l<1e-10){
            if(!perpendicular(N,t[i])){error="degenerate normal";return false;}
            sign[i]=dot(cross(N,t[i]),ba[i])<0?-1.0:1.0;continue;
        }
        t[i]={o[0]/l,o[1]/l,o[2]/l};
        sign[i]=dot(cross(N,t[i]),ba[i])<0?-1.0:1.0;valid[i]=1;
    }
    return true;
}
uint32_t packNormal(const Vec3& n,uint32_t existing){
    const auto enc=[](double v){v=std::clamp(v,-1.0,1.0);return uint32_t(std::clamp<long long>(roundEven((v+1.0)*511.5),0,1023));};
    uint32_t packed=(enc(n[0])<<10)|(enc(n[1])<<20);
    if(n[2]<0.0)packed|=0x40000000u;
    return packed|(existing&0x800003FFu);
}
bool packTangent(std::string& rec,const Vec3& t,double handedness){
    if(std::fabs(norm(t)-1.0)>0.05)return false;
    const auto mag=std::clamp<long long>(roundEven(16383.75*(t[0]+1.0)),0,32767);
    putI16(rec,6,int16_t(t[2]<0.0?-mag:mag));
    const auto ty=uint32_t(std::clamp<long long>(roundEven((t[1]+1.0)*511.5),0,1023));
    const uint32_t existing=u32(rec,16);
    putU32(rec,16,(existing&0x7FFFFC00u)|ty|(handedness<0.0?0x80000000u:0u));
    return true;
}
uint16_t quantize(double value,float mn,float ext){
    if(std::fabs(ext)<1e-10)return 0;
    const double t=std::clamp((value-double(mn))/double(ext),0.0,1.0);
    return uint16_t(std::clamp<long long>(roundEven(t*32767.0),0,32767));
}
}

bool read(std::string_view file,Mesh& mesh,std::string& error){
    mesh={};
    if(!decompress(file,mesh.data)){error="not a readable PAR mesh";return false;}
    return layoutOf(mesh.data,mesh.descriptors,mesh.layouts,error);
}
std::vector<Vec3> positions(const Mesh& mesh,const Layout& layout){
    std::vector<Vec3> out(layout.vertices);
    const auto& desc=mesh.descriptors[layout.descriptor];
    for(uint32_t i=0;i<layout.vertices;++i){
        const size_t at=layout.vertexOffset+size_t(i)*layout.stride;
        for(int k=0;k<3;++k)out[i][k]=position(u16(mesh.data,at+2*k),desc.boundsMin[k],desc.boundsExtent[k]);
    }
    return out;
}
std::vector<Face> faces(const Mesh& mesh,const Layout& layout){
    std::vector<Face> out(layout.indices/3);
    for(size_t i=0;i<out.size();++i)for(int k=0;k<3;++k)out[i][k]=u16(mesh.data,layout.indexOffset+(i*3+k)*2);
    return out;
}
Part lod0(const Mesh& mesh){
    Part part;
    for(const auto& layout:mesh.layouts){
        if(layout.lod!=0||!layout.vertices)continue;
        const auto base=uint32_t(part.points.size());
        const auto p=positions(mesh,layout);part.points.insert(part.points.end(),p.begin(),p.end());
        for(auto f:faces(mesh,layout)){for(auto& i:f)i+=base;part.faces.push_back(f);}
    }
    return part;
}
std::vector<Part> lod0Parts(const Mesh& mesh){
    std::vector<Part> parts;
    for(const auto& layout:mesh.layouts)if(layout.lod==0&&layout.vertices)parts.push_back({positions(mesh,layout),faces(mesh,layout)});
    return parts;
}
bool rewrite(const Mesh& mesh,const std::function<void(std::vector<Vec3>&)>& field,std::string& out,WriteStats& stats,std::string& error){
    struct Decoded {const Layout* layout;std::vector<Vec3> p,q;std::vector<Face> f;std::vector<std::array<double,2>> uv;};
    std::vector<Decoded> decoded;
    stats={};
    for(const auto& layout:mesh.layouts){
        Decoded x{&layout,positions(mesh,layout),{},faces(mesh,layout),{}};
        x.q=x.p;if(!x.q.empty())field(x.q);
        for(const auto& v:x.q)if(!std::isfinite(v[0])||!std::isfinite(v[1])||!std::isfinite(v[2])){error="the fit produced an invalid position";return false;}
        x.uv.resize(layout.vertices);
        for(uint32_t i=0;i<layout.vertices;++i){
            const size_t at=layout.vertexOffset+size_t(i)*40;
            double u=half(u16(mesh.data,at+8)),v=half(u16(mesh.data,at+10));
            if(std::isnan(u)||std::isnan(v))u=v=0;
            x.uv[i]={u,v};
        }
        // Keep triangles from folding: a folded triangle moves as one piece instead.
        if(!x.f.empty()){
            std::vector<Vec3> n0(x.f.size());std::vector<double> area(x.f.size());
            for(size_t i=0;i<x.f.size();++i){const auto& t=x.f[i];n0[i]=cross(sub(x.p[t[1]],x.p[t[0]]),sub(x.p[t[2]],x.p[t[0]]));area[i]=norm(n0[i]);}
            bool settled=false;
            for(int pass=0;pass<30&&!settled;++pass){
                std::vector<size_t> bad;
                for(size_t i=0;i<x.f.size();++i){
                    const auto& t=x.f[i];
                    const auto n1=cross(sub(x.q[t[1]],x.q[t[0]]),sub(x.q[t[2]],x.q[t[0]]));
                    if(area[i]>1e-9&&dot(n0[i],n1)<0.1*area[i]*area[i])bad.push_back(i);
                }
                if(bad.empty()){settled=true;break;}
                stats.stabilised+=bad.size();
                for(const auto i:bad){
                    const auto& t=x.f[i];Vec3 shift{0,0,0};
                    for(const auto v:t)for(int k=0;k<3;++k)shift[k]+=(x.q[v][k]-x.p[v][k])/3.0;
                    for(const auto v:t)for(int k=0;k<3;++k)x.q[v][k]=x.p[v][k]+shift[k];
                }
            }
            if(!settled){
                // Same final check the loop runs.
                for(size_t i=0;i<x.f.size();++i){
                    const auto& t=x.f[i];const auto n1=cross(sub(x.q[t[1]],x.q[t[0]]),sub(x.q[t[2]],x.q[t[0]]));
                    if(area[i]>1e-9&&dot(n0[i],n1)<0.1*area[i]*area[i]){error="folded triangles could not be settled";return false;}
                }
            }
        }
        decoded.push_back(std::move(x));
    }
    out=mesh.data;
    std::vector<std::array<float,3>> newMin(mesh.descriptors.size()),newExt(mesh.descriptors.size());
    for(size_t di=0;di<mesh.descriptors.size();++di){
        Vec3 lo{1e30,1e30,1e30},hi{-1e30,-1e30,-1e30};bool any=false;
        for(const auto& x:decoded)if(size_t(x.layout->descriptor)==di)for(const auto& v:x.q){any=true;for(int k=0;k<3;++k){lo[k]=std::min(lo[k],v[k]);hi[k]=std::max(hi[k],v[k]);}}
        if(!any)continue;
        for(int k=0;k<3;++k){newMin[di][k]=float(lo[k]);newExt[di][k]=float(hi[k]-double(newMin[di][k]));}
        const size_t at=mesh.descriptors[di].offset+3;
        for(int k=0;k<3;++k){putF32(out,at+(2+k)*4,newMin[di][k]);putF32(out,at+(5+k)*4,newExt[di][k]);}
        for(const auto& x:decoded){
            if(size_t(x.layout->descriptor)!=di||x.q.empty())continue;
            double largest=0;
            for(size_t i=0;i<x.q.size();++i){const double s=norm(sub(x.q[i],x.p[i]));largest=std::max(largest,s);stats.maxMove=std::max(stats.maxMove,s);if(s>0.00001)++stats.changedVertices;}
            const auto normals=smoothNormals(x.q,x.f);
            std::vector<Vec3> tan;std::vector<double> sign;std::vector<char> valid;
            if(!tangents(x.q,x.uv,normals,x.f,tan,sign,valid,error))return false;
            const bool rewriteFrames=largest>0.000001;
            for(size_t i=0;i<x.q.size();++i){
                const size_t pos=x.layout->vertexOffset+i*40;
                std::string rec=out.substr(pos,40);
                for(int k=0;k<3;++k)putU16(rec,2*k,quantize(x.q[i][k],newMin[di][k],newExt[di][k]));
                if(rewriteFrames){
                    putU32(rec,16,packNormal(normals[i],u32(rec,16)));
                    if(valid[i]&&!packTangent(rec,tan[i],sign[i])){error="tangent was not unit length";return false;}
                }
                if(rec.compare(8,8,mesh.data,pos+8,8)!=0||rec.compare(20,20,mesh.data,pos+20,20)!=0){error="unrelated vertex bytes changed";return false;}
                out.replace(pos,40,rec);
            }
        }
    }
    // Read the result back: same layout, positions within quantisation, no flipped triangles.
    std::vector<Descriptor> again;std::vector<Layout> againLayouts;std::string check;
    if(!layoutOf(out,again,againLayouts,check)||againLayouts.size()!=mesh.layouts.size()||again.size()!=mesh.descriptors.size()){error="the rewritten mesh does not read back";return false;}
    Mesh written{out,again,againLayouts};
    for(size_t li=0;li<decoded.size();++li){
        const auto& x=decoded[li];const auto& a=againLayouts[li];
        if(a.vertexOffset!=x.layout->vertexOffset||a.indexOffset!=x.layout->indexOffset||a.vertices!=x.layout->vertices||a.indices!=x.layout->indices){error="the rewritten layout moved";return false;}
        const auto actual=positions(written,a);
        for(size_t i=0;i<actual.size();++i)for(int k=0;k<3;++k)stats.maxError=std::max(stats.maxError,std::fabs(actual[i][k]-x.q[i][k]));
        for(const auto& t:x.f){
            const auto n0=cross(sub(x.p[t[1]],x.p[t[0]]),sub(x.p[t[2]],x.p[t[0]]));
            const auto n1=cross(sub(actual[t[1]],actual[t[0]]),sub(actual[t[2]],actual[t[0]]));
            if(norm(n0)>1e-9&&norm(n1)>1e-9&&dot(n0,n1)<0){error="a triangle flipped";return false;}
        }
    }
    if(stats.maxError>=0.00015){error="positions did not survive quantisation";return false;}
    return true;
}
}
