#pragma once
#include "GameTypes.h"
#include "assets/AssetPack.h"
#include <filesystem>
#include <wincodec.h>
#pragma comment(lib, "windowscodecs.lib")
#pragma comment(lib, "ole32.lib")
namespace tee {
struct Vtx { float p[3], n[3], c[4], uv[2]; };
struct Mesh { ID3D11Buffer* vb{}; ID3D11Buffer* ib{}; UINT count{}; };
struct DrawItem { Mesh* mesh; M4 world; float color[4]; };

inline const char* g_shader = R"(
cbuffer Scene : register(b0) { row_major float4x4 uMVP; row_major float4x4 uWorld; float4 uTint; float4 uUv; };
struct In { float3 p:POSITION; float3 n:NORMAL; float4 c:COLOR; float2 uv:TEXCOORD; };
struct Out { float4 p:SV_POSITION; float3 n:NORMAL; float4 c:COLOR; float2 uv:TEXCOORD; };
Texture2D SpriteTex:register(t1); SamplerState SpriteSampler:register(s1);
Out VS(In i) { Out o; o.p=mul(float4(i.p,1),uMVP); o.n=normalize(mul(float4(i.n,0),uWorld).xyz); o.c=i.c*uTint; o.uv=i.uv*uUv.xy+uUv.zw; return o; }
float4 PS(Out i):SV_TARGET { float l=saturate(dot(normalize(i.n),normalize(float3(-0.45,0.82,-0.62)))); float shade=0.55+0.45*l; return float4(i.c.rgb*shade,i.c.a); }
float4 PSTex(Out i):SV_TARGET { float4 t=SpriteTex.Sample(SpriteSampler,i.uv); return float4(t.rgb*i.c.rgb,t.a*i.c.a); }
Out VS2D(In i) { Out o; o.p=float4(i.p,1); o.n=i.n; o.c=i.c; o.uv=i.uv; return o; }
float4 PS2D(Out i):SV_TARGET { return i.c; }
Texture2D FontTex:register(t0); SamplerState FontSampler:register(s0);
float4 PSFont(Out i):SV_TARGET { float a=FontTex.Sample(FontSampler,i.uv).a; return float4(i.c.rgb,i.c.a*a); }
float4 PSTex2D(Out i):SV_TARGET { float4 t=SpriteTex.Sample(SpriteSampler,i.uv); return float4(t.rgb*i.c.rgb,t.a*i.c.a); }
)";

struct SceneCB { M4 mvp,world; float tint[4]; float uv[4]; };
struct Texture { ID3D11ShaderResourceView* srv{}; int width{},height{}; };

inline std::vector<Vtx> MakeCube() {
    std::vector<Vtx> v; const V3 normals[6]={{0,0,-1},{0,0,1},{-1,0,0},{1,0,0},{0,1,0},{0,-1,0}};
    const V3 faces[6][4]={{{-.5f,-.5f,-.5f},{-.5f,.5f,-.5f},{.5f,.5f,-.5f},{.5f,-.5f,-.5f}},
        {{.5f,-.5f,.5f},{.5f,.5f,.5f},{-.5f,.5f,.5f},{-.5f,-.5f,.5f}},
        {{-.5f,-.5f,.5f},{-.5f,.5f,.5f},{-.5f,.5f,-.5f},{-.5f,-.5f,-.5f}},
        {{.5f,-.5f,-.5f},{.5f,.5f,-.5f},{.5f,.5f,.5f},{.5f,-.5f,.5f}},
        {{-.5f,.5f,-.5f},{-.5f,.5f,.5f},{.5f,.5f,.5f},{.5f,.5f,-.5f}},
        {{-.5f,-.5f,.5f},{-.5f,-.5f,-.5f},{.5f,-.5f,-.5f},{.5f,-.5f,.5f}}};
    for(int f=0;f<6;f++) for(int j: {0,1,2,0,2,3}) { V3 p=faces[f][j]; Vtx a{}; a.p[0]=p.x;a.p[1]=p.y;a.p[2]=p.z;a.n[0]=normals[f].x;a.n[1]=normals[f].y;a.n[2]=normals[f].z;a.c[0]=a.c[1]=a.c[2]=a.c[3]=1;v.push_back(a); }
    return v;
}
inline std::vector<Vtx> MakeSphere() {
    std::vector<Vtx> v; constexpr int rings=14,sides=20;
    for(int y=0;y<rings;y++) for(int x=0;x<sides;x++) {
        float u0=float(x)/sides,u1=float(x+1)/sides,v0=float(y)/rings,v1=float(y+1)/rings;
        auto point=[](float u,float t){ float a=u*2*PI,b=t*PI; return V3{std::sin(b)*std::sin(a),std::cos(b),std::sin(b)*std::cos(a)}; };
        V3 p[4]={point(u0,v0),point(u0,v1),point(u1,v1),point(u1,v0)}; int inds[6]={0,1,2,0,2,3};
        for(int i:inds) { Vtx a{};a.p[0]=p[i].x*.5f;a.p[1]=p[i].y*.5f;a.p[2]=p[i].z*.5f;a.n[0]=p[i].x;a.n[1]=p[i].y;a.n[2]=p[i].z;a.c[0]=a.c[1]=a.c[2]=a.c[3]=1;v.push_back(a); }
    }
    return v;
}

