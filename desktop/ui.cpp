#include "game.h"
#include <imm.h>
#include <shellapi.h>
#include <cwctype>
namespace{
constexpr int perPage=18;
const wchar_t* types[]={L"经典",L"造型",L"创意",L"近景",L"组合",L"精选"};
const wchar_t* hues[]={L"原色",L"流金",L"绛红",L"玫瑰",L"深蓝",L"翡翠",L"藤紫",L"银白",L"缤纷"};
const wchar_t* timers[]={L"立即",L"3 秒后",L"10 秒后",L"定时",L"跨年"};
const wchar_t* periods[]={L"晚 霞",L"午 后",L"黎 明",L"深 夜"};
const wchar_t* qualityText[]={L"流畅",L"高",L"极高"};
const wchar_t* options[]={L"爆闪",L"实时阴影",L"水面反射",L"环境特效",L"烟雾",L"行人",L"操作提示",L"垂直同步",L"反转 Y 轴",L"自动稳帧"};
struct Range{float a,b;const wchar_t* name;};
constexpr Range values[]={{0,1,L"音量"},{.42f,1.63f,L"曝光"},{0,1.8f,L"辉光"},{0,2,L"波纹"},{-6,6,L"风速"},{.45f,1.64f,L"烟花大小"},{.46f,1.5f,L"星点密度"},{.22f,2.4f,L"转向速度"},{1,12,L"发射间隔"},{0,1439,L"场景时间"},{0,1439,L"开演时间"}};
float field(const Game& game,int id){
 auto& s=game.cfg;
 switch(id){
  case Volume:return s.volume;case Exposure:return s.exposure;case Bloom:return s.bloom;case Ripple:return s.ripple;
  case Wind:return s.wind;case Size:return s.scale;case Density:return game.density;case Sense:return s.sensitivity;
  case Gap:return s.gap;case ClockTime:return float(s.minute);case AlarmTime:return float(s.alarm);
  default:return 0;
 }
}
bool& option(Settings& s,int index){
 switch(index){
   case Flash:return s.flash;case Shadow:return s.shadow;case Reflect:return s.reflect;case Atmosphere:return s.ambient;
   case Smoke:return s.smoke;case Visitors:return s.visitors;case Tips:return s.tips;case Sync:return s.sync;case Adaptive:return s.autoQuality;default:return s.invert;
 }
}
wstring lower(wstring a){for(auto& ch:a)ch=towlower(ch);return a;}
bool starred(const Settings& cfg,int i){return ((i>=64?cfg.moreStars:cfg.stars)&(1ULL<<(i%64)))!=0;}
}
void Interface::notify(const wstring& message,float time){toast=message;toastUntil=seconds()+time;}
void Interface::open(Page newPage){
 if(newPage!=Page::Library)editList=false;
 if(newPage==Page::Library&&page!=Page::Library){first=0;category=-1;query.clear();}
 if(newPage!=Page::None)hidden=false;
 focus(Input::None);sliding.reset();page=newPage;changedAt=seconds();hits.clear();
}
void Interface::storeIME(HWND hwnd,float left,float top){
 auto im=ImmGetContext(hwnd);
 if(im){
   COMPOSITIONFORM pos{CFS_POINT,{LONG(left*scale),LONG(top*scale)}};
   ImmSetCompositionWindow(im,&pos);
   CANDIDATEFORM popup{0,CFS_CANDIDATEPOS,{LONG(left*scale),LONG((top+29)*scale)}};ImmSetCandidateWindow(im,&popup);
   ImmReleaseContext(hwnd,im);
 }
}
void Interface::focus(Input input){
 if(editing==input)return;
 editing=input;
 if(!window)return;
 if(input==Input::None){
   if(auto im=ImmGetContext(window)){
      ImmNotifyIME(im,NI_COMPOSITIONSTR,CPS_CANCEL,0);
      ImmReleaseContext(window,im);
   }
   ImmAssociateContext(window,nullptr);
 }else ImmAssociateContextEx(window,nullptr,IACE_DEFAULT);
}
void Interface::text(const wstring& s,Game& game){
 if(editing==Input::None)return;
 bool lookup=editing==Input::Search;
 auto& value=lookup?query:game.cfg.wish;
 for(wchar_t c:s){
   if(c<32||c==127||(c>=0xD800&&c<=0xDFFF)||c==0xfffe||c==0xffff)continue;
   if(value.size()>=(lookup?18:8))break;
   value+=c;
 }
 if(lookup)first=0;
}
vector<int> Interface::filtered(const Settings& cfg)const{
 vector<int> ids;
 auto match=lower(query);
 for(int i=0;i<FX_COUNT;i++){
    if(category==6&&!starred(cfg,i))continue;
    if(category>=0&&category<6&&items[i].group!=category)continue;
    if(!match.empty()&&lower(wstring(items[i].name)+L" "+items[i].tags+L" "+items[i].detail).find(match)==wstring::npos)continue;
    ids.push_back(i);
 }
 if(category==5||category==-1&&query.empty()){
    auto pos=[&](int id){constexpr int pick[]={E_liuyang,E_peacock,E_love,E_cloud,E_giant,E_encore,E_wish,E_king,E_medusa,E_halo,E_fish,E_moon,E_milan,E_fan,E_azure,E_rain,E_wing};
        for(int j=0;j<(int)std::size(pick);j++)if(pick[j]==id)return j;return 1000+id;};
    if(category==5)std::stable_sort(ids.begin(),ids.end(),[&](int l,int r){return pos(l)<pos(r);});
    else{
      auto it=std::find(ids.begin(),ids.end(),E_liuyang);
      if(it!=ids.end())std::rotate(ids.begin(),it,it+1);
    }
 }
 return ids;
}
void Interface::wheel(Game& game,int steps){
 if(page==Page::Library){
    if(steps<0)press(game,Act::PageNext);
    if(steps>0)press(game,Act::PageBack);
 }
}
TargetButton Interface::mouseTarget()const{
 if(!hidden||page!=Page::None)for(auto i=hits.rbegin();i!=hits.rend();i++)if(i->box.contains(x,y))return *i;
 return {};
}
void Interface::adjust(Game& game,TargetButton target){
 if(target.action!=Act::Slider)return;
 focus(Input::None);
 int id=target.arg;auto range=values[id];
 auto f=lerp(range.a,range.b,sat((x-target.box.x)/target.box.w));
 auto& s=game.cfg;
 switch(id){
   case Volume:s.volume=f;if(!s.sound&&f>.005f)game.toggleAudio();break;
   case Exposure:s.exposure=f;break;case Bloom:s.bloom=f;break;case Ripple:s.ripple=f;break;
   case Wind:s.wind=roundf(f*10)*.1f;break;case Size:s.scale=f;break;
   case Density:game.density=f;break;case Sense:s.sensitivity=f;break;case Gap:s.gap=roundf(f*10)*.1f;break;
   case ClockTime:game.setTime(int(f+.5f));break;case AlarmTime:s.alarm=int(f+.5f);s.delay=3;break;
 }
}
void Interface::press(Game& game,Act action,int id){
 auto& cfg=game.cfg;
 if(action!=Act::Wish&&action!=Act::Find)focus(Input::None);
 auto add=[&](int n){
    if(cfg.list.size()>=24){notify(L"每段最多编排 24 个烟花");return;}
    auto look=cfg.lookFor(n);cfg.list.push_back({n,look});cfg.program=4;
    notify(wstring(L"已加入  ·  ")+items[n].name+L"  /  "+styleName(n,look.style),1.69f);
 };
 switch(action){
  case Act::Ignore:case Act::ClickBody:return;
  case Act::Quit:game.closing=true;return;
  case Act::Close:open(editList?Page::Show:Page::None);break;
  case Act::Open:game.releasePointer();open(Page(id));break;
  case Act::Help:open(Page::Help);break;
  case Act::Select:case Act::PlayItem:
    if(editList){add(id);break;}
    cfg.select(id);
    open(Page::None);
    if(action==Act::PlayItem&&!game.close.active)game.emit();else notify(wstring(items[id].name)+(game.close.active?L"  ·  左键放置":L"  ·  左键燃放"),1.57f);break;
  case Act::Add:add(id);break;
  case Act::AddCurrent:editList=true;open(Page::Library);break;
  case Act::ReturnShow:open(Page::Show);break;
  case Act::Remove:if(id>=0&&id<int(cfg.list.size()))cfg.list.erase(cfg.list.begin()+id);break;
  case Act::ClearList:cfg.list.clear();break;
  case Act::Program:cfg.program=id;break;
  case Act::Begin:game.play(false);break;
  case Act::Stop:game.stop(false);open(Page::None);break;
  case Act::Auto:if(game.show.running||game.show.scheduled)game.stop(false);else game.play();break;
  case Act::Delay:cfg.delay=id;break;
  case Act::SetAlarm:cfg.alarm=(cfg.alarm+id+1440)%1440;cfg.delay=3;break;
  case Act::Duration:cfg.duration=id;break;
  case Act::Find:focus(Input::Search);break;
  case Act::Wish:focus(Input::Wish);break;
  case Act::EraseWish:cfg.wish.clear();break;
  case Act::LaunchWish:{
     if(cfg.wish.empty()){focus(Input::Wish);notify(L"先输入 1 至 8 个字");break;}
     game.leaveNear();game.unpause();if(game.show.running)game.show.stop(game.fireworks,false);
     if(fabsf(game.cam.yaw)>.55f||fabsf(game.cam.pitch-.139f)>.28f)game.recenter();
     game.fireworks.greet(cfg.wish,game.stage(true),cfg.hue);open(Page::None);break;
  }
  case Act::ClearFind:query.clear();first=0;break;
  case Act::Filter:category=id;first=0;break;
  case Act::PageBack:first=max(0,first-perPage);break;
  case Act::PageNext:if(first+perPage<int(filtered(cfg).size()))first+=perPage;break;
  case Act::Prev:case Act::Next:cfg.select((cfg.effect+(action==Act::Next?1:-1)+FX_COUNT)%FX_COUNT);notify(items[cfg.effect].name,1.1f);break;
  case Act::Favorite:(id>=64?cfg.moreStars:cfg.stars)^=1ULL<<(id%64);notify(wstring(starred(cfg,id)?L"已收藏  ·  ":L"已取消收藏  ·  ")+items[id].name,1.2f);break;
  case Act::Scene:game.changeScene(id);break;
  case Act::Clock:cfg.clock=id;game.timeOfDay=cfg.minute;break;
  case Act::Hour:game.setTime(id);break;
  case Act::Time:game.setTime(cfg.minute+id);break;
  case Act::View:game.changeView(id);break;
  case Act::Third:if(cfg.view)game.changeView(0);cfg.third=id!=0;game.player.zoom=1;game.syncCamera(0);game.title();break;
  case Act::Center:game.recenter();break;
  case Act::Unstuck:game.unstuck();break;
  case Act::Visit:game.visit(id);break;
  case Act::Board:game.board();break;
  case Act::Near:open(Page::None);game.toggleNear();break;
  case Act::Pickup:game.pickup();break;
  case Act::Fire:open(Page::None);if(game.close.active){game.steer=true;game.resumeClick=false;notify(L"看向地面，左键放下，再按住左键点火");}else game.emit();break;
  case Act::Clear:game.stop(true);break;
  case Act::Speed:cfg.speed=float(id)*.01f;game.unpause();break;
  case Act::Sound:game.toggleAudio();break;
  case Act::Shot:game.requestPhoto();break;
  case Act::Record:game.toggleMovie();break;
  case Act::FilmHUD:if(!game.capturing())cfg.filmHUD=id!=0;break;
  case Act::FilmSound:if(!game.capturing())cfg.filmSound=id!=0;break;
  case Act::FilmDelay:if(!game.capturing())cfg.filmDelay=id;break;
  case Act::FilmLength:if(!game.capturing())cfg.filmLength=id;break;
  case Act::FilmPause:game.pauseMovie();break;
  case Act::FilmShow:game.armMovie(true);break;
  case Act::FilmExact:if(!game.capturing())cfg.filmExact=id!=0;break;
  case Act::FilmView:{
    std::error_code error;
    if(game.savedMovie.empty()||!fs::is_regular_file(game.savedMovie,error)){
       game.savedMovie.clear();notify(L"这段录像已移走。可在相册里查找其他录像。");
    }else if(!game.testing&&(INT_PTR)ShellExecuteW(game.hwnd,L"open",game.savedMovie.c_str(),nullptr,nullptr,SW_SHOWNORMAL)<=32)
       notify(L"无法打开播放器。请在相册中使用支持 MP4 的播放器。");
    break;
  }
  case Act::Output:
    if(!game.testing&&(INT_PTR)ShellExecuteW(game.hwnd,L"open",outputPath().c_str(),nullptr,nullptr,SW_SHOWNORMAL)<=32)
       notify(L"相册打开失败，请查看系统图片文件夹。");
    break;
  case Act::Hide:hidden=true;page=Page::None;break;
  case Act::Pause:game.paused=!game.paused;if(game.paused)game.speaker.halt();break;
  case Act::Full:game.setFullscreen(!game.fullscreen);break;
  case Act::Hue:cfg.hue=id;break;
  case Act::Accent:cfg.accent=id;break;
  case Act::Design:cfg.style=id;break;
  case Act::Count:cfg.count=id;break;
  case Act::Quality:game.requestedQuality=-1;cfg.quality=id;game.qualityGrace();break;
  case Act::Resolution:
    if(game.capturing())notify(L"录制结束后可以更改分辨率");
    else{game.requestedRes=0;cfg.res=id;game.qualityGrace();game.title();}
    break;
  case Act::Toggle:
    option(cfg,id)=!option(cfg,id);
    if(id==Adaptive){
       game.qualityGrace();
       if(!cfg.autoQuality&&!game.capturing()){
          if(game.requestedRes)cfg.res=game.requestedRes;
          if(game.requestedQuality>=0)cfg.quality=game.requestedQuality;
          game.requestedRes=0;game.requestedQuality=-1;game.title();
       }
    }
    break;
  case Act::Reset:{
    Settings init;game.requestedQuality=-1;game.qualityGrace();cfg.bloom=init.bloom;cfg.exposure=init.exposure;cfg.quality=init.quality;
    cfg.ripple=init.ripple;cfg.volume=init.volume;cfg.shadow=cfg.reflect=cfg.flash=cfg.smoke=cfg.ambient=cfg.tips=cfg.sync=cfg.visitors=true;
    cfg.invert=false;cfg.autoQuality=true;cfg.sensitivity=1;game.density=1;notify(L"画面和声音设置已恢复");break;
  }
  case Act::ShowFps:performance=!performance;break;
  case Act::Slider:break;
 }
}
#include "paint.inl"

