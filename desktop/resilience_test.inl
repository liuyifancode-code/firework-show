// Audit only. A private COM marker tracks actual object retirement, which is
// independent of the driver's choice to cache freed VRAM.
struct Retirement final : IUnknown{
 std::atomic_ulong refs{1};
 std::shared_ptr<std::atomic_int> count;
 explicit Retirement(std::shared_ptr<std::atomic_int> n):count(n){}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid,void** ptr)override{
    if(!ptr)return E_POINTER;
    *ptr=nullptr;
    if(!IsEqualIID(iid,__uuidof(IUnknown)))return E_NOINTERFACE;
    *ptr=static_cast<IUnknown*>(this);AddRef();return S_OK;
 }
 ULONG STDMETHODCALLTYPE AddRef()override{return ++refs;}
 ULONG STDMETHODCALLTYPE Release()override{
    auto next=--refs;
    if(!next){++(*count);delete this;}
    return next;
 }
};
void Audit::resilience(){
 auto& g=app.g;auto& c=app.cfg;
 c={};c.sync=false;app.active=true;app.reset(true);
 auto frames=[&](int n){
    for(int i=0;i<n;++i){
       if(app.film.alive&&!app.film.stopping&&!app.film.waitForSpace(g.moviePending))break;
       app.guardedFrame([&]{app.frameTick(1./30,wallTime());});
    }
 };
 auto testFault=[&](HRESULT code){
    int before=app.recoveries;
    app.guardedFrame([&]{
       if(code==S_OK)throw std::runtime_error("Audit: one failed draw");
       check(code,"Audit: injected graphics failure");
    });
    checkThat(app.recoveries==before+1&&app.ready&&g.ui&&g.logo&&g.tray&&g.placesMap&&
       g.pyramid[5].srv&&g.indices&&g.finalImage.tex&&g.hdr.rtv&&g.scene.id==c.scene&&
       SUCCEEDED(g.device->GetDeviceRemovedReason()),"Device, chain, views, textures, targets and geometry recreated");
 };
 frames(6);c.filmHUD=true;press(VK_F9);frames(45);
 auto previousClip=app.lastMovie;
 checkThat(app.film.alive&&app.acceptedFrames()==45&&!fs::exists(previousClip)&&g.filmPlane,"45 frames via Present and recording layer, unfinished file is not published");
 double simulation=app.fireworks.now;
 auto stars=app.fireworks.stars.size();
 auto before=app.g.pixels();
 testFault(DXGI_ERROR_DEVICE_RESET);
 auto after=app.g.pixels();
 checkThat(app.fireworks.now==simulation&&app.fireworks.stars.size()==stars&&stars>0&&before.size()==after.size()&&g.litCount>200,"Recreating the device preserves stars, clock and active show");
 checkThat(!app.film.alive&&!app.film.failed&&fs::exists(previousClip)&&fs::file_size(previousClip)>90000&&!g.filmWidth&&!g.filmPlane,"Device reset finalizes MP4 and releases the recording plane");
 capture(L"after-reset");
 c.filmHUD=false;press(VK_F9);frames(35);press(VK_F9);app.finishMovie(true);
 checkThat(app.film.queued==35&&!app.film.failed&&app.lastMovie!=previousClip&&fs::file_size(app.lastMovie)>80000,"Recording starts again on the new device");
 c.sensitivity=1.31f;app.setTime(1286);app.look(51,-29);
 movement('D',.34f);
 auto feet=app.player.feet;float yaw=app.player.yaw;
 c.delay=2;app.play();auto due=app.show.due;
 testFault(D2DERR_RECREATE_TARGET);
 checkThat(app.show.scheduled&&app.show.due==due&&c.minute==1286&&c.sensitivity==1.31f&&
           len(feet-app.player.feet)<.0001f&&yaw==app.player.yaw,"Direct2D target loss preserves player, sensitivity, clock, camera and schedule");
 app.stop(true);c={};c.effect=E_fountain;c.sync=false;
 app.reset(false);press('N');frames(5);interact();frames(5);
 primary(true);frames(34);primary(false);frames(4);
 if(app.close.boxes.empty()){checkThat(false,"Placed a local fountain before a failed draw");return;}
 auto ignition=app.close.boxes.front().ignited;
 // The next incident is a separate one, beyond the retry window.
 app.lastFault=seconds()-31;
 testFault(S_OK);
 checkThat(ignition>=0&&app.close.active&&app.close.any()&&app.close.boxes.front().ignited==ignition&&
    !app.close.pushing()&&!app.nearButton,"A failed frame keeps a lit fuse but releases held input");
 frames(3);auto start=app.player.feet;movement('S',1.02f,true);frames(62);
 checkThat(len(start-app.player.feet)>1.3f&&app.close.any()&&app.close.boxes.front().fired()&&g.litCount>0,"Walk and see previously lit sparks after recovery");
 capture(L"after-fuse");
 app.reset(true);c.third=true;app.steer=true;frames(3);
 auto decodePNG=[&](const fs::path& saved){
    ComPtr<IWICBitmapDecoder> decoder;OK(g.wic->CreateDecoderFromFilename(saved.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder));
    ComPtr<IWICBitmapFrameDecode> raw;OK(decoder->GetFrame(0,&raw));
    ComPtr<IWICFormatConverter> converter;OK(g.wic->CreateFormatConverter(&converter));
    OK(converter->Initialize(raw.Get(),GUID_WICPixelFormat32bppBGRA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
    UINT w,h;OK(converter->GetSize(&w,&h));vector<uint8_t> readback(size_t(w)*h*4);
    OK(converter->CopyPixels(nullptr,w*4,UINT(readback.size()),readback.data()));
    auto expected=g.pixels();
    auto range=std::minmax_element(readback.begin(),readback.end());
    report<<"PNG "<<w<<"x"<<h<<" "<<utf8(saved.filename().wstring())<<"\n";
    return w==g.hdr.w&&h==g.hdr.h&&*range.second-*range.first>128&&readback==expected;
 };
 for(int i=0;i<6;i++)press(VK_F12);
 checkThat(app.snapshot==6,"Six F12 presses queued");
 vector<fs::path> saved;
 for(int i=0;i<6;i++){
    c.res=(i==2||i==3)?3840:2560;
    if(i==4){app.resizeW=1408;app.resizeH=880;}
    if(i==5){app.resizeW=1920;app.resizeH=1080;}
    frames(1);
    checkThat(!app.lastPhoto.empty()&&fs::exists(app.lastPhoto)&&std::find(saved.begin(),saved.end(),app.lastPhoto)==saved.end()&&decodePNG(app.lastPhoto),"PNG from F12 matches every BGRA byte with no stale frames");
    saved.push_back(app.lastPhoto);
 }
 checkThat(app.captureCount==6&&!app.snapshot,"Every queued screenshot committed once");
 auto markerCount=std::make_shared<std::atomic_int>(0);
 int attached=0;
 auto watch=[&](ID3D11DeviceChild* resource){
    constexpr GUID marker={0x52983778,0xa9c2,0x434b,{0xb9,0x79,0x2b,0x3,0xa3,0x8f,0x55,0xee}};
    auto value=new Retirement(markerCount);
    HRESULT h=resource->SetPrivateDataInterface(marker,value);
    value->Release();OK(h);++attached;
 };
 auto memory=[&]()->uint64_t{
    ComPtr<IDXGIDevice> dx;OK(g.device.As(&dx));
    ComPtr<IDXGIAdapter> a;OK(dx->GetAdapter(&a));
    ComPtr<IDXGIAdapter3> adapter;if(FAILED(a.As(&adapter)))return 0;
    DXGI_QUERY_VIDEO_MEMORY_INFO usage{};
    return SUCCEEDED(adapter->QueryVideoMemoryInfo(0,DXGI_MEMORY_SEGMENT_GROUP_LOCAL,&usage))?usage.CurrentUsage:0;
 };
 app.stop(true);
 auto bloom=g.pyramid[0].tex.Get();auto reflection=g.reflection.tex.Get();
 bool same=true;
 for(int cycle=0;cycle<5;cycle++){
    for(int i=0;i<placeCount;i++){
       watch(g.verts.Get());watch(g.indices.Get());
       if(g.gardenArt)watch(g.gardenArt.Get());
       if(g.gardenShade.srv)watch(g.gardenShade.srv.Get());
       if(g.gardenShade.tex)watch(g.gardenShade.tex.Get());
       if(g.loadedTerrain!=(i>=3?1:i)){watch(g.maps[0].Get());watch(g.maps[1].Get());}
       app.changeScene(i);frames(2);
       int size=i==hetouScene?3072:i==parkScene?2048:0;
       same&=g.gardenShade.w==size&&bool(g.gardenArt)==bool(size)&&bool(g.gardenShade.srv)==bool(size);
       same&=g.scene.id==i&&g.pyramid[0].tex.Get()==bloom&&g.reflection.tex.Get()==reflection;
    }
    g.waitGPU();g.ctx->Flush();
    report<<"ROUND "<<cycle+1<<" local GPU bytes "<<memory()<<" retired "<<markerCount->load()<<"/"<<attached<<"\n";
    report.flush();
 }
 g.waitGPU();
 checkThat(same&&markerCount->load()==attached&&attached>=10*placeCount,"35 switches reuse post effects and release obsolete meshes, terrain, scene atlases and shadow maps");
 auto simulate=[&](double dt,int n){for(int i=0;i<n;i++)app.adjustQuality(dt);};
 app.requestedQuality=-1;app.requestedRes=0;
 c.res=3840;c.quality=2;c.autoQuality=true;app.qualityGrace();
 simulate(1./60,900);simulate(.12,5);simulate(1./60,700);
 checkThat(c.res==3840&&c.quality==2,"Smooth rendering and brief spikes retain 4K");
 app.paused=true;simulate(.1,100);app.paused=false;
 app.active=false;simulate(.1,100);app.active=true;
 app.ui.open(Page::Library);simulate(.1,100);app.ui.open(Page::None);
 app.movieCountdown=1;simulate(.1,100);app.movieCountdown=0;
 app.resizeW=1440;simulate(.1,100);app.resizeW=0;
 checkThat(c.res==3840&&c.quality==2,"No downgrade in background, menus, pause, capture countdown, or resize");
 simulate(.05,155);
 checkThat(c.res==2560&&c.quality==2,"Sustained 20 FPS reduces 4K to 2K first");
 frames(1);simulate(.05,220);
 checkThat(c.res==2560&&c.quality==1,"Continuing load reduces reflection and shadow map resolution");
 simulate(.1,310);frames(1);
 checkThat(c.res==2560&&c.quality==0&&g.hdr.w==2560&&g.hdr.h==1440&&g.shadows[0].w==1024&&c.shadow&&c.reflect,"Quality floor retains 2K, light and shadows");
 app.save();c={};app.load();
 checkThat(c.res==3840&&c.quality==2,"Auto adjustment does not overwrite manual preferences");
 c.autoQuality=false;simulate(.1,300);
 checkThat(c.res==3840&&c.quality==2,"Players can turn off adaptation");
 c={};c.sync=false;app.requestedRes=0;app.requestedQuality=-1;
 app.lastFault=seconds()-31;
 testFault(DXGI_ERROR_DEVICE_REMOVED);
 frames(2);checkThat(app.recoveries==4&&!app.closing&&app.locking&&g.hdr.w==2560,"Device removal permits continued play");
 for(auto& f:fs::directory_iterator(outputPath()))if(f.path().filename().wstring().find(L".writing-")!=wstring::npos)checkThat(false,"Unfinished gallery entry");
}
