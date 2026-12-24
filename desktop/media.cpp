#include "media.h"
#include "capture.h"
#include <mfapi.h>
#include <mferror.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <propvarutil.h>
namespace{
float oscillate(float phase){return sinf(tau*phase);}
float cubic(float s){return s*s*(3-2*s);}
float satdot(float x){return x/(1+fabsf(x)*.64f);}
float tapNoise(Rng& r){return 2*r.f()-1;}
vector<float> synth(Sound kind,Rng& r){
 const float duration[]={1.73f,3.62f,.922f,2.21f,.347f,.463f,1.84f,2.44f,2.f,2.f,2.f,1.0f,.254f,.283f,.335f,.42f,.49f,.45f,.219f};
 int n=int(duration[(int)kind]*Mixer::rate);
 vector<float> dst(n);
 float low=0,high=0,middle=0,dust=0,phi=0,tail=0,impulse=0,chirp=0;
 auto strike=[&](float t,float f,float d){return oscillate(t*f)*expf(-t*d);};
 for(int i=0;i<n;i++){
    float t=float(i)/Mixer::rate,u=float(i)/n;
    float a=tapNoise(r),b=tapNoise(r);
    low+=.0109f*(a-low);middle+=.061f*(b-middle);high+=.356f*(a-high);dust+=.00156f*(a-dust);
    float thick=low*9.36f,thin=(middle-low)*3.12f,hiss=(high-middle)*1.58f;
    float x=0;
    switch(kind){
     case Sound::Burst:case Sound::Thunder:{
        float punch=kind==Sound::Thunder?.72f:1.f;
        float air=.81f*thick+.319f*thin+.11f*hiss;
        float shock=.37f*oscillate(38*t+.67f*logf(1+209*t));
        x=(.68f*air+shock)*expf(-t*5.51f)*punch+(thick*.29f+dust*6.84f+.031f*thin)*expf(-t*1.75f);
        float k=t-.106f;if(k>0)x+=.47f*thick*expf(-k*6.91f);
        k=t-.347f;if(k>0)x+=.267f*(thick+.146f*thin)*expf(-k*4.29f);
        if(kind==Sound::Burst)x+=(a*.49f+hiss*.73f+thin*.414f)*expf(-t*48)*smooth(0,.00046f,t);
        if(kind==Sound::Thunder)x+=.566f*strike(t,65,7.68f)+.31f*strike(t,103,11.47f);
        break;
     }
     case Sound::Tick:
        x=(.43f*a+.637f*hiss+.574f*thin)*expf(-t*73)+thick*.72f*expf(-t*31)+strike(t,287.3f,37)*.37f;break;
     case Sound::Crackle:
        if(r.f()<.003f)impulse=r.range(.39f,1.15f);
        impulse*=.973f;
        x=(.7f*hiss+.49f*a+.32f*thin)*impulse*(1-u*u)+.218f*thin*expf(-t*3);
        break;
     case Sound::Sizzle:
        if(r.f()<.006f)tail=r.f();tail*=.983f;
        x=(.146f*hiss+.117f*a+.164f*thin+.568f*tail*hiss)*smooth(0,.054f,t)*smooth(1,.68f,u);break;
     case Sound::Flute:case Sound::Lift:{
        bool whistle=kind==Sound::Flute;
        phi+=((whistle?1740:677)-u*(whistle?914:352)+19*oscillate(6*t)+7*oscillate(t*12.35f)+.43f*a)/Mixer::rate;
        chirp+=.0094f*(a-chirp);
        auto flow=smooth(0,.119f,t)*smooth(1,.12f,u);
        x=(.26f*thick+.201f*thin+.088f*hiss+.11f*oscillate(phi)*(whistle?1.21f:.19f)+.072f*oscillate(phi*2.008f)*(whistle?.76f:.12f))*flow;
        x+=(thick*.55f+thin*.168f+.26f*oscillate(62*t))*expf(-t*18.71f);
        break;
     }
     case Sound::Bell:case Sound::Chime:{
        float hz=kind==Sound::Bell?523.25f:880;
        x=.52f*strike(t,hz,2.64f)+.24f*strike(t,hz*2.012f,4.7f)+.186f*strike(t,hz*3.01f,9.3f)+.059f*strike(t,hz*5.14f,16);
        x*=smooth(0,.0017f,t);break;
     }
     case Sound::Strike:{
        float s=max(0.f,t-.054f);
        x=.44f*hiss*expf(-t*116)+.46f*strike(t,1723,64)+.31f*strike(t,3730,116);
        if(s>0)x+=.33f*(a-high)*expf(-s*83)+.51f*strike(s,629,56)+.112f*hiss*expf(-s*9.35f);
        break;
     }
     case Sound::Rustle:{
        float thud=max(0.f,t-.149f);
        x=(.21f*hiss+.194f*thin)*smooth(0,.056f,t)*expf(-t*8.17f);
        if(thud>0)x+=(thick*.415f+thin*.264f+strike(thud,123,47)*.72f)*expf(-thud*28);
        break;
     }
     case Sound::Fuse:{
        if(r.f()<.0046f){impulse=r.range(.32f,1.14f);phi=r.range(2800.f,5000.f);}
        impulse*=.978f;
        x=((a-high)*.241f+hiss*(.127f+.032f*oscillate(34*t))+.086f*thin
            +impulse*(hiss*.561f+.245f*oscillate(t*phi)))*smooth(.0f,.012f,t)*smooth(1,.745f,u);
        break;
     }
     case Sound::Pop:{
        x=(a*.481f+(a-high)*.14f+hiss*.55f+thin*.39f)*expf(-t*153)
           +(.36f*thick+.23f*strike(t,383,88))*expf(-t*61);
        break;
     }
     case Sound::Foot:case Sound::Wood:case Sound::Snow:{
        x=(.527f*thick+.15f*thin)*expf(-t*26);
        if(t>.083f)x+=(.229f*thick+.136f*thin)*expf(-(t-.083f)*27);
        if(kind==Sound::Wood)x+=.391f*strike(t,117,26)+.234f*strike(t,194,36);
        if(kind==Sound::Snow)x+=(a-high)*.16f*smooth(.13f,0,t)+(.168f*hiss+.12f*thin)*expf(-t*14.1f);
        break;
     }
     default:x=0;
    }
    dst[i]=satdot(x)*smooth(1,.884f,u)*smooth(0,.000371f,t);
 }
 return dst;
}
}
Mixer::Mixer(){
 Rng r{49217};
 for(int i=0;i<(int)samples.size();i++)if(i<8||i>=11)samples[i]=synth((Sound)i,r);
 voices.reserve(160);hall.resize(2*rate,0);
}
void Mixer::reset(){
 voices.clear();std::fill(hall.begin(),hall.end(),0.f);
}
void Mixer::queue(SoundEvent s){
 if(!enabled||voices.size()>=153||s.volume<=.0001f)return;
 V v=s.p-listener.eye;float d=len(v);
 int kind=(int)s.kind;
 if(kind<0||kind>=int(samples.size())||samples[kind].empty())return;
 bool attached=(kind>=(int)Sound::Foot&&kind<=(int)Sound::Snow)||s.kind==Sound::Chime;
 float pitch=s.rate*(s.kind==Sound::Bell?1.f:random.range(.947f,1.063f));
 bool close=kind>=int(Sound::Strike)||((s.kind==Sound::Sizzle||s.kind==Sound::Tick||s.kind==Sound::Lift)&&d<16.f);
 // While an impulse travels, both listener position and orientation can still change.
 voices.push_back({s.p,attached?0.f:-1.f,pitch,0,0,kind,.87f*s.volume,close?2.72f:157.f,0,0,attached});
}
void Mixer::mix(vector<int16_t>& output,int frames,float target,bool paused){
 frames=clamp(frames,0,rate);
 output.resize(frames*2);
 if(!enabled||paused){std::fill(output.begin(),output.end(),int16_t(0));return;}
 vector<float> track(frames*2);
 V facing=listener.dir(),ear=listener.right();
 for(auto& v:voices){
    V delta=v.p-listener.eye;float d=len(delta);
    int skip=0;
    if(v.head<0){
       skip=clamp(int(ceilf((min(d,473.34f)-v.travel)*(rate/343.f))),0,frames);
       v.travel+=skip*(343.f/rate);
       if(skip==frames)continue;
       v.head=0;
    }
    V dir=delta/max(.18f,d);
    float pan=clamp(dot(dir,ear),-.94f,.94f)*(v.attached?.22f:1.f);
    float k=v.strength*min(1.f,v.range/max(.5f,d));
    float left=sqrtf(.5f-.5f*pan)*k,right=sqrtf(.5f+.5f*pan)*k;
    if(v.head==0){v.left=left;v.right=right;}
    // Slew across at most 5 ms when the player turns in the middle of a sound.
    int ramp=min(240,max(1,frames-skip));
    float dl=(left-v.left)/ramp,dr=(right-v.right)/ramp;
    float rear=v.attached?0.f:sat(-dot(facing,dir));
    float cutoff=lerp(18400.f,5290.f,smooth(4,365,d))*(1-.66f*rear);
    float pole=1.f-expf(-tau*cutoff/rate);
    const auto& clip=samples[v.id];
    for(int i=skip;i<frames&&v.head<clip.size()-1;i++){
       float h=max(0.f,v.head);
       int j=int(h);float y=lerp(clip[j],clip[j+1],h-j);
       if(i<skip+ramp){v.left+=dl;v.right+=dr;}
       v.low+=pole*(y-v.low);
       track[i*2]+=v.left*v.low;track[i*2+1]+=v.right*v.low;
       v.head+=v.pitch;
    }
    v.left=left;v.right=right;
 }
 std::erase_if(voices,[&](const auto& v){return v.head>=samples[v.id].size()-1;});
 // Early returns from buildings, softer banks under snow, and a longer
 // response from the river valley. Opposite-channel taps diffuse the tail.
 struct Space{int left[3],right[3];float early,bank,lateReturn;};
 static constexpr Space spaces[]={
    {{4138,10851,21783},{4912,11719,22113},.185f,.143f,.078f},
    {{2766,8013,17981},{3209,9371,19519},.193f,.124f,.068f},
    {{6947,16671,32132},{7207,15517,33604},.074f,.094f,.119f},
    {{8990,16393,24463},{8827,16757,26711},.068f,.044f,.024f},
    {{5539,13163,28081},{6283,14817,26081},.161f,.159f,.118f},
    // Short return from the garden arcade, longer cross-lake echo from the castle.
    {{3389,9589,30523},{3959,10291,31873},.157f,.115f,.103f},
    // Early reflections from the timber shopfronts along the narrow canal.
    {{2153,6277,19547},{2431,6779,19031},.195f,.143f,.089f}};
 static_assert(std::size(spaces)==placeCount);
 const Space& space=spaces[clamp(scene,0,placeCount-1)];
 // Stereo wash from both jet banks. The near bridge faces a louder spray,
 // with the field swapping ears when the listener turns around.
 float waterL=0,waterR=0;
 if(ambience&&scene==parkScene)for(float side:{-1.f,1.f}){
    V delta=V{side*14.2f,1.6f,60}-listener.eye;
    float d=len(delta),falloff=.064f/(1+.0028f*d*d);
    float pan=dot(delta,ear)/max(1.f,d);
    waterL+=falloff*(1-.79f*pan);waterR+=falloff*(1+.79f*pan);
 }
 if(ambience&&scene==hetouScene){
    const V d=V{0,.56f,listener.eye.z}-listener.eye;
    float pan=dot(d,ear)/max(.55f,len(d));
    float waves=.116f/(1+.089f*fabsf(d.x));
    waterL=waves*(1-.54f*pan);waterR=waves*(1+.54f*pan);
 }
 for(int i=0;i<frames;i++,position++){
   int pos=position%rate;
   float t=position/float(rate),a=tapNoise(random),b=tapNoise(random);
   float surf=(.617f+.283f*sinf(t*.671f)+.066f*sinf(t*2.273f));
   windL+=.00672f*(a-windL);windR+=.00917f*(b-windR);
   surfL+=.127f*(a-surfL);surfR+=.14f*(b-surfR);
   float l=track[i*2],r=track[i*2+1];
   if(ambience){
     float sea=scene==3?.194f:.052f;
     l+=windL*(.096f+surf*.106f)+surfL*surf*sea;
     r+=windR*(.099f+surf*.107f)+surfR*surf*sea;
     if(scene==hetouScene){
        float lap=.46f+.31f*sinf(t*3.1f)+.107f*sinf(t*7.6f+.29f);
        l+=waterL*lap*(surfL+.397f*windL);
        r+=waterR*lap*(surfR+.529f*windR);
     }
     if(scene==parkScene){
        float jets=.731f+.16f*sinf(t*.942f)+.071f*sinf(t*3.38f);
        l+=waterL*jets*(surfL*1.169f+a*.177f);
        r+=waterR*jets*(surfR*1.169f+b*.177f);
     }
   }
   auto delayed=[&](int lag,int channel){return hall[((pos+rate-lag)%rate)*2+channel];};
   float u=delayed(space.left[0],1)*space.early+delayed(space.left[1],0)*space.bank+delayed(space.left[2],1)*space.lateReturn;
   float v=delayed(space.right[0],0)*space.early+delayed(space.right[1],1)*space.bank+delayed(space.right[2],0)*space.lateReturn;
   hall[2*pos]=l+u;hall[2*pos+1]=r+v;
   gain+=.00098f*(target-gain);
   auto encode=[&](float s){return int16_t(clamp(satdot(s*1.81f*gain),-.992f,.992f)*32760.f);};
   output[i*2]=encode(l+u);output[i*2+1]=encode(r+v);
 }
}
bool Speaker::open(){
 WAVEFORMATEX format{WAVE_FORMAT_PCM,2,Mixer::rate,Mixer::rate*4,4,16,0};
 auto rc=waveOutOpen(&wave,WAVE_MAPPER,&format,0,0,CALLBACK_NULL);
 if(rc!=MMSYSERR_NOERROR){wave=nullptr;return false;}
 for(auto& part:pool)part.samples.reserve(8192);carry.reserve(8192);return true;
}
void Speaker::play(const vector<int16_t>& data){
 if(!wave||data.empty())return;
 if(carry.size()<24576)carry.insert(carry.end(),data.begin(),data.end());
 constexpr size_t count=1536;
 int sent=0;
 for(auto& q:pool)sent+=q.header.dwFlags&WHDR_INQUEUE?1:0;
 if(sent>12&&carry.size()>6144){carry.clear();return;}
 while(carry.size()>=count&&sent<14){
    auto& q=pool[current];
    if(q.header.dwFlags&WHDR_INQUEUE)break;
    if(q.header.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(wave,&q.header,sizeof(WAVEHDR));
    q.samples.assign(carry.begin(),carry.begin()+count);
    carry.erase(carry.begin(),carry.begin()+count);
    q.header={};q.header.lpData=(char*)q.samples.data();q.header.dwBufferLength=DWORD(q.samples.size()*2);
    if(waveOutPrepareHeader(wave,&q.header,sizeof(WAVEHDR))!=MMSYSERR_NOERROR)break;
    if(waveOutWrite(wave,&q.header,sizeof(WAVEHDR))!=MMSYSERR_NOERROR)break;
    current=(current+1)%pool.size();sent++;
 }
}
void Speaker::halt(){
 if(!wave)return;
 waveOutReset(wave);carry.clear();
 for(auto& b:pool)if(b.header.dwFlags&WHDR_PREPARED)waveOutUnprepareHeader(wave,&b.header,sizeof(WAVEHDR));
}
Speaker::~Speaker(){halt();if(wave)waveOutClose(wave);}
namespace{
using MediaType=ComPtr<IMFMediaType>;
MediaType media(const GUID& major,const GUID& sub){
 MediaType t;OK(MFCreateMediaType(&t));
 OK(t->SetGUID(MF_MT_MAJOR_TYPE,major));OK(t->SetGUID(MF_MT_SUBTYPE,sub));return t;
}
void videoSettings(IMFMediaType* t,int w,int h){
 OK(MFSetAttributeSize(t,MF_MT_FRAME_SIZE,w,h));
 OK(MFSetAttributeRatio(t,MF_MT_FRAME_RATE,30,1));
 OK(MFSetAttributeRatio(t,MF_MT_PIXEL_ASPECT_RATIO,1,1));
 OK(t->SetUINT32(MF_MT_INTERLACE_MODE,MFVideoInterlace_Progressive));
}
void audioSettings(IMFMediaType* t,bool aac){
 OK(t->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS,2));
 OK(t->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND,48000));
 OK(t->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE,16));
 OK(t->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND,aac?24000:192000));
 if(!aac)OK(t->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT,4));
}
void writePacket(IMFSinkWriter* w,DWORD stream,const void* p,DWORD len,long long at,long long duration){
 if(!len||duration<1)return;
 ComPtr<IMFMediaBuffer> memory;OK(MFCreateMemoryBuffer(len,&memory));BYTE* data=nullptr;
 OK(memory->Lock(&data,nullptr,nullptr));memcpy(data,p,len);OK(memory->Unlock());OK(memory->SetCurrentLength(len));
 ComPtr<IMFSample> sample;OK(MFCreateSample(&sample));OK(sample->AddBuffer(memory.Get()));
 OK(sample->SetSampleTime(at));OK(sample->SetSampleDuration(duration));OK(w->WriteSample(stream,sample.Get()));
}
}
void Film::start(const fs::path& target,int w,int h,double start,bool includeAudio,bool nv12){
 if(alive)return;
 if(writer.joinable())writer.join();
 audioEnabled=includeAudio;packed=nv12;
 frames.clear();pendingAudio.clear();queued=dropped=0;lastSample=-1;
 width=w;height=h;path=target;startTime=start;error.clear();
 failed=false;ready=false;stopping=false;alive=true;
 if(!GetModuleHandle(L"mfplat.dll")&&!LoadLibraryExW(L"mfplat.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)){
    alive=false;failed=true;error="Windows Media Foundation is unavailable";return;
 }
 if(!GetModuleHandle(L"mfreadwrite.dll")&&!LoadLibraryExW(L"mfreadwrite.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32)){
    alive=false;failed=true;error="Windows Media Foundation encoder is unavailable";return;
 }
 try{writer=std::thread([this]{encode();});}
 catch(const std::exception& ex){failed=true;alive=false;error=ex.what();}
}
bool Film::needsFrame(double t,unsigned pending){
 if(!alive||stopping)return false;
 double next=floor(max(0.,t-startTime)*30.+.0001);
 if(next<=lastSample)return false;
 std::lock_guard lock(mutex);
 if(frames.size()+pending>=frameLimit()){dropped++;return false;}
 lastSample=next;return true;
}
// Deterministic exports keep every frame. Live recording must never stall the input loop.
bool Film::waitForSpace(unsigned pending,int limitMs){
 std::unique_lock lock(mutex);
 bool ok=signal.wait_for(lock,std::chrono::milliseconds(limitMs),[this,pending]{return !alive||stopping||frames.size()+pending<frameLimit();});
 return ok&&alive&&!stopping;
}
void Film::submit(vector<uint8_t>&& image,double time){
 if(!alive||stopping||image.size()!=size_t(width)*height*(packed?3:8)/2)return;
 {std::lock_guard lock(mutex);
 double slot=floor(max(0.,time-startTime)*30.+.0001);
 long long stamp=queued?max(1LL,(long long)llround(slot*10000000./30)):0;
 frames.push_back({std::move(image),std::move(pendingAudio),stamp});pendingAudio.clear();queued++;}
 signal.notify_one();
}
void Film::finish(bool wait){
 if(alive&&!stopping){
   {std::lock_guard lock(mutex);
     if(!pendingAudio.empty())frames.push_back({{},std::move(pendingAudio),0});
     stopping=true;
   }
   signal.notify_all();
 }
 if(wait&&writer.joinable())writer.join();
}
Film::~Film(){finish(true);}
void Film::encode(){
 HRESULT c=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 bool started=false;
 try{
    OK(c);OK(MFStartup(MF_VERSION));started=true;
    CaptureFile temp(path);
    ComPtr<IMFAttributes> attr;OK(MFCreateAttributes(&attr,4));
    OK(attr->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS,TRUE));
    OK(attr->SetUINT32(MF_SINK_WRITER_DISABLE_THROTTLING,TRUE));
    ComPtr<IMFSinkWriter> sink;
    OK(MFCreateSinkWriterFromURL(temp.working.c_str(),nullptr,attr.Get(),&sink));
    DWORD video=0,audio=0;
    auto out=media(MFMediaType_Video,MFVideoFormat_H264);videoSettings(out.Get(),width,height);
    auto colors=[](IMFMediaType* type){
       OK(type->SetUINT32(MF_MT_YUV_MATRIX,MFVideoTransferMatrix_BT709));
       OK(type->SetUINT32(MF_MT_VIDEO_NOMINAL_RANGE,MFNominalRange_16_235));
       OK(type->SetUINT32(MF_MT_VIDEO_PRIMARIES,MFVideoPrimaries_BT709));
       OK(type->SetUINT32(MF_MT_TRANSFER_FUNCTION,MFVideoTransFunc_709));
    };
    if(packed)colors(out.Get());
    OK(out->SetUINT32(MF_MT_AVG_BITRATE,width>3000?44000000:27500000));
    OK(out->SetUINT32(MF_MT_MPEG2_PROFILE,100));OK(sink->AddStream(out.Get(),&video));
    if(audioEnabled){
       auto aout=media(MFMediaType_Audio,MFAudioFormat_AAC);audioSettings(aout.Get(),true);
       OK(sink->AddStream(aout.Get(),&audio));
    }
    auto input=media(MFMediaType_Video,packed?MFVideoFormat_NV12:MFVideoFormat_RGB32);videoSettings(input.Get(),width,height);
    if(packed)colors(input.Get());
    OK(input->SetUINT32(MF_MT_DEFAULT_STRIDE,UINT32(packed?width:width*4)));
    OK(sink->SetInputMediaType(video,input.Get(),nullptr));
    if(audioEnabled){
       auto ain=media(MFMediaType_Audio,MFAudioFormat_PCM);audioSettings(ain.Get(),false);
       OK(sink->SetInputMediaType(audio,ain.Get(),nullptr));
    }
    OK(sink->BeginWriting());ready=true;
    long long offset=0;
    Chunk prev{};
    for(;;){
       Chunk current;
       {
         std::unique_lock lock(mutex);
         signal.wait(lock,[this]{return stopping||!frames.empty();});
         if(frames.empty()&&stopping)break;
         current=std::move(frames.front());frames.pop_front();
       }
       signal.notify_all();
       if(audioEnabled&&!current.audio.empty()){
          long long end=offset+current.audio.size()/2;
          auto time=[](long long n){return n*10000000LL/48000;};
          writePacket(sink.Get(),audio,current.audio.data(),DWORD(current.audio.size()*2),time(offset),time(end)-time(offset));offset=end;
       }
       if(!current.pixels.empty()){
          if(!prev.pixels.empty())writePacket(sink.Get(),video,prev.pixels.data(),DWORD(prev.pixels.size()),prev.at,max(1LL,current.at-prev.at));
          prev=std::move(current);
       }
    }
    if(prev.pixels.empty())throw std::runtime_error("No video frames submitted");
    writePacket(sink.Get(),video,prev.pixels.data(),DWORD(prev.pixels.size()),prev.at,max(333333LL,offset*10000000LL/48000-prev.at));
    OK(sink->Finalize());sink.Reset();temp.commit();
 }catch(const std::exception& ex){
    error=ex.what();failed=true;
 }
 if(started)MFShutdown();
 if(SUCCEEDED(c))CoUninitialize();
 {std::lock_guard lock(mutex);ready=false;alive=false;}
 signal.notify_all();
}

