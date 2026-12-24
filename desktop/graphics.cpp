#include "graphics.h"
#include "capture.h"
#include "resource_ids.h"
#include <thread>
extern "C" {
 __declspec(dllexport) DWORD NvOptimusEnablement=1;
 __declspec(dllexport) int AmdPowerXpressRequestHighPerformance=1;
}
namespace {
struct Blob {
 BYTE* data;DWORD size;
 explicit Blob(int id){
   HRSRC h=FindResourceW(nullptr,MAKEINTRESOURCEW(id),RT_RCDATA);
   if(!h)throw std::runtime_error("Missing embedded resource "+std::to_string(id));
   data=(BYTE*)LockResource(LoadResource(nullptr,h));size=SizeofResource(nullptr,h);
 }
};
constexpr DXGI_FORMAT hdrFmt=DXGI_FORMAT_R16G16B16A16_FLOAT;
constexpr DXGI_FORMAT screenFmt=DXGI_FORMAT_B8G8R8A8_UNORM;
}
void Graphics::init(HWND win,bool software) {
 hwnd=win;
 ComPtr<IDXGIFactory2> dx;
 OK(CreateDXGIFactory2(0,IID_PPV_ARGS(&dx)));
 const D3D_FEATURE_LEVEL levels[]={D3D_FEATURE_LEVEL_11_1,D3D_FEATURE_LEVEL_11_0};
 auto tryDevice=[&](IDXGIAdapter1* gpu,D3D_DRIVER_TYPE type){
   return D3D11CreateDevice(gpu,type,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,levels,2,D3D11_SDK_VERSION,device.ReleaseAndGetAddressOf(),nullptr,ctx.ReleaseAndGetAddressOf());
 };
 ComPtr<IDXGIFactory6> modern;dx.As(&modern);
 if(!software)for(UINT i=0;i<16;i++){
   ComPtr<IDXGIAdapter1> gpu;
   HRESULT h=modern?modern->EnumAdapterByGpuPreference(i,DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,IID_PPV_ARGS(&gpu)):dx->EnumAdapters1(i,&gpu);
   if(FAILED(h))break;
   DXGI_ADAPTER_DESC1 desc{};gpu->GetDesc1(&desc);
   if(desc.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)continue;
   if(SUCCEEDED(tryDevice(gpu.Get(),D3D_DRIVER_TYPE_UNKNOWN))){
      adapter=desc.Description;break;
   }
 }
 if(!device){OK(tryDevice(nullptr,D3D_DRIVER_TYPE_WARP));warp=true;adapter=L"Microsoft WARP";}
 logLine(L"Direct3D 11  "+adapter);
 OK(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&wic)));
 OK(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,d2d.GetAddressOf()));
 OK(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),(IUnknown**)dwrite.GetAddressOf()));
 RECT rc;GetClientRect(hwnd,&rc);
 DXGI_SWAP_CHAIN_DESC1 sd{};
 sd.Width=max(64L,rc.right);sd.Height=max(64L,rc.bottom);sd.BufferCount=2;
 sd.Format=screenFmt;sd.SampleDesc.Count=1;sd.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;
 sd.SwapEffect=DXGI_SWAP_EFFECT_FLIP_DISCARD;sd.Scaling=DXGI_SCALING_STRETCH;
 sd.AlphaMode=DXGI_ALPHA_MODE_IGNORE;
 HRESULT h=dx->CreateSwapChainForHwnd(device.Get(),hwnd,&sd,nullptr,nullptr,&swap);
 if(FAILED(h)){sd.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;OK(dx->CreateSwapChainForHwnd(device.Get(),hwnd,&sd,nullptr,nullptr,&swap));}
 dx->MakeWindowAssociation(hwnd,DXGI_MWA_NO_ALT_ENTER);
 resizeWindow(sd.Width,sd.Height);
 auto vs=[&](int id,ComPtr<ID3D11VertexShader>& s,const D3D11_INPUT_ELEMENT_DESC* a=nullptr,UINT n=0,ID3D11InputLayout** layout=nullptr){
   Blob b(id);OK(device->CreateVertexShader(b.data,b.size,nullptr,&s));
   if(n)OK(device->CreateInputLayout(a,n,b.data,b.size,layout));
 };
 auto ps=[&](int id,ComPtr<ID3D11PixelShader>& s){Blob b(id);OK(device->CreatePixelShader(b.data,b.size,nullptr,&s));};
 const auto vec=DXGI_FORMAT_R32G32B32_FLOAT;const auto four=DXGI_FORMAT_R32G32B32A32_FLOAT;
 const auto vert=D3D11_INPUT_PER_VERTEX_DATA;const auto batch=D3D11_INPUT_PER_INSTANCE_DATA;
 const D3D11_INPUT_ELEMENT_DESC objLayout[]={
   {"POSITION",0,vec,0,0,vert,0},{"NORMAL",0,vec,0,12,vert,0},{"COLOR",0,vec,0,24,vert,0},
   {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,36,vert,0},{"TEXCOORD",1,DXGI_FORMAT_R32_FLOAT,0,44,vert,0},{"TEXCOORD",2,four,0,48,vert,0}};
 const D3D11_INPUT_ELEMENT_DESC particles[]={
   {"POSITION",0,four,0,0,batch,1},{"TEXCOORD",0,four,0,16,batch,1},{"COLOR",0,four,0,32,batch,1}};
 static_assert(sizeof(Vertex)==64&&sizeof(Sprite)==48&&sizeof(Constants)%16==0);
 vs(id_vsFull,quad);vs(id_vsObject,object,objLayout,6,&meshLayout);vs(id_vsShadow,depthVertex);vs(id_vsSprite,sprite,particles,3,&spriteLayout);
 ps(id_psShadow,shadowAlpha);ps(id_psSky,sky);ps(id_psWater,water);ps(id_psObject,solid);ps(id_psSpark,spark);ps(id_psFog,fog);
 ps(id_psDown,down);ps(id_psUp,up);ps(id_psFinish,finish);ps(id_psPresent,present);ps(id_psContact,contact);ps(id_psContactMix,contactMix);ps(id_psNV12,packVideo);
 constant=buffer(sizeof(Constants),D3D11_BIND_CONSTANT_BUFFER);
 D3D11_RASTERIZER_DESC rs{};
 rs.CullMode=D3D11_CULL_NONE;rs.FillMode=D3D11_FILL_SOLID;rs.DepthClipEnable=TRUE;
 OK(device->CreateRasterizerState(&rs,&raster));rs.DepthBias=25;rs.SlopeScaledDepthBias=1.32f;
 OK(device->CreateRasterizerState(&rs,&shadowRaster));
 D3D11_DEPTH_STENCIL_DESC zs{};zs.DepthEnable=true;zs.DepthFunc=D3D11_COMPARISON_GREATER_EQUAL;zs.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;
 OK(device->CreateDepthStencilState(&zs,&depthOn));zs.DepthFunc=D3D11_COMPARISON_LESS;
 OK(device->CreateDepthStencilState(&zs,&depthWrite));zs.DepthFunc=D3D11_COMPARISON_GREATER_EQUAL;zs.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;
 OK(device->CreateDepthStencilState(&zs,&depthRead));zs.DepthEnable=false;
 OK(device->CreateDepthStencilState(&zs,&depthOff));
 D3D11_BLEND_DESC bs{};
 auto& b=bs.RenderTarget[0];
 b.BlendEnable=true;b.BlendOp=b.BlendOpAlpha=D3D11_BLEND_OP_ADD;b.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
 b.SrcBlend=b.DestBlend=b.DestBlendAlpha=D3D11_BLEND_ONE;b.SrcBlendAlpha=D3D11_BLEND_ZERO;
 OK(device->CreateBlendState(&bs,&additive));
 b.SrcBlend=D3D11_BLEND_SRC_ALPHA;b.DestBlend=D3D11_BLEND_INV_SRC_ALPHA;
 OK(device->CreateBlendState(&bs,&over));
 for(int i=0;i<4;i++){
   D3D11_SAMPLER_DESC d{};
   d.AddressU=d.AddressV=d.AddressW=(i==0||i==3)?D3D11_TEXTURE_ADDRESS_CLAMP:D3D11_TEXTURE_ADDRESS_WRAP;
   d.Filter=i==2?D3D11_FILTER_ANISOTROPIC:i==3?D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT:D3D11_FILTER_MIN_MAG_MIP_LINEAR;
   d.MaxAnisotropy=8;d.ComparisonFunc=i==3?D3D11_COMPARISON_LESS_EQUAL:D3D11_COMPARISON_NEVER;d.MaxLOD=D3D11_FLOAT32_MAX;
   OK(device->CreateSamplerState(&d,&samplers[i]));
 }
 maps[2]=image(id_im_galaxy,true);
 maps[3]=image(id_im_day);maps[4]=image(id_im_dusk);
 maps[5]=image(id_im_noise);maps[6]=image(id_im_sea);maps[7]=image(id_im_moon,true);maps[8]=image(id_im_clouds,true);
 maps[9]=image(id_im_surf0,false,12);maps[10]=image(id_im_bump0,false,12);spruce=image(id_im_spruce);wrapping=image(id_im_wrapping);
}
ComPtr<IWICFormatConverter> Graphics::decode(int id,const GUID& fmt) {
 Blob blob(id);ComPtr<IWICStream> raw;
 OK(wic->CreateStream(&raw));OK(raw->InitializeFromMemory(blob.data,blob.size));
 ComPtr<IWICBitmapDecoder> decoder;
 OK(wic->CreateDecoderFromStream(raw.Get(),nullptr,WICDecodeMetadataCacheOnDemand,&decoder));
 ComPtr<IWICBitmapFrameDecode> frame;OK(decoder->GetFrame(0,&frame));
 ComPtr<IWICFormatConverter> c;OK(wic->CreateFormatConverter(&c));
 OK(c->Initialize(frame.Get(),fmt,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
 return c;
}
ComPtr<ID2D1Bitmap> Graphics::bitmap(int id,ID2D1RenderTarget* surface){
 auto c=decode(id,GUID_WICPixelFormat32bppPBGRA);
 ComPtr<ID2D1Bitmap> bmp;OK((surface?surface:ui.Get())->CreateBitmapFromWicBitmap(c.Get(),nullptr,&bmp));return bmp;
}
void Graphics::clearFilmPlane(){
 filmLogo.Reset();filmTray.Reset();filmPlane.Reset();packedVideo={};reads={};movieHead=moviePending=0;
}
void Graphics::makeFilmPlane(){
 if(filmPlane&&filmLogo&&filmTray)return;
 clearFilmPlane();
 ctx->OMSetRenderTargets(0,nullptr,nullptr);clearSRVs();
 ComPtr<IDXGISurface> surface;OK(finalImage.tex.As(&surface));
 auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,D2D1::PixelFormat(screenFmt,D2D1_ALPHA_MODE_IGNORE),96,96);
 OK(d2d->CreateDxgiSurfaceRenderTarget(surface.Get(),&props,&filmPlane));
 filmPlane->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
 filmLogo=bitmap(id_im_logo,filmPlane.Get());filmTray=bitmap(id_im_tray,filmPlane.Get());
}
ComPtr<ID3D11ShaderResourceView> Graphics::image(int id,bool gray,int layers){
 D3D11_TEXTURE2D_DESC d{};
 d.Format=gray?DXGI_FORMAT_R8_UNORM:DXGI_FORMAT_R8G8B8A8_UNORM;
 d.SampleDesc.Count=1;d.ArraySize=layers;d.MipLevels=0;
 d.BindFlags=D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET;d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
 ComPtr<ID3D11Texture2D> tex;
 for(int layer=0;layer<layers;layer++){
   auto img=decode(id+layer,gray?GUID_WICPixelFormat8bppGray:GUID_WICPixelFormat32bppRGBA);
   UINT w,h;OK(img->GetSize(&w,&h));
   if(!layer){d.Width=w;d.Height=h;OK(device->CreateTexture2D(&d,nullptr,&tex));tex->GetDesc(&d);}
   if(w!=d.Width||h!=d.Height)throw std::runtime_error("Material array size mismatch");
   UINT stride=w*(gray?1:4);
   vector<BYTE> buf(stride*h);
   OK(img->CopyPixels(nullptr,stride,stride*h,buf.data()));
   ctx->UpdateSubresource(tex.Get(),layer*d.MipLevels,nullptr,buf.data(),stride,0);
 }
 ComPtr<ID3D11ShaderResourceView> srv;OK(device->CreateShaderResourceView(tex.Get(),nullptr,&srv));ctx->GenerateMips(srv.Get());return srv;
}
ComPtr<ID3D11Buffer> Graphics::buffer(UINT bytes,unsigned bind,const void* data){
 ComPtr<ID3D11Buffer> buf;
 D3D11_BUFFER_DESC d{};d.ByteWidth=bytes;d.BindFlags=bind;d.Usage=data?D3D11_USAGE_IMMUTABLE:D3D11_USAGE_DYNAMIC;d.CPUAccessFlags=data?0:D3D11_CPU_ACCESS_WRITE;
 D3D11_SUBRESOURCE_DATA in{};in.pSysMem=data;OK(device->CreateBuffer(&d,data?&in:nullptr,&buf));return buf;
}
Target Graphics::target(int w,int h,DXGI_FORMAT fmt,bool mip){
 Target rt{};rt.w=w;rt.h=h;
 D3D11_TEXTURE2D_DESC d{};
 d.Width=w;d.Height=h;d.ArraySize=1;d.MipLevels=mip?0:1;d.SampleDesc.Count=1;d.Format=fmt;
 d.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
 if(mip)d.MiscFlags=D3D11_RESOURCE_MISC_GENERATE_MIPS;
 OK(device->CreateTexture2D(&d,nullptr,&rt.tex));OK(device->CreateRenderTargetView(rt.tex.Get(),nullptr,&rt.rtv));
 OK(device->CreateShaderResourceView(rt.tex.Get(),nullptr,&rt.srv));return rt;
}
Target Graphics::zbuffer(int w,int h,bool sample){
 Target rt{};rt.w=w;rt.h=h;
 D3D11_TEXTURE2D_DESC d{};d.Width=w;d.Height=h;d.ArraySize=1;d.MipLevels=1;d.SampleDesc.Count=1;
 d.Format=DXGI_FORMAT_R32_TYPELESS;d.BindFlags=D3D11_BIND_DEPTH_STENCIL|(sample?D3D11_BIND_SHADER_RESOURCE:0);
 OK(device->CreateTexture2D(&d,nullptr,&rt.tex));
 D3D11_DEPTH_STENCIL_VIEW_DESC ds{};ds.Format=DXGI_FORMAT_D32_FLOAT;ds.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2D;
 OK(device->CreateDepthStencilView(rt.tex.Get(),&ds,&rt.depth));
 if(sample){
    ds.Flags=D3D11_DSV_READ_ONLY_DEPTH;
    OK(device->CreateDepthStencilView(rt.tex.Get(),&ds,&rt.readOnlyDepth));
 }
 if(sample){D3D11_SHADER_RESOURCE_VIEW_DESC s{};s.Format=DXGI_FORMAT_R32_FLOAT;s.ViewDimension=D3D11_SRV_DIMENSION_TEXTURE2D;s.Texture2D.MipLevels=1;OK(device->CreateShaderResourceView(rt.tex.Get(),&s,&rt.srv));}
 return rt;
}
void Graphics::resizeWindow(int w,int h){
 if(!swap||w<32||h<32)return;
 if(w==window.w&&h==window.h&&ui&&logo&&tray&&placesMap&&window.rtv)return;
 logo.Reset();tray.Reset();placesMap.Reset();ui.Reset();ctx->OMSetRenderTargets(0,nullptr,nullptr);
 window={};ctx->Flush();
 OK(swap->ResizeBuffers(0,w,h,DXGI_FORMAT_UNKNOWN,0));
 window.w=w;window.h=h;
 OK(swap->GetBuffer(0,IID_PPV_ARGS(&window.tex)));
 OK(device->CreateRenderTargetView(window.tex.Get(),nullptr,&window.rtv));
 ComPtr<IDXGISurface> surface;OK(window.tex.As(&surface));
 auto props=D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_DEFAULT,D2D1::PixelFormat(screenFmt,D2D1_ALPHA_MODE_IGNORE),96,96);
 OK(d2d->CreateDxgiSurfaceRenderTarget(surface.Get(),&props,&ui));
 ui->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
 logo=bitmap(id_im_logo);tray=bitmap(id_im_tray);placesMap=bitmap(id_im_places);
}
void Graphics::dimension(int res,int q){
 if(filmWidth)res=filmWidth;
 float aspect=filmWidth?16.f/9:float(window.w)/window.h;
 int w=std::max(res,int(ceil(res*9.f/16*aspect*.5))*2);
 int h=max(res*9/16,int(ceil(res/aspect*.5))*2);
 if(aspect<1){h=std::max(res,int(ceil(res*9.f/16/aspect*.5))*2);w=max(res*9/16,int(ceil(res*aspect*.5))*2);}
 if(max(w,h)>maxTexture){float f=maxTexture/float(max(w,h));w=int(w*f*.5)*2;h=int(h*f*.5)*2;}
 if(hdr.w==w&&hdr.h==h&&quality==q)return;
 clearSRVs();ctx->OMSetRenderTargets(0,nullptr,nullptr);
 quality=-1;clearFilmPlane();hdr={};finalImage={};reflection={};depthBuf={};reflectZ={};staging.Reset();
 for(auto& p:pyramid)p={};
 for(auto& p:shadows)p={};
 hdr=target(w,h,hdrFmt);finalImage=target(w,h,screenFmt);depthBuf=zbuffer(w,h,true);
 int downsample=q==2?1:q==1?2:3;
 reflection=target(w/downsample,h/downsample,hdrFmt,true);reflectZ=zbuffer(reflection.w,reflection.h);
 int size=q==2?3072:q==1?2048:1024;
 for(auto& p:shadows)p=zbuffer(size,size,true);
 for(auto& p:pyramid){w=max(1,w/2);h=max(1,h/2);p=target(w,h,hdrFmt);}
 quality=q;
 logLine(fmt(L"原生渲染 %d × %d    反射 %d × %d    阴影 %d",hdr.w,hdr.h,reflection.w,reflection.h,size));
}
#include "visibility.inl"
void Graphics::load(int sceneNumber){
 if(scene.id==sceneNumber&&verts&&indices&&maps[0]&&maps[1])return;
 // Build a complete replacement before unbinding the active scene. On allocation
 // failure the previous scene, its draw ranges and its textures remain usable.
 Scene next;
 next.make(sceneNumber);
 int terrain=sceneNumber>=3?1:sceneNumber;
 auto color=maps[0],mask=maps[1];
 if(terrain!=loadedTerrain||!color||!mask){
    color=image(id_im_bund+terrain);mask=image(id_im_bund_a+terrain,true);
 }
 ComPtr<ID3D11ShaderResourceView> detail;
 Target shade;
 if(sceneNumber==hetouScene){
    detail=image(id_im_hetou);
    shade=zbuffer(3072,3072,true);
 }else if(sceneNumber==parkScene){
    detail=image(id_im_garden);
    shade=zbuffer(2048,2048,true);
 }
 const auto& mesh=next.mesh;
 const auto count=UINT(mesh.indices.size());
 if(!count||mesh.points.empty())throw std::runtime_error("Scene has no geometry");
 auto bounds=buildBounds(next);
 auto vb=buffer(UINT(mesh.points.size()*sizeof(Vertex)),D3D11_BIND_VERTEX_BUFFER,mesh.points.data());
 auto ib=buffer(UINT(mesh.indices.size()*sizeof(unsigned)),D3D11_BIND_INDEX_BUFFER,mesh.indices.data());
 next.mesh={};
 ctx->ClearState();
 scene=std::move(next);groups=std::move(bounds);indexCount=count;
 gardenArt=std::move(detail);gardenShade=std::move(shade);gardenMinute=-1;
 maps[0]=std::move(color);maps[1]=std::move(mask);loadedTerrain=terrain;
 verts=std::move(vb);indices=std::move(ib);
 logLine(fmt(L"%s  %d 三角面",places[scene.id],indexCount/3));
}
void Graphics::releaseDevice(){
 // DXGI flip-model permits only one live chain per HWND. Drop all references
 // to its buffers and flush deferred releases before reusing this window.
 if(ctx)ctx->ClearState();
 clearFilmPlane();logo.Reset();tray.Reset();placesMap.Reset();ui.Reset();window={};
 swap.Reset();
 if(ctx)ctx->Flush();
 *this=Graphics{};
}
void Graphics::size(int w,int h) {
 D3D11_VIEWPORT vp{0,0,float(w),float(h),0,1};ctx->RSSetViewports(1,&vp);
 data.viewport={float(w),float(h),1.f/w,1.f/h};
}
void Graphics::fill(){
 D3D11_MAPPED_SUBRESOURCE map;
 OK(ctx->Map(constant.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map));
 memcpy(map.pData,&data,sizeof(data));ctx->Unmap(constant.Get(),0);
}
void Graphics::full(ID3D11PixelShader* shader){
 ctx->IASetInputLayout(nullptr);ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 ctx->VSSetShader(quad.Get(),nullptr,0);ctx->PSSetShader(shader,nullptr,0);ctx->Draw(3,0);
}
void Graphics::animate(const Geo& g){
 actorCount=(UINT)g.indices.size();
 if(!actorCount)return;
 auto upload=[&](auto& buf,UINT& cap,unsigned type,const void* src,UINT bytes){
    if(cap<bytes){cap=bytes+bytes/2;buf=buffer(cap,type);}
    D3D11_MAPPED_SUBRESOURCE m;OK(ctx->Map(buf.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&m));
    memcpy(m.pData,src,bytes);ctx->Unmap(buf.Get(),0);
 };
 upload(actorVB,actorVBbytes,D3D11_BIND_VERTEX_BUFFER,g.points.data(),(UINT)(g.points.size()*sizeof(Vertex)));
 upload(actorIB,actorIBbytes,D3D11_BIND_INDEX_BUFFER,g.indices.data(),actorCount*sizeof(u32));
}
void Graphics::drawGeometry(bool shadowPass,bool localPass){
 if(!indexCount)return;
 UINT stride=sizeof(Vertex),offset=0;
 ctx->IASetVertexBuffers(0,1,verts.GetAddressOf(),&stride,&offset);ctx->IASetIndexBuffer(indices.Get(),DXGI_FORMAT_R32_UINT,0);
 ctx->IASetInputLayout(meshLayout.Get());
 ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
 ctx->VSSetShader(shadowPass?depthVertex.Get():object.Get(),nullptr,0);
 ctx->PSSetShader(shadowPass?shadowAlpha.Get():solid.Get(),nullptr,0);
 if(shadowPass&&data.misc.x==8.f){
    // A second, cached sun frustum for the distant turrets. Moving visitors
    // and the player stay in the high resolution, local shadow frustum.
    ctx->DrawIndexed(indexCount,0,0);return;
 }
 drawStatic(shadowPass,localPass);
 if(actorCount){
   ctx->IASetVertexBuffers(0,1,actorVB.GetAddressOf(),&stride,&offset);ctx->IASetIndexBuffer(actorIB.Get(),DXGI_FORMAT_R32_UINT,0);
   ctx->DrawIndexed(shadowPass?actorCount:visibleActors,0,0);
 }
}
void Graphics::uploadSprites(const Frame& f){
 // Stream once. Both planar reflection and main views bind ranges of this same buffer.
 litCount=(UINT)min<size_t>(f.sparks.size(),650000);
 hazeCount=(UINT)min<size_t>(f.smoke.size(),16384);
 const unsigned count=litCount+hazeCount;
 if(!count)return;
 if(count>unsigned(cap)){
    cap=max(65536u,count+count/4);
    instances=buffer(sizeof(Sprite)*cap,D3D11_BIND_VERTEX_BUFFER);
 }
 D3D11_MAPPED_SUBRESOURCE map;
 OK(ctx->Map(instances.Get(),0,D3D11_MAP_WRITE_DISCARD,0,&map));
 auto* out=static_cast<Sprite*>(map.pData);
 if(litCount)memcpy(out,f.sparks.data(),sizeof(Sprite)*litCount);
 if(hazeCount)memcpy(out+litCount,f.smoke.data(),sizeof(Sprite)*hazeCount);
 ctx->Unmap(instances.Get(),0);
}
void Graphics::sprites(bool smokePass){
 UINT count=smokePass?hazeCount:litCount;
 if(!count)return;
 UINT stride=sizeof(Sprite),offset=smokePass?litCount*stride:0;
 ctx->IASetVertexBuffers(0,1,instances.GetAddressOf(),&stride,&offset);
 ctx->IASetInputLayout(spriteLayout.Get());ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
 ctx->VSSetShader(sprite.Get(),nullptr,0);ctx->PSSetShader(smokePass?fog.Get():spark.Get(),nullptr,0);
 data.misc.w=smokePass?1.f:0.f;fill();
 blend(smokePass?over.Get():additive.Get());
 ctx->DrawInstanced(4,count,0,0);
}
void Graphics::clearSRVs(){ID3D11ShaderResourceView* empty[20]{};ctx->PSSetShaderResources(0,20,empty);}
void Graphics::bind(int slot,ID3D11ShaderResourceView* srv){ctx->PSSetShaderResources(slot,1,&srv);}
void Graphics::blend(ID3D11BlendState* state){ctx->OMSetBlendState(state,nullptr,~0u);}
void Graphics::setTarget(Target& rt,Target* depth){
 ctx->OMSetRenderTargets(1,rt.rtv.GetAddressOf(),depth?depth->depth.Get():nullptr);size(rt.w,rt.h);
 if(depth)ctx->ClearDepthStencilView(depth->depth.Get(),D3D11_CLEAR_DEPTH,0,0);
}
void Graphics::compose(const Settings& cfg,const Lens& lens,const Frame& frame,float t){
 data={};float h=cfg.minute/60.f,d=daylight(h),s=sunset(h);
 data.eye={lens.eye,t};data.forward={lens.dir(),0};data.right={lens.right(),lens.tangent()*lens.aspect};data.up={lens.up(),lens.tangent()};
 data.day={d,s,h,float(cfg.scene)};
 data.environment={cfg.wind,float(cfg.reflect),float(cfg.shadow),float(cfg.ambient)};
 data.grade={cfg.bloom,cfg.exposure,t,cfg.ripple};
 bool sun=d>.5f||s>.01f;
 float a=sun?(h<12?-.65f:.64f):(cfg.scene==0?-.562f:cfg.scene==1?-.458f:cfg.scene==4?-.675f:.58f);
 float alt=sun?clamp((h-5.56f)*(18.88f-h)*.0258f,.035f,1.28f):.364f+.072f*cosf((h-1)*.37f);
 if(cfg.scene==parkScene){
    if(sun)a=lerp(a,h<12?-2.31f:2.16f,smooth(.15f,.95f,d)*(1-s));
    else a=-.63f;
 }
 V source=yawed(Z,a)*cosf(alt)+Y*sinf(alt);
 data.primary={source,0};
 data.solar={lerp(lerp(V{.119f,.175f,.32f},V{3.62f,3.25f,2.77f},d),V{2.36f,.86f,.327f},s)};
 data.misc={0,float(quality),.056f,0};
 data.focus={frame.center,frame.parkBeat};std::copy(frame.feet.begin(),frame.feet.end(),data.walkers);
 auto close=frame.nearby;
 auto weight=[&](const Light& l){V a=l.p-lens.eye;return l.power/(1.52f+dot(a,a));};
 std::stable_sort(close.begin(),close.end(),[&](auto& a,auto& b){return weight(a)>weight(b);});
 for(int j=0;j<min(3,(int)close.size());j++)data.nearby[j]={{close[j].p,1},close[j].color*close[j].power};
 auto hot=frame.emit;
 std::stable_sort(hot.begin(),hot.end(),[](const Light& a,const Light& b){return a.power>b.power;});
 int used=0;
 for(auto& l:hot){
    if(used==6)break;
    bool consumed=false;
    for(int i=0;i<used;i++){
       V d=data.fires[i].pos.xyz()-l.p;
       if(dot(d,d)<330.f){
          auto energy=data.fires[i].intensity.xyz()+l.color*min(l.power*.62f,.72f);
          data.fires[i].intensity={energy};consumed=true;break;
       }
    }
    if(!consumed)data.fires[used++]={l.p,l.color*l.power};
 }
 auto lamps=scene.lamps;
 auto influence=[&](const Light& f){V a=f.p-(frame.center+Y*1.15f);return (f.power+.64f)/(.71f+dot(a,a));};
 std::stable_sort(lamps.begin(),lamps.end(),[&](const Light& a,const Light& b){return influence(a)>influence(b);});
 for(int i=0;i<min<int>(6,lamps.size());i++){
    auto f=lamps[i];
    data.lamps[i]={f.p,f.color*(f.power*(.985f+.014f*sinf(t*7.7f+f.p.x)))};
 }
 for(int j=0;j<2;j++){
   V l=j&&!hot.empty()?norm(hot.front().p-frame.center):source;
   V x=norm(cross(fabsf(l.y)>.95f?Z:Y,l)),y=norm(cross(l,x));
   data.lightRight[j]={x/15.6f,0};data.lightUp[j]={y/15.6f,0};data.lightDir[j]={l/65.f,0};
 }
}
void Graphics::pointShadows(){
 // Full sphere around the nearest bright ember. Actors include the hand, parcels and spent paper.
 // Static terrain receives these shadows as well as the two large-scale directional maps.
 if(!data.nearby[0].pos.w||!actorCount)return;
 constexpr int side=512;
 if(!pointCube){
    D3D11_TEXTURE2D_DESC d{};
    d.Width=d.Height=side;d.MipLevels=1;d.ArraySize=6;d.Format=DXGI_FORMAT_R32_TYPELESS;d.SampleDesc.Count=1;
    d.BindFlags=D3D11_BIND_DEPTH_STENCIL|D3D11_BIND_SHADER_RESOURCE;d.MiscFlags=D3D11_RESOURCE_MISC_TEXTURECUBE;
    ComPtr<ID3D11Texture2D> tex;OK(device->CreateTexture2D(&d,nullptr,&tex));
    D3D11_SHADER_RESOURCE_VIEW_DESC resource{};resource.Format=DXGI_FORMAT_R32_FLOAT;
    resource.ViewDimension=D3D11_SRV_DIMENSION_TEXTURECUBE;resource.TextureCube.MipLevels=1;
    OK(device->CreateShaderResourceView(tex.Get(),&resource,&pointCube));
    for(int face=0;face<6;face++){
       D3D11_DEPTH_STENCIL_VIEW_DESC ds{};ds.Format=DXGI_FORMAT_D32_FLOAT;ds.ViewDimension=D3D11_DSV_DIMENSION_TEXTURE2DARRAY;
       ds.Texture2DArray.FirstArraySlice=face;ds.Texture2DArray.ArraySize=1;
       OK(device->CreateDepthStencilView(tex.Get(),&ds,&localFaces[face]));
    }
 }
 size(side,side);
 ctx->RSSetState(raster.Get());
 for(int face=0;face<6;face++){
    ctx->OMSetRenderTargets(0,nullptr,localFaces[face].Get());
    ctx->ClearDepthStencilView(localFaces[face].Get(),D3D11_CLEAR_DEPTH,1,0);
    data.misc.x=float(face+2);fill();drawGeometry(true,true);
 }
 ctx->OMSetRenderTargets(0,nullptr,nullptr);
 bind(17,pointCube.Get());
}
void Graphics::drawContactShadows(){
 // Reuse the first bloom target before post processing. The colour and depth
 // images are preserved while only the local occlusion term is composited.
 ctx->OMSetDepthStencilState(depthOff.Get(),0);
 setTarget(pyramid[0]);bind(15,depthBuf.srv.Get());fill();full(contact.Get());
 setTarget(hdr);bind(0,pyramid[0].srv.Get());fill();blend(over.Get());full(contactMix.Get());
 blend(nullptr);bind(15,nullptr);bind(0,maps[0].Get());
 ctx->OMSetRenderTargets(1,hdr.rtv.GetAddressOf(),depthBuf.depth.Get());
}
void Graphics::renderPass(bool mirrored,const Frame& frame){
 Constants saved=data;
 if(mirrored){
   data.eye.y=-data.eye.y;data.forward.y=-data.forward.y;data.forward.w=1;
   data.up.y=-data.up.y;data.right.y=-data.right.y;
   setTarget(reflection,&reflectZ);
 }else{
   setTarget(hdr,&depthBuf);bind(11,reflection.srv.Get());
 }
 fill();blend(nullptr);
 ctx->OMSetDepthStencilState(depthOff.Get(),0);full(sky.Get());
 ctx->OMSetDepthStencilState(depthOn.Get(),0);
 if(!mirrored)full(water.Get());
 drawGeometry();
 if(!mirrored&&quality>0&&data.environment.z>0)drawContactShadows();
 ctx->OMSetDepthStencilState(depthRead.Get(),0);
 if(!mirrored&&hazeCount){
    ctx->OMSetRenderTargets(1,hdr.rtv.GetAddressOf(),depthBuf.readOnlyDepth.Get());
    bind(15,depthBuf.srv.Get());
 }
 sprites(true);
 if(!mirrored&&hazeCount)bind(15,nullptr);
 sprites(false);
 blend(nullptr);ctx->OMSetRenderTargets(0,nullptr,nullptr);
 if(mirrored)ctx->GenerateMips(reflection.srv.Get());
 data=saved;
}
void Graphics::draw(const Settings& cfg,const Lens& lens,const Frame& frame,float t){
 staticDrawn=0;
 load(cfg.scene);
 dimension(cfg.res,cfg.quality);
 clearSRVs();blend(nullptr);
 ctx->VSSetConstantBuffers(0,1,constant.GetAddressOf());
 ctx->PSSetConstantBuffers(0,1,constant.GetAddressOf());
 for(UINT i=0;i<4;i++)ctx->PSSetSamplers(i,1,samplers[i].GetAddressOf());
 compose(cfg,lens,frame,t);animate(frame.actors);visibleActors=min(actorCount,frame.visibleIndices);
 uploadSprites(frame);bind(14,spruce.Get());bind(18,gardenArt.Get());
 ctx->RSSetState(shadowRaster.Get());ctx->OMSetDepthStencilState(depthWrite.Get(),0);
 if(cfg.shadow&&(cfg.scene==parkScene||cfg.scene==hetouScene)){
    if(gardenMinute!=cfg.minute){
       size(gardenShade.w,gardenShade.h);
       ctx->OMSetRenderTargets(0,nullptr,gardenShade.depth.Get());
       ctx->ClearDepthStencilView(gardenShade.depth.Get(),D3D11_CLEAR_DEPTH,1,0);
       data.misc.x=8;fill();drawGeometry(true);
       ctx->OMSetRenderTargets(0,nullptr,nullptr);
       gardenMinute=cfg.minute;
    }
    bind(19,gardenShade.srv.Get());
 }
 if(cfg.shadow)for(int i=0;i<2;i++){
    auto& sh=shadows[i];size(sh.w,sh.h);
    ctx->OMSetRenderTargets(0,nullptr,sh.depth.Get());
    ctx->ClearDepthStencilView(sh.depth.Get(),D3D11_CLEAR_DEPTH,1,0);
    data.misc.x=float(i);fill();
    if(!i||!frame.emit.empty())drawGeometry(true);
 }
 ctx->OMSetRenderTargets(0,nullptr,nullptr);
 if(cfg.shadow)pointShadows();
 bind(16,wrapping.Get());ctx->RSSetState(raster.Get());
 for(int i=0;i<11;i++)bind(i,maps[i].Get());
 for(int i=0;i<2;i++)bind(12+i,shadows[i].srv.Get());
 if(cfg.reflect)renderPass(true,frame);
 renderPass(false,frame);
 ctx->OMSetDepthStencilState(depthOff.Get(),0);
 clearSRVs();blend(nullptr);
 for(int i=0;i<6;i++){
   setTarget(pyramid[i]);data.misc.w=i==0?1.f:0.f;fill();bind(0,i?pyramid[i-1].srv.Get():hdr.srv.Get());full(down.Get());bind(0,nullptr);
 }
 blend(additive.Get());
 for(int i=4;i>=0;i--){
    setTarget(pyramid[i]);fill();bind(0,pyramid[i+1].srv.Get());full(up.Get());bind(0,nullptr);
 }
 blend(nullptr);setTarget(finalImage);fill();bind(0,hdr.srv.Get());bind(1,pyramid[0].srv.Get());full(finish.Get());clearSRVs();
}
void Graphics::blit(){
 ctx->RSSetState(raster.Get());
 ctx->PSSetSamplers(0,1,samplers[0].GetAddressOf());
 ctx->OMSetDepthStencilState(depthOff.Get(),0);
 blend(nullptr);setTarget(window);
 if(filmWidth&&window.w*9!=window.h*16){
    float fit=min(window.w/16.f,window.h/9.f);
    D3D11_VIEWPORT frame{(window.w-fit*16)*.5f,(window.h-fit*9)*.5f,fit*16,fit*9,0,1};
    float black[]={0,0,0,1};ctx->ClearRenderTargetView(window.rtv.Get(),black);
    ctx->RSSetViewports(1,&frame);
 }
 bind(0,finalImage.srv.Get());full(present.Get());
 clearSRVs();ctx->OMSetRenderTargets(0,nullptr,nullptr);
}
bool Graphics::flip(bool sync){auto h=swap->Present(sync?1:0,0);OK(h);return h!=DXGI_STATUS_OCCLUDED;}
void Graphics::waitGPU(){
 D3D11_QUERY_DESC desc{D3D11_QUERY_EVENT};
 ComPtr<ID3D11Query> q;OK(device->CreateQuery(&desc,&q));
 ctx->End(q.Get());ctx->Flush();
 const double timeout=seconds()+10;
 for(;;){
    auto status=ctx->GetData(q.Get(),nullptr,0,0);OK(status);
    if(status!=S_FALSE)break;
    OK(device->GetDeviceRemovedReason());
    if(seconds()>timeout)check(DXGI_ERROR_WAIT_TIMEOUT,"GPU wait timed out");
    std::this_thread::yield();
 }
}
vector<uint8_t> Graphics::pixels(bool hud){
 return readPixels(hud?window:finalImage,staging);
}
void Graphics::enqueueMovie(double stamp){
 // NV12 transfers 1.5 bytes per pixel instead of 4 and is a direct input
 // to the H.264 encoder. Avoid a BGRA conversion on the writer thread.
 int w=finalImage.w/4,h=finalImage.h*3/2;
 if(packedVideo.w!=w||packedVideo.h!=h){
    packedVideo=target(w,h,DXGI_FORMAT_R8G8B8A8_UNORM);
 }
 ctx->RSSetState(raster.Get());ctx->OMSetDepthStencilState(depthOff.Get(),0);
 blend(nullptr);setTarget(packedVideo);bind(0,finalImage.srv.Get());full(packVideo.Get());
 bind(0,nullptr);ctx->OMSetRenderTargets(0,nullptr,nullptr);
 // Copy into a ring so drawing the next frame can overlap PCIe readback.
 auto& job=reads[(movieHead+moviePending)%reads.size()];
 if(!job.buffer){
    D3D11_TEXTURE2D_DESC d{};packedVideo.tex->GetDesc(&d);
    d.Usage=D3D11_USAGE_STAGING;d.BindFlags=0;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;d.MiscFlags=0;
    OK(device->CreateTexture2D(&d,nullptr,&job.buffer));
 }
 job.time=stamp;ctx->CopyResource(job.buffer.Get(),packedVideo.tex.Get());++moviePending;
}
bool Graphics::downloadMovie(bool wait,vector<uint8_t>& bytes,double& stamp){
 if(!moviePending)return false;
 auto& job=reads[movieHead];
 D3D11_MAPPED_SUBRESOURCE data{};
 HRESULT rc=ctx->Map(job.buffer.Get(),0,D3D11_MAP_READ,wait?0:D3D11_MAP_FLAG_DO_NOT_WAIT,&data);
 if(!wait&&rc==DXGI_ERROR_WAS_STILL_DRAWING)return false;
 OK(rc);
 const int stride=packedVideo.w*4,rows=packedVideo.h;
 try{
    bytes.resize(size_t(stride)*rows);
    if(data.RowPitch==stride)memcpy(bytes.data(),data.pData,bytes.size());
    else for(int y=0;y<rows;y++)memcpy(&bytes[y*stride],(uint8_t*)data.pData+y*data.RowPitch,stride);
 }catch(...){ctx->Unmap(job.buffer.Get(),0);throw;}
 ctx->Unmap(job.buffer.Get(),0);
 stamp=job.time;--moviePending;movieHead=(movieHead+1)%reads.size();
 return true;
}
vector<uint8_t> Graphics::readPixels(Target& img,ComPtr<ID3D11Texture2D>& scratch){
 D3D11_TEXTURE2D_DESC desc{},old{};
 img.tex->GetDesc(&desc);if(scratch)scratch->GetDesc(&old);
 if(desc.Width!=old.Width||desc.Height!=old.Height){
   desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;desc.MiscFlags=0;
   OK(device->CreateTexture2D(&desc,nullptr,scratch.ReleaseAndGetAddressOf()));
 }
 ctx->CopyResource(scratch.Get(),img.tex.Get());
 vector<uint8_t> pix(img.w*img.h*4);
 D3D11_MAPPED_SUBRESOURCE m;OK(ctx->Map(scratch.Get(),0,D3D11_MAP_READ,0,&m));
 for(int i=0;i<img.h;i++)memcpy(&pix[i*img.w*4],(uint8_t*)m.pData+i*m.RowPitch,img.w*4);
 ctx->Unmap(scratch.Get(),0);return pix;
}
void Graphics::save(const fs::path& path,bool hud){
 auto pix=pixels(hud);
 CaptureFile output(path);
 const auto& r=hud?window:finalImage;
 ComPtr<IWICStream> file;OK(wic->CreateStream(&file));OK(file->InitializeFromFilename(output.working.c_str(),GENERIC_WRITE));
 ComPtr<IWICBitmapEncoder> enc;OK(wic->CreateEncoder(GUID_ContainerFormatPng,nullptr,&enc));
 OK(enc->Initialize(file.Get(),WICBitmapEncoderNoCache));
 ComPtr<IWICBitmapFrameEncode> frame;OK(enc->CreateNewFrame(&frame,nullptr));OK(frame->Initialize(nullptr));OK(frame->SetSize(r.w,r.h));
 auto format=GUID_WICPixelFormat32bppBGRA;OK(frame->SetPixelFormat(&format));
 OK(frame->WritePixels(r.h,r.w*4,(UINT)pix.size(),pix.data()));
 OK(frame->Commit());OK(enc->Commit());
 frame.Reset();enc.Reset();file.Reset();output.commit();
}

