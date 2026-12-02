#pragma once
#include <cstdint>
#include <string>
namespace hex {
using FrameJob=void(*)();
inline constexpr uint64_t frameIdleHandover=3000;
// The job moves when its thread has exited, or has made no frame call for a while and is not inside the job.
inline constexpr bool moveFrameJob(bool ownerExited,bool jobActive,uint64_t now,uint64_t lastRun){
    return ownerExited||(!jobActive&&now>=lastRun&&now-lastRun>=frameIdleHandover);
}
bool initializeFrameDispatch(FrameJob callback,std::string& error);
uint32_t frameThreadId();
}
