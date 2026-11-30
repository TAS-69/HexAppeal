// Runs the built-in Venus outfit refit outside the game, for checking against the development tool.
// Usage: outfit_refit_engine_tests.exe <game> <output> <records> check|refit|all [--ignore <entry>]... <part>...
#include "../src/outfit_refit.h"
#include <cstdio>
#include <cstring>
#include <string>

int main(int argc,char** argv){
    if(argc<5){std::fprintf(stderr,"usage: %s <game> <output> <records> check|refit|all [--ignore entry]... parts...\n",argv[0]);return 2;}
    hex::OutfitRefitJob job;
    job.game=std::filesystem::u8path(argv[1]);job.output=std::filesystem::u8path(argv[2]);job.records=std::filesystem::u8path(argv[3]);
    const std::string mode=argv[4];
    job.mode=mode=="check"?hex::OutfitRefitMode::Check:mode=="all"?hex::OutfitRefitMode::RefitAll:hex::OutfitRefitMode::Refit;
    for(int i=5;i<argc;++i){
        if(!std::strcmp(argv[i],"--ignore")&&i+1<argc){job.ignoreMods.push_back(argv[++i]);continue;}
        if(!std::strcmp(argv[i],"--range")&&i+1<argc){job.settings.rangeCm=std::atoi(argv[++i]);continue;}
        if(!std::strcmp(argv[i],"--gap")&&i+1<argc){job.settings.gapMm=std::atoi(argv[++i]);continue;}
        if(!std::strcmp(argv[i],"--tighten")){job.settings.tighten=true;continue;}
        job.parts.push_back(argv[i]);
    }
    hex::OutfitRefitResult result;
    const bool ok=hex::runOutfitRefit(job,result);
    for(const auto& l:result.lines)
        std::printf("piece|%s|%s|%s|%s|%s|%s|%s|%s\n",l.part.c_str(),l.model.c_str(),l.state.c_str(),l.madeFor.c_str(),l.source.c_str(),l.detail.c_str(),l.installed.c_str(),l.current.c_str());
    std::printf("done|%d|%s|%d|%s|%d|%d|%ds\n",result.written,result.output.c_str(),int(result.outputEnabled),mode.c_str(),result.removed,result.total,result.seconds);
    if(!ok)std::printf("error|%s\n",result.error.c_str());
    return ok?0:1;
}
