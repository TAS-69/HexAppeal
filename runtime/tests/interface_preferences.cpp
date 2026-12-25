#include "runtime.h"
#include "core/log.h"
#include "core/state.h"
#include "graphics_diagnostics.h"
#include "live_versions.h"
#include <cmath>
#include <fstream>
#include <stdexcept>
static void require(bool value,const char* message){if(!value)throw std::runtime_error(message);}

static void checkDependencyDigest(const std::filesystem::path& folder){
    const auto file=folder/L"digest-fixture.bin";
    {std::ofstream fixture(file,std::ios::binary);fixture<<"original";}
    const auto original=hex::sha256(file,true);
    const auto modified=std::filesystem::last_write_time(file);
    require(original.size()==64&&original==hex::sha256(file)&&original==hex::sha256(file,true),
        "cached and fresh dependency hashes agree");
    {std::ofstream fixture(file,std::ios::binary|std::ios::trunc);fixture<<"modified";}
    std::filesystem::last_write_time(file,modified);
    const auto changed=hex::sha256(file,true);
    require(changed.size()==64&&changed!=original&&changed==hex::sha256(file),
        "editing a dependency with the same size and mtime invalidates its hash");
    std::filesystem::rename(file,folder/L"digest-replaced.bin");
    require(hex::sha256(file,true).empty(),"a removed path does not return its previous hash");
    {std::ofstream fixture(file,std::ios::binary);fixture<<"original";}
    std::filesystem::last_write_time(file,modified);
    require(hex::sha256(file,true)==original,"a replacement file is hashed again");
}

