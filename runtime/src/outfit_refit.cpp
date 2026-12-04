#include "outfit_refit.h"
#include "core/log.h"
#include "game_archive.h"
#include "pac_mesh.h"
#include "refit_geometry.h"
#include <Windows.h>
#include <ShlObj.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <map>
#include <memory>
#include <mutex>
#include <regex>
#include <set>
#include <sstream>
#include <thread>

namespace fs=std::filesystem;
namespace hex {
namespace {
constexpr const char* damianeBody="character/model/1_pc/2_phw/nude/phw_00_nude_00_0001_damian.pac";
constexpr const char* outputTitle="Hex Appeal - Venus Fits (local)";
std::mutex mutex;
OutfitRefitStatus state;
std::atomic<bool> running{false};

fs::path localFolder(){
    wchar_t local[MAX_PATH]{};
    if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,local)))return {};
    return fs::path(local)/L"HexAppeal";
}
fs::path settingsFile(){const auto folder=localFolder();return folder.empty()?fs::path():folder/L"refit.ini";}
int readInt(const wchar_t* key,int fallback){return int(GetPrivateProfileIntW(L"OutfitRefit",key,fallback,settingsFile().c_str()));}
std::string lower(std::string s){for(auto& c:s)c=char(std::tolower((unsigned char)c));return s;}
std::string utf8(const fs::path& p){const auto s=p.u8string();return std::string(s.begin(),s.end());}
std::string readFile(const fs::path& p){std::ifstream in(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(in),{});}
// DMM keeps mods under the game folder, so nested outfit mods pass Windows' 260-character path limit
// (DamiElf 2.5, Dusk and Dawn). Scans and reads use the extended-length form so those files are seen.
fs::path extendedPath(const fs::path& p){
    const auto text=p.lexically_normal().wstring();
    if(text.rfind(L"\\\\?\\",0)==0)return p;
    if(text.rfind(L"\\\\",0)==0)return fs::path(L"\\\\?\\UNC\\"+text.substr(2));
    if(text.size()>2&&text[1]==L':'&&text[2]==L'\\')return fs::path(L"\\\\?\\"+text);
    return p;
}
bool writeFile(const fs::path& p,const std::string& data){
    std::error_code ec;fs::create_directories(p.parent_path(),ec);
    auto temp=p;temp+=L".tmp";
    {std::ofstream out(temp,std::ios::binary|std::ios::trunc);out.write(data.data(),std::streamsize(data.size()));if(!out)return false;}
    return MoveFileExW(temp.c_str(),p.c_str(),MOVEFILE_REPLACE_EXISTING|MOVEFILE_WRITE_THROUGH)!=FALSE;
}
fs::path gameFolder(){
    wchar_t exe[32768]{};const auto n=GetModuleFileNameW(nullptr,exe,32768);
    if(!n||n>=32768)return {};
    const fs::path path(exe);
    return path.parent_path().filename()==L"bin64"?path.parent_path().parent_path():path.parent_path();
}

