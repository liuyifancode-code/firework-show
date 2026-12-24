namespace {
wstring studioClock(double dt){
 int count=max(0,int(dt));
 return count<3600?fmt(L"%02d:%02d",count/60,count%60):fmt(L"%d:%02d:%02d",count/3600,(count/60)%60,count%60);
}
void Painter::recStatus(){
 if(ui.recordedLayer)return;
 if(game.movieCountdown>0&&ui.page!=Page::Recording){
    int left=max(1,int(ceil(game.movieCountdown)));
    float pulse=1-sat(float(left-game.movieCountdown));
    float x=w*.5f,y=h*.403f;
    glow(x,y,132,amber,.227f*pulse);
    disk(x,y,59,night,.797f);disk(x,y,59,soft,.56f,1.56f);
    arc(x,y,59,-pi*.5f,-pi*.5f+max(.034f,pulse*tau),gold,.95f,3.17f);
    center(to_wstring(left),{x-74,y-53,148,101},61+6*pulse,cream,true);
    Box note{x-126,y+81,252,37};
    rect(note,night,.853f,19);
    center(L"即将录制   ·   F9 取消",note,15.31f,gold,true);
 }else if(game.film.alive&&ui.page!=Page::Recording){
    float x=w*.5f,y=49;
    Box area{x-129,y-20,258,40};
    rect(area,night,.884f,20);outline(area,game.moviePaused?gold:red,.46f,20);
    disk(area.x+22,y,5.41f,game.moviePaused?gold:red,.762f+.231f*sinf(t*4));
    wstring line=game.film.stopping?L"正在保存 MP4":(game.moviePaused?L"暂停  ":game.exporting()?L"逐帧  ":L"REC  ")+studioClock(game.movieTime);
    if(!game.film.stopping)line+=game.moviePaused?L"   F10 继续":L"    F9 停止";
    label(line,{area.x+39,area.y,area.w-49,area.h},15.1f,cream,0,true);
    hit(area,Act::Open,int(Page::Recording),L"录制控制  F8");
 }else if(!game.recordNote.empty()&&game.elapsed<game.guidanceUntil&&ui.page==Page::None){
    Box note{w*.5f-207,h-222,414,41};
    rect(note,night,.899f,21);outline(note,gold,.31f,21);
    center(game.recordNote,note,15.37f,gold,true);
 }
}
void Painter::recorder(){
 bool live=game.capturing();
 bool hasMovie=!game.savedMovie.empty();
 float width=578,height=live?465.f:hasMovie?788.f:719.f,x=w-width-35,y=(h-height)*.5f;
 float a=x+30,b=width-60;
 panel(x,y,width,height,L"录制模式",L"只录本游戏。录制提示、桌面、麦克风均不会进入成片。",Record);
 if(live){
    bool waiting=game.movieCountdown>0;
    Box box{a,y+100,b,114};
    rect(box,night,.783f,15);outline(box,edge,.85f,15);
    auto text=waiting?L"倒计时":game.film.stopping?L"保存中":game.moviePaused?L"已暂停":game.exporting()?L"正在逐帧导出":L"录制中";
    disk(a+25,y+133,5.7f,game.moviePaused?gold:red);
    label(text,{a+42,y+113,159,39},17.3f,cream,0,true);
    label(studioClock(waiting?ceil(game.movieCountdown):game.movieTime),{a+172,y+104,b-194,55},31.2f,cream,2,true,1,true);
    auto line=wstring(s.res==3840?L"4K":L"2K")+L"   ·   30 帧   ·   "+(game.recordHUD?L"带游戏界面":L"纯画面")+L"   ·   "+(s.filmSound?L"游戏音效":L"无声");
    label(line,{a+21,y+158,b-42,38},15.67f,soft);
    auto duration=game.movieLength?fmt(L"录满 %d 秒自动保存",game.movieLength):game.autoShow?(s.program<5&&s.duration==0?L"循环节目，按 F9 保存":L"节目结束后自动保存"):L"手动结束录制";
    label(duration,{a,y+228,b,27},16.33f,gold,0,true);
    label(game.exporting()?L"以成片时间计时，导出时不外放。最小化会结束录制。":L"F10 只暂停录像，游戏继续。最小化或退出会结束录制。",{a,y+259,b,32},14.68f,soft);
    if(waiting)action({a,y+310,b,45},L"取消倒计时    F9",Act::Record);
    else if(!game.film.stopping){
       action({a,y+310,245,45},game.moviePaused?L"继续录制    F10":L"暂停录制    F10",Act::FilmPause);
       action({a+258,y+310,b-258,45},L"停止并保存    F9",Act::Record,0,true);
    }
    action({a,y+384,184,48},L"打开相册",Act::Output);
    action({a+196,y+384,b-196,48},L"回到游戏",Act::Close);
    return;
 }
 auto pair=[&](float dy,const wchar_t* key,Act act,int choice,const wchar_t* first,const wchar_t* last,int v0=0,int v1=1){
    label(key,{a,y+dy,109,42},16.4f,cream,0,true);
    action({a+114,y+dy,195,42},first,act,v0,false,choice==v0,15.72f);
    action({a+320,y+dy,b-320,42},last,act,v1,false,choice==v1,15.72f);
 };
 pair(99,L"画面",Act::FilmHUD,s.filmHUD,L"纯画面",L"带游戏界面");
 pair(154,L"声音",Act::FilmSound,s.filmSound,L"无声",L"游戏音效");
 pair(209,L"分辨率",Act::Resolution,s.res,L"2K   2560 × 1440",L"4K   3840 × 2160",2560,3840);
 label(L"倒计时",{a,y+264,105,42},16.4f,cream,0,true);
 int wait[]={0,3,5};
 for(int j=0;j<3;j++)action({a+114+j*137,y+264,129,42},j?fmt(L"%d 秒",wait[j]):L"立即",Act::FilmDelay,wait[j],false,s.filmDelay==wait[j],15.42f);
 label(L"时长上限",{a,y+319,105,42},16.4f,cream,0,true);
 int lengths[]={0,10,30,60,120};
 for(int j=0;j<5;j++)action({a+114+j*82,y+319,76,42},j?fmt(L"%d 秒",lengths[j]):L"不限",Act::FilmLength,lengths[j],false,s.filmLength==lengths[j],14.96f);
 pair(373,L"录节目",Act::FilmExact,s.filmExact,L"实时录制",L"逐帧导出");
 y+=51;
 divider(a,y+388,b);
 rect({a,y+411,b,89},night,.71f,14);
 icon(Album,a+30,y+440,21,gold);
 label(L"图片  /  花火人间",{a+57,y+421,267,34},16.37f,cream,0,true);
 label(fmt(L"MP4   ·   30 帧/秒   ·   约 %d MB/分钟",s.res==3840?332:208),{a+18,y+455,347,31},14.23f,soft);
 action({a+b-138,y+433,120,43},L"打开相册",Act::Output,0,false,false,15.1f);
 wstring explanation=s.filmSound&&(!s.sound||s.volume<.001f)?L"当前游戏已静音。先在画面与声音中打开声音并调高音量。":
     s.filmHUD?L"会录入场景信息和操作栏，隐藏设置面板和录像计时。":L"仅保存场景、角色和烟花。按 F10 暂停或继续录像。";
 label(explanation,{a,y+509,b,31},14.32f,soft);
 label(s.filmExact?L"逐帧仅用于录节目，导出时不外放。F9 始终实时录制。":L"录节目从头播放，按 G 更换。逐帧导出能保留每一帧。",{a,y+540,b,29},14.3f,dull);
 if(hasMovie){
    divider(a,y+578,b);
    auto info=L"上次录像   "+studioClock(game.savedSeconds+.00001)+fmt(L"   ·   %.1f MB",game.savedSize/1000000.);
    label(info,{a,y+589,b-151,41},15.7f,soft,0,true);
    action({a+b-138,y+589,138,41},L"播放上次录像",Act::FilmView,0,false,false,15.1f);
    y+=69;
 }
 action({a,y+588,248,52},wstring(s.filmExact?L"导出  ·  ":L"录节目  ·  ")+modes[s.program],Act::FilmShow,0,false,false,15.37f);
 action({a+260,y+588,b-260,52},L"开始录制    F9",Act::Record,0,true);
}
}
