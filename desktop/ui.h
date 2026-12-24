#pragma once
#include "graphics.h"
struct Game;
enum class Page{None,Library,Scene,Show,View,Settings,Help,Effect,Exit,Recording,Guide};
enum class Input{None,Search,Wish};
enum class Act{
 Ignore,Close,Open,Quit,Select,Prev,Next,Favorite,Filter,PageBack,PageNext,Find,ClearFind,
 Add,AddCurrent,Remove,ClearList,Program,Begin,Auto,Wish,LaunchWish,EraseWish,Delay,SetAlarm,Duration,
 Scene,Clock,Hour,Time,View,Third,Center,Fire,Clear,Stop,Speed,Sound,Shot,Record,Output,
 Hide,Pause,Full,ClickBody,Hue,Accent,Design,Count,Reset,ShowFps,
 Quality,Resolution,Toggle,Slider,Help,PlayItem,ReturnShow,Near,Pickup,Unstuck,Visit,Board,
 FilmSound,FilmHUD,FilmDelay,FilmLength,FilmShow,FilmPause,FilmView,FilmExact
};
enum Control{ Volume,Exposure,Bloom,Ripple,Wind,Size,Density,Sense,Gap,ClockTime,AlarmTime };
enum Switch{ Flash,Shadow,Reflect,Atmosphere,Smoke,Visitors,Tips,Sync,Invert,Adaptive };
struct Box{
 float x=0,y=0,w=0,h=0;
 float cx()const{return x+w*.5f;}float cy()const{return y+h*.5f;}
 bool contains(float a,float b)const{return a>=x&&a<x+w&&b>=y&&b<y+h;}
 Box inset(float a)const{return {x+a,y+a,w-2*a,h-2*a};}
 D2D1_RECT_F rect()const{return D2D1::RectF(x,y,x+w,y+h);}
};
struct TargetButton{
 Box box;Act action=Act::Ignore;int arg=0;
 wstring hint;
};
struct Interface{
 HWND window=nullptr;
 Page page=Page::None;
 Input editing=Input::None;
 int category=-1,first=0;
 bool hidden=false,editList=false,performance=false,controls=true;
 bool recordedLayer=false;
 wstring query,toast;
 double toastUntil=0,changedAt=-8;
 float scale=1,w=1280,h=720,x=640,y=360;
 int selectedPane=0;
 vector<TargetButton> hits;
 std::optional<TargetButton> sliding;
 std::map<int,ComPtr<IDWriteTextFormat>> fonts;
 void paint(Game& game);
 void paintRecording(Game& game);
 void setCursor(int mx,int my){x=mx/scale;y=my/scale;}
 void notify(const wstring& message,float seconds=2.5f);
 void open(Page p);
 void text(const wstring& s,Game& app);
 void wheel(Game& app,int steps);
 void press(Game& app,Act action,int arg=0);
 void adjust(Game& app,TargetButton hit);
 vector<int> filtered(const Settings& s)const;
 TargetButton mouseTarget()const;
 void storeIME(HWND hwnd,float left,float top);
 void focus(Input field);
};