class Renderer {
public:
    ID3D11Device* dev{}; ID3D11DeviceContext* ctx{}; IDXGISwapChain* swap{}; ID3D11RenderTargetView* rtv{};
    ID3D11Texture2D* depth{}; ID3D11DepthStencilView* dsv{}; ID3D11DepthStencilState* depthOn{}; ID3D11DepthStencilState* depthOff{};
    ID3D11BlendState* blend{}; ID3D11RasterizerState* raster{}; ID3D11Buffer* cb{}; ID3D11Buffer* uiVB{};
    ID3D11VertexShader* vs{}; ID3D11PixelShader* ps{}; ID3D11PixelShader* psTex{}; ID3D11VertexShader* vs2d{}; ID3D11PixelShader* ps2d{}; ID3D11PixelShader* psFont{}; ID3D11PixelShader* psTex2d{};
    ID3D11InputLayout* layout{}; ID3D11ShaderResourceView* fontSRV{}; ID3D11SamplerState* sampler{};
    Mesh cube,sphere; Texture teeSkin,gameAtlas; ID3D11BlendState* alphaBlend{}; int width{1280},height{720}; M4 view,proj; V3 cameraRight{1,0,0}; std::vector<Vtx> uiSolid,uiText; bool ready{},comInitialized{};

    HRESULT MakeMesh(Mesh& m,const std::vector<Vtx>& v) {
        D3D11_BUFFER_DESC bd{};bd.Usage=D3D11_USAGE_IMMUTABLE;bd.ByteWidth=UINT(v.size()*sizeof(Vtx));bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;
        D3D11_SUBRESOURCE_DATA sd{};sd.pSysMem=v.data(); HRESULT hr=dev->CreateBuffer(&bd,&sd,&m.vb); if(FAILED(hr))return hr;
        m.count=UINT(v.size()); return S_OK;
    }
    HRESULT Init(HWND hwnd,int w,int h) {
        width=w;height=h; DXGI_SWAP_CHAIN_DESC sc{};sc.BufferCount=2;sc.BufferDesc.Width=w;sc.BufferDesc.Height=h;sc.BufferDesc.Format=DXGI_FORMAT_R8G8B8A8_UNORM;
        sc.BufferUsage=DXGI_USAGE_RENDER_TARGET_OUTPUT;sc.OutputWindow=hwnd;sc.SampleDesc.Count=1;sc.Windowed=TRUE;sc.SwapEffect=DXGI_SWAP_EFFECT_DISCARD;
        D3D_FEATURE_LEVEL fl{}; HRESULT hr=D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&sc,&swap,&dev,&fl,&ctx);
        if(FAILED(hr))return hr;
        ID3DBlob *vb=nullptr,*pb=nullptr,*err=nullptr;
        auto compile=[&](const char* entry,const char* target,ID3DBlob** out){ return D3DCompile(g_shader,strlen(g_shader),nullptr,nullptr,nullptr,entry,target,D3DCOMPILE_ENABLE_STRICTNESS,0,out,&err); };
        hr=compile("VS","vs_4_0",&vb); if(FAILED(hr))return hr;
        hr=compile("PS","ps_4_0",&pb); if(FAILED(hr))return hr;
        dev->CreateVertexShader(vb->GetBufferPointer(),vb->GetBufferSize(),nullptr,&vs);dev->CreatePixelShader(pb->GetBufferPointer(),pb->GetBufferSize(),nullptr,&ps);
        ID3DBlob* ptex=nullptr;compile("PSTex","ps_4_0",&ptex);dev->CreatePixelShader(ptex->GetBufferPointer(),ptex->GetBufferSize(),nullptr,&psTex);ptex->Release();
        ID3DBlob *v2=nullptr,*p2=nullptr,*pf=nullptr,*pt2=nullptr; compile("VS2D","vs_4_0",&v2);compile("PS2D","ps_4_0",&p2);compile("PSFont","ps_4_0",&pf);compile("PSTex2D","ps_4_0",&pt2);
        dev->CreateVertexShader(v2->GetBufferPointer(),v2->GetBufferSize(),nullptr,&vs2d);dev->CreatePixelShader(p2->GetBufferPointer(),p2->GetBufferSize(),nullptr,&ps2d);dev->CreatePixelShader(pf->GetBufferPointer(),pf->GetBufferSize(),nullptr,&psFont);dev->CreatePixelShader(pt2->GetBufferPointer(),pt2->GetBufferSize(),nullptr,&psTex2d);
        D3D11_INPUT_ELEMENT_DESC il[]={{"POSITION",0,DXGI_FORMAT_R32G32B32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},{"NORMAL",0,DXGI_FORMAT_R32G32B32_FLOAT,0,12,D3D11_INPUT_PER_VERTEX_DATA,0},{"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,24,D3D11_INPUT_PER_VERTEX_DATA,0},{"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,40,D3D11_INPUT_PER_VERTEX_DATA,0}};
        hr=dev->CreateInputLayout(il,4,vb->GetBufferPointer(),vb->GetBufferSize(),&layout);vb->Release();pb->Release();v2->Release();p2->Release();pf->Release();pt2->Release();if(err)err->Release();if(FAILED(hr))return hr;
        D3D11_BUFFER_DESC cbd{};cbd.ByteWidth=(sizeof(SceneCB)+15)&~15; cbd.Usage=D3D11_USAGE_DEFAULT;cbd.BindFlags=D3D11_BIND_CONSTANT_BUFFER;dev->CreateBuffer(&cbd,nullptr,&cb);
        D3D11_BUFFER_DESC ubd{};ubd.ByteWidth=sizeof(Vtx)*12000;ubd.Usage=D3D11_USAGE_DYNAMIC;ubd.BindFlags=D3D11_BIND_VERTEX_BUFFER;ubd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;dev->CreateBuffer(&ubd,nullptr,&uiVB);
        D3D11_DEPTH_STENCIL_DESC dd{};dd.DepthEnable=TRUE;dd.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ALL;dd.DepthFunc=D3D11_COMPARISON_LESS;dev->CreateDepthStencilState(&dd,&depthOn);dd.DepthEnable=FALSE;dd.DepthWriteMask=D3D11_DEPTH_WRITE_MASK_ZERO;dev->CreateDepthStencilState(&dd,&depthOff);
        D3D11_BLEND_DESC bd{};bd.RenderTarget[0].BlendEnable=TRUE;bd.RenderTarget[0].SrcBlend=D3D11_BLEND_SRC_ALPHA;bd.RenderTarget[0].DestBlend=D3D11_BLEND_INV_SRC_ALPHA;bd.RenderTarget[0].BlendOp=D3D11_BLEND_OP_ADD;bd.RenderTarget[0].SrcBlendAlpha=D3D11_BLEND_ONE;bd.RenderTarget[0].DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;bd.RenderTarget[0].BlendOpAlpha=D3D11_BLEND_OP_ADD;bd.RenderTarget[0].RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;dev->CreateBlendState(&bd,&blend);
        bd.RenderTarget[0].SrcBlend=D3D11_BLEND_SRC_ALPHA;bd.RenderTarget[0].DestBlend=D3D11_BLEND_INV_SRC_ALPHA;dev->CreateBlendState(&bd,&alphaBlend);
        D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;dev->CreateRasterizerState(&rd,&raster);
        D3D11_SAMPLER_DESC sm{};sm.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;sm.AddressU=sm.AddressV=sm.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;dev->CreateSamplerState(&sm,&sampler);
        MakeMesh(cube,MakeCube());MakeMesh(sphere,MakeSphere());CreateFontTexture();
        const HRESULT comHr=CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
        comInitialized=SUCCEEDED(comHr);
        if(FAILED(comHr)&&comHr!=RPC_E_CHANGED_MODE)return comHr;
        const std::filesystem::path root=FindProjectRoot();
        if(root.empty())return HRESULT_FROM_WIN32(ERROR_FILE_NOT_FOUND);
        hr=LoadTexture(tee3d::assets::AtlasPath(root,tee3d::assets::Atlas::Tee),teeSkin);if(FAILED(hr))return hr;
        hr=LoadTexture(tee3d::assets::AtlasPath(root,tee3d::assets::Atlas::Game),gameAtlas);if(FAILED(hr))return hr;
        ResizeTargets();ready=true;return S_OK;
    }
    std::filesystem::path FindProjectRoot() const {
        std::array<wchar_t,32768> module{};
        const DWORD length=GetModuleFileNameW(nullptr,module.data(),static_cast<DWORD>(module.size()));
        const std::filesystem::path exeDir=length?std::filesystem::path(std::wstring(module.data(),length)).parent_path():std::filesystem::current_path();
        const std::array<std::filesystem::path,4> candidates={exeDir,exeDir.parent_path(),std::filesystem::current_path(),std::filesystem::current_path().parent_path()};
        std::error_code ec;
        for(const auto& candidate:candidates)
            if(!candidate.empty()&&std::filesystem::exists(tee3d::assets::AtlasPath(candidate,tee3d::assets::Atlas::Tee),ec)&&std::filesystem::exists(tee3d::assets::AtlasPath(candidate,tee3d::assets::Atlas::Game),ec))
                return candidate;
        return {};
    }
    HRESULT LoadTexture(const std::filesystem::path& path,Texture& out) {
        IWICImagingFactory* factory=nullptr;IWICBitmapDecoder* decoder=nullptr;IWICBitmapFrameDecode* frame=nullptr;IWICFormatConverter* converter=nullptr;
        HRESULT hr=CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory));if(FAILED(hr))return hr;
        hr=factory->CreateDecoderFromFilename(path.c_str(),nullptr,GENERIC_READ,WICDecodeMetadataCacheOnLoad,&decoder);
        if(SUCCEEDED(hr))hr=decoder->GetFrame(0,&frame);if(SUCCEEDED(hr))hr=factory->CreateFormatConverter(&converter);
        if(SUCCEEDED(hr))hr=converter->Initialize(frame,GUID_WICPixelFormat32bppRGBA,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom);
        UINT w=0,h=0;if(SUCCEEDED(hr))hr=converter->GetSize(&w,&h);std::vector<uint8_t> pixels(size_t(w)*h*4);
        if(SUCCEEDED(hr))hr=converter->CopyPixels(nullptr,w*4,UINT(pixels.size()),pixels.data());
        if(SUCCEEDED(hr)){D3D11_TEXTURE2D_DESC td{};td.Width=w;td.Height=h;td.MipLevels=1;td.ArraySize=1;td.Format=DXGI_FORMAT_R8G8B8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;D3D11_SUBRESOURCE_DATA data{};data.pSysMem=pixels.data();data.SysMemPitch=w*4;ID3D11Texture2D* tex=nullptr;hr=dev->CreateTexture2D(&td,&data,&tex);if(SUCCEEDED(hr)){hr=dev->CreateShaderResourceView(tex,nullptr,&out.srv);tex->Release();out.width=int(w);out.height=int(h);}}
        if(converter)converter->Release();if(frame)frame->Release();if(decoder)decoder->Release();if(factory)factory->Release();return hr;
    }
    void CreateFontTexture() {
        const int W=256,H=144,CW=16,CH=24; BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bi.bmiHeader.biWidth=W;bi.bmiHeader.biHeight=-H;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
        void* pixels=nullptr;HDC screen=GetDC(nullptr),mem=CreateCompatibleDC(screen);HBITMAP bmp=CreateDIBSection(screen,&bi,DIB_RGB_COLORS,&pixels,nullptr,0);HGDIOBJ oldBmp=SelectObject(mem,bmp);HFONT font=CreateFontW(-17,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,FF_DONTCARE,L"Consolas");HGDIOBJ oldFont=SelectObject(mem,font);std::memset(pixels,0,W*H*4);SetBkMode(mem,TRANSPARENT);SetTextColor(mem,RGB(255,255,255));
        for(int ch=32;ch<128;ch++){int n=ch-32,x=(n%16)*CW+2,y=(n/16)*CH+2; wchar_t c=wchar_t(ch);TextOutW(mem,x,y,&c,1);}
        auto* px=static_cast<uint8_t*>(pixels);for(int i=0;i<W*H;i++){uint8_t a=std::max({px[i*4],px[i*4+1],px[i*4+2]});px[i*4]=px[i*4+1]=px[i*4+2]=255;px[i*4+3]=a;}
        D3D11_TEXTURE2D_DESC td{};td.Width=W;td.Height=H;td.MipLevels=1;td.ArraySize=1;td.Format=DXGI_FORMAT_B8G8R8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
        D3D11_SUBRESOURCE_DATA data{};data.pSysMem=pixels;data.SysMemPitch=W*4;ID3D11Texture2D* tex=nullptr;if(SUCCEEDED(dev->CreateTexture2D(&td,&data,&tex))){dev->CreateShaderResourceView(tex,nullptr,&fontSRV);tex->Release();}
        SelectObject(mem,oldFont);SelectObject(mem,oldBmp);DeleteObject(font);DeleteObject(bmp);DeleteDC(mem);ReleaseDC(nullptr,screen);
    }
    void ResizeTargets() {
        if(!swap)return; if(rtv)rtv->Release();if(dsv)dsv->Release();if(depth)depth->Release();
        ID3D11Texture2D* bb=nullptr;swap->GetBuffer(0,__uuidof(ID3D11Texture2D),(void**)&bb);dev->CreateRenderTargetView(bb,nullptr,&rtv);bb->Release();
        D3D11_TEXTURE2D_DESC td{};td.Width=UINT(width);td.Height=UINT(height);td.MipLevels=1;td.ArraySize=1;td.Format=DXGI_FORMAT_D24_UNORM_S8_UINT;td.SampleDesc.Count=1;td.BindFlags=D3D11_BIND_DEPTH_STENCIL;dev->CreateTexture2D(&td,nullptr,&depth);dev->CreateDepthStencilView(depth,nullptr,&dsv);
        D3D11_VIEWPORT vp{};vp.Width=float(width);vp.Height=float(height);vp.MaxDepth=1;ctx->RSSetViewports(1,&vp);float aspect=float(width)/std::max(1,height);proj=Perspective(PI/3,aspect,.1f,160);
    }
    void Resize(int w,int h) { if(!ready||w<1||h<1)return;width=w;height=h;ctx->OMSetRenderTargets(0,nullptr,nullptr);ResizeTargets(); }
    M4 View(V3 eye,V3 target){view=LookAt(eye,target,{0,1,0});cameraRight=Normalize(Cross({0,1,0},target-eye));return view;}
    void Begin() { float c[4]={.075f,.14f,.21f,1};ctx->ClearRenderTargetView(rtv,c);ctx->ClearDepthStencilView(dsv,D3D11_CLEAR_DEPTH|D3D11_CLEAR_STENCIL,1,0);ctx->OMSetRenderTargets(1,&rtv,dsv);ctx->RSSetState(raster);ctx->OMSetBlendState(nullptr,nullptr,0xffffffff);ctx->OMSetDepthStencilState(depthOn,0);ctx->IASetInputLayout(layout);ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);ctx->VSSetShader(vs,nullptr,0);ctx->PSSetShader(ps,nullptr,0);ctx->VSSetConstantBuffers(0,1,&cb); }
    void Draw(Mesh& mesh,const M4& world,const float color[4]) {
        SceneCB sc{};sc.world=world;sc.mvp=Mul(world,Mul(view,proj));std::memcpy(sc.tint,color,16);sc.uv[0]=sc.uv[1]=1;ctx->UpdateSubresource(cb,0,nullptr,&sc,0,0);
        UINT stride=sizeof(Vtx),offset=0;ctx->IASetVertexBuffers(0,1,&mesh.vb,&stride,&offset);ctx->PSSetShader(ps,nullptr,0);ctx->Draw(mesh.count,0);
    }
    void Draw(Mesh& mesh,const M4& world,std::initializer_list<float> color){float c[4]={1,1,1,1};int i=0;for(float v:color){if(i<4)c[i++]=v;}Draw(mesh,world,c);}
    M4 Obj(V3 p,V3 s,float yaw=0){return Mul(Mul(Scale(s.x,s.y,s.z),RotateY(yaw)),Translate(p));}
    void Part(Mesh& mesh,V3 root,float yaw,V3 local,V3 size,const float color[4],float partYaw=0){M4 w=Mul(Mul(Mul(Scale(size.x,size.y,size.z),RotateY(partYaw)),Translate(local)),Mul(RotateY(yaw),Translate(root)));Draw(mesh,w,color);}
    void Sprite(const Texture& tex,V3 center,float w,float h,float u0,float v0,float u1,float v1,const float color[4],V3 right={}) {
        if(!tex.srv)return;if(LenSq(right)<.001f)right=cameraRight;right=Normalize(right);V3 up{0,1,0};V3 p[4]={center+right*(-w*.5f)+up*(h*.5f),center+right*(w*.5f)+up*(h*.5f),center+right*(w*.5f)-up*(h*.5f),center+right*(-w*.5f)-up*(h*.5f)};
        const int ix[6]={0,1,2,0,2,3};const float uv[4][2]={{u0,v0},{u1,v0},{u1,v1},{u0,v1}};Vtx v[6]{};for(int i=0;i<6;i++){int q=ix[i];v[i].p[0]=p[q].x;v[i].p[1]=p[q].y;v[i].p[2]=p[q].z;v[i].n[2]=-1;std::memcpy(v[i].c,color,16);v[i].uv[0]=uv[q][0];v[i].uv[1]=uv[q][1];}
        D3D11_MAPPED_SUBRESOURCE map{};if(FAILED(ctx->Map(uiVB,0,D3D11_MAP_WRITE_DISCARD,0,&map)))return;std::memcpy(map.pData,v,sizeof(v));ctx->Unmap(uiVB,0);UINT stride=sizeof(Vtx),offset=0;ctx->IASetVertexBuffers(0,1,&uiVB,&stride,&offset);SceneCB sc{};sc.world=M4::Identity();sc.mvp=Mul(view,proj);sc.tint[0]=sc.tint[1]=sc.tint[2]=sc.tint[3]=1;sc.uv[0]=sc.uv[1]=1;ctx->UpdateSubresource(cb,0,nullptr,&sc,0,0);ctx->VSSetConstantBuffers(0,1,&cb);ctx->VSSetShader(vs,nullptr,0);ctx->PSSetShader(psTex,nullptr,0);ctx->PSSetShaderResources(1,1,&tex.srv);ctx->PSSetSamplers(1,1,&sampler);ctx->OMSetBlendState(alphaBlend,nullptr,0xffffffff);ctx->Draw(6,0);ID3D11ShaderResourceView* none=nullptr;ctx->PSSetShaderResources(1,1,&none);ctx->OMSetBlendState(nullptr,nullptr,0xffffffff);
    }
    void SpriteUI(const Texture& tex,float x,float y,float w,float h,float u0,float v0,float u1,float v1,const float color[4]) {
        if(!tex.srv)return;
        const float x0=x/width*2-1,x1=(x+w)/width*2-1;
        const float y0=1-y/height*2,y1=1-(y+h)/height*2;
        const float points[4][4]={{x0,y0,u0,v0},{x1,y0,u1,v0},{x1,y1,u1,v1},{x0,y1,u0,v1}};
        const int indices[6]={0,1,2,0,2,3};Vtx vertices[6]{};
        for(int i=0;i<6;i++){const int q=indices[i];vertices[i].p[0]=points[q][0];vertices[i].p[1]=points[q][1];vertices[i].n[2]=-1;vertices[i].uv[0]=points[q][2];vertices[i].uv[1]=points[q][3];std::memcpy(vertices[i].c,color,16);}
        D3D11_MAPPED_SUBRESOURCE map{};if(FAILED(ctx->Map(uiVB,0,D3D11_MAP_WRITE_DISCARD,0,&map)))return;std::memcpy(map.pData,vertices,sizeof(vertices));ctx->Unmap(uiVB,0);
        UINT stride=sizeof(Vtx),offset=0;ctx->IASetVertexBuffers(0,1,&uiVB,&stride,&offset);ctx->VSSetShader(vs2d,nullptr,0);ctx->PSSetShader(psTex2d,nullptr,0);
        ctx->PSSetShaderResources(1,1,&tex.srv);ctx->PSSetSamplers(1,1,&sampler);ctx->OMSetDepthStencilState(depthOff,0);ctx->OMSetBlendState(alphaBlend,nullptr,0xffffffff);ctx->Draw(6,0);
        ID3D11ShaderResourceView* none=nullptr;ctx->PSSetShaderResources(1,1,&none);
    }
    void AddUIVert(std::vector<Vtx>& out,float x,float y,float color[4],float u=0,float v=0){Vtx a{};a.p[0]=x/width*2-1;a.p[1]=1-y/height*2;a.p[2]=0;a.n[2]=-1;std::memcpy(a.c,color,16);a.uv[0]=u;a.uv[1]=v;out.push_back(a);}
    void Rect(float x,float y,float w,float h,float r,float g,float b,float a=1) {
        float col[4]={r,g,b,a};float x0=x/width*2-1,x1=(x+w)/width*2-1,y0=1-y/height*2,y1=1-(y+h)/height*2;
        auto put=[&](float xx,float yy){Vtx v{};v.p[0]=xx;v.p[1]=yy;v.c[0]=r;v.c[1]=g;v.c[2]=b;v.c[3]=a;v.n[2]=-1;uiSolid.push_back(v);};
        put(x0,y0);put(x1,y0);put(x1,y1);put(x0,y0);put(x1,y1);put(x0,y1);
    }
    void Text(float x,float y,float scale,const std::string& s,float r=0.94f,float g=0.96f,float b=1) {
        float col[4]={r,g,b,1};float xstart=x;const int cw=16,ch=24,W=256,H=144;
        for(unsigned char c:s){if(c=='\n'){x=xstart;y+=scale*14;continue;}if(c<32||c>127)c='?';int n=c-32,ix=(n%16)*cw,iy=(n/16)*ch;float u0=float(ix)/W,v0=float(iy)/H,u1=float(ix+cw)/W,v1=float(iy+ch)/H;float x0=x/width*2-1,x1=(x+scale*8)/width*2-1,y0=1-y/height*2,y1=1-(y+scale*12)/height*2;
            auto p=[&](float xx,float yy,float u,float v){Vtx a{};a.p[0]=xx;a.p[1]=yy;a.n[2]=-1;std::memcpy(a.c,col,16);a.uv[0]=u;a.uv[1]=v;uiText.push_back(a);};p(x0,y0,u0,v0);p(x1,y0,u1,v0);p(x1,y1,u1,v1);p(x0,y0,u0,v0);p(x1,y1,u1,v1);p(x0,y1,u0,v1);x+=scale*8;}
    }
    void FlushUI() {
        auto draw=[&](std::vector<Vtx>& v,ID3D11PixelShader* shader){if(v.empty())return;D3D11_MAPPED_SUBRESOURCE map{};if(SUCCEEDED(ctx->Map(uiVB,0,D3D11_MAP_WRITE_DISCARD,0,&map))){std::memcpy(map.pData,v.data(),v.size()*sizeof(Vtx));ctx->Unmap(uiVB,0);UINT stride=sizeof(Vtx),offset=0;ctx->IASetVertexBuffers(0,1,&uiVB,&stride,&offset);ctx->VSSetShader(vs2d,nullptr,0);ctx->PSSetShader(shader,nullptr,0);ctx->Draw(UINT(v.size()),0);}};
        ctx->OMSetDepthStencilState(depthOff,0);ctx->OMSetBlendState(blend,nullptr,0xffffffff);draw(uiSolid,ps2d);if(fontSRV){ctx->PSSetShaderResources(0,1,&fontSRV);ctx->PSSetSamplers(0,1,&sampler);draw(uiText,psFont);ID3D11ShaderResourceView* none=nullptr;ctx->PSSetShaderResources(0,1,&none);}uiSolid.clear();uiText.clear();
    }
    void Present(){swap->Present(1,0);}
    void Shutdown(){if(ctx)ctx->ClearState();auto rel=[](auto*& p){if(p){p->Release();p=nullptr;}};rel(cube.vb);rel(sphere.vb);rel(teeSkin.srv);rel(gameAtlas.srv);rel(swap);rel(rtv);rel(dsv);rel(depth);rel(depthOn);rel(depthOff);rel(blend);rel(alphaBlend);rel(raster);rel(cb);rel(uiVB);rel(vs);rel(ps);rel(psTex);rel(vs2d);rel(ps2d);rel(psFont);rel(psTex2d);rel(layout);rel(fontSRV);rel(sampler);rel(ctx);rel(dev);if(comInitialized){CoUninitialize();comInitialized=false;}}
};

}
