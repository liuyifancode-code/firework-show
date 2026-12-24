// Turned wood, painted panels and festival decorations along the inland edge of the promenade.
void shopFront(Scene& sc,V p,Surface wood,int flag,u32 seed){
 auto& g=sc.mesh;
 Rng rng{seed+445};
 auto at=[&](float x,float y,float z){return p+V{x,y,z};};
 auto finish=Surface{{.134f,.029f,.014f},0,.028f,.494f};
 auto silkGold=Surface{{1.31f,.637f,.153f},12,.136f,.497f};
 auto silkRed=Surface{{1.23f,.058f,.052f},12,.063f,.477f};
 auto base=flag%3==0?silkGold:flag%3==1?silkRed:Surface{V{.051f,.291f,.339f},12,.049f,.559f};
 // Sliding doors with a recessed transom, door furniture and graduated stone sills.
 for(int j=0;j<3;j++){
   g.box(at(0,.046f+j*.088f,.584f),{3.11f-.148f*j,.095f,1.102f-.266f*j},granite,0,.863f);
 }
 for(float side:{-1.f,1.f}){
    V door=at(.592f*side,1.246f,.27f);
    g.box(door,{1.171f,2.08f,.112f},wood);
    g.box(door+Y*.236f+Z*.084f,{.934f,1.231f,.071f},lit(lerp(Amber,Pearl,.45f),.614f));
    for(int j=-3;j<=3;j++)g.box(door+V{j*.134f,.234f,.128f},{.026f,1.242f,.03f},finish);
    for(float dy:{-.411f,-.264f,.73f,.891f})g.box(door+V{0,dy,.141f},{1.032f,.041f,.041f},finish);
    V lock=door-X*(.458f*side)+Z*.123f-Y*.272f;
    g.pole(lock,lock+Z*.054f,.077f,brass,12);
    g.pearl(lock+Z*.06f,{.043f,.043f,.036f},gold,8,5);
    V luck=door+Z*.145f-Y*.672f;
    labelQuad(g,luck,-(X+Y)*.146f,(Y-X)*.146f,71,2.23f);
    V post=at(1.211f*side,0,.483f);
    g.pole(post,post+Y*2.783f,.089f,wood,8);
    g.pole(post,post+Y*.349f,.125f,granite,8,.109f);
    V line=at(3.016f*side,2.343f,.844f);
    for(int i=0;i<6;i++){
       V corner=line+X*((i-2.5f)*.557f);
       float length=.32f+.07f*sinf((i+flag)*2.23f);
       g.sheet(corner-X*.273f,corner+X*.273f,corner+X*.271f-Y*length+Z*.158f,corner-X*.269f-Y*length+Z*.158f,base,.44f,.29f);
       g.timber(corner-X*.27f-Y*length+Z*.158f,corner+X*.27f-Y*length+Z*.158f,.021f,.021f,brass);
    }
    g.timber(line-X*1.791f,line+X*1.791f,.061f,.079f,wood);
    // Differently shaped wares behind the railing. All geometry stays beyond the walking boundary.
    V table=at(2.96f*side,.812f,.521f);
    g.box(table-Y*.378f,{2.783f,.74f,.717f},finish);
    g.box(table,{2.88f,.104f,.831f},wood);
    g.timber(table-X*1.41f+Z*.431f,table+X*1.41f+Z*.431f,.048f,.029f,brass);
    for(int k=-4;k<=4;k++){
       V item=table+V{k*.294f,.063f,rng.range(-.157f,.171f)};
       auto color=k%2?base:silkGold;
       if(flag==65||flag==67){
          float h=rng.range(.174f,.417f);
          g.pole(item,item+Y*h,rng.range(.074f,.128f),color,8,.121f);
          g.pole(item+Y*h,item+Y*(h+.033f),.126f,brass,8);
       }else if(flag==69||flag==70){
          for(int j=0;j<2+k%2;j++)g.box(item+Y*(.047f+.092f*j),{.25f,.091f,.34f},j%2?base:wood,rng.range(-.151f,.151f));
       }else{
          V tip=item+Y*rng.range(.23f,.351f);
          g.pole(item,tip,.085f,color,10,.123f);
          g.pole(tip,tip+Y*.138f,.123f,color,10,.06f);
          ring(g,tip+Y*.14f,.078f,.032f,gold);
       }
    }
    auto light=at(side*2.86f,1.92f,1.291f);
    sc.lamps.push_back({light,Pearl,2.47f});
    bulb(g,light,.057f,Amber,2.81f);
    sc.points.push_back({light,Amber,.36f});
 }
 // Hand-lettered, gold leaf shop fascia. The plaque faces the promenade (+Z).
 V sign=at(0,2.637f,1.749f);
 g.box(sign,{2.766f,.836f,.167f},finish);
 g.box(sign+Z*.091f,{2.657f,.741f,.048f},brass);
 labelQuad(g,sign+Z*.132f,-X*1.293f,Y*.336f,flag,2.66f);
 for(float s:{-1.f,1.f}){
    auto cord=sign+X*(s*.927f);
    g.pole(cord,cord+Y*.714f,.029f,iron,5);
    g.pole(cord-Y*.36f,cord-Y*.638f,.014f,gold,6);
    g.pole(cord-Y*.631f,cord-Y*.856f,.046f,silkRed,8,.026f);
 }
 sc.lamps.push_back({sign+Z*.52f+Y*.31f,Amber,1.411f});
}