// Minimal JSON reader for DMM's config.json.
struct Json {
    enum Kind {Null,Bool,Number,String,Array,Object} kind=Null;
    std::string text;std::vector<Json> items;std::vector<std::pair<std::string,Json>> fields;
    const Json* get(const std::string& key) const{for(const auto& f:fields)if(f.first==key)return &f.second;return nullptr;}
};
struct JsonReader {
    const std::string& s;size_t at=0;
    void space(){while(at<s.size()&&(s[at]==' '||s[at]=='\t'||s[at]=='\r'||s[at]=='\n'))++at;}
    bool string(std::string& out){
        if(at>=s.size()||s[at]!='"')return false;++at;out.clear();
        while(at<s.size()&&s[at]!='"'){
            char c=s[at++];
            if(c!='\\'){out+=c;continue;}
            if(at>=s.size())return false;
            c=s[at++];
            switch(c){case 'n':out+='\n';break;case 't':out+='\t';break;case 'r':out+='\r';break;case 'b':out+='\b';break;case 'f':out+='\f';break;
                case 'u':{
                    if(at+4>s.size())return false;
                    unsigned cp=std::stoul(s.substr(at,4),nullptr,16);at+=4;
                    if(cp>=0xD800&&cp<=0xDBFF&&at+6<=s.size()&&s[at]=='\\'&&s[at+1]=='u'){const unsigned lo=std::stoul(s.substr(at+2,4),nullptr,16);at+=6;cp=0x10000+((cp-0xD800)<<10)+(lo-0xDC00);}
                    if(cp<0x80)out+=char(cp);
                    else if(cp<0x800){out+=char(0xC0|(cp>>6));out+=char(0x80|(cp&63));}
                    else if(cp<0x10000){out+=char(0xE0|(cp>>12));out+=char(0x80|((cp>>6)&63));out+=char(0x80|(cp&63));}
                    else{out+=char(0xF0|(cp>>18));out+=char(0x80|((cp>>12)&63));out+=char(0x80|((cp>>6)&63));out+=char(0x80|(cp&63));}
                    break;}
                default:out+=c;}
        }
        if(at>=s.size())return false;++at;return true;
    }
    bool value(Json& v){
        space();if(at>=s.size())return false;
        const char c=s[at];
        if(c=='"'){v.kind=Json::String;return string(v.text);}
        if(c=='{'){
            v.kind=Json::Object;++at;space();
            if(at<s.size()&&s[at]=='}'){++at;return true;}
            for(;;){
                space();std::string key;if(!string(key))return false;space();
                if(at>=s.size()||s[at]!=':')return false;++at;
                Json item;if(!value(item))return false;v.fields.emplace_back(std::move(key),std::move(item));
                space();if(at<s.size()&&s[at]==','){++at;continue;}
                if(at<s.size()&&s[at]=='}'){++at;return true;}
                return false;
            }
        }
        if(c=='['){
            v.kind=Json::Array;++at;space();
            if(at<s.size()&&s[at]==']'){++at;return true;}
            for(;;){
                Json item;if(!value(item))return false;v.items.push_back(std::move(item));
                space();if(at<s.size()&&s[at]==','){++at;continue;}
                if(at<s.size()&&s[at]==']'){++at;return true;}
                return false;
            }
        }
        const size_t start=at;
        while(at<s.size()&&std::string(",}] \t\r\n").find(s[at])==std::string::npos)++at;
        v.text=s.substr(start,at-start);
        v.kind=v.text=="true"||v.text=="false"?Json::Bool:v.text=="null"?Json::Null:Json::Number;
        return at>start;
    }
};
bool parseJson(const std::string& text,Json& out){
    std::string s=text;if(s.size()>=3&&s.compare(0,3,"\xEF\xBB\xBF")==0)s.erase(0,3);
    JsonReader r{s};return r.value(out);
}