static void checkLiveVersions(){
    using hex::LiveCheck;
    const auto unlisted=[](const char* name){hex::DependencyFile file;file.valid=true;file.path=name;file.detail=hex::unverifiedDependency(name);return file;};
    const auto warns=[](const hex::DependencyFile& file){return file.valid&&!file.verified&&!file.checking;};
    const auto shared=hex::unverifiedDependency("Venus Body for Damiane"),fileList=hex::unverifiedDependency("DMM's active file-list format");
    hex::DependencyStatus start;
    start.instant=unlisted("Instant Surgery");start.physics=unlisted("Two Reasons Body Physics");start.creator=unlisted("Character Creator");start.spouse=unlisted("Spouse Overhaul");
    start.venus=unlisted("Venus Body for Damiane");start.hex=unlisted("Hex's Hentai Preset");start.hex.detail+=" Kept note.";
    start.bodyMode=hex::BodyMode::Venus;start.bodyVerified=start.venusMounted=true;start.venusBodySlots=0b0111101;
    start.bodyWarning=fileList+"\n\n"+shared;start.bodyDetail=start.bodyWarning;
    start.slotBodyWarnings[1]=hex::unverifiedDependency("the mounted witch body replacement");
    start.slotBodyWarnings[3]=hex::unverifiedDependency("the mounted witch appearance replacement");
    const auto run=[&](const hex::LiveChecks& live){auto status=start;hex::applyLiveChecks(status,live);return status;};

    auto status=run({});
    for(const auto* file:{&status.instant,&status.physics,&status.creator,&status.spouse,&status.venus,&status.hex})
        require(file->checking&&!file->verified&&!file->liveChecked&&file->detail.find("not been verified")==std::string::npos,"an untried version is being checked, neither verified nor warned about");
    require(status.hex.detail.rfind("Checking this version: ",0)==0&&status.hex.detail.find(" Kept note.")!=std::string::npos,"text after the version warning stays");
    require(status.bodyWarning.empty()&&status.bodyDetail.find("Checking")==0&&status.checkingBodyWitches==0b1010&&status.witchBodyWarnings[1].empty(),"untried bodies are named as not checked yet");

    hex::LiveChecks passed;passed.instant=passed.physics=passed.creator=passed.spouse=passed.preset=LiveCheck::Passed;passed.shapedBodies=0b1000;
    status=run(passed);
    for(const auto* file:{&status.instant,&status.physics,&status.creator,&status.spouse,&status.venus,&status.hex})
        require(file->verified&&file->liveChecked&&!file->checking&&file->detail.rfind("Verified by Hex Appeal's own checks: ",0)==0,"a version that passed its own check is verified");
    require(status.checkingBodyWitches==0b0010&&status.witchBodyWarnings[3].empty()&&status.bodyDetail==status.venus.detail,"only the witch who took a shape is settled");

    hex::LiveChecks failed;failed.instant=failed.physics=failed.creator=failed.spouse=failed.preset=LiveCheck::Failed;failed.refusedBodies=0b1000;
    status=run(failed);
    for(const auto* file:{&status.instant,&status.physics,&status.creator,&status.spouse,&status.venus,&status.hex})
        require(warns(*file)&&file->detail.find("not been verified")!=std::string::npos,"a version that failed its check keeps its warning");
    require(status.bodyWarning==shared&&status.bodyDetail==shared,"a refused body keeps the shared warning, without the file list's");
    require(!status.witchBodyWarnings[3].empty()&&status.witchBodyWarnings[1].empty()==false&&status.checkingBodyWitches==0,"without Instant Surgery's functions no body can be checked, so each keeps its warning ");

    // Bari wears another body here, so what happens to her says nothing about the Venus file.
    hex::LiveChecks other;other.shapedBodies=0b0010;
    status=run(other);require(status.venus.checking&&!status.venus.verified&&status.witchBodyWarnings[1].empty()&&!(status.checkingBodyWitches&0b0010),"another body doesn't settle Venus");
    other.shapedBodies=0;other.refusedBodies=0b0010;
    status=run(other);require(status.venus.checking&&!status.witchBodyWarnings[1].empty(),"another body's refusal doesn't fail Venus");
    other.shapedVenusAddon=true;
    require(run(other).venus.verified,"an add-on character with the mounted body settles Venus");
    other=passed;other.shapedBodies=0b0001;other.refusedBodies=0b0100;
    require(run(other).venus.verified,"one refused shape doesn't undo a body that works");
    other={};other.refusedBodies=0b1000;
    status=run(other);require(!status.witchBodyWarnings[3].empty()&&status.witchBodyWarnings[1].empty()&&status.checkingBodyWitches==0b0010,"a refused body warns for its own witch only");

    // Bari's northern look and her shop look are separate bodies.
    require(hex::bodySlot(1,true)==1&&hex::bodySlot(1,false)==6&&hex::bodySlot(0,false)==0&&hex::bodySlot(5,false)==5&&hex::slotWitch(6)==1&&hex::slotWitch(1)==1,"each look belongs to its body");
    start.slotBodyWarnings[6]=start.slotBodyWarnings[1];
    other={};other.shapedBodies=0b0000010;
    status=run(other);require(status.witchBodyWarnings[1].empty()&&(status.checkingBodyWitches&0b0010),"one of Bari's bodies doesn't settle the other");
    other.refusedBodies=0b1000000;
    require(!run(other).witchBodyWarnings[1].empty(),"her refused body warns though the other works");
    other={};other.shapedBodies=0b1000010;
    status=run(other);require(status.witchBodyWarnings[1].empty()&&!(status.checkingBodyWitches&0b0010),"both of Bari's bodies are settled");
    start.slotBodyWarnings[6].clear();

    // The file in Settings may not be the one the game draws.
    start.venusMounted=false;
    status=run(passed);require(warns(status.venus),"a body file the game doesn't draw isn't settled by the one it does");
    start.venus.verified=true;start.venus.detail="Verified Venus Body for Damiane 2.7.";
    status=run({});require(status.bodyWarning.empty()&&status.checkingBodyWitches==0b111111&&status.bodyDetail.find("2.7")==std::string::npos,"an untried mounted body is named although another file was picked");
    other={};other.shapedBodies=0b0000001;
    status=run(other);require(status.bodyWarning.empty()&&status.checkingBodyWitches==0b1010,"a shape on the mounted body settles it");
    other={};other.refusedBodies=0b0000001;
    require(run(other).bodyWarning==shared,"a refused mounted body keeps its warning");
    start.venus=unlisted("Venus Body for Damiane");

    // Nothing learned about the bodies the game started with counts for others.
    std::string atStart;other={};
    hex::keepBodyResults(other,atStart,{},false);require(!other.remounted,"a file list not read yet decides nothing");
    other=passed;other.shapedVenusAddon=true;hex::keepBodyResults(other,atStart,"a",false);
    require(atStart=="a"&&other.shapedBodies==passed.shapedBodies&&!other.remounted,"the first mount is the one the game loaded");
    hex::keepBodyResults(other,atStart,"b",true);
    require(atStart=="a"&&!other.shapedBodies&&!other.refusedBodies&&!other.shapedVenusAddon&&other.remounted,"a changed mount has no results");
    start.venusMounted=true;
    status=run(other);require(status.venus.checking&&!status.venus.verified&&status.venus.detail.find("Restart the game")!=std::string::npos&&status.bodiesRemounted&&status.instant.verified,"a body mounted later waits for a restart");
    other=passed;hex::keepBodyResults(other,atStart,"a",true);require(other.shapedBodies==passed.shapedBodies&&!other.remounted,"the first mount keeps its results");
    other=passed;hex::keepBodyResults(other,atStart,{},true);require(other.shapedBodies==passed.shapedBodies&&!other.remounted,"a file list that can't be read for a moment changes nothing");
    std::string first;other=passed;hex::keepBodyResults(other,first,"a",true);require(first=="a"&&!other.remounted,"a list that is there at the first look is the one the game started with");
    std::string bare;other=passed;hex::keepBodyResults(other,bare,{},true);require(other.shapedBodies==passed.shapedBodies&&!other.remounted,"shapes on the game's own bodies stay");
    other=passed;hex::keepBodyResults(other,bare,"a",true);require(!other.shapedBodies&&other.remounted,"bodies mounted after a start without any have no results");
    start.venusBodySlots=0;start.venusMounted=false;
    require(run({}).bodyWarning==shared,"a mounted body that nothing else mentions keeps its warning");
    start.venusBodySlots=0b0111101;start.venusMounted=true;

    // A plugin the game hasn't loaded can't be checked, and neither can anything tried through Instant Surgery.
    other={};other.instant=other.creator=LiveCheck::NotLoaded;
    status=run(other);
    require(status.creator.checking&&!status.creator.loaded&&status.creator.detail.rfind("Not checked: ",0)==0&&status.spouse.loaded&&!status.instant.loaded,"an installed plugin that isn't loaded says so");
    require(warns(status.hex)&&warns(status.physics)&&warns(status.venus),"nothing promises a check that can't be made");
    start.venusMounted=true;start.bodyMode=hex::BodyMode::Vanilla;start.venus={};start.bodyWarning.clear();
    start.bodyDetail=fileList;start.slotBodyWarnings[4]=hex::unverifiedDependency("the original-witch body resource");
    status=run(passed);require(!status.venus.valid&&!status.venus.verified&&(status.checkingBodyWitches&0b10000)&&status.bodyDetail.find("not been verified")==std::string::npos,"Vanilla bodies are settled witch by witch");

    hex::DependencyStatus listed;listed.instant.valid=listed.instant.verified=true;listed.instant.detail="Verified installed version";
    listed.physics.detail="Two Reasons Body Physics is not installed or its file is unreadable.";listed.bodyDetail="Shape checks each character's live body.";
    const auto before=listed;hex::applyLiveChecks(listed,failed);
    require(listed.instant.verified&&!listed.instant.liveChecked&&listed.instant.detail==before.instant.detail,"a tested version stays as it is");
    require(!listed.physics.valid&&!listed.physics.checking&&listed.physics.detail==before.physics.detail&&listed.bodyDetail==before.bodyDetail,"a missing file gets no status");

    std::string notices="A\n\nB\n\nC";
    hex::dropNotice(notices,"B");require(notices=="A\n\nC","a middle notice leaves its neighbours apart");
    hex::dropNotice(notices,"C");hex::dropNotice(notices,"missing");hex::dropNotice(notices,{});require(notices=="A","the last notice leaves no gap");
    hex::dropNotice(notices,"A");require(notices.empty(),"the only notice leaves nothing");
    require(hex::LiveChecks{}==hex::LiveChecks{}&&!(passed==failed),"a new result is noticed");

    using State=hex::CompatibilityState;
    require(hex::outfitCheck(State::Ready,State::Ready,false)==LiveCheck::Passed,"working outfits and underwear pass");
    require(hex::outfitCheck(State::Waiting,State::Ready,false)==LiveCheck::Pending&&hex::outfitCheck(State::Ready,State::Waiting,false)==LiveCheck::Pending,"a check still waiting decides nothing");
    require(hex::outfitCheck(State::Waiting,State::Ready,true)==LiveCheck::Failed,"outfit functions that stay unusable fail, though Wardrobe keeps waiting");
    require(hex::outfitCheck(State::Blocked,State::Ready,false)==LiveCheck::Failed&&hex::outfitCheck(State::Ready,State::Blocked,false)==LiveCheck::Failed,"a blocked feature fails");
    require(hex::surgeryCheck(true,true,true,false,60000)==LiveCheck::Passed,"bound shaping functions pass");
    require(hex::surgeryCheck(false,false,true,true,5000)==LiveCheck::Pending&&hex::surgeryCheck(false,false,false,false,5000)==LiveCheck::Pending,"start-up gets its time");
    require(hex::surgeryCheck(false,false,true,false,40000)==LiveCheck::Pending,"a slow start without a problem isn't a failure");
    require(hex::surgeryCheck(false,false,true,true,20000)==LiveCheck::Failed&&hex::surgeryCheck(false,true,true,false,5000)==LiveCheck::Failed,"a problem that stays is a failure");
    require(hex::surgeryCheck(false,false,false,false,20000)==LiveCheck::NotLoaded,"a plugin the loader skipped isn't loaded");
}

