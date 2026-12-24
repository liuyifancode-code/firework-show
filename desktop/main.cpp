#include "game.h"
#include "park.h"
#include <shellapi.h>
#include <shlobj.h>
#include <imm.h>
#include <ctime>
#include "config.inl"
#include "input.inl"
#include "ignition.inl"
#include "recovery.inl"
#include "tour.inl"

void Game::init(HWND win,bool verify,bool useWarp){
 hwnd=win;testing=verify;
 logLine(L"—— 花火人间 2.4  x64 ——");
 if(!verify)load();
 timeOfDay=cfg.minute;
 initGraphics(useWarp);

 if(!verify&&!speaker.open())logLine(L"未能打开播放设备，继续无声运行。");
 fireworks.attachOnStep=true;
 ui.window=hwnd;
 if(!testing){
    ImmAssociateContext(hwnd,nullptr);
    RAWINPUTDEVICE mouse{1,2,0,hwnd};
    // Remote Desktop can supply only translated WM_MOUSEMOVE events.
    rawMouse=!GetSystemMetrics(SM_REMOTESESSION)&&RegisterRawInputDevices(&mouse,1,sizeof(mouse))!=FALSE;
    logLine(rawMouse?L"鼠标原始输入已启用":L"使用窗口相对鼠标输入");
 }
 fireworks.audio=[this](SoundEvent s){mix.queue(s);};
 fireworks.density=density;fireworks.wind=cfg.wind;fireworks.flash=cfg.flash;
 mix.enabled=cfg.sound;
 reset(true);
 ready=true;title();updatedAt=seconds();reportedAt=updatedAt;
}
void Game::shutdown(){
 ready=false;leaveNear();releasePointer();finishMovie(true);speaker.halt();
 if(!testing)save();
 ui.fonts.clear();g.releaseDevice();
 logLine(L"退出完成");
}
void Game::title(){
 wstring title=L"花火人间  ·  "+wstring(places[cfg.scene])+L"     "+(cfg.res==3840?L"4K":L"2K")+L"    |    "+(cfg.view==3&&orbitHeld?L"自由镜头":cfg.view?views[cfg.view]:cfg.third?L"第三人称":L"第一人称");
 SetWindowTextW(hwnd,title.c_str());
}
void Game::setFullscreen(bool v){
 if(v==fullscreen)return;
 releasePointer();
 if(v){
    savedStyle=(DWORD)GetWindowLongPtrW(hwnd,GWL_STYLE);GetWindowRect(hwnd,&savedWindow);
    MONITORINFO info{sizeof(info)};GetMonitorInfoW(MonitorFromWindow(hwnd,MONITOR_DEFAULTTONEAREST),&info);
    auto r=info.rcMonitor;
    SetWindowLongPtrW(hwnd,GWL_STYLE,(savedStyle&~WS_OVERLAPPEDWINDOW)|WS_POPUP);
    SetWindowPos(hwnd,HWND_TOP,r.left,r.top,r.right-r.left,r.bottom-r.top,SWP_FRAMECHANGED|SWP_NOACTIVATE);
 }else{
    SetWindowLongPtrW(hwnd,GWL_STYLE,savedStyle);
    SetWindowPos(hwnd,nullptr,savedWindow.left,savedWindow.top,savedWindow.right-savedWindow.left,savedWindow.bottom-savedWindow.top,SWP_FRAMECHANGED|SWP_NOZORDER|SWP_NOACTIVATE);
 }
 fullscreen=v;
}
void Game::setTime(int value){
 cfg.clock=0;timeOfDay=(value%1440+1440)%1440;cfg.minute=int(timeOfDay);
}
void Game::reset(bool opening){
 leaveNear();close.clear();
 show.stop(fireworks,true);mix.reset();lastSteps=0;player.reset(cfg.scene);cfg.view=0;
 aboard=false;homeDock=0;sailTime=0;
 player.feet=spawnPoint();
 aim={.514f,.43f};paused=false;angleTime=0;orbitHeld=false;
 if(cfg.clock==2)timeOfDay=cfg.minute;
 g.load(cfg.scene);syncCamera(0);
 director=stage();
 if(opening){
    fireworks.design=0;fireworks.accent=0;show.welcome(fireworks,director,cfg.scene);
    if(cfg.sound)mix.queue({Sound::Burst,V{3,88,107},.49f,1.08f});
 }
 title();
}
void Game::changeScene(int id){
 if(id<0||id>=int(std::size(places)))return;
 bool placing=close.active;
 bool wasScheduled=show.scheduled;
 auto prev=show;
 bool wasOpening=show.opening;
 bool playing=show.running;
 g.load(id);qualityGrace();
 cfg.scene=id;reset(!placing&&(wasOpening||(!playing&&!wasScheduled)));
 if(placing)toggleNear();
 else if(wasScheduled){show=prev;show.score.scene=id;}
 else if(playing&&!wasOpening){auto chosen=prev.score;chosen.scene=id;show.start(fireworks,director,chosen);}
 ui.notify(wstring(places[id])+L"  ·  "+hhmm(cfg.minute));
}
void Game::changeView(int v){
 if(v)leaveNear();
 orbitHeld=false;cfg.view=clamp(v,0,3);
 angleTime=0;
 if(!v){player.yaw=0;if(!close.active)player.pitch=.139f;player.zoom=1;
    if(cfg.scene==parkScene){
       player.yaw=atan2f(-player.feet.x,132-player.feet.z);
       if(!close.active)player.pitch=gardens::frontAngle+.5f*smooth(27,114,player.feet.z);
    }
    if(cfg.scene==hetouScene){
       if(!close.active)player.pitch=.107f;
       if(aboard)player.yaw=hetou::tour(homeDock,sailTime,float(animateAt)).yaw;
    }
    player.arm=6.18f;}
 else {
    preset.preset(v);preset.aspect=cam.aspect;
    if(cfg.scene==hetouScene){
       if(v==1){preset.eye={0,1.63f,11.4f};preset.pitch=.115f;preset.zoom=.932f;}
       if(v==2){preset.eye={-15,55,-29};preset.pitch=-.226f;preset.yaw=.078f;preset.zoom=1.04f;}
    }
    if(cfg.scene==parkScene){
       if(v==1){preset.eye={0,1.86f,14.4f};preset.pitch=.197f;preset.zoom=.938f;}
       if(v==2){preset.eye={-35,45,-19};preset.pitch=.053f;preset.yaw=.187f;preset.zoom=.902f;}
    }
 }
 syncCamera(0);title();
}
void Game::recenter(){
 if(!cfg.view){
    changeView(0);
 }else changeView(cfg.view);
 ui.notify(close.active?L"水平方向已回正":L"镜头已回正",1.3f);
}
void Game::look(float dx,float dy){
 float k=.00264f*cfg.sensitivity/max(.66f,cam.zoom);
 if(cfg.invert)dy=-dy;
 if(cfg.view){
   if(cfg.view==3&&!orbitHeld){preset=cam;orbitHeld=true;title();ui.notify(L"自由镜头  ·  按 R 恢复自动运镜",1.9f);}
   preset.yaw=std::remainder(preset.yaw+dx*k,tau);
   preset.pitch=clamp(preset.pitch-dy*k,-1.31f,1.42f);
 }else player.look(dx*k,dy*k,close.active);
 syncCamera(0);
}
void Game::zoomBy(float ticks){
 auto& z=cfg.view?preset.zoom:player.zoom;
 z=clamp(z*powf(1.101f,ticks),.644f,cfg.view||!cfg.third?3.54f:3.04f);syncCamera(0);
}
void Game::syncCamera(float dt){
 float aspect=g.filmWidth?16.f/9:float(g.window.w)/max(1,g.window.h);
 if(cfg.view==0){
    if(aboard){
       Lens& lens=player.camera;
       lens.aspect=aspect;lens.zoom=player.zoom;lens.pitch=player.pitch;lens.yaw=player.yaw;
       player.arm=cfg.third?2.48f:0;
       lens.eye=player.feet+Y*1.64f;
       if(cfg.third){
          V offset=-lens.dir()*player.arm+lens.right()*.61f+Y*.39f;
          // Keep the borrowed camera on the open foredeck and below bridge arches.
          V forward=yawed(Z,player.facing);
          float aft=-dot(offset,forward);
          if(aft>1.29f)offset+=forward*(aft-1.29f);
          lens.eye+=offset;
          lens.eye.y=clamp(lens.eye.y,player.feet.y+.68f,4.25f);
          player.arm=len(lens.eye-(player.feet+Y*1.64f));
       }
    }else player.updateCamera(cfg,dt,aspect);
    cam=player.camera;
 }else{
    preset.aspect=aspect;cam=preset;
    if(cfg.view==3&&!orbitHeld){
       auto t=float(angleTime);
       cam.eye={sinf(t*.146f)*18,6.65f+4.33f*sinf(t*.21f),20-6*cosf(t*.114f)};
       cam.yaw=-sinf(t*.146f)*.071f;cam.pitch=.142f+.031f*cosf(t*.24f);
       if(cfg.scene==hetouScene){
          cam.eye={3.1f*sinf(.106f*t),22.3f+5.f*cosf(.13f*t),-16+195*(1-cosf(t*.035f))};
          cam.yaw=-.043f*sinf(t*.11f);cam.pitch=-.116f+.042f*cosf(.082f*t);cam.zoom=1.07f;
       }
       if(cfg.scene==parkScene){
          cam.eye={15.6f*sinf(.121f*t),8.4f-5.7f*cosf(t*.164f),20.3f-5.2f*cosf(.109f*t)};
          cam.yaw=atan2f(-cam.eye.x,142.f-cam.eye.z);
          cam.pitch=.191f+.026f*cosf(t*.157f);cam.zoom*=.919f;
       }
    }
 }
 zoomBlend=lerp(zoomBlend,focusZoom?1.f:0.f,1-expf(-dt*17.31f));
 cam.zoom*=1+.467f*zoomBlend;
 mix.listener=cam;
}
Lens Game::stage(bool manual)const{
 Lens target=cam;
 if(!manual){
    target.yaw=0;target.pitch=cfg.scene==parkScene?.214f:.145f;target.zoom=1;
    target.eye={0,3.34f,cfg.scene==hetouScene?max(.0f,cam.eye.z):0.f};
 }else{
    target.pitch=clamp(target.pitch,.073f,1.38f);
    if(cfg.scene!=hetouScene)target.yaw=clamp(target.yaw,-1.117f,1.117f);
    target.zoom=clamp(target.zoom,.917f,1.58f);
 }
 return target;
}
void Game::unpause(){paused=false;}
void Game::emit(float u,float v){
 if(close.active)return;
 if(elapsed-fired<.087&&!testing)return;
 fired=elapsed;
 unpause();if(show.running)show.stop(fireworks,show.opening);
 auto id=cfg.effect;
 fireworks.design=cfg.style;fireworks.accent=cfg.accent;
 fireworks.density=density;fireworks.wind=cfg.wind;fireworks.flash=cfg.flash;
 bool ground=items[id].group==3&&id!=E_wand||id==E_curtain;
 if(id!=E_wand&&cfg.scene!=hetouScene){
    if(fabsf(cam.yaw)>(ground?.716f:1.109f)||cam.pitch<-.64f||(ground&&cam.pitch>.321f)){
       recenter();ui.notify(L"已朝向水上燃放区",1.44f);
    }
 }
 auto angle=stage(true);
 if(id==E_wand)angle=cam;
 float y=clamp(v,.142f,.49f);
 for(int i=0;i<cfg.count;i++){
    float x=u;
    if(cfg.count>1)x=clamp(u+(i-(cfg.count-1)*.5f)*.167f,.08f,.92f);
    fireworks.launch(id,angle,x,id==E_wand?v:y,cfg.scale*(cfg.count>1?.758f:1),cfg.hue);
    if(id==E_wand||id==E_long||id==E_love||id==E_liuyang)break;
 }
 if(cfg.style==4&&id!=E_wand)ui.notify(wstring(items[id].name)+L"  ·  "+styleName(id,fireworks.lastStyle[id]),1.36f);
 if(id==E_wand){aim={u,v};ui.notify(cfg.third&&cfg.view==0?L"仙女棒已点亮  ·  按 V 切到第一人称画光轨":L"移动鼠标画出光轨");}
}
void Game::play(bool now){
 if(cfg.program==4&&cfg.list.empty()){ui.open(Page::Show);ui.notify(L"先在烟花库加入一款烟花");return;}
 int id=now?0:cfg.delay;
 if(fabsf(cam.yaw)>.57f||fabsf(cam.pitch-.136f)>.335f)recenter();
 double due=id==0?0:id==1?wallTime()+3:id==2?wallTime()+10:nextEvent(cfg.alarm,id==4);
 director=stage();
 mix.reset();paused=false;
 show.start(fireworks,director,cfg,due,id==4);
 ui.open(Page::None);
 ui.notify(id?L"节目已预约  ·  请保持游戏打开":wstring(L"正在上演  ·  ")+modes[cfg.program]);
}
void Game::stop(bool clear){
 show.stop(fireworks,clear);if(clear){mix.reset();close.clear();}
 if(clear){ui.notify(L"已清空烟花",1.2f);paused=false;}
 else ui.notify(L"已停止节目",1.2f);
}
void Game::toggleAudio(){
 cfg.sound=!cfg.sound;mix.enabled=cfg.sound;
 if(!cfg.sound){mix.reset();speaker.halt();}
 ui.notify(cfg.sound?L"已开启声音":L"已静音",1.21f);
}
#include "recording.inl"
void Game::step(float dt,double wall){
 actual=wall;
 elapsed+=dt;
 tickMovie(dt);
 if(exporting())dt=1.f/30;
 updatePointer();
 bool user=ui.page==Page::None&&!editing();
 if(!paused){
    if(cfg.clock==1)cfg.minute=int(localSeconds()/60);
    if(cfg.clock==2){timeOfDay=fmod(timeOfDay+dt*6,1440.);cfg.minute=int(timeOfDay);}
 }
 if(user){
    float turn=(key[VK_RIGHT]-key[VK_LEFT])*dt*573;
    // Only the vertical mouse axis can raise a hand-lighting view.
    float tilt=close.active?0.f:(key[VK_DOWN]-key[VK_UP])*dt*426;
    if(turn||tilt)look(turn,tilt);
    if(key['Z']||key['X'])zoomBy((key['Z']-key['X'])*dt*6.1f);
 }
 float forward=user?float(key['W']-key['S']):0;
 float strafe=user?float(key['D']-key['A']):0;
 if((forward||strafe)&&cfg.view>0)changeView(0);
 float sim=paused?0:dt*cfg.speed;
 angleTime+=sim;
 int previousLandings=player.landings;
 if(aboard){
    sailTime+=sim;
    auto boat=hetou::tour(homeDock,sailTime,float(animateAt+sim));
    player.feet=boat.p+yawed(Z,boat.yaw)*2.74f;player.facing=boat.yaw;
    player.clock+=sim;
 }else player.move(cfg,paused?0:dt,forward,strafe,user&&key[VK_SHIFT]);
 syncCamera(dt);
 if(lastSteps!=player.steps||previousLandings!=player.landings){
    lastSteps=player.steps;
    auto kind=(cfg.scene==0||cfg.scene==4||cfg.scene>=parkScene)?Sound::Foot:cfg.scene==2&&player.feet.z<-.83f?Sound::Snow:Sound::Wood;
    bool landed=previousLandings!=player.landings;
    mix.queue({kind,player.feet,landed?.557f:.23f+.13f*player.run,landed?.816f:1.03f});
    if(landed)mix.queue({Sound::Rustle,player.feet+Y,.39f,.86f});
 }
 fireworks.density=density;fireworks.wind=cfg.wind;fireworks.flash=cfg.flash;
 mix.enabled=cfg.sound;mix.ambience=cfg.ambient;mix.scene=cfg.scene;
 if(show.scheduled&&wall>=show.due){
    unpause();if(fabsf(cam.yaw)>.53f)recenter();
    ui.notify(show.midnight?L"新年快乐":L"预约节目开始");
 }
 if(!paused&&show.step(fireworks,director,sim,wall))ui.notify(L"演出结束",2.6f);
 animateAt+=sim;
 if(close.active||close.any())ignitionStep(sim,user&&!paused);
 frame.clear();
 if(cfg.scene==parkScene&&show.running&&show.score.program==parkShow)
    frame.parkBeat=float(parkDuration+fireworks.now-show.deadline);
 frame.decorate(g.scene,cfg,cam,float(animateAt));
 if(cfg.scene==hetouScene)hetou::animate(frame,cfg,cam,float(animateAt),aboard?homeDock:-1,sailTime);
 bool wand=fireworks.wandUntil>fireworks.now;
 if(cfg.scene==hetouScene&&cfg.view)player.camera=cam;
 player.pose(frame,cfg,wand,&close);
 if(cfg.scene==hetouScene&&cfg.view)frame.center={cam.eye.x,1.62f,cam.eye.z};
 if(wand){
    if(cfg.third&&!cfg.view&&player.arm>.67f){
      V dir=norm(yawed(V{.66f,.93f+.342f*sinf(player.clock*3.5f),.526f},player.facing));
      float remain=sat(float(fireworks.wandUntil-fireworks.now)*.1f);
      fireworks.wandAt(player.hand,player.hand+dir*(.254f+.325f*remain));
      frame.actors.pole(player.hand+dir*.578f,player.hand+dir*.249f,.0016f,parcelArt::black,9);
    }else if(!cfg.view)holdSparkler(frame,fireworks,cam,aim,player);
    else fireworks.aimWand(cam,aim.x,aim.y);
    fireworks.scatterWand(fireworks.now);
 }
 if(close.active||close.any())drawIgnition();
 fireworks.render(frame,cfg,cam);
 player.castBody(frame,cfg,close.lean);
}
void Game::requestPhoto(){if(snapshot<6)++snapshot;else ui.notify(L"正在连续拍照，请稍候");}
void Game::draw(bool displayUI,bool submit){
 if(g.moviePending&&cfg.quality!=g.quality)flushMovie(true);
 g.draw(cfg,cam,frame,float(animateAt));
 if(displayUI||submit)g.blit();
 if(displayUI)ui.paint(*this);
 if(snapshot){
    qualityGrace();
    try{
      lastPhoto=uniqueCapture(L".png");
      g.save(lastPhoto);
      ui.notify(fmt(L"原图已保存  ·  %d × %d  ·  图片 / 花火人间",g.hdr.w,g.hdr.h),3.35f);
      logLine(L"照片已写入 "+lastPhoto.wstring());captureCount++;
    }catch(const std::exception& e){
       if(g.device&&FAILED(g.device->GetDeviceRemovedReason()))throw;
       logLine(widen(e.what()));ui.notify(L"照片未写入，请检查图片目录是否可用。");
    }
    --snapshot;
 }
 if(submit)g.flip(cfg.sync&&!exporting());
}
void Game::frameTick(double dt,double wall){
 if(recoveryPending)throw std::runtime_error("Scene resource creation failed");
 // Export advances only after a slot is available. Return to the message
 // pump every few milliseconds so F9, resize and close remain responsive.
 if(exporting()&&!film.waitForSpace(g.moviePending,4))return;
 adjustQuality(dt);
 if(resizeW&&resizeH){
    g.resizeWindow(resizeW,resizeH);resizeW=resizeH=0;
 }
 step(float(min(dt,.098)),wall);
 draw(true,true);recordSound(exporting()?1./30:min(.15,dt));
 frameNumber++;reported++;
 sinceReport+=float(dt);
 if(sinceReport>=.65f){fps=reported/sinceReport;reported=0;sinceReport=0;}
}
namespace{
LRESULT CALLBACK nativeProc(HWND w,UINT msg,WPARAM wp,LPARAM lp){
 auto app=(Game*)GetWindowLongPtrW(w,GWLP_USERDATA);
 if(!app||!app->ready)return DefWindowProcW(w,msg,wp,lp);
 try{return app->message(msg,wp,lp);}catch(const std::exception& ex){
   if(dynamic_cast<const NativeError*>(&ex))app->recoveryPending=true;
   logLine(L"输入异常 "+widen(ex.what()));app->ui.notify(L"操作未完成，请稍后重试。");return 0;
 }
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int nShow){
 const double boot=seconds();
 int argc=0;
 LPWSTR* argv=CommandLineToArgvW(GetCommandLineW(),&argc);
 wstring mode=argc>1?argv[1]:L"";
 bool verify=mode==L"--hetou-film"||mode==L"--show-check"||mode==L"--hetou-route"||mode==L"--bridge-4k"||mode==L"--bridge"||mode==L"--hetou"||mode==L"--hetou-4k"||mode==L"--escape"||mode==L"--overhead-reel"||mode==L"--overhead-4k"||mode==L"--overhead"||mode==L"--park-walk"||mode==L"--park"||mode==L"--park-show"||mode==L"--record-gala"||mode==L"--record-live"||mode==L"--resilience"||mode==L"--record-test"||mode==L"--record-4k"||mode==L"--walkthrough"||mode==L"--tree"||mode==L"--tree-frames"||mode==L"--controls"||mode==L"--near-test"||mode==L"--hands"||mode==L"--ignite"||mode==L"--verify"||mode==L"--replay"||mode==L"--benchmark"||mode==L"--liuyang"||mode==L"--anthology"||mode==L"--vows"||mode==L"--frames"||mode==L"--silver-frames"||mode==L"--places"||mode==L"--gala"||mode==L"--gala-frames"||mode==L"--styles"||mode==L"--samples"||mode==L"--probe"||mode==L"--warp-probe";
 fs::path root;
 if(verify){
    root=argc>2?fs::absolute(argv[2]):fs::temp_directory_path()/L"HuahuoBench";
    customRoot=root;
 }else if(nShow==SW_HIDE){
    customRoot=fs::temp_directory_path()/fmt(L"Huahuo-hidden-%lu",GetCurrentProcessId());
 }
 LocalFree(argv);
 int result=0;
 HRESULT apartment=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
 try{
    OK(apartment);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    WNDCLASSEXW cls{sizeof(cls)};
    cls.hInstance=instance;cls.lpfnWndProc=nativeProc;cls.hCursor=LoadCursor(nullptr,IDC_ARROW);
    cls.hIcon=LoadIconW(instance,MAKEINTRESOURCEW(101));cls.hIconSm=cls.hIcon;
    cls.lpszClassName=L"HuahuoPeopleDesktop2";cls.style=CS_HREDRAW|CS_VREDRAW|CS_OWNDC;
    if(!RegisterClassExW(&cls))throw std::runtime_error("Unable to register the native window");
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    auto style=DWORD(verify?WS_POPUP:WS_OVERLAPPEDWINDOW);
    int width=verify?1920:min(1760,int(min(float(work.right-work.left)*.912f,float(work.bottom-work.top-60)*16.f/9)*.991f)/16*16),height=width*9/16;
    RECT rc{0,0,width,height};AdjustWindowRectEx(&rc,style,FALSE,0);
    width=rc.right-rc.left;height=rc.bottom-rc.top;
    int x=(work.right+work.left-width)/2,y=(work.top+work.bottom-height)/2;
    auto window=CreateWindowExW(0,cls.lpszClassName,L"花火人间  ·  正在点亮夜空…",style,x,y,width,height,nullptr,nullptr,instance,nullptr);
    if(!window)throw std::runtime_error("CreateWindowExW");
    auto app=std::make_unique<Game>();
    SetWindowLongPtrW(window,GWLP_USERDATA,(LONG_PTR)app.get());
    app->init(window,verify,mode==L"--warp-probe");
    double created=seconds();
    app->step(.0001f,wallTime());
    if(verify)app->draw(true,false);
    else app->guardedFrame([&]{app->draw(true,false);});
    logLine(fmt(L"进程 %lu  初始化 %.1f ms  首帧提交 %.1f ms",GetCurrentProcessId(),1000*(created-boot),1000*(seconds()-boot)));
    if(verify)result=verifyGame(*app,mode,root);
    else{
       if(nShow!=SW_HIDE){ShowWindow(window,nShow);UpdateWindow(window);}
       app->guardedFrame([&]{app->g.flip(false);});
       logLine(fmt(L"进程 %lu  首帧已呈现 %.1f ms",GetCurrentProcessId(),1000*(seconds()-boot)));
       MSG event{};
       double previous=seconds();bool quitting=false;
       while(!quitting&&!app->closing){
          while(PeekMessageW(&event,nullptr,0,0,PM_REMOVE)){
             if(event.message==WM_QUIT){quitting=true;break;}
             TranslateMessage(&event);DispatchMessageW(&event);
          }
          if(quitting||app->closing)break;
          double now=seconds();
          if(app->minimized||nShow==SW_HIDE){
             if(app->show.scheduled&&wallTime()>=app->show.due&&!app->paused)app->step(.001f,wallTime());
             MsgWaitForMultipleObjects(0,nullptr,FALSE,95,QS_ALLINPUT);previous=now;
             continue;
          }
          if(!app->active&&now-previous<.059&&!app->film.alive){
             MsgWaitForMultipleObjects(0,nullptr,FALSE,17,QS_ALLINPUT);continue;
          }
          int restored=app->recoveries;
          app->guardedFrame([&]{app->frameTick(now-previous,wallTime());});
          previous=restored==app->recoveries?now:seconds();
       }
    }
    app->shutdown();
    SetWindowLongPtrW(window,GWLP_USERDATA,0);app.reset();DestroyWindow(window);
 }catch(const std::exception& ex){
    auto msg=L"游戏遇到问题，请检查显卡驱动和可用内存。\n\n"+widen(ex.what())+L"\n\n日志位于  "+(settingsPath()/L"运行记录.log").wstring();
    logLine(msg);result=4;
    if(!verify&&nShow!=SW_HIDE)MessageBoxW(nullptr,msg.c_str(),L"花火人间",MB_OK|MB_ICONERROR);
 }
 if(SUCCEEDED(apartment))CoUninitialize();
 return result;
}