// Installed files by game path: DMM's enabled mods in load order (last wins, per-file overrides honoured),
// then the game's own archives.
struct Layer {std::string entry;fs::path path,root;};
class Sources {
public:
    fs::path dmm,mods;std::set<std::string> active;std::vector<std::string> order;
    std::map<std::string,std::vector<Layer>> layers;std::map<std::string,std::string> overrides;std::set<fs::path> excluded;
    explicit Sources(const fs::path& game,const std::vector<std::string>& ignore):game(game){
        for(const auto& root:{game/L"nexus_downloads"/L"dmm_update",game}){std::error_code ec;if(fs::is_regular_file(root/L"config.json",ec)){dmm=root;break;}}
        if(dmm.empty())dmm=game/L"nexus_downloads"/L"dmm_update";
        Json config;const bool parsed=parseJson(readFile(dmm/L"config.json"),config)&&config.kind==Json::Object;
        const auto strings=[&](const char* key){std::vector<std::string> out;if(!parsed)return out;if(const auto* v=config.get(key))for(const auto& i:v->items)if(i.kind==Json::String)out.push_back(i.text);return out;};
        mods=dmm/L"mods";
        if(parsed)if(const auto* p=config.get("modsPath");p&&p->kind==Json::String&&!p->text.empty())mods=fs::u8path(p->text);
        const auto activeList=strings("activeBrowserMods");active.insert(activeList.begin(),activeList.end());
        for(const auto& e:strings("definitiveLoadOrder"))if(e.rfind("browser:",0)==0&&active.count(e.substr(8)))order.push_back(e.substr(8));
        for(const auto& e:activeList)if(std::find(order.begin(),order.end(),e)==order.end())order.push_back(e);
        if(parsed)if(const auto* o=config.get("browserFileOverrides"))for(const auto& f:o->fields)if(f.second.kind==Json::String)overrides[lower(f.first)]=f.second.text;
        std::vector<std::string> kept;
        for(const auto& entry:order){
            if(std::find(ignore.begin(),ignore.end(),entry)!=ignore.end())continue;
            const auto folder=mods/fs::u8path(entry);std::error_code ec;
            if(!fs::is_directory(folder,ec))continue;
            kept.push_back(entry);
            const auto root=fs::weakly_canonical(folder,ec);
            const auto scan=extendedPath(folder);
            for(fs::recursive_directory_iterator it(scan,fs::directory_options::skip_permission_denied,ec),end;it!=end;it.increment(ec)){
                if(ec)break;
                if(!it->is_regular_file(ec))continue;
                auto rel=lower(utf8(it->path().lexically_relative(scan)));
                std::replace(rel.begin(),rel.end(),'\\','/');
                const auto at=rel.find("character/");
                if(at==std::string::npos||(at&&rel[at-1]!='/'))continue;
                layers[rel.substr(at)].push_back({entry,it->path(),root});
            }
        }
        order=kept;
    }
    void exclude(const fs::path& folder){std::error_code ec;excluded.insert(fs::weakly_canonical(folder,ec));}
    const Layer* winner(const std::string& key) const{
        const auto found=layers.find(key);if(found==layers.end())return nullptr;
        if(const auto o=overrides.find(key);o!=overrides.end())
            for(const auto& l:found->second)if((l.entry==o->second||l.entry.rfind(o->second+"/",0)==0)&&!excluded.count(l.root))return &l;
        for(auto it=found->second.rbegin();it!=found->second.rend();++it)if(!excluded.count(it->root))return &*it;
        return nullptr;
    }
    bool read(const std::string& key,std::string& data,std::string& origin){
        if(const auto* l=winner(key)){data=readFile(l->path);origin=l->entry;return !data.empty();}
        origin="game";
        data=(key.rfind("character/bin__/prefab/",0)==0?prefabs():models()).read(key);
        return !data.empty();
    }
    std::string findPrefab(const std::string& part){
        const auto name="/"+lower(part)+".prefab";
        std::string hit;
        for(const auto& [key,list]:layers)
            if(key.rfind("character/bin__/prefab/",0)==0&&key.size()>name.size()&&key.compare(key.size()-name.size(),name.size(),name)==0&&winner(key))hit=key;
        if(!hit.empty())return hit;
        for(const auto route:prefabs().routes())
            if(route.size()>name.size()&&route.compare(route.size()-name.size(),name.size(),name)==0)return std::string(route);
        return {};
    }
    std::vector<std::pair<std::string,fs::path>> libraryBodies() const{
        std::vector<std::pair<std::string,fs::path>> out;std::error_code ec;
        const auto scan=extendedPath(mods);
        for(fs::recursive_directory_iterator it(scan,fs::directory_options::skip_permission_denied,ec),end;it!=end;it.increment(ec)){
            if(ec)break;
            if(!it->is_regular_file(ec)||lower(utf8(it->path().filename()))!="phw_00_nude_00_0001_damian.pac")continue;
            const auto rel=it->path().lexically_relative(scan);
            auto part=rel.begin();std::string label=utf8(*part);
            if(++part!=rel.end()){const auto second=utf8(*part);if(!second.empty()&&(second[0]=='['||(second.size()>1&&std::isdigit((unsigned char)second[0])&&std::isdigit((unsigned char)second[1]))))label+=" / "+second;}
            out.push_back({label,it->path()});
        }
        return out;
    }
    std::string vanillaBody(){return models().read(damianeBody);}
private:
    fs::path game;
    // The archive index is large; it is read once per game session.
    GameArchive& models(){static std::unique_ptr<GameArchive> a;static fs::path at;if(!a||at!=game){a=std::make_unique<GameArchive>(game/L"0009","character/model/1_pc/2_phw");at=game;}return *a;}
    GameArchive& prefabs(){static std::unique_ptr<GameArchive> a;static fs::path at;if(!a||at!=game){a=std::make_unique<GameArchive>(game/L"0009","character/bin__/prefab");at=game;}return *a;}
};