static void checkGraphicsReport(hex::Runtime& runtime)
{
    const auto options = runtime.profiles.parent_path() / L"video-options.xml";
    const auto log = options.parent_path() / L"HexAppeal.log";
    hex::setGraphicsSettingsPath(options);
    {
        std::ofstream previous(log);
        previous << "Previous session\n";
    }
    ml::Log::OpenSession(log);
    LOG("Startup fixture.");
    const auto startup = runtime.recentLog();
    const auto startupMarker = startup.find("Startup fixture.");
    require(startup.rfind("Hex Appeal ", 0) == 0 && startupMarker != std::string::npos &&
            startup.find("\nGraphics\r\n") == std::string::npos && startup.find("Previous session") == std::string::npos,
            "the automatic log starts with the build header and no graphics data");
    bool previousPreserved = false;
    for (const auto& file : std::filesystem::directory_iterator(log.parent_path())) {
        if (file.path() == log || file.path().extension() != L".log") continue;
        std::ifstream archive(file.path());
        std::string line;
        previousPreserved |= std::getline(archive, line) && line == "Previous session";
    }
    require(previousPreserved, "starting a session preserves its previous log");
    auto summary = hex::graphicsSummary({32,32});
    require(summary.find("Game swapchain size: Not observed yet") != std::string::npos,
            "hidden swapchain probes do not become the game resolution");
    require(summary.find("Frame Generation (saved game setting): Settings unavailable") != std::string::npos,
            "missing preferences do not imply a Frame Generation mode");
    {
        std::ofstream saved(options, std::ios::trunc);
        saved << R"(<EngineOptionSave><EngineOption><EngineOptionVideo>
            <OptionStringVector Name="_frameGenerationModeSelect" _value="Intel XeSS Frame Generation"/>
            <OptionStringVector Name="_numFramesToGenerate" _value="2">
                <OptionStringVector Name="_frameGenerationModeSelect" _value="Nested choice"/>
            </OptionStringVector>
            <OptionBool _value="True" Name="_enableHDR"/>
        </EngineOptionVideo></EngineOption></EngineOptionSave>)";
    }
    runtime.reportNote("Outfit function","joined at +20: +0 jumps to Example");
    require(runtime.diagnosticReport().find("\nOutfit function / joined at +20: +0 jumps to Example\n")!=std::string::npos,"a noted finding is in the report");
    runtime.reportNote("Outfit function",{});
    require(runtime.diagnosticReport().find("Outfit function")==std::string::npos,"and leaves it once it is gone");
    const auto preview = runtime.diagnosticReport();
    require(preview.find("\nGraphics\n")==std::string::npos &&
            preview.find("Intel XeSS Frame Generation")==std::string::npos &&
            runtime.recentLog()==startup,
            "the on-screen report and automatic log omit graphics data even with saved settings present");
    std::filesystem::path report;
    std::string error;
    require(runtime.saveDiagnosticReport(report, error, {3840,2160}), "save report with graphics diagnostics");
    std::ifstream input(report);
    const std::string contents((std::istreambuf_iterator<char>(input)), {});
    const auto graphics = contents.find("\nGraphics\n");
    const auto checks = contents.find("\nFeature checks\n");
    require(graphics != std::string::npos && checks != std::string::npos && graphics < checks &&
            contents.find("Game swapchain size: 3840 x 2160") < checks &&
            contents.find("Frame Generation (saved game setting): Intel XeSS Frame Generation") < checks &&
            contents.find("Frames to generate (saved game setting): 2") < checks &&
            contents.find("HDR (saved game setting): True") < checks &&
            contents.find("VSync (saved game setting): Not recorded") < checks &&
            contents.find("Loaded graphics libraries (presence alone does not establish enablement)") < checks,
            "saved reports start with observed resolution, saved options and independently labelled DLLs");
    require(runtime.recentLog()==startup,
            "saving a report does not append graphics details to the automatic log");
    {
        std::ofstream saved(options, std::ios::trunc);
        saved << R"(<EngineOptionSave><EngineOption><EngineOptionVideo>
            <OptionStringVector Name="_frameGenerationModeSelect" _value="Off"/>)";
    }
    summary = hex::graphicsSummary();
    require(summary.find("Settings unavailable") != std::string::npos &&
            summary.find("Intel XeSS Frame Generation") == std::string::npos,
            "truncated preferences do not retain stale settings or report partial settings as current");
    // Startup tracking across sessions.
    {std::ofstream previous(log, std::ios::trunc);
     previous << "Hex Appeal 1.1.2 session\n[t] [info ] [startup] Watching for the game's first frame.\n";}
    ml::Log::OpenSession(log);
    require(ml::Log::PreviousStartupIncomplete(), "a session that ended during startup is noticed");
    ml::Log::MarkStartupComplete();
    ml::Log::OpenSession(log);
    require(!ml::Log::PreviousStartupIncomplete(), "a session that finished starting is not flagged");
    {std::ofstream previous(log, std::ios::trunc); previous << "Hex Appeal 1.1.1 session\n";}
    ml::Log::OpenSession(log);
    require(!ml::Log::PreviousStartupIncomplete(), "logs from versions without startup tracking are not flagged");
    hex::setGraphicsSettingsPath({});
}

