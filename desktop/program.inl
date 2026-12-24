void Engine::greet(const wstring& text,const Lens& cam,int hue){
 if(text.empty())return;
 int n=min(8,(int)text.size());
 HDC dc=CreateCompatibleDC(nullptr);
 HFONT font=CreateFontW(-112,0,0,0,FW_BOLD,0,0,0,GB2312_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH,L"Microsoft YaHei");
 HGDIOBJ oldFont=SelectObject(dc,font);
 SIZE extent{};GetTextExtentPoint32W(dc,text.c_str(),n,&extent);
 int w=max(1L,extent.cx+14),h=max(1L,extent.cy+8);
 BITMAPINFO bi{};bi.bmiHeader={sizeof(BITMAPINFOHEADER),w,-h,1,32,BI_RGB};
 uint32_t* px=nullptr;HBITMAP bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,(void**)&px,nullptr,0);auto oldBitmap=SelectObject(dc,bitmap);
 if(px){
  std::fill(px,px+w*h,0u);
  SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB(255,255,255));
  TextOutW(dc,7,4,text.c_str(),n);GdiFlush();
  float width=min(.574f,.267f*w/h/cam.aspect),radius=clamp(width*cam.aspect*210/w*cam.tangent()/.516f,.174f,1.02f);
  auto point=[&](float x,float y,float d){return cam.at(.5f+width*(x-.5f),.229f+(y-.5f)*width*h/w*cam.aspect,d);};
  for(int i=0;i<n;i++){
     Shot a;a.p=point((i+.5f)/n,.5f,245);a.base={a.p.x*.88f,.61f,a.p.z};a.right=cam.right();a.front=cam.front();a.hue=hue;
     whip(a,a.p,i%2?Gold:Straw,1.09f);
     if(i%2==0)sound(Sound::Lift,a.base,.32f);
     auto starsInLetter=std::make_shared<vector<std::pair<V,float>>>();
     int step=n>5?5:4;
     for(int y=0;y<h;y+=step)for(int x=i*w/n;x<(i+1)*w/n;x+=step){
        float coverage=float(px[y*w+x]&255)/255;
        if(coverage>.35f)starsInLetter->push_back({point(float(x)/w,float(y)/h,rng.range(243,247)),coverage});
     }
     after(1.09f,[=,this]{
       if(i%2==0)sound(Sound::Burst,a.p,.48f);
       flashAt(a,Gold,.47f,false);
       for(auto& [target,intensity]:*starsInLetter){
          auto& s=star(a.p,target-a.p,tone(a,rng.f()<.651f?Straw:Gold,i),rng.range(3.24f,4.116f),.018f,radius*1.86f,.13f*radius);
          s.path=Shape;s.drag=4.48f;s.brightness=intensity*1.18f;s.noise=.407f;
       }
     });
  }
 }
 SelectObject(dc,oldFont);SelectObject(dc,oldBitmap);DeleteObject(bitmap);DeleteObject(font);DeleteDC(dc);
}
void Show::welcome(Engine& w,const Lens& cam,int scene){
 w.clear();w.silent=true;
 running=true;opening=true;midnight=false;scheduled=false;index=0;
 double start=w.now;
 score={};score.scene=scene;score.program=0;deadline=0;due=0;
 if(scene==4){
    // Open mid-flight on the river. Leave automatic selection untouched for the user's first launch.
    w.design=3;w.accent=0;
    w.launch(E_liuyang,cam,.5f,.31f,.966f,0);
    for(int i=0;i<18;i++)w.step(.25);
    w.silent=false;next=start+19.19;return;
 }
 auto add=[&](double time,int id,float x,float y,float size,int hue,float depth){
   w.step(start+time-w.now);w.launch(id,cam,x,y,size,hue,depth);
 };
 if(scene==hetouScene){
    // Leave a lane of clear sky over the wheel between two small gold peonies.
    w.design=0;w.accent=1;
    add(0,E_peony,.373f,.27f,.51f,1,1.22f);
    add(.29,E_chrys,.654f,.216f,.637f,8,1.32f);
    w.step(start+2.6-w.now);w.silent=false;next=start+6.17;return;
 }
 if(scene==parkScene){
    // A fan of separate shells frames the spire and leaves its silhouette legible.
    w.design=1;w.accent=7;
    add(0,E_chrys,.287f,.245f,.876f,1,1.16f);
    add(.038,E_chrys,.714f,.248f,.881f,1,1.16f);
    w.design=0;w.accent=0;
    add(.227,E_peony,.414f,.18f,.572f,3,1.24f);
    add(.284,E_peony,.589f,.195f,.58f,6,1.22f);
    add(.399,E_pistil,.146f,.362f,.633f,4,.93f);
    add(.457,E_pistil,.856f,.36f,.644f,3,.97f);
    add(.782,E_chrys,.362f,.39f,.477f,4,.97f);
    add(.824,E_chrys,.645f,.39f,.498f,1,.97f);
    add(1.84,E_pistil,.5f,.135f,.74f,0,1.26f);
    add(2.01,E_thousand,.239f,.29f,.763f,1,1);
    add(2.09,E_thousand,.764f,.29f,.757f,1,1);
    w.step(start+2.736-w.now);w.silent=false;next=start+3.68;return;
 }
 add(0,E_chrys,.472f,.31f,1.084f,1,1.1f);
 add(.228,E_peony,.247f,.384f,.708f,2,1.f);
 add(.329,E_pistil,.741f,.331f,.806f,0,1.08f);
 add(.565,E_chrys,.349f,.428f,.48f,3,.83f);
 add(.724,E_chrys,.625f,.431f,.513f,1,.87f);
 add(1.886,E_chrys,.313f,.281f,.736f,6,1.02f);
 add(2.125,E_peony,.596f,.265f,.973f,3,1.23f);
 add(2.249,E_chrys,.799f,.406f,.473f,4,.93f);
 w.step(start+2.696-w.now);w.silent=false;next=start+3.027;
}
void Show::start(Engine& w,const Lens& cam,const Settings& opt,double when,bool nye){
 stop(w,false);score=opt;index=0;midnight=nye;
 due=when;
 if(when>0){scheduled=true;return;}
 begin(w,cam);
}
void Show::begin(Engine& w,const Lens& cam){
 w.stopRemoteSources();running=true;scheduled=false;due=0;index=0;opening=false;
 auto message=score.wish.empty()&&midnight?L"新年快乐":score.wish;
 next=w.now+(message.empty()?0.:3.46);
 deadline=score.program==parkShow?next+parkDuration:score.program==5?next+114:score.program==6?next+123:score.program==7?next+62:score.duration>0?w.now+score.duration:0;
 if(!message.empty())w.greet(message,cam,score.hue);
}
void Show::stop(Engine& w,bool all){
 running=false;scheduled=false;opening=false;midnight=false;deadline=0;due=0;
 if(all)w.clear();else w.stopRemoteSources();
}
#include "castle_score.inl"
float Show::cue(Engine& w,const Lens& cam){
 static constexpr int sets[4][16]={
  {E_thousand,E_chrys,E_peony,E_pistil,E_heart,E_chrys,E_palm,E_rocket,E_jelly,E_peony,E_chrys,E_cross,E_saturn,E_willow,E_chrys,E_titan},
  {E_chrys,E_peony,E_fan,E_chrys,E_thousand,E_willow,E_chrys,E_titan,E_cake,E_peony,E_chrys,E_wish,E_chrys,E_crown,E_thousand,E_king},
  {E_pistil,E_saturn,E_jelly,E_chrys,E_ballet,E_meteor,E_jelly5,E_peony,E_hills,E_chrys,E_bee,E_rocket,E_cross,E_jelly,E_moon,E_star},
  {E_heart,E_peony,E_chrys,E_butterfly,E_love,E_peony,E_rose,E_chrys,E_tree,E_heart,E_peony,E_saturn,E_chrys,E_wing,E_peony,E_love}};
 auto n=index++;
 // Curated timelines retain their scripted colour order by default. Explicit options
 // still override the edition, and a custom playlist shares the manual launch settings.
 w.design=score.style==4&&(score.program==5||score.program==6)?0:score.style;
 w.accent=score.accent;
 if(score.program==parkShow)return castleCue(w,cam,score,n);
 if(score.program==7){
    // Independent score in seconds. A low fan, river reflections and slower shells alternate
    // with cross-river volleys. Hold the last twenty seconds for the complete silver canopy.
    struct Entry{float beat;int id;float x,y,scale;int style;int main=0,other=0;float depth=1;};
    static constexpr Entry scoreline[]={
      {0,E_peacock,.5f,.31f,.91f,0},
      {.48f,E_chrys,.314f,.393f,.631f,1,4,1,1.12f},
      {.68f,E_chrys,.686f,.393f,.631f,1,1,4,1.12f},
      {1.47f,E_pistil,.50f,.259f,.991f,0,0,0,1.28f},
      {3.33f,E_peony,.19f,.386f,.49f,2,6,7},
      {3.51f,E_peony,.341f,.343f,.563f,2,3,7},
      {3.69f,E_peony,.5f,.278f,.873f,3,2,1,1.19f},
      {3.87f,E_peony,.659f,.343f,.563f,2,3,7},
      {4.05f,E_peony,.81f,.386f,.49f,2,6,7},
      {5.31f,E_azure,.5f,.282f,.998f,1,0,0,1.14f},
      {7.18f,E_fan,.5f,.362f,.817f,1,4,7,.875f},
      {8.42f,E_thousand,.266f,.295f,.764f,0,7},
      {8.54f,E_thousand,.734f,.295f,.764f,0,7},
      {9.66f,E_halo,.5f,.257f,.926f,0,0,0,1.33f},
      {11.92f,E_tri,.505f,.352f,.879f,0},
      {13.28f,E_chrys,.246f,.314f,.684f,2,2,3,1.08f},
      {13.41f,E_chrys,.754f,.314f,.684f,2,4,6,1.08f},
      {14.82f,E_giant,.49f,.265f,.908f,0,0,0,1.18f},
      {16.34f,E_wing,.5f,.371f,.876f,0,0,0,.944f},
      {18.57f,E_palm,.227f,.374f,.769f,1,1,7},
      {18.74f,E_palm,.773f,.374f,.769f,1,7,1},
      {19.36f,E_jelly,.5f,.253f,.848f,3,4,6,1.21f},
      {22.25f,E_wish,.50f,.366f,.883f,1,1,2,.91f},
      {23.13f,E_crown,.301f,.264f,.806f,0,7,0,1.18f},
      {23.76f,E_crown,.699f,.264f,.806f,0,1,0,1.18f},
      {25.34f,E_thousand,.5f,.237f,.836f,3,8,7,1.146f},
      {27.12f,E_symphony,.5f,.337f,.875f,2},
      {28.09f,E_pistil,.179f,.368f,.524f,0,2},
      {28.42f,E_pistil,.821f,.368f,.524f,0,2},
      {28.78f,E_pistil,.329f,.306f,.694f,2,6,3},
      {29.08f,E_pistil,.671f,.306f,.694f,2,6,3},
      {29.53f,E_chrys,.5f,.274f,1.117f,3,7,2,1.231f},
      {31.38f,E_goldfan,.5f,.398f,.817f,3,1,7,.827f},
      {32.87f,E_titan,.281f,.241f,.833f,0,0,0,1.23f},
      {33.12f,E_titan,.719f,.241f,.833f,0,0,0,1.23f},
      {33.78f,E_willow,.5f,.271f,.997f,3,1,7,1.34f},
      {36.66f,E_fish,.501f,.393f,.842f,0},
      {38.61f,E_rocket,.203f,.379f,.517f,0,5},
      {38.87f,E_rocket,.797f,.379f,.517f,0,5},
      {40.72f,E_liuyang,.5f,.314f,.973f,3}
    };
    if(n>=int(std::size(scoreline)))return 64;
    auto cue=scoreline[n];
    w.design=score.style==4?cue.style:score.style;
    w.accent=score.accent?score.accent:score.hue?0:cue.other;
    w.launch(cue.id,cam,cue.x,cue.y,cue.scale*score.scale,score.hue?score.hue:cue.main,cue.depth);
    return n+1<int(std::size(scoreline))?scoreline[n+1].beat-cue.beat:64.f;
 }
 if(score.program==5){
    // After the introductory narration in the reference the firework sequence lasts about 114 seconds.
    struct Note{float beat;int effect;float x,height,scale;int color;};
    static constexpr Note track[]={
       {0,E_halo,.5f,.316f,1.17f,0},{4.62f,E_chrys,.5f,.342f,.81f,7},
       {9.12f,E_chrys,.506f,.316f,1.02f,1},{13.74f,E_chrys,.498f,.311f,1.06f,1},
       {18.17f,E_chrys,.516f,.302f,1.19f,1},{22.91f,E_chrys,.489f,.322f,1.17f,7},
       {27.87f,E_thousand,.497f,.337f,.93f,1},{32.56f,E_peony,.531f,.319f,.92f,2},
       {35.42f,E_thousand,.501f,.324f,.95f,7},{37.64f,E_chrys,.49f,.292f,1.04f,2},
       {41.94f,E_peony,.488f,.312f,.93f,1},{44.31f,E_thousand,.5f,.307f,.987f,1},
       {46.82f,E_chrys,.51f,.317f,1.067f,2},{49.41f,E_peacock,.5f,.32f,1.12f,0},
       {56.8f,E_peak,.5f,.31f,1,0},{63.17f,E_candle,.5f,.348f,.85f,2},
       {68.44f,E_wish,.5f,.321f,1.08f,1},{72.26f,E_wish,.5f,.296f,1.15f,1},
       {77.03f,E_thousand,.5f,.31f,1,1},{79.61f,E_chrys,.494f,.316f,1.12f,1},
       {80.05f,E_peony,.5f,.322f,.582f,2},{82.44f,E_chrys,.51f,.319f,1.06f,1},
       {85.55f,E_rocket,.5f,.32f,1.04f,0},{88.11f,E_chrys,.5f,.306f,1.18f,1},
       {88.31f,E_peony,.5f,.34f,.641f,4},{92.29f,E_pistil,.5f,.336f,1.15f,0},
       {95.62f,E_chrys,.51f,.32f,1.07f,3},{96.01f,E_chrys,.48f,.35f,.67f,1},
       {99.89f,E_peony,.5f,.311f,1.f,3},{102.44f,E_encore,.5f,.306f,1.11f,0},
       {104.61f,E_encore,.5f,.307f,1.048f,7}
    };
    if(n>=int(std::size(track)))return 120;
    auto note=track[n];
    w.launch(note.effect,cam,note.x,note.height,note.scale*score.scale,score.hue?score.hue:note.color);
    return n+1<int(std::size(track))?track[n+1].beat-note.beat:119.f;
 }
 if(score.program==6){
    static constexpr int effects[]={E_cloud,E_hills,E_tri,E_milan,E_moon,E_peak,E_peacock,E_medusa,E_king,E_giant,E_halo,E_fan,E_wish,E_symphony,E_fish,E_wing,E_azure};
    constexpr float gaps[]={8,7,7,8,7,7,8,7,7,9,7,5,7,8,7,7,7};
    if(n>=int(std::size(effects)))return 124;
    w.launch(effects[n],cam,.5f,.327f,score.scale,score.hue);
    return gaps[n];
 }
 if(score.program==4){
    auto item=score.list.empty()?Cue{E_chrys}:score.list[n%score.list.size()];
    int id=item.effect;w.design=item.look.style;w.accent=item.look.accent;
    const float x[]={.5f,.317f,.683f,.421f,.59f};
    bool center=items[id].group==4||items[id].group==3||items[id].group==5||id==E_meteor;
    w.launch(id,cam,center?.5f:x[n%5],.334f,score.scale,item.look.hue);
    return id==E_long?300:id==E_liuyang?max(20.f,score.gap):id==E_love?max(19.f,score.gap):score.gap;
 }
 int id=sets[score.program%4][n%16];
 int scheme[][4]={{1,4,3,6},{2,1,2,1},{4,6,5,7},{3,6,3,2}};
 bool large=items[id].group==4||id==E_meteor||id==E_jelly5||id==E_ballet||id==E_rose;
 float positions[]={.477f,.253f,.708f,.397f,.642f,.207f,.52f,.81f,.49f};
 bool center=large||n%9==0||n%9==6||n%9==8;
 float x=large?.5f:positions[n%9]+rng.range(-.024f,.024f);
 float y=center?rng.range(.266f,.347f):rng.range(.292f,.411f);
 int col=id==E_chrys||id==E_peony?scheme[score.program%4][rng.pick(4)]:0;
 w.launch(id,cam,x,y,(center?1.067f:rng.range(.6f,.95f))*score.scale,col,rng.range(.91f,1.18f));
 if((n%3==0||large)&&id!=E_meteor&&id!=E_king&&id!=E_love){
   for(float side:{-1.f,1.f})w.launch(E_chrys,cam,.5f+side*.267f,.425f,.513f,scheme[score.program%4][rng.pick(4)],.91f);
 }
 return id==E_love?19.f:large?2.616f:rng.range(.92f,1.33f);
}
bool Show::step(Engine& w,const Lens& cam,double dt,double real){
 if(scheduled&&real>=due)begin(w,cam);
 double end=w.now+dt;
 if(running){
    while(next<=end&&(!deadline||next<deadline)){
       w.step(max(0.,next-w.now));next+=cue(w,cam);
    }
    if(deadline>0&&end>=deadline){
       w.step(max(0.,deadline-w.now));stop(w);w.step(max(0.,end-w.now));return true;
    }
 }
 w.step(max(0.,end-w.now));return false;
}

