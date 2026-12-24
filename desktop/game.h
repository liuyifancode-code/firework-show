#pragma once
#include "player.h"
#include "hetou.h"
#include "ui.h"
#include "media.h"
#include "effects.h"
#include "ignition.h"
double wallTime();
double nextEvent(int minute,bool newYear);
wstring hhmm(int minutes);
fs::path settingsPath();
struct Game{
 HWND hwnd=nullptr;
 bool testing=false,ready=false,fullscreen=false,active=true,minimized=false,closing=false;
 bool key[256]{},spin=false,locking=false,dragging=false,hideCursor=false,tracking=false,nearButton=false;
 bool steer=true,rawMouse=false,focusZoom=false,clipped=false,resumeClick=false;
 bool haveAbsolute=false;
 POINT absoluteAt{};
 int wheelCarry=0;
 float zoomBlend=0;
 bool orbitHeld=false,paused=false;
 unsigned snapshot=0;
 void requestPhoto();
 POINT hold{},initialPointer{};
 RECT savedWindow{};DWORD savedStyle=0;
 int resizeW=0,resizeH=0;
 Graphics g;
 Frame frame;
 Lens cam,preset,director;
 Walker player;
 Settings cfg;
 Interface ui;
 fx::Engine fireworks;
 fx::Show show;
 Ignition close;
 Mixer mix;
 Speaker speaker;
 Film film;
 vector<int16_t> pcm;
 double elapsed=0,actual=0,soundClock=0,fired=-50,animateAt=0,angleTime=0;
 double timeOfDay=0,updatedAt=0,lastPointer=0,reportedAt=0;
 double movieTime=0;
 double movieCountdown=0,movieTail=-1;
 bool moviePaused=false,autoShow=false,recordHUD=false;
 int movieLength=0;
 bool capturing()const{return movieCountdown>0||film.alive;}
 bool exporting()const{return autoShow&&cfg.filmExact&&film.alive&&!film.stopping&&!moviePaused;}
 void armMovie(bool launchShow);
 void beginMovie();
 void pauseMovie();
 void flushMovie(bool wait=false);
 uint64_t acceptedFrames()const{return film.queued+g.moviePending;}
 void finishMovie(bool wait=false);
 void endMovieFeedback();
 void tickMovie(float dt);
 bool enoughSpace(bool notify);
 double diskCheck=0;
 double guidanceUntil=0;
 wstring recordNote;
 float density=1,fps=0,sinceReport=0;
 int frameNumber=0,lastSteps=0,captureCount=0,reported=0;
 uint64_t recorded=0;
 bool feedback=false;
 fs::path lastPhoto,lastMovie,savedMovie;
 double savedSeconds=0;
 uint64_t savedSize=0;
 V2 aim{.536f,.452f};
 void init(HWND w,bool verify=false,bool useWarp=false);
 void shutdown();
 void frameTick(double dt,double now);
 void recoverGraphics(const std::exception& error);
 void initGraphics(bool useWarp);
 template<class Action> void guardedFrame(Action&& render){
    try{render();}
    catch(const std::exception& ex){recoverGraphics(ex);}
 }
 void adjustQuality(double dt);
 void qualityGrace(double seconds=2.5){qualityHold=seconds;qualityPeriod=slowPeriod=0;qualityFrames=0;}
 double qualityHold=2.5,qualityPeriod=0,slowPeriod=0,lastFault=-60;
 int qualityFrames=0,faultStreak=0,recoveries=0;
 bool recoveryPending=false;
 int requestedRes=0,requestedQuality=-1;
 void lowerQuality(bool minimum=false);
 void draw(bool displayUI=true,bool submit=true);
 void step(float delta,double wall);
 void syncCamera(float dt);
 void toggleNear();
 void leaveNear();
 void inspectPlacement();
 void nearPress();
 void pickup();
 void ignitionStep(float dt,bool interactive);
 void emberContacts(float dt);
 void drawIgnition();
 void fireAt(Parcel& b);
 void closeJet(Parcel& b,int beat);
 void nearView(float dt);
 void unstuck();
 void arrive(V location,float yaw,float pitch);
 int atDock()const;
 void board();
 void visit(int index);
 bool aboard=false;
 int homeDock=0;
 double sailTime=0;
 V spawnPoint()const;
 void reset(bool opening=true);
 void changeScene(int id);
 void changeView(int id);
 void recenter();
 void look(float dx,float dy);
 void zoomBy(float delta);
 void emit(float u=.5f,float v=.313f);
 void setFullscreen(bool value);
 void toggleMovie();
 void toggleAudio();
 void play(bool now=false);
 void setTime(int minute);
 void stop(bool clear);
 void releasePointer();
 void updatePointer();
 void freeCursor();
 void jump();
 void lockPointer(bool toggle);
 void rawMotion(USHORT flags,LONG dx,LONG dy);
 void mouseMove(int x,int y);
 void onMouse(UINT message,WPARAM wp,LPARAM lp);
 void onKey(UINT vk,bool down,bool held);
 LRESULT message(UINT msg,WPARAM wp,LPARAM lp);
 void load();void save();
 void title();
 void copyIntoField();
 void recordSound(double dt);
 void unpause();
 bool isLooking()const{return spin||locking;}
 bool editing()const{return ui.editing!=Input::None;}
 Lens stage(bool manual=false)const;
};
int verifyGame(Game& game,const wstring& action,const fs::path& root);