void checkInterfacePreferences(const std::filesystem::path& profiles){
    hex::Runtime runtime;
    runtime.profiles=profiles;
    std::filesystem::create_directories(runtime.profiles.parent_path());const auto file=runtime.profiles.parent_path()/L"interface.ini";
    {std::ofstream old(file);old<<"[Interface]\nVersion=1\nCompact=1\nUnderwearHiddenMask=8\nFullNudeMask=2\n";}
    runtime.loadInterface(file);require(runtime.blockGameInput&&runtime.compact&&runtime.underwearHiddenMask==8&&runtime.outfitHiddenMask==2,"legacy outfit visibility migrates independently of underwear and input blocking");
    require(runtime.outfitRangeMeters==45,"legacy settings use the default 45 metre outfit range");
    {std::ofstream old(file);old<<"[Interface]\nCompact=1\nUnderwearHiddenMask=8\nFullNudeMask=2\nOutfitHiddenMask=0\n";}
    runtime.loadInterface(file);require(runtime.outfitHiddenMask==0&&runtime.underwearHiddenMask==8,"an explicit disabled outfit preference wins over its legacy key");
    {std::ofstream old(file);old<<"[Interface]\nCompact=1\nUnderwearHiddenMask=8\nUnderwearTakeoverMask=63\n";}
    runtime.loadInterface(file);require(!runtime.allowExternalUnderwear,"preserve an existing all-witch takeover");
    {std::ofstream old(file);old<<"[Interface]\nCompact=1\nUnderwearHiddenMask=8\nUnderwearTakeoverMask=8\n";}
    runtime.loadInterface(file);require(runtime.allowExternalUnderwear,"a legacy per-witch takeover keeps external control enabled globally");
    runtime.outfitHiddenMask=4;
    runtime.allowExternalUnderwear=false;
    runtime.outfitRangeMeters=63;
    for(uint32_t bit=1;bit<=hex::PinHideOutfit;bit<<=1){runtime.quickPins=bit;runtime.blockGameInput=false;require(runtime.saveInterface(),"save interface");hex::Runtime restored;restored.loadInterface(file);require(restored.quickPins==bit&&!restored.blockGameInput&&restored.compact&&restored.underwearHiddenMask==8&&restored.outfitHiddenMask==4&&!restored.allowExternalUnderwear,"each pin, input and independent visibility choice persist");}
    hex::Runtime saved;saved.loadInterface(file);require(saved.outfitRangeMeters==63,"outfit range survives a restart");
    runtime.outfitRangeMeters=0;require(runtime.saveInterface(),"save the game-default outfit range");
    saved.loadInterface(file);require(saved.outfitRangeMeters==0,"game-default outfit range is retained");
    {std::ofstream corrupt(file);corrupt<<"[Interface]\nQuickPins=-1\nBlockGameInput=1\nOutfitRangeMeters=999\n";}
    runtime.loadInterface(file);require(runtime.quickPins==hex::AllQuickPins&&runtime.blockGameInput&&ml::State::Get().blockGameInput,"unknown pin bits bounded and blocking loaded atomically");
    require(runtime.outfitRangeMeters==120,"outfit range is clamped when loading settings");
    const hex::WardrobePosition origin={-10,20,30},nearby={-7,24,42};
    require(hex::inOutfitRange(origin,nearby,13)&&!hex::inOutfitRange(origin,nearby,12),"outfit range uses the full world distance including height");
    require(!hex::inOutfitRange(origin,nearby,0)&&!hex::inOutfitRange(origin,{NAN,20,30},45),"game-default mode and invalid positions skip the extra range scan");
    require(hex::needsObservedWardrobeUpdate(true,true,false)&&hex::needsObservedWardrobeUpdate(false,false,true)&&
            !hex::needsObservedWardrobeUpdate(true,false,false)&&!hex::needsObservedWardrobeUpdate(true,true,true),
            "render observations recover missing actors without repeating a range update or ignoring a known distance");
    checkGraphicsReport(runtime);
    checkDependencyDigest(profiles.parent_path());
    checkLiveVersions();
}
