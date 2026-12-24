namespace {
void Painter::library(){
 const float width=889,height=715;
 float x=w-width-34,y=(h-height)/2;
 auto ids=ui.filtered(s);int count=int(ids.size());
 ui.first=min(ui.first,max(0,(count-1)/perPage)*perPage);
 panel(x,y,width,height,ui.editList?L"添加到节目":L"烟花库",ui.editList?L"点击添加，可重复选择。按右上角返回编排。":L"点击选择烟花，点击爱心收藏。",Burst);
 input({x+510,y+24,300,43},true);
 const wchar_t* tabs[]={L"全部",L"经典",L"造型",L"创意",L"近景",L"组合",L"精选",L"收藏"};
 for(int j=0;j<8;j++){
    Box b{x+31+j*103.7f,y+91,96.7f,36};
    bool sel=ui.category==j-1;bool hover=hit(b,Act::Filter,j-1);
    if(sel||hover)rect(b,sel?gold:cream,sel?.116f:.074f,9);
    center(tabs[j],b,15.8f,sel?gold:hover?white:soft,sel);
    if(sel)rect({b.cx()-19,b.y+b.h-1,38,2.45f},amber,1,1);
 }
 divider(x+33,y+135,width-66);
 if(!count)center(ui.category==6?L"还没有收藏，点击烟花右上角的爱心即可收藏。":L"没有找到匹配的烟花，试试别的名称。",{x+54,y+269,width-108,95},18,soft);
 int preview=s.effect;
 for(int j=0;j<min(count-ui.first,perPage);j++){
    int id=ids[ui.first+j];
    Box card{x+31.5f+(j%6)*139.01f,y+149+(j/6)*153.2f,127.7f,141.8f};
    bool chosen=s.effect==id,hover=hit(card,Act::Select,id);
    if(hover)preview=id;
    rect(card,hover?0x32425d:0x0a1020,.92f,11);
    Box thumb{card.x+4,card.y+4,card.w-8,card.h-36};
    auto src=Box{float(id%8)*256,float(id/8)*256+12,256,232};
    d->PushAxisAlignedClip(thumb.rect(),D2D1_ANTIALIAS_MODE_ALIASED);
    tile(id,{thumb.x,thumb.y-6,thumb.w,thumb.w},9);
    d->PopAxisAlignedClip();
    outline(card,chosen?gold:hover?cream:edge,chosen?.994f:hover?.554f:.64f,11,chosen?1.63f:1.f);
    center(items[id].name,{card.x+2,card.y+card.h-32,card.w-4,31},wcslen(items[id].name)>6?14.f:15.1f,chosen?gold:cream,true);
    if(chosen){disk(card.x+17,card.y+18,10.55f,gold);icon(Tick,card.x+17,card.y+18,16,ink);}
    Box fav{card.x+card.w-33,card.y+3,30,30};
    bool active=starred(s,id);
    bool hot=hit(fav,Act::Favorite,id,active?L"取消收藏":L"收藏");
    if(active||hot||hover)disk(fav.cx(),fav.cy(),13,night,.81f);
    icon(active||hot?HeartFill:Heart,fav.cx(),fav.cy(),17.6f,active?red:hot?gold:soft,active||hot?1:.72f);
 }
 divider(x+33,y+613,width-66);
 label(fmt(L"%s    ·    %.1f 秒",items[preview].name,items[preview].seconds),{x+34,y+628,310,26},16.2f,gold,0,true);
 label(items[preview].detail,{x+34,y+655,width-304,34},14.9f,soft);
 circleBtn(x+width-170,y+652,42,Back,Act::PageBack,L"上一页");
 circleBtn(x+width-51,y+652,42,Chevron,Act::PageNext,L"下一页");
 center(fmt(L"%d  /  %d",count?ui.first/perPage+1:0,(count+perPage-1)/perPage),{x+width-147,y+632,77,40},15.9f,cream,true);
 if(ui.editList)action({x+width-365,y+623,141,32},fmt(L"返回编排  %d / 24",int(s.list.size())),Act::ReturnShow,0,true,false,13.6f);
 else label(fmt(L"共 %d 款",count),{x+width-156,y+671,90,24},12.8f,dull,1);
}
void Painter::scene(){
 float width=534,height=778,x=w-width-35,y=(h-height)/2;
 panel(x,y,width,height,L"场景与时间",s.scene==hetouScene?L"按 L 查看导览，走到西岸码头后可以乘画舫。":s.scene==parkScene?L"沿左右两座桥走到城堡前，按 G 选「城堡星愿」。":L"切换场景会回到起点。也可按 Ctrl + 1 至 7。",Compass);
 float a=x+29,b=width-58;
 constexpr int order[]={4,parkScene,0,1,2,3,hetouScene};
 static_assert(std::size(order)==placeCount);
 for(int j=0;j<placeCount;j++){
    int i=order[j];
    Box r{a+j%2*244,y+182+(j/2)*86,232,78};
    if(i==hetouScene)r={a,y+87,b,86};
    bool hover=hit(r,Act::Scene,i);
    float sampleH=640*r.h/r.w;
    auto src=Box{float(i%2)*640,float(i/2)*360+360*(i==parkScene?.486f:.611f)-sampleH*.5f,640,sampleH};
    if(i==hetouScene)src={0,1144,1280,231.26f};
    image(g.placesMap.Get(),r,src,hover||s.scene==i?1:.81f);
    gradient({r.x,r.y+r.h-52,r.w,52},night,night,0,.91f);
    outline(r,s.scene==i?gold:soft,hover||s.scene==i?1:.313f,3,s.scene==i?2:1);
    if(i==hetouScene)label(L"唐山 · 丰南     /     漫步与乘船     Ctrl + 7",{r.x+108,r.y+r.h-37,340,27},14.4f,cream,2,true);
    label(places[i],{r.x+15,r.y+r.h-38,r.w-32,29},16.94f,s.scene==i?gold:white,0,true);
    if(s.scene==i){disk(r.x+r.w-22,r.y+21,11.47f,gold);icon(Tick,r.x+r.w-22,r.y+21,16.81f,ink);}
 }
 y+=71;
 divider(a,y+378,b);
 icon(s.minute>380&&s.minute<1110?Sun:Moon,a+11,y+409,22,gold);
 label(L"昼夜",{a+34,y+389,100,39},17.72f,cream,0,true);
 label(hhmm(s.minute),{a+b-130,y+384,130,48},29.56f,gold,2,true,1,true);
 const wchar_t* clocks[]={L"手动设置",L"本机时间",L"昼夜循环"};
 for(int i=0;i<3;i++)action({a+161*i,y+438,153,39},clocks[i],Act::Clock,i,false,s.clock==i,15);
 slider(a,y+489,b,ClockTime);
 const wchar_t* names[]={L"拂晓",L"午后",L"晚霞",L"夜晚"};int presets[]={354,865,1101,1260};
 for(int i=0;i<4;i++)action({a+121*i,y+533,113,37},names[i],Act::Hour,presets[i],false,s.minute==presets[i],15);
 action({a,y+584,79,34},L"− 1 小时",Act::Time,-60,false,false,13.7f);
 action({a+87,y+584,80,34},L"− 1 分",Act::Time,-1,false,false,13.7f);
 action({a+175,y+584,80,34},L"+ 1 分",Act::Time,1,false,false,13.7f);
 action({a+263,y+584,81,34},L"+ 1 小时",Act::Time,60,false,false,13.7f);
 action({a+353,y+584,123,34},L"定时演出",Act::Open,int(Page::Show),false,false,14.6f);
 slider(a,y+643,b,Wind);
}
void Painter::view(){
 float width=530,height=594,x=w-width-35,y=(h-height)/2;
 panel(x,y,width,height,L"镜头与移动",L"转动镜头不会改变已升空烟花的位置。",Eye);
 float a=x+30,b=width-60;
 label(L"观赏视角",{a,y+95,b,28},17.8f,cream,0,true);
 action({a,y+136,229,47},L"第三人称",Act::Third,1,false,!s.view&&s.third);
 action({a+241,y+136,229,47},L"第一人称",Act::Third,0,false,!s.view&&!s.third);
 for(int j=0;j<3;j++)action({a+j*160,y+195,150,41},j==0?L"贴近水面":j==1?L"高空俯瞰":s.view==3&&game.orbitHeld?L"恢复运镜":L"自动运镜",Act::View,j+1,false,s.view==j+1,15.5f);
 slider(a,y+252,b,Sense);
 flag(a,y+295,216,Invert);flag(a+252,y+295,b-252,Visitors);
 divider(a,y+345,b);
 const wchar_t* keys[]={L"W A S D",L"Shift  /  空格",L"移动鼠标  /  右键",L"F  /  Esc",L"滚轮  /  Z  X"};
 const wchar_t* details[]={L"行走，也可从观赏镜头回到步道",L"按住奔跑 / 跳跃",L"转动视角 / 按住拉近观察",L"恢复鼠标转向 / 释放鼠标",L"拉近或拉远镜头"};
 for(int i=0;i<5;i++){label(keys[i],{a,y+356+28*i,167,28},14.72f,gold,0,true);label(details[i],{a+172,y+356+28*i,304,28},14.72f,soft);}
 action({a,y+518,211,46},L"回正镜头  R",Act::Center);
 action({a+224,y+518,b-224,46},L"回到游戏",Act::Close,0,true);
}
void Painter::effect(){
 float width=603,height=766,x=w-width-35,y=(h-height)/2;
 panel(x,y,width,height,L"花式与配色",L"每款单独记住花式和配色。J 切换花式，左键交互。",Burst);
 float a=x+30,b=width-60;
 int id=s.effect;
 tile(id,{a,y+93,104,104},11);
 outline({a,y+93,104,104},gold,.56f,11);
 label(items[id].name,{a+123,y+91,308,35},21.5f,cream,0,true);
 label(fmt(L"%s    /    约 %.1f 秒",types[items[id].group],items[id].seconds),{a+123,y+126,298,24},14.67f,gold);
 label(items[id].detail,{a+123,y+149,b-130,52},14.78f,soft,0,false,1,false,true);
 circleBtn(a+b-15,y+109,38,starred(s,id)?HeartFill:Heart,Act::Favorite,L"收藏",id,starred(s,id));
 divider(a,y+210,b);
 label(L"花式",{a,y+220,85,32},16.81f,cream,0,true);
 label(s.style==4?L"每次燃放都会切换花式":L"保持所选花式，配色可以单独调整",{a+65,y+221,b-197,30},14.12f,dull);
 action({a+b-115,y+219,115,34},L"自动变换",Act::Design,4,false,s.style==4,14.61f);
 for(int i=0;i<4;i++){
    Box r{a+i*138.35f,y+265,127.92f,109};
    bool over=hit(r,Act::Design,i,styleName(id,i));
    rect(r,night,.75f,10);
    int idx=id+i*FX_COUNT;
    auto src=Box{float(idx%16)*192,float(idx/16)*192,192,192};
    src.y+=15;src.h-=41;
    image(g.tray.Get(),{r.x+2,r.y+2,r.w-4,r.h-4},src,over||s.style==i?1:.9f);
    gradient({r.x+2,r.y+42,r.w-4,r.h-44},night,night,0,.989f);
    outline(r,s.style==i?gold:soft,over||s.style==i?.994f:.317f,4,s.style==i?1.87f:1);
    center(styleName(id,i),{r.x+2,r.y+77,r.w-4,29},14.85f,s.style==i?gold:cream,true);
    if(s.style==i){disk(r.x+16,r.y+16,10,gold);icon(Tick,r.x+16,r.y+16,15,ink);}
 }
 auto colorRow=[&](float dy,bool other){
    int chosen=other?s.accent:s.hue;
    label(other?L"副色":L"主色",{a,y+dy-22,63,23},15.66f,cream,0,true);
    label(other&&!chosen?L"自动":hues[chosen],{a,y+dy+2,61,21},13.37f,gold);
    for(int i=0;i<9;i++){
       float r=a+86+(b-107)*i/8,cy=y+dy;
       bool active=hit({r-21,cy-21,42,42},other?Act::Accent:Act::Hue,i,other&&!i?L"自动配色":hues[i]);
       if(!i)icon(Burst,r,cy,25,gold);
       else if(i==8)for(int j=0;j<7;j++){
          float u=j*tau/7;auto p0=polar(u)*13.44f,p1=polar(u+tau/7)*13.44f;
          poly({{r,cy},{r+p0.x,cy+p0.z},{r+p1.x,cy+p1.z}},chips[j+1]);
       }else disk(r,cy,13.36f,chips[i]);
       if(chosen==i||active)disk(r,cy,18.42f,cream,chosen==i?1:.49f,1.51f);
    }
 };
 colorRow(411,false);colorRow(462,true);
 divider(a,y+497,b);
 bool one=id==E_wand||id==E_long||id==E_love||id==E_liuyang;
 label(L"同时燃放",{a,y+512,114,36},16.4f,soft);
 if(one)label(L"这一款单次燃放一组",{a+115,y+512,b-115,36},15.08f,gold,2);
 else for(int i=1;i<=5;i++)action({a+114+(i-1)*87,y+512,78,36},to_wstring(i),Act::Count,i,false,s.count==i);
 slider(a,y+566,b,Size);slider(a,y+609,b,Density);
 label(s.style==4?L"自动变换包含经典花式。选定副色后，星火会在燃放中变色。":s.style==0?L"保留基本形态。选择副色可加入颜色转换。":L"主色与副色决定分区或变化顺序，金属火星保留部分原色。",{a,y+646,b,29},14.23f,dull);
 action({a,y+687,137,51},L"更换烟花",Act::Open,int(Page::Library));
 action({a+148,y+687,165,51},L"+  加入编排",Act::Add,id);
 action({a+324,y+687,b-324,51},game.close.active?L"返回放置":L"燃放",Act::Fire,0,true);
}
void Painter::settings(){
 float width=559,height=778,x=w-width-35,y=(h-height)/2;
 panel(x,y,width,height,L"游戏设置",g.adapter+L"    ·    "+fmt(L"%d × %d",g.hdr.w,g.hdr.h),SettingsCog);
 float a=x+30,b=width-60;
 label(L"渲染分辨率",{a,y+94,128,39},16,cream,0,true);
 action({a+140,y+94,173,40},L"2K    2560 × 1440",Act::Resolution,2560,false,s.res==2560,14.6f);
 action({a+324,y+94,175,40},L"4K    3840 × 2160",Act::Resolution,3840,false,s.res==3840,14.6f);
 label(L"画面质量",{a,y+145,132,39},16,cream,0,true);
 for(int i=0;i<3;i++)action({a+140+i*123,y+145,113,40},qualityText[i],Act::Quality,i,false,s.quality==i);
 slider(a,y+205,b,Exposure);slider(a,y+248,b,Bloom);slider(a,y+291,b,Ripple);
 divider(a,y+344,b);
 for(int i=0;i<8;i++)flag(a+(i%2)*269,y+357+i/2*39,230,i);
 divider(a,y+524,b);
 label(L"声音",{a,y+540,58,36},16.3f,cream,0,true);
 action({a+69,y+540,67,35},s.sound?L"开启":L"静音",Act::Sound,0,false,s.sound,14.73f);
 slider(a+164,y+542,b-164,Volume);
 label(L"播放速度",{a,y+595,107,36},15.72f,soft);
 int steps[]={25,50,100,150};const wchar_t* names[]={L"0.25×",L"0.5×",L"1×",L"1.5×"};
 for(int i=0;i<4;i++)action({a+119+i*97,y+595,89,36},names[i],Act::Speed,steps[i],false,fabsf(s.speed*100-steps[i])<.01f,15);
 flag(a,y+641,149,Adaptive);label(L"持续低帧时减轻负载，最低保留 2K",{a+167,y+641,b-167,34},14.1f,dull);
 action({a,y+701,127,44},L"脱离卡死",Act::Unstuck,0,false,true,15.5f);
 action({a+137,y+701,113,44},L"恢复默认",Act::Reset,0,false,false,15.2f);
 action({a+260,y+701,113,44},L"打开相册",Act::Output,0,false,false,15.2f);
 action({a+383,y+701,b-383,44},L"完成",Act::Close,0,true);
}
void Painter::show(){
 float width=629,height=747,x=w-width-35,y=(h-height)/2;
 bool editing=s.program==4;
 bool special=s.program>=5;
 panel(x,y,width,height,L"烟花节目",L"定时使用电脑的本地时钟，与游戏里的昼夜相互独立。",Sequencer);
 float a=x+30,b=width-60;
 // Keep the eight original slots in other locations. A selected garden
 // programme stays accessible if the player carries it to another shore.
 bool garden=s.scene==parkScene||s.program==parkShow;
 int order[]={parkShow,7,5,6,4,0,1,2,3};
 for(int i=garden?0:1;i<int(std::size(order));i++){
    int id=order[i];
    int count=garden&&i<5?5:4;
    float ww=(b+9)/count-9,xx=a+(i<5?i-(garden?0:1):i-5)*(ww+9);
    action({xx,y+(i<5?92:140),ww,39},modes[id],Act::Program,id,false,s.program==id,15.35f);
 }
 if(editing){
    label(fmt(L"我的顺序  ·  %d / 24",int(s.list.size())),{a,y+188,202,28},14.6f,cream,0,true);
    label(L"点击移除",{a+204,y+188,103,28},13.28f,dull);
    action({a+349,y+186,94,30},L"清空",Act::ClearList,0,false,false,13.5f);
    action({a+453,y+186,116,30},L"+ 加入烟花",Act::AddCurrent,0,false,true,13.5f);
    for(int i=0;i<24;i++){
       Box p{a+(i%12)*47.58f,y+222+(i/12)*46,42,42};
       if(i<int(s.list.size())){
          const auto& cue=s.list[i];const auto& look=cue.look;
          tile(cue.effect,p,5,1,look.style);
          if(look.hue)disk(p.x+8,p.y+8,3.92f,chips[look.hue]);
          if(look.accent)disk(p.x+17,p.y+8,3.92f,chips[look.accent]);
          bool hover=hit(p,Act::Remove,i,fmt(L"%d  %s  ·  %s  ·  %s / %s",i+1,items[cue.effect].name,styleName(cue.effect,look.style),hues[look.hue],look.accent?hues[look.accent]:L"自动"));
          outline(p,hover?red:edge,.87f,5);
          if(hover){rect(p,night,.73f,5);icon(Close,p.cx(),p.cy(),18,cream);}
       }else{
          rect(p,night,.66f,5);if(i==int(s.list.size())){hit(p,Act::AddCurrent);icon(Add,p.cx(),p.cy(),18,gold);}
       }
    }
    slider(a,y+316,b,Gap);
 }else{
    int highlights[][5]={{0,1,3,7,22},{0,50,48,17,46},{4,59,15,55,58},{5,62,14,40,44},{0,0,0,0,0},{60,0,55,39,63},{21,55,56,57,59},{55,9,59,22,64},{E_chrys,E_butterfly,E_meteor,E_heart,E_crown}};
    for(int i=0;i<5;i++){
       int id=highlights[s.program][i];Box shot{a+115.6f*i,y+200,106.6f,102};
       tile(id,shot,10);outline(shot,edge,.743f,10);
    }
    const wchar_t* detail[]={L"从经典金菊到缓落的垂柳，交替点亮两侧的天空。",L"暖红与流金交替，扇面、组合礼花和高空花团压轴。",L"水母、星环与流星雨交错，最后一朵星光缓缓熄灭。",L"爱心、蝴蝶、许愿树和花瀑相继盛开。",L"",L"1 分 54 秒  ·  彩翼花环、蓝星金尾、金树与银白花瀑。",L"2 分 03 秒  ·  从七彩祥云到蔚蓝星海，17 款烟花依次登场。",L"1 分 02 秒  ·  蓝金花扇、双冠接力、火树银花与漫天彩瀑。",L"30 秒  ·  双翼花火、蓝色星雨与金冠。推荐上海迪士尼水面视角。"};
    label(detail[s.program],{a,y+307,b,38},14.93f,gold);
 }
 divider(a,y+358,b);
 label(L"开演",{a,y+372,70,36},15.66f,cream,0,true);
 for(int j=0;j<5;j++)action({a+79+99*j,y+372,93,36},timers[j],Act::Delay,j,false,s.delay==j,14.7f);
 if(s.delay==3){
    slider(a,y+418,b-116,AlarmTime);
    action({a+b-104,y+416,49,34},L"−1",Act::SetAlarm,-1,false,false,14);
    action({a+b-49,y+416,49,34},L"+1",Act::SetAlarm,1,false,false,14);
 }else{
    label(s.delay==4?L"下一个公历元旦 00:00 开演，建议提前关闭系统休眠。":s.delay?L"倒计时结束后开始，请保持游戏打开。":L"开始时会先显示你的祝福，留空则直接播放烟花。",{a,y+418,b,33},14.32f,dull);
 }
 label(L"时长",{a,y+469,70,36},15.66f,cream,0,true);
 if(special)label(s.program==5?L"114 秒  ·  完整播放一次":s.program==6?L"123 秒  ·  完整播放一次":s.program==parkShow?L"30 秒  ·  完整播放一次":L"62 秒  ·  完整播放一次",{a+82,y+469,b-82,36},15.6f,soft);
 else{
    int durs[]={30,60,180,300,0};
    for(int j=0;j<5;j++)action({a+79+99*j,y+469,93,36},j==4?L"连续":fmt(L"%d 秒",durs[j]),Act::Duration,durs[j],false,s.duration==durs[j],14.7f);
 }
 divider(a,y+522,b);
 label(L"夜空祝福",{a,y+534,166,29},16.67f,cream,0,true);
 input({a,y+573,b-155,42},false);
 action({a+b-143,y+573,143,42},L"单独燃放",Act::LaunchWish,0,false,false,15.27f);
 if(game.show.scheduled||game.show.running)action({a,y+655,174,54},game.show.scheduled?L"取消预约":L"停止当前节目",Act::Stop,0,false,false,15.62f);
 else action({a,y+655,174,54},L"回到游戏",Act::Close);
 action({a+188,y+655,b-188,54},s.delay==0?L"开始演出":L"预约开演",Act::Begin,0,true);
}
void Painter::help(){
 float width=582,height=693,x=w-width-35,y=(h-height)/2;
 panel(x,y,width,height,L"操作指南",L"在设置中点「脱离卡死」，可以回到本场景的起点。",Question);
 float a=x+31,b=width-62;
 constexpr const wchar_t* key[]={L"W A S D  /  Shift  /  空格",L"移动鼠标  /  按住右键",L"Esc  /  F",L"滚轮  /  V  /  R",L"鼠标左键",L"Q  E  /  B  /  J  /  K",L"T  /  G  /  C  /  O",L"Enter  /  P  /  Del",L"F8  /  F9  /  F10  /  F12",L"F11  /  H  /  M",L"Home  /  F3",L"L  /  U"};
 constexpr const wchar_t* desc[]={L"行走 / 奔跑 / 跳跃",L"转动视角 / 拉近观察",L"释放指针 / 恢复转向",L"远近 / 切换人称 / 回正镜头",L"燃放、放置或按住点火",L"切换 / 烟花库 / 花式 / 配色",L"场景 / 节目 / 视角 / 设置",L"节目开关 / 暂停 / 清空",L"录制面板 / 开始保存 / 暂停续录 / 拍照",L"全屏 / 隐藏界面 / 静音",L"回到起点 / 显示帧率",L"河头老街导览 / 乘船或上岸"};
 for(int i=0;i<12;i++){
    auto r=y+93+i*36.3f;
    label(key[i],{a,r,231,33},15.71f,gold,0,true);
    label(desc[i],{a+232,r,b-232,33},15.7f,cream);
    divider(a,r+34,b);
 }
 label(L"N  亲手点燃    左键放下，长按点火    鼠标抬头    Y 收回",{a,y+534,b,31},14.19f,gold);
 label(L"画面含频繁闪光。可在设置里关闭爆闪、调整辉光和降低音量。",{a,y+565,b,35},14.55f,soft);
 action({a,y+614,150,47},L"打开相册",Act::Output);
 action({a+161,y+614,158,47},L"退出游戏",Act::Open,int(Page::Exit));
 action({a+331,y+614,b-331,47},L"回到游戏",Act::Close,0,true);
}
void Painter::exit(){
 float width=456,height=244,x=(w-width)*.5f,y=(h-height)*.5f;
 panel(x,y,width,height,L"离开花火人间？",L"设置和收藏会保存在当前电脑上。",Burst,false);
 label(game.film.alive?L"退出前会先保存正在录制的视频。":game.show.scheduled?L"退出将取消本次预约。":L"下次打开，可以继续选择喜欢的烟花。",{x+33,y+94,width-66,42},16,soft);
 action({x+32,y+159,186,49},L"继续观赏",Act::Close,0,true);
 action({x+233,y+159,190,49},L"退出游戏",Act::Quit);
}
}

