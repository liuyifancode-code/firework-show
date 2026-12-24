namespace{
using RGB24=unsigned int;
constexpr RGB24 cream=0xfff5e5,white=0xfafaff,gold=0xf6cf91,amber=0xe9ab61,
 soft=0xc1cbdc,dull=0x9baac2,muted=0x708098,red=0xff6355,paper=0x172136,
 night=0x0b1121,ink=0x271b11,edge=0x394157,glass=0x121b2e;
constexpr RGB24 chips[]={0xfbf2d6,0xffbc57,0xff4546,0xff6598,0x49a3fc,0x46e6ad,0xb884fe,0xe1eef9,0xc097ff};
enum Symbol{Camera,Play,Pause,Record,SoundOn,SoundOff,Photo,Compass,Expand,ExitFull,Album,SettingsCog,Folder,Chevron,Back,ClearIcon,Close,Down,Binocular,Home,Sun,Moon,Pin,Four,Clock,Tick,Heart,HeartFill,Question,View,Skip,Add,Minus,Search,Burst,RecordStop,Calendar,Sliders,Sequencer,Stop,Eye,Keys,Leaf,Save,TargetIcon,Trash};
struct Painter{
 Interface& ui;
 Game& game;Graphics& g;
 Settings& s;
 ID2D1RenderTarget* d;
 ComPtr<ID2D1SolidColorBrush> brush;
 float w,h,t;
 wstring hint;
 Painter(Interface& owner,Game& app):ui(owner),game(app),g(app.g),s(app.cfg),d(owner.recordedLayer?g.filmPlane.Get():g.ui.Get()),w(owner.w),h(owner.h),t(float(game.elapsed)){
    OK(d->CreateSolidColorBrush(D2D1::ColorF(0xffffff),&brush));
 }
 auto color(RGB24 c,float opacity=1){brush->SetColor(D2D1::ColorF(c,sat(opacity)));return brush.Get();}
 void rect(Box b,RGB24 c,float a=1,float r=0){
    if(r>0)d->FillRoundedRectangle(D2D1::RoundedRect(b.rect(),r,r),color(c,a));
    else d->FillRectangle(b.rect(),color(c,a));
 }
 void outline(Box b,RGB24 c,float a=1,float r=0,float stroke=1){
    d->DrawRoundedRectangle(D2D1::RoundedRect(b.rect(),r,r),color(c,a),stroke);
 }
 void gradient(Box b,RGB24 from,RGB24 to,float a=1,float e=1,bool horizontal=false,float radius=0){
    D2D1_GRADIENT_STOP stops[]={{0,D2D1::ColorF(from,sat(a))},{1,D2D1::ColorF(to,sat(e))}};
    ComPtr<ID2D1GradientStopCollection> collection;
    if(FAILED(d->CreateGradientStopCollection(stops,2,&collection)))return;
    auto p0=D2D1::Point2F(b.x,b.y),p1=D2D1::Point2F(horizontal?b.x+b.w:b.x,horizontal?b.y:b.y+b.h);
    ComPtr<ID2D1LinearGradientBrush> band;
    if(SUCCEEDED(d->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(p0,p1),collection.Get(),&band))){
       if(radius)d->FillRoundedRectangle(D2D1::RoundedRect(b.rect(),radius,radius),band.Get());
       else d->FillRectangle(b.rect(),band.Get());
    }
 }
 void glow(float x,float y,float r,RGB24 c,float opacity){
    D2D1_GRADIENT_STOP stops[]={{0,D2D1::ColorF(c,opacity)},{.355f,D2D1::ColorF(c,opacity*.496f)},{1,D2D1::ColorF(c,0.f)}};
    ComPtr<ID2D1GradientStopCollection> collection;
    if(FAILED(d->CreateGradientStopCollection(stops,3,&collection)))return;
    auto pt=D2D1::Point2F(x,y);
    ComPtr<ID2D1RadialGradientBrush> burst;
    if(SUCCEEDED(d->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(pt,{0,0},r,r),collection.Get(),&burst)))d->FillEllipse({pt,r,r},burst.Get());
 }
 void line(float a,float b,float c,float e,RGB24 f,float thick=1,float opacity=1){
    d->DrawLine({a,b},{c,e},color(f,opacity),thick);
 }
 void disk(float x,float y,float r,RGB24 c,float a=1,float stroke=0){
    auto o=D2D1::Ellipse({x,y},r,r);
    if(stroke)d->DrawEllipse(o,color(c,a),stroke);else d->FillEllipse(o,color(c,a));
 }
 void arc(float x,float y,float r,float a,float b,RGB24 c,float alpha=1,float stroke=1.5f){
    int n=int(abs(a-b)*r*.42f)+2;
    auto last=polar(a)*r;
    for(int i=1;i<=n;i++){
       auto v=polar(lerp(a,b,float(i)/n))*r;
       line(x+last.x,y+last.z,x+v.x,y+v.z,c,stroke,alpha);last=v;
    }
 }
 void poly(const vector<V2>& pts,RGB24 tint,float opacity=1,bool solid=true,float pen=1.5f){
    if(pts.size()<2)return;
    ComPtr<ID2D1PathGeometry> geo;ComPtr<ID2D1GeometrySink> sink;
    if(FAILED(g.d2d->CreatePathGeometry(&geo))||FAILED(geo->Open(&sink)))return;
    sink->BeginFigure({pts[0].x,pts[0].y},solid?D2D1_FIGURE_BEGIN_FILLED:D2D1_FIGURE_BEGIN_HOLLOW);
    for(size_t i=1;i<pts.size();i++)sink->AddLine({pts[i].x,pts[i].y});
    sink->EndFigure(solid?D2D1_FIGURE_END_CLOSED:D2D1_FIGURE_END_OPEN);sink->Close();
    if(solid)d->FillGeometry(geo.Get(),color(tint,opacity));else d->DrawGeometry(geo.Get(),color(tint,opacity),pen);
 }
 void label(const wstring& str,Box box,float px=16,RGB24 c=white,int align=0,bool bold=false,float alpha=1,bool latin=false,bool wrap=false){
    if(str.empty())return;
    int key=int(px*10)+bold*10000+latin*20000;
    auto& face=ui.fonts[key];
    if(!face){
       OK(g.dwrite->CreateTextFormat(latin?L"Segoe UI":L"Microsoft YaHei UI",nullptr,bold?DWRITE_FONT_WEIGHT_SEMI_BOLD:DWRITE_FONT_WEIGHT_NORMAL,
          DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,px,L"zh-cn",&face));
       face->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    }
    face->SetTextAlignment(align==1?DWRITE_TEXT_ALIGNMENT_CENTER:align==2?DWRITE_TEXT_ALIGNMENT_TRAILING:DWRITE_TEXT_ALIGNMENT_LEADING);
    face->SetWordWrapping(wrap?DWRITE_WORD_WRAPPING_WRAP:DWRITE_WORD_WRAPPING_NO_WRAP);
    d->DrawTextW(str.c_str(),UINT32(str.size()),face.Get(),box.rect(),color(c,alpha),D2D1_DRAW_TEXT_OPTIONS_CLIP,DWRITE_MEASURING_MODE_NATURAL);
 }
 void center(const wstring& str,Box b,float px=16,RGB24 c=white,bool bold=false,float a=1){label(str,b,px,c,1,bold,a);}
 void image(ID2D1Bitmap* bitmap,Box dest,Box src,float opacity=1){
   if(bitmap)d->DrawBitmap(bitmap,dest.rect(),opacity,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR,src.rect());
 }
 void tile(int i,Box dest,float round=0,float opacity=1,int design=-1){
    if(design<0)design=s.lookFor(i).style;
    if(design==4)design=i==E_liuyang?3:0;
    int cell=i+clamp(design,0,3)*FX_COUNT;
    auto origin=Box{float(cell%16)*192,float(cell/16)*192,192,192};
    if(!round){image((ui.recordedLayer?g.filmTray.Get():g.tray.Get()),dest,origin,opacity);return;}
    ComPtr<ID2D1BitmapBrush> texture;
    auto props=D2D1::BitmapBrushProperties(D2D1_EXTEND_MODE_CLAMP,D2D1_EXTEND_MODE_CLAMP,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);
    if(SUCCEEDED(d->CreateBitmapBrush((ui.recordedLayer?g.filmTray.Get():g.tray.Get()),props,&texture))){
       texture->SetTransform(D2D1::Matrix3x2F::Translation(-origin.x,-origin.y)*D2D1::Matrix3x2F::Scale(dest.w/192,dest.h/192)*D2D1::Matrix3x2F::Translation(dest.x,dest.y));
       texture->SetOpacity(opacity);
       d->FillRoundedRectangle(D2D1::RoundedRect(dest.rect(),round,round),texture.Get());
    }
 }
 void icon(Symbol kind,float x,float y,float px,RGB24 c=white,float alpha=1){
   const float f=px/24.f;
   auto l=[&](float a,float b,float u,float v,float width=1.64f){
      line(x+a*f,y+b*f,x+u*f,y+v*f,c,width*f,alpha);
   };
   auto o=[&](float u,float v,float r,float stroke=1.61f){disk(x+f*u,y+f*v,f*r,c,alpha,stroke*f);};
   auto box=[&](float u,float v,float a,float b,float rad=2){
      outline({x+u*f,y+v*f,a*f,b*f},c,alpha,rad*f,1.55f*f);
   };
   auto path=[&](std::initializer_list<V2> seq,bool fill=false){
      vector<V2> p;for(auto q:seq)p.push_back({x+q.x*f,y+q.y*f});poly(p,c,alpha,fill,1.71f*f);
   };
   switch(kind){
    case Photo:case Camera:
      path({{-9,-6},{-5,-6},{-3,-9},{3,-9},{5,-6},{9,-6},{10,-5},{10,7},{9,8},{-9,8},{-10,7},{-10,-5},{-9,-6}});
      o(0,1,4.25f);o(7,-3,1,0);break;
    case Record:box(-10,-6.6f,13.3f,13.2f,2.2f);path({{3.5f,-2.5f},{9.5f,-6},{9.5f,6},{3.5f,2.5f}});break;
    case RecordStop:case Stop:rect({x-6.6f*f,y-6.6f*f,13.2f*f,13.2f*f},c,alpha,2.2f*f);break;
    case Play:path({{-5,-8},{8.5f,0},{-5,8}},true);break;
    case Pause:l(-3.5f,-7,-3.5f,7,3.45f);l(3.5f,-7,3.5f,7,3.45f);break;
    case SoundOn:case SoundOff:
      path({{-10,-3.5f},{-6,-3.5f},{-.75f,-8},{-.75f,8},{-6,3.5f},{-10,3.5f},{-10,-3.5f}});
      if(kind==SoundOn){arc(x-f,y,6*f,-.73f,.73f,c,alpha,1.62f*f);arc(x-f,y,10.5f*f,-.819f,.819f,c,alpha,1.62f*f);}
      else {l(4,-3,10,3);l(4,3,10,-3);}break;
    case SettingsCog:{
      vector<V2> v;
      for(int i=0;i<=40;i++){
        float r=i%5==1||i%5==2?10.61f:8.16f;V p=polar(tau*i/40)*r*f;
        v.push_back({x+p.x,y+p.z});
      }
      poly(v,c,alpha,false,1.64f*f);o(0,0,3.33f);break;
    }
    case Sliders:l(-9,-5,0,-5);l(5,-5,9,-5);o(2.5f,-5,2.5f);l(-9,5,-5,5);l(0,5,9,5);o(-2.5f,5,2.5f);break;
    case Expand:case ExitFull:for(int a:{-1,1})for(int b:{-1,1}){
      float u=a*(kind==Expand?9.f:3.f),v=b*(kind==Expand?9.f:3.f);
      l(u,v,a*6,v);l(u,v,u,b*6);if(kind==Expand){l(u,v,a*3,v);l(u,v,u,b*3);}else{l(u,v,a*9,v);l(u,v,u,b*9);}
    }break;
    case Four:case Album:for(int a:{-1,1})for(int b:{-1,1})box(a*5.23f-3.69f,b*5.23f-3.69f,7.38f,7.38f,1.56f);break;
    case Compass:o(0,0,9.44f);path({{5,-5},{2.2f,2.2f},{-5,5},{-2.2f,-2.2f},{5,-5}});o(0,0,1,0);break;
    case Binocular:case View:case Eye:
      path({{-10,0},{-7.1f,-3.71f},{-3.4f,-6.14f},{0,-7},{3.4f,-6.14f},{7.1f,-3.71f},{10,0},{7.1f,3.71f},{3.4f,6.14f},{0,7},{-3.4f,6.14f},{-7.1f,3.71f},{-10,0}});
      o(0,0,3.24f);break;
    case Close:l(-6.35f,-6.35f,6.35f,6.35f);l(-6.35f,6.35f,6.35f,-6.35f);break;
    case Chevron:path({{-3,-6},{3,0},{-3,6}});break;
    case Back:path({{3,-6},{-3,0},{3,6}});break;
    case Down:path({{-5,-2},{0,3},{5,-2}});break;
    case Clock:o(0,0,9);path({{0,-5},{0,.25f},{3.71f,3.1f}});break;
    case Sun:o(0,0,4.6f);for(int i=0;i<8;i++){V a=polar(i*tau/8);l(7*a.x,7*a.z,10*a.x,10*a.z);}break;
    case Moon:arc(x,y,8.94f*f,-2.01f,1.91f,c,alpha,1.71f*f);arc(x-7.5f*f,y-.52f*f,8.47f*f,-1.16f,1.14f,c,alpha,1.71f*f);break;
    case Pin:o(0,-2.36f,2.49f);arc(x,y-2.4f*f,7.1f*f,2.59f,6.83f,c,alpha,1.56f*f);path({{-6.1f,1.25f},{0,10},{6.1f,1.25f}});break;
    case Tick:path({{-7,.06f},{-2,5.24f},{7.33f,-5.64f}});break;
    case Heart:case HeartFill:{
      vector<V2> p;for(int i=0;i<=42;i++){float a=tau*i/42;float b=sinf(a);p.push_back({x+9.38f*f*b*b*b,y-(13*cosf(a)-5*cosf(2*a)-2*cosf(3*a)-cosf(4*a)+2)*.589f*f});}
      poly(p,c,alpha,kind==HeartFill,1.53f*f);break;
    }
    case Add:l(0,-7,0,7);[[fallthrough]];
    case Minus:l(-7,0,7,0);break;
    case Search:o(-1.54f,-1.54f,6.89f);l(3.53f,3.53f,9.37f,9.37f,1.92f);break;
    case Burst:
      for(int i=0;i<14;i++){
         auto a=polar(tau*i/14);
         float b=i%2==0?9.41f:6.65f;
         l(2.784f*a.x,2.784f*a.z,b*a.x,b*a.z,1.38f);o((b+1.94f)*a.x,(b+1.94f)*a.z,.832f,0);
      }
      o(0,0,1.45f,0);break;
    case Sequencer:
      box(-9,-9,18,18,3.44f);path({{-2.5f,-4},{4.29f,0},{-2.5f,4}},true);break;
    case Calendar:box(-9,-7,18,16);l(-4.5f,-10,-4.5f,-4);l(4.5f,-10,4.5f,-4);l(-9,-2,9,-2);
      o(-4,2,1,0);o(0,2,1,0);o(4,2,1,0);o(-4,5.6f,1,0);break;
    case Question:o(0,0,9.62f);arc(x,y-2.54f*f,3.08f*f,-3.12f,1.21f,c,alpha,1.57f*f);l(.92f,.02f,0,2.39f);o(0,5.34f,1,0);break;
    case ClearIcon:case Trash:l(-9,-5.63f,9,-5.63f);l(-3,-8,3,-8);path({{-6.66f,-4.72f},{-5.373f,8.45f},{5.373f,8.45f},{6.66f,-4.72f}});l(-2,-2,-2,5);l(2,-2,2,5);break;
    case Folder:path({{-10,-7},{-3,-7},{0,-4},{9,-4},{9,7},{-10,7},{-10,-7}});l(-10,-1,9,-1);break;
    default:o(0,0,8.53f);o(0,0,3.96f);break;
   }
 }
 bool hit(Box b,Act action,int id=0,const wstring& tooltip=L""){
    ui.hits.push_back({b,action,id,tooltip});
    return !game.isLooking()&&b.contains(ui.x,ui.y);
 }
 bool action(Box b,const wstring& text,Act actionId,int id=0,bool primary=false,bool selected=false,float px=16){
    bool hot=hit(b,actionId,id);
    if(primary){
       gradient(b,hot?0xffedd1:0xffdfad,hot?0xfcd595:0xedb974,1,1,false,9);
       outline(b,cream,.65f,9);
    }else{
       rect(b,selected?0x734d30:hot?0x394961:0x25334d,selected?.41f:hot?.771f:.555f,8);
       outline(b,selected?amber:hot?soft:edge,selected?.85f:hot?.55f:.36f,8);
    }
    center(text,b,px,primary?ink:selected?gold:hot?white:soft,primary||selected);
    return hot;
 }
 void circleBtn(float x,float y,float side,Symbol symbol,Act actionId,const wstring& tip,int id=0,bool active=false){
    Box b{x-side*.5f,y-side*.5f,side,side};
    bool over=hit(b,actionId,id,tip);
    if(active||over)disk(x,y,side*.47f,active?amber:white,over?.164f:.113f);
    icon(symbol,x,y,side*.514f,active?gold:over?white:cream,.985f);
 }
 void divider(float x,float y,float width){line(x,y,x+width,y,edge,1,.7f);}
 void slider(float x,float y,float width,int id){
    float v=field(game,id);auto range=values[id];bool clock=id==ClockTime||id==AlarmTime;
    wstring value=clock?hhmm(int(v)):id==Wind?fmt(L"%+.1f m/s",v):id==Gap?fmt(L"%.1f 秒",v):fmt(L"%d%%",int(v*100+.5f));
    float offset=clock?88:89,end=clock?75:id==Wind?92:67;
    Box track{x+offset,y+1,width-offset-end,31};
    bool hover=hit(track,Act::Slider,id);
    label(range.name,{x,y,offset-5,32},15,soft);
    label(value,{track.x+track.w+3,y,end-3,32},15.6f,cream,2,true);
    float a=sat((v-range.a)/(range.b-range.a));
    rect({track.x,track.cy()-2,track.w,4},0x3d4960,1,2);
    rect({track.x,track.cy()-2,track.w*a,4},amber,.99f,2);
    float knob=track.x+track.w*a;
    if(hover||ui.sliding&&ui.sliding->arg==id)disk(knob,track.cy(),11,gold,.22f);
    disk(knob,track.cy(),5.57f,gold);disk(knob,track.cy(),3.26f,cream);
 }
 void flag(float x,float y,float width,int opt){
    bool on=option(s,opt);Box button{x,y,width,34};
    bool hover=hit(button,Act::Toggle,opt);
    label(options[opt],{x,y,width-43,34},15.7f,hover?white:soft);
    rect({x+width-38,y+7,38,20},on?amber:0x374159,hover?1:.92f,10);
    disk(x+width-(on?10:28),y+17,7.21f,on?ink:soft);
 }
 void input(Box b,bool search){
    bool hot=hit(b,search?Act::Find:Act::Wish);
    bool focus=ui.editing==(search?Input::Search:Input::Wish);
    wstring value=search?ui.query:s.wish;
    rect(b,night,.79f,8);outline(b,focus?gold:hot?soft:edge,focus?1:.83f,8);
    if(search)icon(Search,b.x+19,b.cy(),18,focus?gold:dull);
    auto labelBox=Box{b.x+(search?35:14),b.y,b.w-(search?69:51),b.h};
    auto hint=search?L"搜索名称或效果":L"输入祝福，最多 8 个字";
    label(value.empty()&&!focus?hint:value+(focus&&fmod(t,1)<.54f?L"│":L""),labelBox,15.5f,value.empty()&&!focus?dull:white);
    if(focus)ui.storeIME(game.hwnd,labelBox.x+min(labelBox.w-3,float(value.size()*15)),b.y+4);
    if(!value.empty())circleBtn(b.x+b.w-18,b.cy(),30,Close,search?Act::ClearFind:Act::EraseWish,L"清空输入");
 }
 void panel(float x,float y,float width,float height,const wstring& title,const wstring& sub,Symbol mark,bool close=true){
   rect({0,0,w,h},0x040917,ui.page==Page::Exit?.62f:.264f);
   Box body{x,y,width,height};hit(body,Act::ClickBody);
   for(int i=1;i<=7;i++)rect(body.inset(-2.37f*i),0x020612,.034f,18+i);
   gradient(body,0x1d2a41,0x0c1323,.981f,.985f,false,19);
   outline(body,0x637087,.66f,19,1.05f);
   gradient({x+24,y+.24f,width-48,1},gold,edge,.682f,.019f,true);
   if(mark==Burst)icon(mark,x+41,y+43,33,gold);else icon(mark,x+41,y+43,26,gold);
   label(title,{x+67,y+14,width-130,36},23,cream,0,true);
   label(sub,{x+68,y+49,width-116,22},13.4f,dull);
   if(close)circleBtn(x+width-38,y+41,43,Close,Act::Close,L"返回  Esc");
 }
 void top();
 void footer();
 void library();
 void scene();
 void guide();
 void view();
 void show();
 void settings();
 void effect();
 void help();
 void recorder();
 void recStatus();
 void exit();
 void draw();
};
}
#include "hud.inl"
#include "panels.inl"
#include "guide.inl"
#include "studio.inl"
void Interface::paintRecording(Game& game){
 game.g.makeFilmPlane();
 // Draw the in-world controls on a second target after the monitor was
 // presented. No desktop, menus, countdown or capture indicator are copied.
 Interface layer;
 layer.recordedLayer=true;layer.x=layer.y=-800;
 layer.fonts=fonts;layer.paint(game);
}
void Interface::paint(Game& game){
 auto target=recordedLayer?game.g.filmPlane.Get():game.g.ui.Get();
 if(!target)return;
 const auto& size=recordedLayer?game.g.finalImage:game.g.window;
 scale=min(size.w/1440.f,size.h/810.f);
 w=size.w/scale;h=size.h/scale;
 target->BeginDraw();
 target->SetTransform(D2D1::Matrix3x2F::Scale(scale,scale));
 hits.clear();
 try{
    Painter painter(*this,game);painter.draw();
    if(!recordedLayer)painter.recStatus();
 }catch(...){target->EndDraw();throw;}
 HRESULT result=target->EndDraw();
 if(result==D2DERR_RECREATE_TARGET){
    check(result,"Direct2D target lost");
 }else OK(result);
}

