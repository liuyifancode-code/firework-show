#pragma once
#include "core.h"
#include <dxgi1_6.h>
#include <d3d11.h>
#include <dwrite.h>
#include <d2d1.h>
#include <wincodec.h>
struct Target{
 int w=0,h=0;
 ComPtr<ID3D11Texture2D> tex;
 ComPtr<ID3D11RenderTargetView> rtv;
 ComPtr<ID3D11ShaderResourceView> srv;
 ComPtr<ID3D11DepthStencilView> depth,readOnlyDepth;
};
struct PackedSource{Q pos,intensity;};
struct alignas(16) Constants {
 Q eye,forward,right,up,viewport,day,environment,grade,primary,solar;
 Q lightRight[2],lightUp[2],lightDir[2],misc;
 PackedSource fires[6],lamps[6];Q focus,walkers[6];PackedSource nearby[3];
};
struct Graphics{
 HWND hwnd=nullptr;
 bool warp=false;
 wstring adapter;
 ComPtr<ID3D11Device> device;
 ComPtr<ID3D11DeviceContext> ctx;
 ComPtr<IDXGISwapChain1> swap;
 ComPtr<IWICImagingFactory> wic;
 ComPtr<ID2D1Factory> d2d;
 ComPtr<ID2D1RenderTarget> ui;
 ComPtr<IDWriteFactory> dwrite;
 ComPtr<ID2D1Bitmap> logo,tray,placesMap;
 ComPtr<ID2D1RenderTarget> filmPlane;
 ComPtr<ID2D1Bitmap> filmLogo,filmTray;
 int filmWidth=0;
 void clearFilmPlane();
 void makeFilmPlane();
 ComPtr<ID3D11VertexShader> quad,object,sprite,depthVertex;
 ComPtr<ID3D11PixelShader> sky,water,solid,spark,fog,down,up,finish,present,shadowAlpha,contact,contactMix,packVideo;
 ComPtr<ID3D11InputLayout> meshLayout,spriteLayout;
 ComPtr<ID3D11Buffer> constant,verts,indices,instances;
 ComPtr<ID3D11DepthStencilState> depthOn,depthOff,depthRead,depthWrite;
 ComPtr<ID3D11RasterizerState> raster,shadowRaster;
 ComPtr<ID3D11BlendState> additive,over;
 ComPtr<ID3D11SamplerState> samplers[4];
 ComPtr<ID3D11ShaderResourceView> maps[11];
 ComPtr<ID3D11ShaderResourceView> spruce,wrapping,gardenArt;
 Target gardenShade;
 int gardenMinute=-1;
 ComPtr<ID3D11ShaderResourceView> pointCube;
 ComPtr<ID3D11DepthStencilView> localFaces[6];
 void pointShadows();
 ComPtr<ID3D11Buffer> actorVB,actorIB;
 UINT actorCount=0,visibleActors=0,actorVBbytes=0,actorIBbytes=0;
 void animate(const Geo& g);
 Target window,hdr,finalImage,reflection,depthBuf,reflectZ,shadows[2],pyramid[6];
 Scene scene;
 Constants data{};
 UINT litCount=0,hazeCount=0;
 int cap=0,loadedTerrain=-1,quality=-1;
 int maxTexture=8192;
 unsigned indexCount=0;
 struct Group{unsigned begin,end;V center,extent;};
 vector<Group> groups;
 bool cullStatic=true;
 unsigned staticDrawn=0;
 static vector<Group> buildBounds(const Scene& data);
 void drawStatic(bool shadow,bool local);
 ComPtr<ID3D11Texture2D> staging;
 struct Readback {ComPtr<ID3D11Texture2D> buffer;double time=0;};
 std::array<Readback,3> reads;
 unsigned movieHead=0,moviePending=0;
 Target packedVideo;
 void enqueueMovie(double stamp);
 bool downloadMovie(bool wait,vector<uint8_t>& bytes,double& stamp);
 vector<uint8_t> readPixels(Target& image,ComPtr<ID3D11Texture2D>& scratch);
 void init(HWND win,bool software=false);
 void releaseDevice();
 void resizeWindow(int w,int h);
 void dimension(int res,int qualityMode);
 void load(int sceneNumber);
 void draw(const Settings& cfg,const Lens& lens,const Frame& frame,float t);
 void blit();
 bool flip(bool sync=true);
 void waitGPU();
 void save(const fs::path& path,bool hud=false);
 vector<uint8_t> pixels(bool hud=false);
 ComPtr<IWICFormatConverter> decode(int id,const GUID& fmt);
 ComPtr<ID2D1Bitmap> bitmap(int id,ID2D1RenderTarget* surface=nullptr);
 ComPtr<ID3D11ShaderResourceView> image(int id,bool gray=false,int layers=1);
 Target target(int w,int h,DXGI_FORMAT fmt,bool mip=false);
 Target zbuffer(int w,int h,bool sample=false);
 ComPtr<ID3D11Buffer> buffer(UINT bytes,unsigned bind,const void* data=nullptr);
 void size(int w,int h);
 void fill();
 void full(ID3D11PixelShader* shader);
 void drawGeometry(bool shadowPass=false,bool localPass=false);
 void uploadSprites(const Frame& frame);
 void sprites(bool smoke);
 void compose(const Settings& cfg,const Lens& lens,const Frame& frame,float t);
 void renderPass(bool mirrored,const Frame& frame);
 void drawContactShadows();
 void setTarget(Target& rt,Target* depth=nullptr);
 void clearSRVs();
 void bind(int slot,ID3D11ShaderResourceView* srv);
 void blend(ID3D11BlendState* state);
};