std::vector<std::string> prefabModels(const std::string& data){
    std::set<std::string> found;
    const std::string start="character/model/";
    const auto allowed=[](char c){return std::isalnum((unsigned char)c)||c=='_'||c=='/'||c=='-'||c=='.';};
    for(size_t at=data.find(start);at!=std::string::npos;at=data.find(start,at+1)){
        for(size_t end=at+start.size();end<data.size()&&allowed(data[end]);++end)
            if(end+1>=at+start.size()+4&&data.compare(end-3,4,".pac")==0){found.insert(lower(data.substr(at,end+1-at)));break;}
    }
    return {found.begin(),found.end()};
}
std::string pretty(const std::string& name){
    if(name.empty())return {};
    if(name=="game")return "Crimson Desert";
    static const std::regex suffix(R"(_\d+_[^_/]+_\d{4}-\d\d-\d\dT[^_/]+_[A-Za-z0-9]+)");
    auto out=std::regex_replace(name,suffix,"");
    std::replace(out.begin(),out.end(),'_',' ');
    while(!out.empty()&&out.back()==' ')out.pop_back();
    return out;
}
std::string stem(const std::string& path){const auto slash=path.find_last_of('/');const auto dot=path.find_last_of('.');return path.substr(slash+1,dot==std::string::npos||dot<slash?std::string::npos:dot-slash-1);}
uint32_t fnv(const std::string& s){uint32_t h=2166136261u;for(const unsigned char c:s){h^=c;h*=16777619u;}return h;}
std::string number(double v,int digits=1){std::ostringstream o;o.setf(std::ios::fixed);o.precision(digits);o<<v;return o.str();}

// source: checksum of the original piece the refit was made from; empty in records from 1.1.8 to 1.1.9.
struct Record {std::string part,settings,madeFor,from,time,source;};
std::string checksum(const std::string& data){char text[16];sprintf_s(text,"%08x",fnv(data));return text;}
std::string settingsText(const OutfitRefitSettings& s){
    return std::to_string(s.rangeCm)+"/"+std::to_string(s.gapMm)+"/"+(s.tighten?"1":"0")+"/"+std::to_string(s.tightenMaxMm);
}
std::map<std::string,Record> loadRecords(const fs::path& file,const fs::path& output){
    std::map<std::string,Record> out;std::ifstream in(file);
    for(std::string line;std::getline(in,line);){
        std::vector<std::string> f;std::stringstream ss(line);std::string x;while(std::getline(ss,x,'\t'))f.push_back(x);
        if(f.size()<6)continue;
        std::error_code ec;
        if(!fs::is_regular_file(output/L"files"/L"0009"/fs::u8path(f[0]),ec))continue;
        out[f[0]]={f[1],f[2],f[3],f[4],f[5],f.size()>6?f[6]:std::string()};
    }
    return out;
}
bool saveRecords(const fs::path& file,const std::map<std::string,Record>& records){
    std::string text;
    for(const auto& [model,r]:records)text+=model+'\t'+r.part+'\t'+r.settings+'\t'+r.madeFor+'\t'+r.from+'\t'+r.time+'\t'+r.source+'\n';
    return writeFile(file,text);
}
std::string now(){
    const auto t=std::time(nullptr);std::tm tm{};localtime_s(&tm,&t);
    char b[32];std::strftime(b,sizeof b,"%Y-%m-%d %H:%M:%S",&tm);return b;
}
}

