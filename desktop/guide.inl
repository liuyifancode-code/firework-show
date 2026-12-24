namespace {
void Painter::guide(){
 using namespace hetou;
 const float width=705,height=760,x=w-width-35,y=(h-height)*.5f;
 panel(x,y,width,height,L"河头老街  /  夜游导览",L"单击地点直接前往。地图上的青色箭头表示你的位置和朝向。",Compass);
 const Box map{x+27,y+90,246,560};
 gradient(map,0x182d3c,0x131e30,1,1,false,14);
 outline(map,0x6c8990,.47f,14);
 auto mx=[&](float a){return map.cx()+a*2.62f;};
 auto my=[&](float z){return y+589-z*.951f;};
 const auto water=0x164357;
 rect({mx(-18),my(498),94.32f,my(8)-my(498)},water,1,12);
 disk(map.cx(),my(476),49,water);
 arc(map.cx(),my(476),40,pi,2*pi,0x699997,.46f,1.4f);
 center(L"惠  丰  湖",{map.cx()-47,my(476)-27,94,26},14.2f,0xb0ddd6,true);
 for(int side:{-1,1}){
    float a=mx(side*24.f);
    line(a,my(north),a,my(1),amber,2,.51f);
    for(int i=0;i<towerCount;i++){
       float z=towerZ(i),k=mx(side*19.f);
       rect({k-2,my(z)-2.5f,4,5},amber,.77f,1);
       if(i%3)rect({mx(side*32.f)-6,my(z)-3.5f,12,7},0x946949,.69f,2);
    }
    for(float z:bridges)line(map.cx(),my(z),a,my(z),amber,2,.65f);
    line(map.cx(),my(2),a,my(2),amber,2,.63f);
    for(int i=0;i<31;i++){
       float z=my(21+i*14.6f);
       line(map.cx()+side*11,z,map.cx()+side*11,z-6,0x74c1c3,1.7f,.76f);
    }
 }
 for(int i=0;i<4;i++){
    float b=my(bridges[i]);
    rect({mx(-18),b-4,94.32f,8},i==0?0xd05a47:0xb99062,.95f,4);
    if(i==3)rect({map.cx()-19,b-7,38,14},amber,.97f,3);
 }
 for(float z:quays)rect({mx(-22),my(z)-6,25,12},0x479da5,.97f,3);
 float ax=x+293;
 auto here=game.player.feet;
 for(int i=0;i<int(std::size(stops));i++){
    auto& spot=stops[i];
    Box row{ax,y+91+50.8f*i,384,45};
    V q={spot.x,here.y,spot.z};
    float dist=len(q-here);
    bool port=spot.x== -16.5f;
    auto tone=port?0x88e2dc:gold;
    float px=mx(spot.x),py=my(spot.z);
    bool hover=hit(row,Act::Visit,i);
    hover=hit({px-14,py-14,28,28},Act::Visit,i,spot.name)||hover;
    rect(row,hover?0x37455a:0x080e20,hover?.98f:.43f,9);
    if(hover||dist<5)outline(row,tone,.71f,9);
    center(fmt(L"%02d",i+1),{ax+6,row.y,33,45},14.5f,tone,true);
    label(spot.name,{ax+47,row.y,138,45},15.85f,cream,0,true);
    label(spot.note,{ax+180,row.y,186,45},13.3f,soft);
    icon(Chevron,ax+365,row.cy(),15,tone);
    if(hover)glow(px,py,38,tone,.54f);
    disk(px,py,12,hover?tone:night);
    disk(px,py,12,tone,.93f,1.46f);
    center(to_wstring(i+1),{px-12,py-12,24,24},13.1f,hover?night:tone,true);
 }
 const float px=mx(here.x),py=my(here.z),sn=sinf(game.player.yaw),co=cosf(game.player.yaw);
 auto point=[&](float a,float b){return V2{px+co*a+sn*b,py+sn*a-co*b};};
 disk(px,py,10,night,.88f);
 poly({point(0,13),point(8,-9),point(0,-5),point(-8,-9)},0x6ffff2,1,true);
 divider(x+28,y+665,width-56);
 int dock=game.atDock();
 if(game.aboard||dock>=0){
    label(game.aboard?L"正在乘船  ·  随时可以回到最近的码头":L"已抵达码头  ·  在船上可以自由转动镜头",{x+29,y+680,330,49},14.8f,soft);
    action({x+365,y+681,153,47},game.aboard?L"上岸    U":L"乘船    U",Act::Board,0,true);
 }else{
    label(L"西岸有三个码头，到岸边按 U 乘船。按 N 在空地点烟花。",{x+30,y+680,469,49},15,soft);
 }
 action({x+531,y+681,145,47},L"返回    L",Act::Close,0,dock<0&&!game.aboard);
}
}
