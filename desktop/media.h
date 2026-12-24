#pragma once
#include "core.h"
#include <deque>
#include <atomic>
#include <mutex>
#include <condition_variable>
#include <thread>
#include <mmsystem.h>

// 48 kHz stereo. The same mixer feeds the speaker, video writer and deterministic replay tests.
struct Mixer{
 static constexpr int rate=48000;
 struct Token{
    V p;
    float head=0,pitch=1,left=0,right=0;
    int id=0;
    float strength=0,range=157,low=0,travel=0;
    bool attached=false;
 };
 std::array<vector<float>,19> samples;
 vector<Token> voices;
 Lens listener;
 Rng random{41502};
 int scene=0;
 float gain=0;
 bool enabled=true,ambience=true;
 uint64_t position=0;
 float windL=0,windR=0,surfL=0,surfR=0;
 vector<float> hall;
 Mixer();
 void queue(SoundEvent sound);
 void mix(vector<int16_t>& destination,int frames,float volume,bool paused=false);
 void reset();
};
struct Speaker{
 struct Block{WAVEHDR header{};vector<int16_t> samples;};
 HWAVEOUT wave=nullptr;
 std::array<Block,24> pool;
 unsigned current=0;
 int queued=0;
 vector<int16_t> carry;
 bool open();
 void play(const vector<int16_t>& data);
 void halt();
 ~Speaker();
};
struct Film{
 struct Chunk{vector<uint8_t> pixels;vector<int16_t> audio;long long at=0;};
 std::mutex mutex;
 std::condition_variable signal;
 std::deque<Chunk> frames;
 std::thread writer;
 std::atomic_bool alive{false},stopping{false},ready{false},failed{false};
 fs::path path;
 bool audioEnabled=true,packed=false;
 string error;
 int width=0,height=0;
 double startTime=0,lastSample=-1;
 uint64_t queued=0,dropped=0;
 vector<int16_t> pendingAudio;
 void start(const fs::path& target,int w,int h,double start,bool includeAudio=true,bool nv12=false);
 void submit(vector<uint8_t>&& image,double time);
 // Permit a bounded start-up backlog while Media Foundation opens its
 // hardware transform. Keep the memory budget independent of resolution.
 size_t frameLimit()const{
    if(!packed)return 6;
    return min<size_t>(32,(184u<<20)/(size_t(width)*height*3/2));
 }
 bool needsFrame(double t,unsigned pending);
 bool waitForSpace(unsigned pending,int limitMs=30000);
 void finish(bool wait);
 void encode();
 ~Film();
};