bool runOutfitRefit(const OutfitRefitJob& job,OutfitRefitResult& result) try{
    using namespace refit;
    const auto started=std::chrono::steady_clock::now();
    const auto& s=job.settings;
    const bool dry=job.mode==OutfitRefitMode::Check;
    Sources src(job.game,job.ignoreMods);
    const auto output=job.output.empty()?src.mods/fs::u8path(outputTitle):job.output;
    src.exclude(output);src.exclude(src.mods/fs::u8path(outputTitle));   // never refit Hex Appeal's own refits
    result.output=utf8(output);
    const auto recordsFolder=job.records.empty()?localFolder()/L"Refit":job.records;
    char tag[16];sprintf_s(tag,"%08x",fnv(lower(utf8(output))));
    const auto recordsFile=recordsFolder/(std::string("refits-")+tag+".tsv");
    auto records=loadRecords(recordsFile,output);bool recordsChanged=false;
    if(!dry)for(const auto* stray:{L"refits.json",L"refit-report.json"}){std::error_code ec;fs::remove(output/stray,ec);}   // older test builds kept these in the mod folder
    auto parts=job.parts;
    if(job.mode==OutfitRefitMode::RefitAll){std::set<std::string> all;for(const auto& [m,r]:records)all.insert(r.part);parts.assign(all.begin(),all.end());}

    // Bodies: the mounted Damiane body is the target; the vanilla and every installed Damiane body are candidates.
    std::string targetData,targetOrigin;
    if(!src.read(damianeBody,targetData,targetOrigin)){result.failed=true;result.error="No Damiane body is installed.";return false;}
    std::string error;pac::Mesh mesh;
    if(!pac::read(targetData,mesh,error)){result.failed=true;result.error="The Venus body could not be read: "+error;return false;}
    struct Candidate {std::string label;BodyMesh body;std::unique_ptr<Surface> surface;};
    std::vector<Candidate> candidates;
    candidates.push_back({"Venus",bodyMesh(pac::lod0Parts(mesh)),nullptr});
    std::set<uint32_t> seen{fnv(targetData)};
    const auto addBody=[&](const std::string& label,const std::string& data){
        if(data.empty()||!seen.insert(fnv(data)).second)return;
        pac::Mesh m;std::string e;if(!pac::read(data,m,e))return;
        auto body=bodyMesh(pac::lod0Parts(m));
        if(sameTopology(body,candidates[0].body))candidates.push_back({label,std::move(body),nullptr});
    };
    addBody("Vanilla Damiane",src.vanillaBody());
    for(const auto& [label,path]:src.libraryBodies())addBody(label,readFile(path));
    for(auto& c:candidates)c.surface=std::make_unique<Surface>(c.body.points,c.body.faces);
    const auto& target=candidates[0];
    std::map<size_t,std::unique_ptr<BodyField>> fields;
    const double gap=s.gapMm/1000.0,range=s.rangeCm/100.0,tightenMax=s.tightenMaxMm/1000.0;
    const auto outputEntry=utf8(output.filename());
    const bool enabled=src.active.count(outputEntry)!=0;
    const auto dropOld=[&](const std::string& model,OutfitRefitLine& line){
        if(dry)return;
        std::error_code ec;
        if(fs::remove(output/L"files"/L"0009"/fs::u8path(model),ec)){records.erase(model);recordsChanged=true;line.detail+=line.detail.empty()?"old refit removed":"; old refit removed";++result.removed;}
    };

    std::set<std::string> done;
    for(const auto& part:parts){
        const auto prefab=src.findPrefab(part);
        std::string prefabData,prefabOrigin;
        if(prefab.empty()||!src.read(prefab,prefabData,prefabOrigin)){result.lines.push_back({part,"","missing","","","Not found in the game or your mods","none",""});continue;}
        for(const auto& model:prefabModels(prefabData)){
            if(!done.insert(model).second)continue;
            if(model.rfind("character/model/1_pc/2_phw/",0)!=0||model.find("/weapon/")!=std::string::npos||model.find("/13_hel/")!=std::string::npos||
               model.find("/nude/")!=std::string::npos||model.find("/head/")!=std::string::npos)continue;   // not a body-fitted Damiane piece
            OutfitRefitLine line{part,stem(model),"","","","","none",""};
            std::error_code ec;
            const bool installedFile=fs::is_regular_file(output/L"files"/L"0009"/fs::u8path(model),ec);
            std::string raw,origin;
            // current: "1" made from this original with these settings, "0" other settings, "2" from an earlier
            // version of the original piece (the outfit mod was updated since the refit).
            const auto finish=[&](){
                if(installedFile&&fs::is_regular_file(output/L"files"/L"0009"/fs::u8path(model),ec)){
                    line.installed=enabled?"enabled":"disabled";
                    const auto r=records.find(model);
                    line.current=r==records.end()?"":!raw.empty()&&!r->second.source.empty()&&r->second.source!=checksum(raw)?"2":
                        r->second.settings==settingsText(s)?"1":"0";
                }
                result.lines.push_back(line);
            };
            if(!src.read(model,raw,origin)){line.state="missing";line.detail="Mesh not found";finish();continue;}
            line.source=pretty(origin);
            pac::Mesh garment;
            if(!pac::read(raw,garment,error)){line.state="unsupported";line.detail=error;finish();continue;}
            const auto lod=pac::lod0(garment);
            const auto dTarget=target.surface->distance(lod.points);
            size_t nearCount=0;for(const auto d:dTarget)if(std::fabs(d)<0.04)++nearCount;
            if(nearCount<30){line.state="loose";finish();continue;}
            // The body a piece was made for: compare snug areas where the bodies differ with snug areas where
            // they agree; on its own body a piece keeps the same thickness and stays outside in both.
            std::vector<std::vector<double>> dists{dTarget};
            for(size_t c=1;c<candidates.size();++c)dists.push_back(candidates[c].surface->distance(lod.points));
            std::vector<double> differ,agree;std::vector<size_t> discIdx,calmIdx;
            for(size_t i=0;i<lod.points.size();++i){
                double lo=1e30,hi=-1e30,closest=1e30;
                for(const auto& d:dists){lo=std::min(lo,d[i]);hi=std::max(hi,d[i]);closest=std::min(closest,std::fabs(d[i]));}
                if(closest>=0.02)continue;
                if(hi-lo>0.003)discIdx.push_back(i);else if(hi-lo<0.001)calmIdx.push_back(i);
            }
            size_t best=0;
            if(discIdx.size()>=30&&calmIdx.size()>=30){
                std::vector<double> score(dists.size());
                for(size_t c=0;c<dists.size();++c){
                    std::vector<double> disc,calm;double inDisc=0,inCalm=0;
                    for(const auto i:discIdx){disc.push_back(dists[c][i]);inDisc+=dists[c][i]<-0.002;}
                    for(const auto i:calmIdx){calm.push_back(dists[c][i]);inCalm+=dists[c][i]<-0.002;}
                    const double shift=std::fabs(median(disc)-median(calm))*1000;
                    const double inside=std::fabs(inDisc/disc.size()-inCalm/calm.size())*100;
                    score[c]=(0.3*shift+0.3*spread(disc)*1000+0.25*inside)/1000;
                }
                best=size_t(std::min_element(score.begin(),score.end())-score.begin());
                if(best&&score[0]-score[best]<0.0015)best=0;
            }
            line.madeFor=best?pretty(candidates[best].label):"Venus";
            // Keep the piece's own relation to its body: points meant to sit inside it (hidden by the game's
            // shrinking) may stay that deep; points outside it keep at least the clearance.
            const double clearance=std::max(gap*0.5,0.001);
            std::vector<double> required(lod.points.size());
            for(size_t i=0;i<required.size();++i){const double d=dists[best][i];required[i]=d>=0?std::min(d,clearance):d;}
            const auto before=summary(dTarget,required);
            const bool slotOk=model.find("/9_upperbody/")!=std::string::npos||model.find("/10_lowerbody/")!=std::string::npos;
            const BodyField* field=nullptr;
            if(best){
                auto& f=fields[best];
                if(!f)f=std::make_unique<BodyField>(candidates[best].body,target.body,range);
                field=f.get();
            }else if(!(s.tighten&&slotOk)){line.state="fits";dropOld(model,line);finish();continue;}
            auto moved=lod.points;if(field)field->apply(moved);
            CorrectionReport report;
            auto vec=corrections(moved,lod.faces,*target.surface,required,gap,s.tighten&&slotOk,tightenMax,report);
            CorrectionField fix(moved,std::move(vec));
            const auto full=[field,&fix](std::vector<pac::Vec3>& p){if(field)field->apply(p);fix.apply(p);};
            auto after=lod.points;full(after);
            const auto afterSummary=summary(target.surface->distance(after),required);
            double change=0;for(size_t i=0;i<after.size();++i){const auto d=pac::Vec3{after[i][0]-lod.points[i][0],after[i][1]-lod.points[i][1],after[i][2]-lod.points[i][2]};change=std::max(change,std::sqrt(d[0]*d[0]+d[1]*d[1]+d[2]*d[2]));}
            line.detail="clipping "+std::to_string(before.clipping)+" -> "+std::to_string(afterSummary.clipping)+" points, moves up to "+number(change*1000)+" mm";
            if(change<0.0005){line.state="fits";line.detail.clear();dropOld(model,line);finish();continue;}
            if(afterSummary.clipping>before.clipping){line.state="kept";dropOld(model,line);finish();continue;}
            if(dry){line.state="needs";finish();continue;}
            std::string written;pac::WriteStats stats;
            if(!pac::rewrite(garment,full,written,stats,error)){line.state="kept";line.detail="could not write a clean mesh: "+error;dropOld(model,line);finish();continue;}
            if(!writeFile(output/L"files"/L"0009"/fs::u8path(model),written)){line.state="error";line.detail="could not write the refit file";finish();continue;}
            records[model]={part,settingsText(s),line.madeFor,origin,now(),checksum(raw)};recordsChanged=true;
            line.state="refit";line.installed=enabled?"enabled":"disabled";line.current="1";
            result.lines.push_back(line);++result.written;
        }
    }
    if(result.written&&!dry){
        writeFile(output/L"mod.json",std::string("{\n  \"modinfo\": {\n    \"title\": \"")+outputTitle+"\",\n    \"version\": \"0.1.0\",\n    \"author\": \"local\",\n"
            "    \"description\": \"Outfit pieces refit to Venus Body for Damiane on this computer by Hex Appeal. Made from your installed files; not for redistribution. Load after the outfit mods.\"\n  }\n}\n");
    }
    if(recordsChanged&&!dry)saveRecords(recordsFile,records);
    result.total=int(records.size());result.outputEnabled=enabled;
    result.seconds=int(std::chrono::duration_cast<std::chrono::seconds>(std::chrono::steady_clock::now()-started).count());
    return true;
}catch(const std::exception& e){result.failed=true;result.error=std::string("The refit stopped: ")+e.what();return false;}

