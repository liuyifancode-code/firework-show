// Deterministic, offline verification. These modes run the shipping D3D pipeline from an invisible native window.
#include "game.h"
#include "park.h"
#include "samples.h"
#include <iomanip>
#include <numeric>
#include <limits>
namespace{
struct Audit{
 Game& app;
 fs::path folder;
 std::ofstream report;
 int passed=0,failed=0;
 uint64_t probes=0;
 explicit Audit(Game& g,const fs::path& p):app(g),folder(p),report(p/L"result.txt",std::ios::binary|std::ios::trunc){
    if(!report)throw std::runtime_error("Unable to open the audit file");
    report<<utf8(g.g.adapter)<<"\n";
 }
 void checkThat(bool ok,const string& key){
    report<<(ok?"PASS  ":"FAIL  ")<<key<<"\n";
    if(ok)passed++;else failed++;
    report.flush();
 }
 void capture(const wstring& label,bool hud=false){
    app.g.save(folder/(label+L".png"),hud);
 }
 void redraw(bool hud=true){
    app.step(0,wallTime());app.draw(hud,false);
 }
 void press(UINT key){
    SendMessageW(app.hwnd,WM_KEYDOWN,key,0);SendMessageW(app.hwnd,WM_KEYUP,key,0);
 }
 void primary(bool down){
    auto point=MAKELPARAM(app.g.window.w/2,app.g.window.h/2);
    SendMessageW(app.hwnd,down?WM_LBUTTONDOWN:WM_LBUTTONUP,down?MK_LBUTTON:0,point);
 }
 void interact(){primary(true);primary(false);}
 void movement(UINT key,float sec,bool run=false){
    if(run)SendMessageW(app.hwnd,WM_KEYDOWN,VK_SHIFT,0);SendMessageW(app.hwnd,WM_KEYDOWN,key,0);
    for(int i=0;i<int(sec*60+.5f);i++)app.step(1.f/60.f,wallTime());
    SendMessageW(app.hwnd,WM_KEYUP,key,0);if(run)SendMessageW(app.hwnd,WM_KEYUP,VK_SHIFT,0);
 }
 void click(Act act,int arg=0,float frac=.5f){
    auto& hits=app.ui.hits;
    auto f=std::find_if(hits.begin(),hits.end(),[&](auto& a){return a.action==act&&a.arg==arg;});
    if(f==hits.end()){checkThat(false,"Missing button "+std::to_string((int)act)+" arg "+std::to_string(arg));return;}
    auto r=f->box;auto scale=app.ui.scale;
    auto where=MAKELPARAM(int((r.x+frac*r.w)*scale),int(r.cy()*scale));
    SendMessageW(app.hwnd,WM_MOUSEMOVE,0,where);
    SendMessageW(app.hwnd,WM_LBUTTONDOWN,MK_LBUTTON,where);
    SendMessageW(app.hwnd,WM_LBUTTONUP,0,where);
    // A zero-duration redraw inside exact export would advance the production
    // fixed step without encoding it. Let the first frameTick own that tick.
    if(!app.exporting())redraw();
 }
 void streetFilm();
 void transitions();
 void street(bool large);
 void escapeTest();
 void tourRoute();
 void bridgeTake(bool large);
 void park(bool movie);
 void parkWalk();
 void nearTest();
 void overhead();
 void overheadOrigins();
 void overheadReel(bool fourK);
 void controls();
 void recording(bool large);
 void recordLive();
 void recordGala();
 void resilience();
 void menu();
 void motion();
 void visuals();
 void audio();
 void effects(bool samples);
 void variations(bool samples);
 void scores();
 void performance();
 void video(int reel,bool stills);
 int result(){
    report<<"CHECKS "<<passed+failed<<"   PASSED "<<passed<<"   FAILED "<<failed<<"    SAMPLES "<<probes<<"\n";
    report.close();
    return failed?3:0;
 }
};
double difference(const vector<uint8_t>& a,const vector<uint8_t>& b,int w,int h,float v0=0,float v1=1,float u0=0,float u1=1){
 double d=0;int n=0;
 for(int y=int(h*v0);y<int(h*v1);y+=2)for(int x=int(w*u0);x<int(w*u1);x+=2){
    auto row=(w*y+x)*4;
    for(int i=0;i<3;i++){d+=abs(int(a[row+i])-int(b[row+i]));n++;}
 }
 return d/max(1,n);
}
#include "ignition_test.inl"
#include "overhead_test.inl"
#include "controls_test.inl"
#include "recording_test.inl"
#include "live_test.inl"
#include "resilience_test.inl"
#include "park_test.inl"
#include "transition_test.inl"
#include "hetou_test.inl"
#include "hetou_route_test.inl"
#include "hetou_film_test.inl"
void Audit::menu(){
 auto& ui=app.ui;auto& c=app.cfg;auto& w=app.fireworks;
 checkThat(ui.page==Page::None&&!ui.hits.empty()&&app.g.hdr.w==2560&&app.g.hdr.h==1440,"Initial 2K window and HUD");
 checkThat(c.scene==4&&c.program==7&&c.effect==E_liuyang&&c.style==4,"New game selects Liuyang embankment, show and automatic effects");
 checkThat(app.show.opening&&app.frame.sparks.size()>6000&&app.frame.smoke.size()>29,"Welcome is already in bloom");
 for(auto page:{Page::Library,Page::Show,Page::Scene,Page::Settings,Page::Help,Page::View,Page::Effect,Page::Exit}){
    ui.open(page);app.step(.016f,wallTime());app.draw(true,false);capture(L"panel"+to_wstring(int(page)),true);
    checkThat(ui.hits.size()>2&&ui.page==page,"Draw panel "+std::to_string(int(page)));
 }
 ui.open(Page::None);redraw();click(Act::Open,int(Page::Library));
 checkThat(ui.page==Page::Library&&ui.filtered(c).size()==FX_COUNT,"Open entire library using window coordinates");
 click(Act::Find);
 for(wchar_t ch:wstring(L"浏阳"))SendMessageW(app.hwnd,WM_CHAR,ch,0);
 redraw();auto results=ui.filtered(c);
 checkThat(results.size()==1&&results[0]==E_liuyang,"Chinese search");
 click(Act::Favorite,E_liuyang);
 checkThat(c.moreStars==1,"Favorite beyond bit 63");
 click(Act::ClearFind);click(Act::Filter,6);
 checkThat(ui.filtered(c).size()==1,"Favorites filter");
 click(Act::Select,E_liuyang);
 checkThat(ui.page==Page::None&&c.effect==E_liuyang,"Select new effect");
 click(Act::Fire);app.step(.1f,wallTime());
 checkThat(!app.show.running&&w.future.size()>50,"Manual launch button takes over");
 press(VK_DELETE);checkThat(w.future.empty()&&w.stars.empty()&&w.puffs.empty(),"Cancel live and scheduled particles");
 press('B');redraw();click(Act::PageNext);click(Act::PageNext);click(Act::PageNext);
 checkThat(ui.first==54,"Last page");
 click(Act::Favorite,E_encore);checkThat(c.stars==(1ULL<<63),"Favorite bit 63");
 click(Act::PageBack);checkThat(ui.first==36,"Previous page");press(VK_ESCAPE);redraw();
 press('T');redraw();click(Act::Hour,1101);checkThat(c.minute==1101&&c.clock==0,"Evening preset");
 click(Act::Time,-1);checkThat(c.minute==1100,"One minute adjustment");
 click(Act::Clock,1);checkThat(c.minute==int(localSeconds()/60),"Local time matches");
 click(Act::Clock,2);auto start=c.minute;app.step(2,wallTime());
 checkThat(c.minute==(start+12)%1440,"Time lapse");
 click(Act::Slider,ClockTime,.5f);checkThat(c.clock==0&&abs(c.minute-720)<4,"Time slider sets custom time");
 click(Act::Slider,Wind,.25f);checkThat(abs(c.wind+3)<.15f,"Reverse wind");
 click(Act::Hour,1260);click(Act::Scene,0);click(Act::Scene,4);checkThat(c.scene==4&&app.g.scene.id==4,"Fifth location via thumbnail");
 click(Act::Scene,parkScene);checkThat(c.scene==parkScene&&app.g.scene.id==parkScene,"Shanghai park via thumbnail");
 click(Act::Scene,1);checkThat(c.scene==1&&app.g.scene.id==1,"Switch to riverside town");
 click(Act::Close);
 click(Act::Open,int(Page::Effect));
 checkThat(c.effect==E_liuyang&&std::none_of(ui.hits.begin(),ui.hits.end(),[](auto& h){return h.action==Act::Count;}),"Only one full length Liuyang show per launch");
 capture(L"liuyang-options",true);
 click(Act::Open,int(Page::Library));click(Act::Select,E_chrys);
 checkThat(c.effect==E_chrys,"Choose a standalone shell for salvo controls");
 click(Act::Open,int(Page::Effect));click(Act::Count,3);click(Act::Hue,2);
 click(Act::Accent,4);click(Act::Design,2);redraw();capture(L"duotone",true);
 checkThat(c.accent==4&&c.hue==2&&c.style==2,"Secondary hue and structural pattern preference");
 press('J');checkThat(c.style==3,"Cycle pattern hotkey");press('J');checkThat(c.style==4,"Automatic pattern selection");
 click(Act::Slider,Size,.62f);click(Act::Slider,Density,.72f);
 checkThat(c.count==3&&c.hue==2&&c.scale>1.08f&&app.density>1,"Salvo controls");
 click(Act::Open,int(Page::Library));click(Act::Select,E_chrys);
 auto shots=w.shots;press('F');interact();press(VK_ESCAPE);checkThat(w.shots==shots+3,"Left mouse triggers 3 shells");
 checkThat(w.rounds[E_chrys]>=3,"Automatic variation advances with each salvo");
 press('P');double now=w.now;app.step(.043f,wallTime());
 checkThat(w.now==now&&app.paused,"Pause");press('P');
 app.step(.063f,wallTime());checkThat(w.now>now,"Resume");
 press('H');redraw();checkThat(ui.hidden&&ui.hits.empty(),"Hide HUD and disable its targets");
 press('H');redraw();
 press('M');checkThat(!c.sound,"Mute hotkey");press('M');
 press('O');redraw();
 click(Act::Quality,2);click(Act::Resolution,3840);
 checkThat(app.g.hdr.w==3840&&app.g.hdr.h==2160&&app.g.shadows[0].w==3072&&app.g.reflection.w==3840,"4K and full-resolution reflection");
 press(VK_F12);redraw();
 checkThat(app.captureCount==1&&fs::exists(app.lastPhoto)&&fs::file_size(app.lastPhoto)>423291,"Photo via F12");
 click(Act::Resolution,2560);click(Act::Quality,1);
 click(Act::Toggle,Shadow);click(Act::Toggle,Reflect);click(Act::Toggle,Flash);
 checkThat(!c.reflect&&!c.shadow&&!c.flash,"Disable reflection, shadows and flash");
 click(Act::Reset);checkThat(c.reflect&&c.shadow&&c.flash,"Restore defaults");
 click(Act::Close);press(VK_DELETE);
 press('G');redraw();click(Act::Program,7);click(Act::Begin);
 checkThat(app.show.running&&app.show.score.program==7&&fabs(app.show.deadline-w.now-62)<.0001,"Select the complete Liuyang show from the programme panel");
 press(VK_DELETE);press('G');redraw();click(Act::Program,4);click(Act::ClearList);click(Act::AddCurrent);
 click(Act::Select,E_jelly);click(Act::Select,E_heart);click(Act::Select,E_liuyang);click(Act::ReturnShow);
 click(Act::Remove,1);checkThat(c.list==vector<Cue>{{E_jelly},{E_liuyang}},"Add/remove custom timeline");
 click(Act::Close);press('K');redraw();
 click(Act::Design,1);click(Act::Hue,2);click(Act::Accent,4);click(Act::Add,E_chrys);
 click(Act::Design,3);click(Act::Hue,5);click(Act::Accent,1);click(Act::Add,E_chrys);
 checkThat(c.list.size()==4&&c.list[2]==Cue{E_chrys,{1,2,4}}&&c.list[3]==Cue{E_chrys,{3,5,1}},"Store two arrangements of the same shell in one playlist");
 click(Act::Close);press('E');
 checkThat(c.effect==E_peony&&c.style==4&&!c.hue&&!c.accent,"New shell keeps independent colours");
 press('K');redraw();click(Act::Design,0);click(Act::Hue,6);click(Act::Accent,7);click(Act::Close);press('Q');
 checkThat(c.effect==E_chrys&&c.style==3&&c.hue==5&&c.accent==1,"Revisit a shell with its own preset intact");
 press('G');redraw();capture(L"custom",true);
 click(Act::Wish);
 for(wchar_t ch:wstring(L"新年快乐万事如意呀"))SendMessageW(app.hwnd,WM_CHAR,ch,0);
 redraw();checkThat(c.wish==L"新年快乐万事如意","Eight-character greeting cap");
 press(VK_BACK);press(VK_BACK);press(VK_BACK);press(VK_BACK);press(VK_ESCAPE);
 redraw();checkThat(c.wish==L"新年快乐"&&ui.page==Page::Show,"Edit and leave input");
 click(Act::LaunchWish);w.step(2.57);redraw();
 checkThat(w.stars.size()>200,"Chinese greeting rendered as particles");
 capture(L"wish");
 press('G');redraw();click(Act::Delay,1);click(Act::Duration,30);click(Act::Begin);
 checkThat(app.show.scheduled&&app.show.due>wallTime(),"Three-second timer");
 auto due=app.show.due;
 app.emit();checkThat(app.show.scheduled,"Manual launch keeps future appointment");
 app.step(.016f,due-.2);checkThat(app.show.scheduled&&!app.show.running,"No early start");
 app.step(.016f,due+.002);checkThat(!app.show.scheduled&&app.show.running,"Timer starts at deadline");
 app.show.step(w,app.director,31,due+31);
 checkThat(!app.show.running,"Duration stops launch program");
 c.alarm=37;c.delay=3;app.play();
 checkThat(app.show.scheduled&&app.show.due>wallTime()&&app.show.due-wallTime()<=90000,"Next local HH:MM");
 c.delay=4;app.play();auto stamp=(time_t)app.show.due;std::tm calendar{};localtime_s(&calendar,&stamp);
 checkThat(app.show.midnight&&calendar.tm_mon==0&&calendar.tm_mday==1&&calendar.tm_hour==0&&calendar.tm_min==0,"New Year local calendar rollover");
 app.stop(true);app.save();
 auto saved=c;c={};app.load();
 checkThat(c.style==saved.style&&c.accent==saved.accent&&c.wish==saved.wish&&c.moreStars==1&&c.stars==saved.stars&&c.list==saved.list&&c.scene==saved.scene&&c.alarm==37,"UTF-8 local save/reload");
 checkThat(c.lookFor(E_peony)==Look{0,6,7}&&c.lookFor(E_chrys)==Look{3,5,1},"Individual presets retained after preferences reload");
 c={};app.reset(false);app.ui.open(Page::None);
}
void Audit::motion(){
 auto& hero=app.player;auto& c=app.cfg;auto &w=app.fireworks;
 c={};c.scene=0;app.reset(false);
 auto initial=hero.feet;movement('W',.89f);
 float walking=len(hero.feet-initial);int steps=hero.steps;
 checkThat(walking>1.49f&&walking<1.92f&&steps>=1,"Walk and step animation");
 V middle=hero.feet;movement('W',.89f,true);float sprint=len(hero.feet-middle);
 checkThat(sprint>walking*1.84f&&hero.run>.86f,"Shift sprint faster than walk");
 app.draw(false,false);capture(L"run");
 movement('W',1.5f,true);
 checkThat(hero.feet.z<=11.77f&&hero.feet.z>11.5f&&hero.feet.y<.77f,"Riverside steps and landing");
 movement('D',.89f,true);
 checkThat(hero.feet.x<=2.418f&&hero.feet.x>2.2f,"Step-side collision");
 press(VK_HOME);auto center=hero.feet;
 SendMessageW(app.hwnd,WM_RBUTTONDOWN,MK_RBUTTON,MAKELPARAM(800,530));
 SendMessageW(app.hwnd,WM_MOUSEMOVE,MK_RBUTTON,MAKELPARAM(1329,416));
 SendMessageW(app.hwnd,WM_RBUTTONUP,0,MAKELPARAM(1329,416));
 checkThat(hero.yaw>.85f&&hero.pitch>.39f&&len(hero.feet-center)<.0001f&&!app.isLooking(),"Right mouse orbit without rotating position");
 press('R');checkThat(fabsf(hero.yaw)<.001f&&len(center-hero.feet)<.001f,"Return view retains position");
 SendMessageW(app.hwnd,WM_MOUSEWHEEL,MAKEWPARAM(0,120),0);
 checkThat(hero.zoom>1,"Wheel zoom");
 press('V');redraw();
 checkThat(!c.third&&len(app.cam.eye-hero.feet)<1.78f,"First person eye height");
 auto before=app.cam.eye;press('F');SendMessageW(app.hwnd,WM_MOUSEMOVE,0,MAKELPARAM(1540,527));press(VK_ESCAPE);
 checkThat(!app.isLooking()&&fabsf(hero.yaw)>1,"Mouse follow and release");
 movement('W',.76f);checkThat(hero.feet.x>.96f&&len(before-app.cam.eye)>1,"Move relative to rotated view");
 press('R');press('V');press(VK_HOME);
 movement(VK_LEFT,2.076f);auto dir=app.cam.dir();
 checkThat(dir.z<-.892f&&c.third,"Turn 180 degrees");
 app.draw(false,false);capture(L"behind");
 movement(VK_LEFT,2.087f);checkThat(app.cam.dir().z>.88f,"Complete 360 orbit");
 app.reset(false);
 c.effect=E_wand;app.emit();app.step(.036f,wallTime());app.step(.065f,wallTime());
 checkThat(w.now<w.wandUntil&&len(app.player.hand-w.wandBase)<.002f&&len(w.wandTip-w.wandBase)<.64f,"Sparkler attached to hand");
 checkThat(w.stars.size()>40&&std::all_of(w.stars.begin(),w.stars.end(),[&](const auto& s){return !s.handheld||len(s.p-w.wandTip)<.129f;}),"All ignition sparks originate at the moving hand");
 app.draw(false,false);capture(L"hand");
 press('V');
 for(int i=0;i<49;i++){app.mouseMove(710+11*i,456+int(sinf(i*.24f)*69));app.step(1/60.f,wallTime());}
 checkThat(w.trace.size()>12,"First-person sparkler drawing");
 const float startWire=len(w.wandTip-w.wandBase);
 checkThat(startWire>.52f&&startWire<.58f&&len(app.cam.eye-w.wandBase)<.72f&&!app.frame.nearby.empty(),"Sparkler is physically held at arm length and lights the glove");
 app.draw(false,false);capture(L"trace");
 for(int i=0;i<62;i++)app.step(1/30.f,wallTime());
 checkThat(len(w.wandTip-w.wandBase)<startWire-.061f&&len(w.wandTip-w.wandBase)>.45f,"Sparkler glow retreats along the wire as it burns");
 app.draw(false,false);capture(L"wire");
 press('V');app.stop(true);
 for(int i=1;i<=3;i++){
    app.changeView(i);app.step(.045f,wallTime());auto old=app.cam.eye;app.step(.077f,wallTime());
    checkThat(c.view==i&&app.cam.eye.finite()&&(i!=3||len(old-app.cam.eye)>.001f),"Observer camera "+std::to_string(i));
 }
 app.look(91,-40);auto fixed=app.cam;app.step(.01f,wallTime());
 checkThat(c.view==3&&app.orbitHeld&&len(fixed.eye-app.cam.eye)<.001f&&len(fixed.dir()-app.cam.dir())<.001f,"Manual orbit preserves the moving camera without switching to aerial");
 press('R');app.step(.03f,wallTime());checkThat(!app.orbitHeld&&c.view==3,"Resume automatic camera");
 movement('W',.117f);checkThat(!c.view,"WASD returns to avatar");
 Rng test{15418};
 for(int id=0;id<int(std::size(places));id++){
    Walker a;a.reset(id);Settings local;local.scene=id;
    bool inside=true;
    for(int j=0;j<7000;j++){
       if(j%79==0)a.look(test.range(-2.04f,2.04f),test.range(-1.38f,1.38f));
       a.move(local,1.f/40,1,(j/63)%3-1,j%341<244);
       a.updateCamera(local,.025f,16.f/9);
       if(id==hetouScene){
          V p=a.feet;
          inside&=p.finite()&&a.camera.eye.finite()&&hetou::walkable(p)&&fabsf(p.y-hetou::floorAt(p))<.002f;
          probes++;continue;
       }
       if(id==parkScene){
          V p=a.feet;
          inside&=p.finite()&&a.camera.eye.finite()&&gardens::dry(p)&&fabsf(p.x)<=39.39f&&p.z>=-17.30f&&p.z<=118.33f;
          inside&=fabsf(p.y-gardens::floorAt(p))<.001f;
          if(p.z>9.51f&&p.z<78.49f)inside&=fabsf(fabsf(p.x)-26.25f)<2.97f;
          for(auto b:gardens::beds){
             V d{fabsf(p.x)-b.x,0,p.z-b.z};inside&=len(d)>b.r+.30f;
          }
          probes++;continue;
       }
       inside&=a.feet.finite()&&a.camera.eye.finite()&&fabsf(a.feet.x)<=(id==4?53.49f:id==0?37.11f:id==1?8.42f:4.43f)&&a.feet.z<=(id==4?11.793f:id==0?11.771f:id==1?8.08f:8.77f)&&a.feet.z>=(id==4?-16.689f:-12.79f);
       if(id==4){
          if(a.feet.z>8.36f)inside&=fabsf(a.feet.x)<3.094f;
          if(a.feet.z>10.94f)inside&=fabsf(a.feet.y-.725f)<.003f;
          if(a.feet.z<8.8f)inside&=fabsf(a.feet.y-1.45f)<.003f;
       }
       if((id==2||id==3)&&a.feet.z>-5.43f)inside&=fabsf(a.feet.x)<2.041f;
       if(id==1&&a.feet.z>-6.86f)inside&=fabsf(fabsf(a.feet.x)-3.91f)>.389f;
       if(id==0&&a.feet.z>8.86f)inside&=fabsf(a.feet.x)<2.423f;
       probes++;
    }
    checkThat(inside,"Motion volume 7000 samples in scene "+std::to_string(id));
 }
}
void Audit::visuals(){
 auto& c=app.cfg;auto& g=app.g;
 for(int id=0;id<int(std::size(places));id++){
    c={};c.scene=id;app.reset(true);app.step(.001f,wallTime());app.draw(false,false);
    capture(L"scene"+to_wstring(id));
    auto optimized=g.pixels();
    auto drawn=g.staticDrawn;
    g.cullStatic=false;app.draw(false,false);
    auto all=g.pixels();g.cullStatic=true;
    report<<"Scene "<<id<<" static triangles "<<drawn/3<<" / "<<(g.indexCount+g.scene.nearCount)*2/3<<"\n";
    checkThat(optimized==all,"Culling preserves every primary-view pixel including reflections and shadows "+std::to_string(id));
    c.third=false;app.step(.016f,wallTime());app.draw(false,false);capture(L"first"+to_wstring(id));
    c.third=true;app.player.look(pi,0);app.step(.016f,wallTime());app.draw(false,false);capture(L"reverse"+to_wstring(id));
    app.player.look(pi,.21f);app.setTime(823);app.step(.016f,wallTime());app.draw(false,false);capture(L"day"+to_wstring(id));
    app.setTime(1101);app.step(.016f,wallTime());app.draw(false,false);capture(L"dusk"+to_wstring(id));
    checkThat(g.scene.id==id&&g.indexCount>100000&&g.actorCount>10000&&g.shadows[0].depth&&g.reflection.srv,"World geometry, actors, shadows and reflections in "+std::to_string(id));
 }
 c={};c.scene=0;c.visitors=false;app.reset(false);app.player.pitch=-.091f;app.step(.093f,wallTime());
 c.minute=1260;
 auto captureOne=[&](const wchar_t* name){
    app.draw(false,false);capture(name);return g.pixels();
 };
 auto base=captureOne(L"unlit");
 auto z=app.stage();app.fireworks.launch(E_chrys,z,.36f,.318f,1.31f,2);
 app.fireworks.step(1.731f);app.step(0,wallTime());
 auto glow=captureOne(L"lit");
 checkThat(!app.frame.emit.empty(),"Explosion provides world-space lights");
 auto emit=std::move(app.frame.emit);app.frame.emit.clear();
 auto without=captureOne(L"noBounce");app.frame.emit=std::move(emit);
 c.shadow=false;auto unshaded=captureOne(L"noShadow");c.shadow=true;
 c.reflect=false;auto flat=captureOne(L"noMirror");c.reflect=true;
 c.smoke=false;app.step(0,wallTime());auto clean=captureOne(L"noFog");
 auto diff=[&](const vector<uint8_t>& a,const vector<uint8_t>& b,float from,float until){return difference(a,b,g.hdr.w,g.hdr.h,from,until);};
 double flash=diff(base,glow,.726f,1),light=diff(glow,without,.735f,.986f);
 double shade=diff(glow,unshaded,.69f,1),water=diff(glow,flat,.456f,.595f),fog=diff(glow,clean,0,.55f);
 report<<"Mean RGB difference | explosion "<<flash<<" | dynamic light "<<light<<" | shadow "<<shade<<" | reflection "<<water<<" | smoke "<<fog<<"\n";
 checkThat(flash>.58,"Illumination before and after burst");
 checkThat(light>.421f,"Colored illumination on pavement with unchanged sparks");
 checkThat(shade>.037,"Shadow on/off pavement pixels");
 checkThat(water>2,"Water reflection toggle");
 checkThat(fog>.0014,"Lit smoke toggle");
 c.smoke=true;app.stop(true);app.reset(false);app.player.pitch=-.47f;app.setTime(821);app.step(.01f,wallTime());
 auto day=captureOne(L"dayShadow");c.shadow=false;auto dayOff=captureOne(L"dayShadowOff");
 double sunlight=diff(day,dayOff,.39f,.95f);
 report<<"Daytime shadow contrast "<<sunlight<<"\n";
 checkThat(sunlight>.43,"Sunlit dynamic character and rail shadows");
 c={};app.reset(false);
 g.resizeWindow(1280,800);redraw();checkThat(g.hdr.w==2560&&g.hdr.h==1600,"16:10 viewport");capture(L"aspect1610",true);
 g.resizeWindow(1180,650);redraw();checkThat(g.hdr.w>=2560&&g.hdr.h>=1440,"Resizable at minimum 1440 vertical pixels");
 g.resizeWindow(1920,1080);redraw();
}
void Audit::effects(bool fullSamples){
 auto& c=app.cfg;auto& g=app.g;
 std::ofstream stats(folder/"effects.csv",std::ios::binary);stats<<"\xEF\xBB\xBF"<<"index,name,seconds,lit,smoke_count,sprites,clean\n";
 double done=0;
 for(int id=0;id<FX_COUNT;id++){
    fx::Engine w;w.rng.seed=8804018+id;Lens cam=app.stage();Frame f;
    bool good=true;int sampled=0;
    c.effect=id;w.launch(id,cam,.5f,id==E_wand?.5f:.324f,1);
    if(fullSamples){
       cam.preset(1);cam.eye.z=110;cam.eye.y=3.45f;cam.pitch=.19f;cam.yaw=-.028f;
       w.clear();w.rng.seed=8804018+id;
       w.launch(id,cam,.5f,id==E_wand?.5f:.35f,1);
    }
    auto checkBuffer=[&](auto& buf){
       for(auto& p:buf){
         probes++;
         if(!p.pos.xyz().finite()||!p.prev.xyz().finite()||!p.color.xyz().finite()||!std::isfinite(p.pos.w+p.prev.w+p.color.w))good=false;
       }
    };
    while(w.now<cueTime[id]-.00001){
       w.step(min(.263,double(cueTime[id])-w.now));
       f.clear();w.render(f,c,cam);checkBuffer(f.sparks);checkBuffer(f.smoke);sampled+=int(f.sparks.size()+f.smoke.size());
    }
    int smokeCount=int(f.smoke.size()),spriteCount=int(f.sparks.size());
    good&=w.shots>=1&&sampled>10&&(smokeCount+spriteCount>=6);
    bool special=id>=48||id==E_cloud||id==E_moon||id==E_thousand||id==E_wand||id==E_jelly||id==E_wing||id==E_fan;
    if(fullSamples||special){
       g.draw(c,cam,f,27.25f);
       capture((fullSamples?L"sample":L"effect")+to_wstring(id));
    }
    if(id==E_peony)good&=std::none_of(w.stars.begin(),w.stars.end(),[](const auto& p){return p.path==fx::Ballistic&&p.length>.0001f;});
    if(id==E_chrys)good&=std::count_if(w.stars.begin(),w.stars.end(),[](const auto& p){return p.length>.33f;})>100;
    if(id==E_thousand)good&=w.bursts>=20;
    if(id==E_wand)good&=w.wandUntil==10.;
    for(int j=0;j<46&&(!w.future.empty()||!w.stars.empty()||!w.glows.empty()||!w.jets.empty()||!w.puffs.empty());j++){
       if(id==E_long)break;
       w.step(.93);
       f.clear();w.render(f,c,cam);checkBuffer(f.sparks);checkBuffer(f.smoke);
    }
    if(id==E_long){
       while(w.now<299.67)w.step(.22);
       good&=!w.jets.empty();w.step(.56);good&=w.jets.empty();w.step(17.0);
    }
    bool clean=w.stars.empty()&&w.puffs.empty()&&w.jets.empty()&&w.glows.empty()&&w.future.empty()&&w.platforms.empty()&&w.now>=w.wandUntil;
    if(!w.platforms.empty()&&w.stars.empty()&&w.future.empty()){w.step(10);clean=w.platforms.empty();}
    good&=clean;
    done+=w.now;
    stats<<id<<","<<utf8(items[id].name)<<","<<cueTime[id]<<","<<w.lit<<","<<smokeCount<<","<<spriteCount<<","<<(clean?"yes":"no")<<"\n";
    checkThat(good,"Effect "+std::to_string(id+1)+" "+utf8(items[id].name)+"  instances="+std::to_string(spriteCount)+"  haze="+std::to_string(smokeCount));
 }
 report<<"Effect simulation seconds "<<done<<"\n";
}
#include "variation_test.inl"
void Audit::scores(){
 for(int i=0;i<int(std::size(modes));i++){
    Settings c;c.program=i;c.duration=30;if(i==parkShow)c.scene=parkScene;
    fx::Show q;fx::Engine e;Lens cam;
    q.start(e,cam,c);
    int turns=0;
    double boundary=i==5?114:i==6?123:i==7?62:i==parkShow?parkDuration:c.duration;
    size_t peak=0;
    while(q.running&&turns++<1300){
       q.step(e,cam,.17,123.44);peak=max(peak,e.stars.size());
    }
    report<<"Timeline "<<i<<"  stop at "<<e.now<<"  cues "<<q.index<<"  shots "<<e.shots<<"  peak "<<peak<<"\n";
    checkThat(!q.running&&e.now>=boundary-.001&&e.now<boundary+.189&&e.shots>0&&peak<=18001&&(i!=6||e.shots==17)&&(i!=7||(e.shots==40&&e.lastStyle[E_liuyang]==3))&&(i!=parkShow||(e.shots>=45&&e.lastStyle[E_crown]==1)),"Program "+std::to_string(i));
 }
}
void Audit::audio(){
 Mixer mix;mix.ambience=false;
 mix.queue({Sound::Burst,{64,29,106},1,1});
 vector<int16_t> pcm;
 mix.mix(pcm,10567,.78f);
 checkThat(std::all_of(pcm.begin(),pcm.end(),[](int16_t s){return !s;}),"Propagation delay");
 mix.mix(pcm,48000,.78f);
 long long left=0,right=0;
 for(int i=0;i<48000;i++){left+=abs(int(pcm[2*i]));right+=abs(int(pcm[2*i+1]));}
 checkThat(left>30000&&right>left*1.22,"Distance attenuated stereo pan");
 mix.mix(pcm,4800,.78f,true);
 checkThat(std::all_of(pcm.begin(),pcm.end(),[](int16_t s){return !s;}),"Audio pause");
 auto energy=[&](int start=0){
    double l=0,r=0;
    for(int i=start;i<int(pcm.size())/2;i++){l+=std::abs(pcm[2*i]);r+=std::abs(pcm[2*i+1]);}
    return std::pair{l,r};
 };
 mix.reset();mix.listener.eye={};
 mix.queue({Sound::Burst,{34.3f,0,0},1,1});
 mix.mix(pcm,2400,.78f);
 mix.listener.yaw=pi;
 mix.mix(pcm,3600,.78f);
 auto [a,b]=energy();
 report<<"Turn between flash and shock: L "<<a<<" R "<<b<<"\n";
 checkThat(a>b*3.9&&b>10000,"Delayed blast arrives on the listener's new left");
 mix.listener.yaw=0;
 mix.mix(pcm,1700,.78f);
 auto [l,r]=energy(240);
 checkThat(r>l*3.9&&l>10000,"The active blast tail follows head rotation");
 mix.reset();mix.listener.eye={};
 mix.queue({Sound::Tick,{0,0,68.6f},.9f,1});
 mix.mix(pcm,4800,.78f);
 mix.listener.eye={0,0,-3.43f};
 mix.mix(pcm,5100,.78f);
 checkThat(energy().first==0,"Retreating from the wave delays its arrival");
 mix.mix(pcm,1010,.78f);
 checkThat(energy().first>10000,"The wave catches the moving listener");
 std::array<int,placeCount> echo{};
 auto saved=std::move(mix.samples[int(Sound::Pop)]);
 mix.samples[int(Sound::Pop)]={1,0,0,0};
 for(int sc=0;sc<placeCount;sc++){
    mix.reset();mix.scene=sc;mix.listener.eye={};
    mix.queue({Sound::Pop,{},1,1});mix.mix(pcm,12000,.78f);
    for(int j=42;j<12000;j++)if(pcm[j*2]||pcm[j*2+1]){echo[sc]=j;break;}
 }
 mix.samples[int(Sound::Pop)]=std::move(saved);
 auto times=echo;std::sort(times.begin(),times.end());
 checkThat(times.front()>0&&std::adjacent_find(times.begin(),times.end())==times.end()&&echo[1]<echo[0]&&echo[3]>echo[4],"All seven scenes have distinct early reflections");
 app.cfg={};app.cfg.visitors=false;app.reset(true);app.g.dimension(2560,1);
 app.toggleMovie();
 for(int i=0;i<98;i++){
    if(!app.film.waitForSpace(app.g.moviePending))break;
    app.step(1/30.f,wallTime());app.draw(false,false);app.recordSound(1./30.);
 }
 report<<"Pre-finalize queue "<<app.film.queued<<" CPU, "<<app.g.moviePending<<" GPU, stalls "<<app.film.dropped<<"\n";
 app.finishMovie(true);
 auto& movie=app.film;
 report<<"MP4 "<<utf8(app.lastMovie.wstring())<<"   frames "<<movie.queued<<"   "<<movie.error<<"\n";
 checkThat(!movie.failed&&movie.queued==98&&movie.dropped==0&&fs::exists(app.lastMovie)&&fs::file_size(app.lastMovie)>350000,"Record 98/98 native game frames with AAC sound to Chinese path");
}
void Audit::performance(){
 auto& g=app.g;
 app.cfg={};app.cfg.sync=false;app.ui.open(Page::None);
 report<<"name,scene,internal,quality,frames,seconds,fps,median_ms,p95_ms,peak_sprites,peak_smoke\n";report.flush();
 for(int test=0;test<13;test++){
    app.cfg={};app.cfg.scene=test>=11?parkScene:test<4?test:test>=8?4:0;app.cfg.sync=false;
    if(test==4)app.cfg.quality=0;
    if(test==5)app.cfg.quality=2;
    if(test==6)app.cfg.res=3840;
    bool intense=test==7||test==9||test==10||test==12;
    app.reset(!intense);
    if(intense){app.cfg.effect=E_liuyang;app.cfg.style=test==7?0:3;app.emit();
       int ticks=test==10||test==12?301:74;
       for(int j=0;j<ticks;j++)app.fireworks.step(.05);
    }
    app.key['W']=true;
    for(int i=0;i<12;i++){app.step(.016f,wallTime());app.draw(true,true);app.recordSound(.016f);}
    g.waitGPU();double start=seconds(),last=start;
    int n=test==6?123:intense?222:231;
    vector<double> lag;
    int maximum=0,smoke=0;
    for(int i=0;i<n;i++){
       app.key['W']=i<66;app.key['D']=i>=66&&i<114;
       app.player.yaw=.121f*sinf(float(i)*.019f);
       app.step(1.f/48,wallTime());app.draw(true,true);app.recordSound(1./48);
       maximum=max(maximum,(int)app.frame.sparks.size());
       smoke=max(smoke,(int)app.frame.smoke.size());
       double tick=seconds();lag.push_back((tick-last)*1000);last=tick;
    }
    g.waitGPU();double secondsUsed=seconds()-start;
    std::sort(lag.begin(),lag.end());
    report<<((test==10||test==12)?"gala_finale":test==9?"gala_canopy":intense?"silver_tree":"walk")<<","<<utf8(places[app.cfg.scene])<<","<<g.hdr.w<<"x"<<g.hdr.h<<","<<app.cfg.quality<<","<<n<<","<<std::fixed<<std::setprecision(2)<<secondsUsed<<","<<n/secondsUsed<<","<<lag[n/2]<<","<<lag[int(n*.95)]<<","<<maximum<<","<<smoke<<"\n";
    report.flush();
    checkThat(maximum>1000&&SUCCEEDED(g.device->GetDeviceRemovedReason()),"No device loss in run "+std::to_string(test));
 }
}
}
#include "replay.inl"
int verifyGame(Game& app,const wstring& mode,const fs::path& root){
 fs::create_directories(root);Audit test(app,root);
 if(mode==L"--hetou-film"){test.streetFilm();return test.result();}
 if(mode==L"--show-check"){test.transitions();return test.result();}
 if(mode==L"--hetou-route"){test.tourRoute();return test.result();}
 if(mode==L"--bridge"||mode==L"--bridge-4k"){test.bridgeTake(mode==L"--bridge-4k");return test.result();}
 if(mode==L"--hetou"||mode==L"--hetou-4k"){test.street(mode==L"--hetou-4k");return test.result();}
 if(mode==L"--escape"){test.escapeTest();return test.result();}
 if(mode==L"--overhead-reel"||mode==L"--overhead-4k"){test.overheadReel(mode==L"--overhead-4k");return test.result();}
 if(mode==L"--overhead"){test.overhead();test.overheadOrigins();return test.result();}
 if(mode==L"--park-walk"){test.parkWalk();return test.result();}
 if(mode==L"--park"||mode==L"--park-show"){test.park(mode==L"--park-show");return test.result();}
 if(mode==L"--record-gala"){test.recordGala();return test.result();}
 if(mode==L"--record-live"){test.recordLive();return test.result();}
 if(mode==L"--resilience"){test.resilience();return test.result();}
 if(mode==L"--record-test"||mode==L"--record-4k"){test.recording(mode==L"--record-4k");return test.result();}
 if(mode==L"--controls"){test.controls();return test.result();}
 if(mode==L"--walkthrough"){
    auto& c=app.cfg;auto& hero=app.player;
    c={};c.quality=2;c.visitors=true;c.third=false;c.scene=4;
    app.reset(false);
    auto photo=[&](const wchar_t* title,float x,float z,float yaw,float pitch,int minute,float zoom=1){
       app.setTime(minute);
       hero.feet={x,1.45f,z};hero.yaw=yaw;hero.pitch=pitch;hero.zoom=zoom;
       app.step(.017f,wallTime());app.draw(false,false);test.capture(title);
    };
    photo(L"market",0,2,pi,.06f,1251);
    photo(L"sign",-10.18f,-13.7f,pi,.098f,1299);
    photo(L"street",7.19f,-10.2f,2.05f,.029f,1272);
    photo(L"morning",21.326f,-9.51f,-2.297f,.019f,459);
    photo(L"valley",0,6,0,.058f,821,1.46f);
    photo(L"mist",0,5,.471f,.08f,1098,1.46f);
    photo(L"banks",.1f,7.1f,-.83f,.019f,1162);
    c.third=true;
    photo(L"night",-.9f,4,pi,.041f,1259,1.21f);
    photo(L"mask",0,.4f,pi,.042f,1247,3.04f);
    test.checkThat(app.g.hdr.w==2560&&app.g.hdr.h==1440&&app.g.indexCount>200000,"2K waterfront vista and market");
    return test.result();
 }
 if(mode==L"--tree"||mode==L"--tree-frames"){test.video(6,mode==L"--tree-frames");return test.result();}
 if(mode==L"--near-test"){test.nearTest();return test.result();}
 if(mode==L"--hands"||mode==L"--ignite"){test.video(5,mode==L"--hands");return test.result();}
 if(mode==L"--benchmark"){test.performance();return test.result();}
 if(mode==L"--gala"||mode==L"--gala-frames"||mode==L"--replay"||mode==L"--liuyang"||mode==L"--vows"||mode==L"--anthology"||mode==L"--frames"||mode==L"--silver-frames"){
    test.video(mode==L"--gala"||mode==L"--gala-frames"?4:mode==L"--vows"?2:mode==L"--anthology"?3:mode==L"--liuyang"||mode==L"--silver-frames"?1:0,mode==L"--gala-frames"||mode==L"--frames"||mode==L"--silver-frames");
    return test.result();
 }
 if(mode==L"--styles"){
    app.cfg.scene=3;app.cfg.ambient=false;app.cfg.bloom=1.08f;app.cfg.visitors=false;
    app.g.load(3);test.variations(true);return test.result();
 }
 if(mode==L"--samples"||mode==L"--places"){
    app.cfg.scene=3;app.cfg.ambient=false;app.cfg.bloom=1.26f;app.cfg.visitors=false;
    for(int i=0;i<int(std::size(places));i++){
       app.cfg.scene=i;app.g.load(i);Lens cam;Frame f;f.decorate(app.g.scene,app.cfg,cam,1.6f);
       if(i==parkScene){
          app.cfg.ambient=true;cam.eye={0,3.56f,14};cam.pitch=.211f;cam.zoom=.973f;
          fx::Engine e;fx::Show display;display.welcome(e,cam,i);
          f.clear();f.decorate(app.g.scene,app.cfg,cam,5.6f);e.render(f,app.cfg,cam);
       }
       if(i==hetouScene){
          cam.eye={0,1.63f,11.4f};cam.pitch=.115f;cam.zoom=.932f;app.cfg.bloom=1;app.cfg.ambient=true;
          f.clear();f.decorate(app.g.scene,app.cfg,cam,1.6f);hetou::animate(f,app.cfg,cam,1.6f,-1,0);
       }
       if(i==4){fx::Engine e;e.design=3;e.launch(E_liuyang,cam,.5f,.31f,.819f);for(int i=0;i<66;i++)e.step(.1);e.render(f,app.cfg,cam);}
       app.g.draw(app.cfg,cam,f,1.6f);test.capture(L"location"+to_wstring(i));
    }
    test.checkThat(app.g.scene.id==placeCount-1,"Render all seven destination tiles");
    if(mode==L"--samples"){app.cfg.scene=3;app.g.load(3);test.effects(true);}return test.result();
 }
 test.capture(L"desktop",true);test.capture(L"world");
 app.g.flip(false);
 if(mode==L"--probe"||mode==L"--warp-probe"){
    test.checkThat(app.g.hdr.w==2560&&app.g.hdr.h==1440&&app.frame.sparks.size()>3000,"Full 2K game frame");
    test.press('V');test.movement('W',.45f);test.press('R');test.press('B');test.redraw();
    test.checkThat(!app.cfg.third&&app.player.feet.z>3.41f&&app.ui.page==Page::Library,"External launch movement and library");
    return test.result();
 }
 test.checkThat(app.locking,"Mouse controls the view on the first game frame");
 test.press(VK_ESCAPE);
 test.menu();test.motion();test.visuals();test.effects(false);test.variations(false);test.scores();test.audio();test.nearTest();test.controls();
 test.overhead();test.overheadOrigins();
 return test.result();
}

