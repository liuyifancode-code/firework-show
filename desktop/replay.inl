// Deterministic capture at 30 Hz with the actual game simulation, camera rig, HDR passes and stereo mixer.
// Export and contact frames use an isolated output directory. The system clock and player preferences are untouched.
namespace{
void Audit::video(int reel,bool stills){
 constexpr int fps=30;
 constexpr int spans[]={53,21,118,127,64,46,22};
 const wchar_t* names[]={L"花火人间 · 实机漫游",L"浏阳 · 火树银花",L"此生不换",L"流光集锦",L"浏阳盛典",L"亲手点燃与漫步",L"浏阳 · 银花原景"};
 auto& s=app.cfg;auto& hero=app.player;auto& w=app.fireworks;
 auto clip=[&](int scene,int time,bool opening=false){
    std::fill(std::begin(app.key),std::end(app.key),false);
    s={};s.scene=scene;s.quality=2;s.sync=false;
    app.setTime(time);
    app.reset(opening);
 };
 auto follow=[&](float yaw,float pitch,float zoom){
    hero.yaw=yaw;hero.pitch=pitch;hero.zoom=zoom;app.syncCamera(0);
 };
 auto launch=[&](int id,float x=.5f,float y=.314f,float k=1,int hue=0,int design=0,int other=0){
    w.design=design;w.accent=other;
    w.launch(id,app.stage(),x,y,k,hue);
 };
 w.rng.seed=23012027;
 app.elapsed=app.animateAt=0;
 app.ui.open(Page::None);app.ui.hidden=true;app.density=1;
 if(reel==5){
    app.g.resizeWindow(2560,1440);
    clip(4,1274);
    s.effect=E_liuyang;s.style=3;
    press('N');
 }else if(reel==1||reel==6){
    clip(4,1305);app.changeView(1);
    app.preset.pitch=.182f;app.preset.zoom=1.09f;app.syncCamera(0);
    s.effect=E_liuyang;s.style=reel==6?0:3;
 }else if(reel>=2){
    clip(reel==4?4:reel==2?1:0,1245);app.changeView(1);
    s.program=reel==4?7:reel==2?5:6;s.delay=0;s.duration=0;app.play(true);
 }else{
    clip(0,1260,true);
 }
 app.g.dimension(2560,2);
 auto path=folder/(wstring(names[reel])+L" · 2K.mp4");
 Film mv;
 if(!stills)mv.start(path,2560,1440,0);
 vector<int16_t> track;
 int end=spans[reel]*fps;
 double wall=wallTime();
 double started=seconds();
 for(int i=0;i<end;i++){
    float t=float(i)/fps;
    auto at=[&](float a){return i==int(a*fps+.5f);};
    auto ramp=[&](float a,float b){return smooth(a,b,t);};
    if(reel==5){
       auto holdLeft=[&](float a,float b){
          if(at(a))primary(true);
          if(at(b))primary(false);
       };
       if(t<26){
          if(at(.36f))interact();
          holdLeft(1.24f,2.47f);
          app.key['S']=app.key[VK_SHIFT]=t>=3.65f&&t<5.386f;
          // In this capture the shell is directly over the placed box.
          // Pan with relative mouse deltas after stepping back from it.
          if(t>=3.65f)mousePitch(app,lerp(-.718f,-.127f,ramp(3.65f,4.96f))+
               1.45f*ramp(5.11f,6.17f)+.04f*sinf(t)*ramp(6.18f,7.f));
       }else if(t<36){
          if(at(26)){
             clip(1,1241);s.effect=E_fountain;s.style=1;s.hue=1;s.accent=7;press('N');
          }
          if(at(26.43f))interact();
          holdLeft(27.35f,28.56f);
          app.key['S']=app.key[VK_SHIFT]=t>32.41f&&t<33.46f;
          if(at(33.71f))press('V');
          if(t>33.86f)follow(.124f*ramp(33.86f,35.9f),.119f+.037f*ramp(33.86f,35.9f),1.05f);
          if(at(35.5f))checkThat(!app.paused,"Recording continues beside the fountain");
       }else{
          if(at(36)){
             clip(4,1233);s.effect=E_cracker;s.style=0;press('N');
          }
          if(at(36.48f))interact();
          holdLeft(37.28f,38.49f);
          app.key['W']=t>41.43f&&t<42.65f;
          if(at(44.73f)){
             checkThat(!app.paused&&app.close.any(),"Uninterrupted cracker chain");
             press('O');redraw();click(Act::Unstuck);
             checkThat(!app.paused&&app.close.any()&&len(app.player.feet-app.spawnPoint())<.02f,"Return without clearing the film or burning props");
          }
       }
       app.ui.hidden=t<26;
       app.ui.toastUntil=0;
    }else if(reel==6){
       if(at(.40f))app.emit();
       app.preset.zoom=1.124f+.044f*ramp(2,8)-.144f*ramp(11.5f,15.61f);
       app.preset.pitch=.214f+.008f*ramp(1,6)+.015f*ramp(13,15.63f);
    }else if(reel==1){
       if(at(.40f))app.emit();
       app.preset.zoom=1.065f+.027f*ramp(1,9)-.111f*ramp(11,17);
       app.preset.pitch=.182f+.023f*ramp(2,8)+.018f*ramp(12,16);
    }else if(reel>=2){
       float phase=t*.087f;
       app.preset.eye.x=9.5f*sinf(phase);app.preset.eye.z=17.f+3.314f*sinf(phase*.67f);
       app.preset.yaw=-.041f*sinf(phase);
       app.preset.pitch=.193f+.014f*sinf(phase*.825f);
       app.preset.zoom=.956f+.014f*cosf(phase*.741f);
       if(reel==4){
          app.preset.pitch=.207f+.027f*ramp(10,17)-.023f*ramp(22,25)+.022f*ramp(45,54);
          app.preset.zoom=.953f-.042f*ramp(3,8)+.052f*ramp(10,16)-.036f*ramp(16,20)+.048f*ramp(23,27)-.052f*ramp(31,35)+.028f*ramp(41,48)-.054f*ramp(51,57);
       }
    }else if(t<6){
       app.key['W']=t>.491f&&t<2.608f;
       if(at(1.414f))press(VK_SPACE);
       app.key[VK_SHIFT]=t>1.59f&&t<2.273f;
       float pan=.16f*ramp(.36f,2.57f)-.22f*ramp(2.57f,5.94f);
       follow(pan,.139f-.075f*ramp(.7f,2.1f)+.108f*ramp(2.2f,5.12f),1+.137f*ramp(1.7f,5.73f));
    }else if(t<12.5f){
       if(at(6)){
          clip(1,1101);s.effect=E_wand;
          follow(2.79f,-.041f,1.26f);app.emit();
          // The first reveal comes as the lens returns around the character.
       }
       follow(2.79f*(1-ramp(6.62f,11.61f)),-.041f+.178f*ramp(7.51f,11.81f),1.28f-.31f*ramp(6.6f,11.8f));
       if(at(9.34f))press('V'); // First-person sparkler, with the city still visible behind the glove.
       if(at(8.61f))launch(E_milan,.314f,.351f,.618f);
       if(at(9.172f))launch(E_heart,.541f,.293f,.83f);
    }else if(t<18.5f){
       if(at(12.5f)){clip(1,1339);s.third=false;launch(E_peacock,.5f,.31f,.88f,0,1);launch(E_thousand,.49f,.291f,.864f,0,3);}
       app.key['W']=t<14.61f;
       follow(-.146f+.233f*ramp(12.51f,17.39f),.067f+.097f*ramp(12.51f,15.2f),1);
       if(at(14.313f))launch(E_willow,.58f,.331f,.93f,7,2,3);
    }else if(t<25.5f){
       if(at(18.5f)){clip(2,1393);launch(E_medusa,.501f,.299f,.91f,0,1);}
       app.key['W']=t<20.48f;
       follow(-.108f+.22f*ramp(18.5f,25.4f),.093f+.109f*ramp(19.1f,24),1);
       if(at(20.2f))launch(E_jelly5,.502f,.271f,1);
       if(at(22.94f))launch(E_meteor,.5f,.338f,1);
    }else if(t<31.5f){
       if(at(25.5f)){clip(3,1096);app.changeView(1);launch(E_cloud,.5f,.341f,1.08f);}
       app.preset.yaw=.094f-.19f*ramp(25.5f,31.58f);
       app.preset.pitch=.091f+.099f*ramp(25.5f,30.98f);
    }else if(t<40.5f){
       if(at(31.5f)){clip(4,1317);app.changeView(1);s.effect=E_liuyang;s.style=3;app.emit();}
       app.preset.zoom=1.12f-.156f*ramp(31.65f,40.47f);
       app.preset.pitch=.172f;
    }else if(t<47.5f){
       if(at(40.5f)){clip(3,1203);s.third=false;launch(E_wing);launch(E_titan,.501f,.28f,1);}
       app.key['W']=t<42.8f;
       follow(.112f-.19f*ramp(40.5f,46.7f),.04f+.122f*ramp(40.5f,45.98f),1);
       if(at(43.27f))launch(E_butterfly,.53f,.298f,.826f,0,3);
    }else{
       if(at(47.5f)){
          clip(1,1251);w.greet(L"新年快乐",app.stage(),1);
          launch(E_fan,.5f,.372f,.82f);
          launch(E_chrys,.223f,.379f,.526f,2);launch(E_chrys,.777f,.379f,.526f,2);
       }
       follow(.054f-.082f*ramp(47.5f,53),.13f+.032f*ramp(47.8f,52.71f),.99f+.21f*ramp(48.6f,52.8f));
    }
    app.step(1.f/fps,wall+i/double(fps));
    app.mix.mix(track,Mixer::rate/fps,s.volume,app.paused);
    bool hud=reel==5&&!app.ui.hidden;
    if(stills){
       if(i%fps==fps/2||i==0){
          app.draw(hud,false);capture(L"at"+to_wstring(i/fps)+(i?L"":L"-start"),hud);
       }
    }else{
       if(!mv.waitForSpace(0)||!mv.needsFrame(i/double(fps),0))break;
       app.draw(hud,false);
       mv.pendingAudio.insert(mv.pendingAudio.end(),track.begin(),track.end());
       mv.submit(app.g.pixels(hud),i/double(fps));
    }
    if(i%(fps*5)==0){
       report<<"Rendered "<<i<<"/"<<end<<"  time "<<seconds()-started<<" s\n";report.flush();
    }
 }
 if(stills){checkThat(true,"Scene inspection: "+utf8(names[reel]));return;}
 mv.finish(true);
 report<<utf8(path.wstring())<<"  encoded "<<mv.queued<<"  "<<mv.error<<"\n";
 checkThat(!mv.failed&&mv.queued==end&&mv.dropped==0&&fs::exists(path)&&fs::file_size(path)>1000000,"Native 2560x1440 H.264 + AAC: "+utf8(names[reel]));
}
}
