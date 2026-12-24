// "城堡星愿" — a 30 s mirror score. u measures the distance from the central
// spire. Some pairs are rolled across the lake, others ignite together.
static float castleCue(Engine& w,const Lens& cam,const Settings& score,int n){
 struct Beat {float at;int fx;float u,y,size;int style,left,right;float roll;int bell=-1;};
 static constexpr Beat bars[]={
    { .00f,E_chrys,    .201f,.246f,.847f,1,1,1,.042f,0},
    { .21f,E_peony,    .092f,.194f,.537f,0,3,6,.047f},
    { .42f,E_pistil,   .331f,.336f,.641f,0,4,3,.061f,4},
    { .76f,E_chrys,    .139f,.362f,.492f,1,4,1,.042f,7},
    {1.89f,E_pistil,   0,.149f,.717f,0,0,0,0,12},
    {2.22f,E_thousand, .273f,.325f,.696f,0,1,1,.076f},
    {3.67f,E_butterfly,.206f,.274f,.766f,0,3,6,.089f,9},
    {4.30f,E_peony,    .337f,.359f,.476f,3,6,3,.073f,7},
    {4.84f,E_palm,     .121f,.337f,.596f,2,1,1,.157f},
    {5.76f,E_chrys,    .313f,.251f,.778f,3,3,6,.102f,4},
    {6.34f,E_saturn,   .152f,.199f,.729f,0,7,7,.064f},
    {7.97f,E_meteor,   0,.272f,.973f,0,4,4,0,2},
    {8.40f,E_chrys,    .34f,.401f,.534f,0,4,4,.075f},
    {9.13f,E_peony,    .231f,.321f,.694f,1,8,8,.081f,5},
    {9.84f,E_cross,    .114f,.213f,.626f,0,7,7,.067f},
    {11.22f,E_pistil,  0,.172f,.784f,1,4,4,0,9},
    {11.74f,E_willow,  .254f,.249f,.693f,0,7,7,.156f},
    {13.63f,E_peony,   .157f,.262f,.574f,2,3,3,.055f,7},
    {14.16f,E_heart,   .261f,.272f,.831f,0,3,3,.024f,12},
    {14.65f,E_chrys,   .352f,.385f,.494f,2,1,1,.081f},
    {15.42f,E_heart,   0,.157f,.649f,2,3,3,0,11},
    {16.26f,E_thousand,.158f,.347f,.521f,2,6,6,.116f},
    {17.71f,E_crown,   .264f,.251f,.794f,0,1,1,.126f,7},
    {18.61f,E_pistil,  .129f,.202f,.737f,0,0,0,.231f},
    {19.82f,E_titan,   .207f,.225f,.766f,0,1,1,.062f,0},
    {20.76f,E_chrys,   .346f,.365f,.527f,1,1,1,.039f,4},
    {21.11f,E_chrys,   .259f,.313f,.62f,1,3,3,.021f,7},
    {21.46f,E_chrys,   .175f,.248f,.746f,1,4,4,.04f,9},
    {21.83f,E_chrys,   .094f,.197f,.561f,1,7,7,.018f,12},
    {22.63f,E_crown,   .216f,.178f,.881f,1,1,1,.065f,16},
    {23.21f,E_thousand,.307f,.312f,.722f,0,1,1,.061f},
    {24.01f,E_peony,   .13f,.276f,.659f,1,3,3,.107f},
    {24.69f,E_pistil,  0,.176f,.822f,0,0,0,0,12},
    {25.01f,E_chrys,   .298f,.219f,.862f,2,7,7,.077f},
    {25.58f,E_star,    .149f,.236f,.583f,1,1,1,.041f,7},
 };
 if(n>=int(std::size(bars)))return parkDuration;
 Beat b=bars[n];float scale=b.size*score.scale;
 w.design=score.style==4?b.style:score.style;
 w.accent=score.accent;
 bool paired=b.u>.001f;
 int hue=score.hue?score.hue:b.left;
 float depth=b.u>.27f?1.02f:b.u<.13f?1.226f:1.139f;
 w.launch(b.fx,cam,.5f-b.u,b.y,scale,hue,depth);
 if(paired){
    int other=score.hue?score.hue:b.right;
    w.after(b.roll,[&w,b,cam,scale,other,depth]{
       w.launch(b.fx,cam,.5f+b.u,b.y,scale,other,depth);
    },true);
 }
 if(b.bell>=0)w.sound(Sound::Bell,cam.at(.5f,.41f,105),.48f,powf(2.f,(b.bell-5)/12.f));
 return n+1<int(std::size(bars))?bars[n+1].at-b.at:parkDuration;
}