OutfitRefitSettings outfitRefitSettings(){
    OutfitRefitSettings s;
    s.rangeCm=std::clamp(readInt(L"RangeCm",s.rangeCm),minimumRefitRangeCm,maximumRefitRangeCm);
    s.gapMm=std::clamp(readInt(L"GapMm",s.gapMm),0,maximumRefitGapMm);
    s.tighten=readInt(L"Tighten",0)!=0;
    s.tightenMaxMm=std::clamp(readInt(L"TightenMaxMm",s.tightenMaxMm),0,maximumRefitTightenMm);
    return s;
}
bool saveOutfitRefitSettings(const OutfitRefitSettings& s,std::string& error){
    const auto file=settingsFile();
    if(file.empty()){error="The refit settings could not be saved.";return false;}
    std::error_code ec;fs::create_directories(file.parent_path(),ec);
    const auto write=[&](const wchar_t* key,int value){return WritePrivateProfileStringW(L"OutfitRefit",key,std::to_wstring(value).c_str(),file.c_str())!=FALSE;};
    if(!write(L"RangeCm",s.rangeCm)||!write(L"GapMm",s.gapMm)||!write(L"Tighten",s.tighten?1:0)||!write(L"TightenMaxMm",s.tightenMaxMm)){
        error="The refit settings could not be saved.";return false;
    }
    return true;
}
OutfitRefitStatus outfitRefitStatus(){
    std::lock_guard<std::mutex> lock(mutex);
    auto copy=state;
    copy.helperReady=true;copy.helperDetail="Outfit refit is built into Hex Appeal.";
    copy.running=running.load();
    return copy;
}
bool startOutfitRefit(const std::string& witchName,const std::string& key,const std::vector<std::string>& parts,
                      OutfitRefitMode mode,std::string& error){
    if(parts.empty()&&mode!=OutfitRefitMode::RefitAll){error="This character has no outfit pieces to refit.";return false;}
    if(running.exchange(true)){error="A refit or outfit check is already running.";return false;}
    OutfitRefitJob job;job.game=gameFolder();job.parts=parts;job.settings=outfitRefitSettings();job.mode=mode;
    {
        std::lock_guard<std::mutex> lock(mutex);
        auto& result=mode==OutfitRefitMode::Check?state.check:mode==OutfitRefitMode::Refit?state.refit:state.all;
        result=OutfitRefitResult{};result.witch=witchName;result.key=key;
        state.running=true;state.runningMode=mode;state.runningWitch=witchName;state.runningKey=key;
    }
    const char* name=mode==OutfitRefitMode::Check?"check":mode==OutfitRefitMode::Refit?"refit":"refit of all refits";
    LOG("Outfit %s started for %s: %zu part(s), range %d cm, gap %d mm, tighten %d (%d mm).",name,witchName.c_str(),parts.size(),
        job.settings.rangeCm,job.settings.gapMm,int(job.settings.tighten),job.settings.tightenMaxMm);
    std::thread([job,witchName,key,mode,name]{
        SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
        OutfitRefitResult result;result.witch=witchName;result.key=key;
        runOutfitRefit(job,result);
        result.finished=true;result.finishedAt=GetTickCount64();
        LOG("Outfit %s for %s finished in %d s: %zu mesh(es), %d written, %d old refit(s) removed%s%s",name,witchName.c_str(),result.seconds,
            result.lines.size(),result.written,result.removed,result.failed?"; ":"",result.failed?result.error.c_str():"");
        {
            std::lock_guard<std::mutex> lock(mutex);
            (mode==OutfitRefitMode::Check?state.check:mode==OutfitRefitMode::Refit?state.refit:state.all)=std::move(result);
            state.running=false;
        }
        running=false;
    }).detach();
    return true;
}
}
