namespace{
void Painter::top(){
 if(!ui.recordedLayer)gradient({0,0,w,151},0x050918,0x050918,.67f,0);
 auto mark=ui.recordedLayer?g.filmLogo.Get():g.logo.Get();
 Box logo{36,30,172,43};auto dims=mark->GetSize();logo.h=logo.w*dims.height/dims.width;
 auto go=hit(logo,Act::Open,int(Page::Help),L"操作指南  F1");
 image(mark,logo,{0,0,dims.width,dims.height},go?1:.969f);
 auto x=logo.x+logo.w+4;
 rect({x,33,20,34},0xc0362c,.917f,3.2f);outline({x+2,35,16,30},0xffd1a8,.63f,1.7f,.64f);
 center(L"新",{x,34,20,15},11.72f,cream,true);center(L"春",{x,48,20,15},11.72f,cream,true);
 if(ui.performance){
    label(fmt(L"%d × %d   ·   %.0f FPS   ·   %.1f k",g.hdr.w,g.hdr.h,game.fps,game.frame.sparks.size()/1000.),{39,85,325,24},14.6f,cream,0,true,.94f,true);
 }
// Recording controls are composited last and excluded from the saved movie.
 float width=288;
 float start=w-35-width;
 Box toolbar{start,25,width,52};
 rect(toolbar,0x080e20,.572f,26);
 outline(toolbar,white,.154f,26);
 float top=51;
 circleBtn(start+29,top,43,s.sound?SoundOn:SoundOff,Act::Sound,s.sound?L"静音  M":L"开启声音  M");
 circleBtn(start+75,top,43,Camera,Act::Shot,L"保存原图  F12");
 circleBtn(start+121,top,43,game.capturing()&&!ui.recordedLayer?RecordStop:Record,Act::Open,L"录制模式  F8",int(Page::Recording),game.capturing()&&!ui.recordedLayer);
 circleBtn(start+167,top,43,game.fullscreen?ExitFull:Expand,Act::Full,L"切换全屏  F11");
 circleBtn(start+213,top,43,SettingsCog,Act::Open,L"游戏设置与脱离卡死  O",int(Page::Settings));
 circleBtn(start+259,top,43,Question,Act::Open,L"操作指南  F1",int(Page::Help));
 Box meta{start-250,25,233,52};
 bool hot=hit(meta,Act::Open,int(Page::Scene),L"选择场景和时间  T");
 rect(meta,hot?glass:0x080e20,hot?.89f:.57f,26);outline(meta,hot?gold:white,hot?.631f:.154f,26);
 icon(Pin,meta.x+25,top,19.7f,gold);label(places[s.scene],{meta.x+42,meta.y,97,52},16.7f,cream,0,true);
 line(meta.x+140,39,meta.x+140,63,cream,1,.22f);
 label(hhmm(s.minute),{meta.x+157,meta.y-.6f,58,52},17.4f,white,0,true,1,true);
 icon(Down,meta.x+212,top,15.1f,soft);
 if(game.show.running||game.show.scheduled||game.paused){
    const auto& play=game.show;
    double left=play.scheduled?play.due-game.actual:play.deadline-game.fireworks.now;
    int span=max(0,int(ceil(left)));
    wstring state=game.paused?L"暂停":play.scheduled?L"已预约":play.opening?L"自由演出":modes[play.score.program];
    if(!game.paused&&span>0){
       if(span>=86400)state+=fmt(L"   %d 天 %02d 小时",span/86400,span/3600%24);
       else if(span>=3600)state+=fmt(L"   %02d:%02d:%02d",span/3600,span/60%60,span%60);
       else state+=fmt(L"   %02d:%02d",span/60,span%60);
    }
    float spanW=game.paused?126:span>0?241:156;
    float y=ui.performance?116.f:92.f;
    Box score{36,y,spanW,36};
    bool hover=hit(score,game.paused?Act::Pause:Act::Open,int(Page::Show),game.paused?L"继续  P":L"编排演出  G");
    rect(score,night,hover?.82f:.566f,18);outline(score,gold,.237f,18);
    if(game.paused)icon(Pause,score.x+20,score.cy(),17,gold);
    else if(play.scheduled)icon(Clock,score.x+20,score.cy(),17,gold);
    else for(int j=0;j<4;j++){
       float len=4.63f+8.6f*(.5f+.5f*sinf(t*5.12f+float(j)*2.19f));rect({score.x+14+3.96f*j,score.cy()-len/2,2.04f,len},gold,.991f,1);
    }
    label(state,{score.x+36,score.y,score.w-62,score.h},14.67f,gold,0,true);
    if(!game.paused)circleBtn(score.x+score.w-19,score.cy(),29,Close,Act::Stop,L"停止节目  Enter");
    if(play.scheduled&&span>0&&span<=10){
       float pulse=1-sat(float(span-left));
       glow(w*.5f,h*.384f,142,amber,.239f*pulse);
       center(to_wstring(span),{w*.5f-116,h*.384f-95,232,190},105+9*pulse,cream,true);
    }
 }
}
void Painter::footer(){
 float y=h-61;
 gradient({0,h-181,w,181},0x060b18,0x030817,0,.915f);
 if(!ui.recordedLayer&&!game.close.active&&s.tips&&game.elapsed<18){
    auto tip=game.cfg.view?L"移动鼠标环顾     滚轮变焦     WASD 回到步道":L"WASD 移动    Shift 奔跑    空格跳跃    左键燃放    N 亲手点燃    Esc 释放鼠标";
    if(game.aboard)tip=L"鼠标环顾    左键燃放    L 导览    U 就近上岸";
    auto a=smooth(18.f,15.f,float(game.elapsed));
    center(tip,{w*.5f-345,h-151,690,27},14.6f,white,false,.904f*a);
 }
 Box hero{35,y-42,335,84};
 rect(hero,0x080e20,.678f,18);outline(hero,cream,.187f,18);
 auto hover=hit(hero,Act::Open,int(Page::Effect),L"花式、双色搭配与大小  K");
 tile(s.effect,{hero.x+10,y-32,64,64},12);
 outline({hero.x+9.8f,y-32.3f,64.6f,64.6f},gold,.743f,12);
 label(fmt(L"%s  ·  %s",types[items[s.effect].group],styleName(s.effect,s.style)),{hero.x+89,y-32,159,25},13,hover?gold:soft,0,true);
 label(items[s.effect].name,{hero.x+89,y-9,185,37},wcslen(items[s.effect].name)>6?19.4f:22,cream,0,true);
 circleBtn(hero.x+272,y,37,Back,Act::Prev,L"上一款  Q");
 circleBtn(hero.x+311,y,37,Chevron,Act::Next,L"下一款  E");
 float area=495;
 Box menu{w*.5f-area*.5f,y-32,area,64};rect(menu,0x0a1020,.75f,20);outline(menu,cream,.186f,20);
 const wchar_t* nav[]={L"烟花库",L"场景",L"节目",L"视角"};
 const wchar_t* tips[]={L"选择烟花  B",L"场景和时间  T",L"定时与编排  G",L"视角与移动  C"};
 Page pages[]={Page::Library,Page::Scene,Page::Show,Page::View};
 Symbol symbols[]={Four,Compass,Sequencer,Eye};
 for(int i=0;i<4;i++){
    Box b{menu.x+7+(area-14)*i/4,menu.y+6,(area-14)*.25f,52};
    bool hot=hit(b,Act::Open,int(pages[i]),tips[i]);
    if(hot)rect(b,cream,.127f,14);
    if(i)line(b.x-1,b.y+14,b.x-1,b.y+38,soft,1,.198f);
    float x=b.cx()-(i?32:41);icon(symbols[i],x+8,y,22.3f,gold);
    label(nav[i],{x+30,y-17,71,34},17.88f,hot?gold:cream,0,true);
 }
 Box quick{w-362,y-29,156,58};
 rect(quick,0x080e1e,.72f,29);outline(quick,cream,.161f,29);
 circleBtn(quick.x+30,y,44,Trash,Act::Clear,L"清空烟花  Del");
 circleBtn(quick.x+78,y,44,game.paused?Play:Pause,Act::Pause,game.paused?L"继续  P":L"暂停  P");
 circleBtn(quick.x+126,y,44,game.show.running||game.show.scheduled?Stop:Play,Act::Auto,game.show.running||game.show.scheduled?L"停止节目  Enter":L"开始节目  Enter",0,game.show.running);
 Box toggle{w-197,y-88,162,39};
 bool close=game.close.active;
 bool over=hit(toggle,Act::Near,0,close?L"退出亲手点燃  N":L"把烟花放到脚边点燃  N");
 rect(toggle,close?0x442420:0x080e20,over?.94f:.81f,20);outline(toggle,gold,close||over?.898f:.442f,20,1.2f);
 center(close?L"返回远景   N":L"亲手点燃   N",toggle,15.3f,gold,true);
 Box fire{w-186,y-35,151,70};
 bool ready=hit(fire,Act::Fire,0,close?(game.close.nearest?L"按住左键点火":L"左键放置"):L"左键燃放当前烟花");
 glow(fire.cx(),y,117,0xf09046,ready?.278f:.15f);
 gradient(fire,ready?0xffefcd:0xffe4b8,ready?0xffce83:0xe9ad63,1,1,false,35);
 outline(fire.inset(4.2f),0x774a25,.427f,32,1.07f);
 outline(fire,cream,.715f,35);
 icon(Burst,fire.x+38,y,30,ink);
 if(close&&game.close.nearest)label(L"按住点火",{fire.x+58,y-19,86,38},18.67f,ink,0,true);
 else label(close?(game.player.pitch>=-.311f?L"低 头":L"放 下"):L"燃 放",{fire.x+65,y-19,76,38},22,ink,0,true);
}
void Painter::draw(){
 auto& local=game.close;
 if(ui.page==Page::None&&!ui.hidden){
    top();if(!local.held)footer();
    if(s.scene==hetouScene&&!local.held){
       float cy=ui.performance?121.f:94.f;
       if(game.show.running||game.show.scheduled||game.paused)cy+=46;
       Box nav{36,cy,163,40};
       bool hover=hit(nav,Act::Open,int(Page::Guide),L"河头老街 · 导览与乘船");
       rect(nav,night,hover?.92f:.72f,20);outline(nav,gold,hover?.89f:.47f,20);
       icon(Compass,nav.x+22,nav.cy(),21,gold);
       label(L"场内导览    L",{nav.x+41,nav.y,121,40},15.5f,gold,0,true);
       if(game.aboard||(!local.active&&game.atDock()>=0)){
          Box boat{36,cy+50,game.aboard?222.f:196.f,40};
          bool over=hit(boat,Act::Board);
          rect(boat,0x0a2431,.92f,20);outline(boat,0x8cdfd3,over?.95f:.58f,20);
          center(game.aboard?L"游船观景  ·  U 就近上岸":L"左键或 U 乘画舫",boat,15.3f,0xb3f2ea,true);
       }
    }
    if(local.active){
       auto nearest=local.find(local.nearest);
       float left=10000;Parcel* lit=nullptr;
       for(auto& b:local.boxes)if(b.lit()&&!b.fired()){
          float sec=b.fuseTime-float(game.fireworks.now-b.ignited);
          if(sec<left){left=sec;lit=&b;}
       }
       auto* recent=local.find(local.lastLit);
       bool rising=recent&&recent->fired()&&recent->aerial()&&
          game.fireworks.now-recent->started<min(5.f,items[recent->id].seconds);
       wstring msg;
       if(local.held)msg=L"正在点火    ·    按住左键不松开";
       else if(lit)msg=fmt(L"%s   ·   %.1f 秒    %s",items[lit->id].name,max(.0f,left),lit->wand()?L"即将点亮":
          lit->aerial()?L"后退，鼠标抬头":L"即将绽放");
       else if(game.player.airborne)msg=L"落地后可以放置或点火";
       else if(nearest)msg=wstring(items[nearest->id].name)+L"    ·    按住左键点火    Y 收回";
       else if(rising&&game.player.pitch<.95f&&(!local.valid||game.fireworks.now-recent->started<1.7f))msg=game.cfg.invert?
          L"已升空    ·    鼠标向下移动抬头看":L"已升空    ·    鼠标向上移动抬头看";
       else if(game.player.pitch>=-.311f)msg=L"移动鼠标转向    ·    左键看向地面";
       else if(local.covered)msg=L"上方有遮挡    ·    换到露天处或选择地面烟花";
       else if(local.valid)msg=L"移动选择落点    ·    左键放下    B 选烟花";
       else msg=L"换一块平坦空地    ·    靠近未点燃的烟花可收回";
       float mw=clamp(53.f+msg.size()*16.17f,302.f,587.f);
       Box lineBox{w*.5f-mw*.5f,h-166,mw,47};
       rect(lineBox,night,.809f,24);outline(lineBox,lit?red:gold,lit?.89f:.513f,24);
       center(msg,lineBox,15.62f,lit?0xffbd83:cream,true);
       if(local.held){
          float progress=local.progress;
          float cx=w*.5f,cy=h*.5f;
          disk(cx,cy,24,night,.69f);disk(cx,cy,22,soft,.51f,2.3f);
          arc(cx,cy,22,-pi*.5f,-pi*.5f+max(.01f,progress*tau),gold,1,3.05f);
          center(fmt(L"%d",int(progress*100)),{cx-18,cy-18,36,36},14.3f,gold,true);
       }
    }
    if(!ui.recordedLayer&&game.resumeClick&&!game.locking&&!game.isLooking()&&s.tips){
       Box cursor{w*.5f-139,25,278,38};
       rect(cursor,night,.82f,20);outline(cursor,cream,.187f,20);
       center(L"单击空白处继续游戏    ·    F 跟随",cursor,14.21f,gold,true);
    }
    if(game.locking&&!local.active){
       float x=w*.5f,y=h*.34f;
       disk(x,y,4,white,.83f,1.32f);disk(x,y,1.21f,gold);
    }
 }else if(ui.page!=Page::None){
    switch(ui.page){
       case Page::Library:library();break;
       case Page::Scene:scene();break;
       case Page::Show:show();break;
       case Page::View:view();break;
       case Page::Guide:guide();break;
       case Page::Settings:settings();break;
       case Page::Help:help();break;
       case Page::Effect:effect();break;
       case Page::Exit:exit();break;
       case Page::Recording:recorder();break;
       default:break;
    }
 }
 if(!ui.hidden&&seconds()<ui.toastUntil){
    float alpha=sat(float(ui.toastUntil-seconds())*3);
    float width=clamp(44.f+ui.toast.size()*16,98.f,684.f);
    float loc=ui.page==Page::None?98:h-61;
    Box b{w*.5f-width*.5f,loc,width,39};
    if(ui.page!=Page::None)b.x=std::max(28.f,(w-(ui.page==Page::Library?892.f:628.f))*.5f-width*.5f);
    if(ui.page==Page::Exit)b.y=141;
    rect(b,0x080e20,.882f*alpha,20);outline(b,gold,.349f*alpha,20);
    center(ui.toast,b,15.3f,cream,true,alpha);
 }
 if(!ui.hidden&&!game.isLooking()){
    auto over=ui.mouseTarget();
    if(!local.held&&!over.hint.empty()&&game.elapsed-game.lastPointer>.347){
       float width=37+over.hint.size()*14.33f;
       Box b{clamp(ui.x-width*.5f,12.f,w-width-12),ui.y<107?ui.y+31:ui.y-48,width,33};
       rect(b,night,.941f,7);outline(b,edge,.824f,7);center(over.hint,b,13.9f,cream);
    }
 }
}
}

