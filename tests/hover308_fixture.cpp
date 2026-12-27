#include "../junkinotch.wh.cpp"
#include <cstdio>
// Fake DDA COM boundary returns only an owned fabricated D3D texture and
// documented metadata. Never DuplicateOutput or acquire any desktop image.
class SyntheticDup269 final:public IDXGIOutputDuplication{
    ULONG refs=1;ComPtr<IDXGIResource> image;
public:
    DXGI_OUTDUPL_FRAME_INFO info{};bool timeout=false;unsigned acquired=0,released=0;bool held=false;
    explicit SyntheticDup269(IDXGIResource* r):image(r){r->AddRef();}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** out) override {if(!out)return E_POINTER;*out=nullptr;if(id==__uuidof(IUnknown)||id==__uuidof(IDXGIObject)||id==__uuidof(IDXGIOutputDuplication)){*out=static_cast<IDXGIOutputDuplication*>(this);AddRef();return S_OK;}return E_NOINTERFACE;}
    ULONG STDMETHODCALLTYPE AddRef() override {return ++refs;}
    ULONG STDMETHODCALLTYPE Release() override {const ULONG n=--refs;if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE SetPrivateData(REFGUID,UINT,const void*) override {return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE SetPrivateDataInterface(REFGUID,const IUnknown*) override {return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE GetPrivateData(REFGUID,UINT*,void*) override {return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE GetParent(REFIID,void**) override {return E_NOTIMPL;}
    void STDMETHODCALLTYPE GetDesc(DXGI_OUTDUPL_DESC* d) override {if(d)*d={};}
    HRESULT STDMETHODCALLTYPE AcquireNextFrame(UINT,DXGI_OUTDUPL_FRAME_INFO* f,IDXGIResource** r) override {if(timeout)return DXGI_ERROR_WAIT_TIMEOUT;if(!r||!f||held)return DXGI_ERROR_INVALID_CALL;held=true;++acquired;*f=info;*r=image.Get();(*r)->AddRef();return S_OK;}
    HRESULT STDMETHODCALLTYPE GetFrameDirtyRects(UINT,RECT*,UINT* required) override {if(required)*required=0;return S_OK;}
    HRESULT STDMETHODCALLTYPE GetFrameMoveRects(UINT,DXGI_OUTDUPL_MOVE_RECT*,UINT* required) override {if(required)*required=0;return S_OK;}
    HRESULT STDMETHODCALLTYPE GetFramePointerShape(UINT,void*,UINT*,DXGI_OUTDUPL_POINTER_SHAPE_INFO*) override {return E_NOTIMPL;}
    HRESULT STDMETHODCALLTYPE MapDesktopSurface(DXGI_MAPPED_RECT*) override {return E_ACCESSDENIED;}
    HRESULT STDMETHODCALLTYPE UnMapDesktopSurface() override {return E_ACCESSDENIED;}
    HRESULT STDMETHODCALLTYPE ReleaseFrame() override {if(!held)return DXGI_ERROR_INVALID_CALL;held=false;++released;return S_OK;}
};
static LRESULT CALLBACK Cursor269Proc(HWND h,UINT m,WPARAM w,LPARAM l){if(m==WM_NCHITTEST)return HTTRANSPARENT;return DefWindowProcW(h,m,w,l);}
static int Cursor269Fixture(){
 int pass=0,fail=0;auto check=[&](bool ok,const char* message){printf("%s %s\n",ok?"PASS":"FAIL",message);pass+=ok;fail+=!ok;return ok;};
 SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
 {
  // Render the complete DC pass. A GDI-only preview can look correct in
  // isolation and still disappear when the enclosing D2D card is committed.
  GearSettings::View::MaterialPreview preview;
  // Fully owned BGRA grid. No wallpaper or private screen required.
  auto& wall=preview.wallpaper;wall.width=320;wall.height=180;
  wall.bgra.resize(320*180*4);
  for(int y=0;y<180;y++)for(int x=0;x<320;x++){
   auto* p=wall.bgra.data()+(y*320+x)*4;
   p[0]=x%256;p[1]=y;p[2]=(x/14+y/8)%2?170:32;p[3]=255;
  }
  const auto square=wall.crop(180,180),wide=wall.crop(320,80);
  check((square.front()&65535)==70&&(square.back()&65535)==(179*256+249),"wallpaper preserves center across narrow previews");
  check((wide.front()&65535)==0&&(wide.back()&65535)==(79*256+63),"wide preview samples from the top edge");
  SettingsUI::VectorCanvas canvas;
  SettingsUI::PaintBuffer frame;
  ComPtr<ID2D1Factory> factory;
  const RECT area{0,0,416,64};
  HDC screen=GetDC(nullptr);
  bool ready=screen&&frame.ensure(screen,416,64,true);
  if(screen)ReleaseDC(nullptr,screen);
  ready=ready&&SUCCEEDED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,factory.Put()));
  for(bool acrylic:{false,true,true}){
   if(!check(ready&&canvas.begin(factory.Get(),frame.dc,area,acrylic),"Settings preview render target"))break;
   canvas.fill(SettingsUI::FloatRect(area),RGB(30,30,30),0);
   auto sample=std::make_unique<JunkiNotchUiController>();
   sample->systemTransparencyEnabled=true;
   ModSettings opts;opts.eyesEnabled=true;
   for(int i=0;i<4;++i)check(preview.draw(canvas,{6+i*104,8,96+i*104,54},i,*sample,opts,HwState{}),"render material");
   if(!check(canvas.end(),"Settings preview EndDraw"))break;
   GdiFlush();
   for(int i=0;i<4;++i){
    int visible=0,different=0;
    for(int y=0;y<46;++y)for(int x=0;x<90;++x){
     auto* p=frame.pixels+(8+y)*frame.width+6+i*104+x;
     if((*p&0xffffff)!=0x1e1e1e&&(!acrylic||*p>>24==255))++visible;
     if(i&&*p!=p[-104])++different;
    }
    printf("preview %d visible %d different %d\n",i,visible,different);
    check(visible>4000&&(!i||different>100),"material pixels survive card composition");
   }
   if(!acrylic){
    std::vector<uint32_t> before(frame.pixels,frame.pixels+64*frame.width);
    opts.blurStrength=40;opts.appearanceTint=95;opts.clearGlassTint=90;
    if(!check(canvas.begin(factory.Get(),frame.dc,area,false),"preview controls target"))break;
    for(int i=1;i<=3;++i)preview.draw(canvas,{6+i*104,8,96+i*104,54},i,*sample,opts,HwState{});
    if(!check(canvas.end(),"preview controls EndDraw"))break;
    GdiFlush();
    for(int i=1;i<=3;++i){
     int changed=0;
     for(int y=8;y<54;++y)for(int x=6+i*104;x<96+i*104;++x){
      int n=y*frame.width+x;
      if(before[n]!=frame.pixels[n])++changed;
     }
     printf("material %d changed %d\n",i,changed);
     check(changed>20,"material setting changes rendered pixels");
    }
    // Exercise the same hardware path used in Settings without sampling the desktop.
    ComPtr<ID3D11Device> hardware;
    if(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                                 nullptr,0,D3D11_SDK_VERSION,hardware.Put(),nullptr,nullptr))){
     sample->clearGpu.device=hardware;
     opts.clearGlassRenderer=ClearGlassRenderer::Auto;opts.liveBackdrop=true;opts.clearGlassRealOptics=true;
     auto renderSample=[&](const ModSettings& option){
      std::vector<uint32_t> pixels;
      if(!canvas.begin(factory.Get(),frame.dc,area,false))return pixels;
      const bool ok=preview.draw(canvas,{0,0,180,64},3,*sample,option,HwState{});
      if(!canvas.end()||!ok)return pixels;
      GdiFlush();
      for(int y=0;y<64;++y)pixels.insert(pixels.end(),frame.pixels+y*frame.width,frame.pixels+y*frame.width+180);
      return pixels;
     };
     for(auto style:{JunkiNotchStyle::Notch,JunkiNotchStyle::Pill}){
      opts.islandStyle=style;opts.clearGlassTint=0;opts.clearGlassSpecular=70;
      opts.clearGlassRefraction=80;opts.clearGlassMagnify=112;
      const auto base=renderSample(opts);
      check(!base.empty()&&preview.tiles[3].shaderUsed,"Settings hardware shader rendered");
      auto serial=preview.gpu?preview.gpu->serial:0;
      check(renderSample(opts)==base&&preview.gpu&&preview.gpu->serial==serial,"cache hit skips GPU pass");
      for(int i=0;i<4;++i){
       auto changed=opts;
       if(i==0)changed.clearGlassTint=75;
       if(i==1)changed.clearGlassSpecular=0;
       if(i==2)changed.clearGlassRefraction=0;
       if(i==3)changed.clearGlassMagnify=150;
       const auto next=renderSample(changed);int diff=0;
       if(next.size()==base.size())for(size_t j=0;j<next.size();++j)diff+=next[j]!=base[j];
       printf("GPU preview style=%d control=%d changed=%d\n",int(style),i,diff);
       check(diff>0&&preview.tiles[3].shaderUsed,"optical control changes hardware output");
      }
     }
     opts.clearGlassRenderer=ClearGlassRenderer::CpuGdi;
     check(!renderSample(opts).empty()&&!preview.tiles[3].shaderUsed,"CPU selection drops GPU sample");
    }else printf("SKIP no D3D11 hardware for preview\n");
    if(!check(canvas.begin(factory.Get(),frame.dc,area,false),"badge pass"))break;
    for(int i=0;i<6;++i){
     opts.sysMonCompactStyle=ParseResourceCompactStyle(i);
     preview.badge(canvas,{0,0,200,32},*sample,opts,false);
     check(preview.draw(canvas,{208,0,408,64},4+i,*sample,opts,HwState{}),"style and clock tile");
    }
    for(int i=0;i<4;++i){
     opts.aiCompactStyle=ParseAiCompactStyle(i);
     preview.badge(canvas,{0,32,200,64},*sample,opts,true);
    }
    for(auto page:kDockPages)preview.page(canvas,{0,0,160,42},page,0x2288ff,*sample,opts);
    check(preview.tiles[preview.pageShell].bitmap.Get()!=nullptr,"all page miniatures share wallpaper shell");
    check(preview.tiles[preview.metricShell].bitmap&&preview.tiles[preview.agentShell].bitmap,"metric and agent material shells");
    for(bool show:{false,true}){
     opts.showPreview=show;
     check(preview.draw(canvas,{210,0,411,63},preview.todayCard,*sample,opts,HwState{}),"Today samples and privacy variants");
    }
    check(sample->history.empty()&&sample->pendingHits.empty(),"sample notifications and hits remain isolated");
    check(canvas.end(),"resource and AI badges EndDraw");
   }
  }
 }
 auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;ModSettings c;c.theme=JunkiNotchTheme::LiquidGlass;c.themeAppearance=ThemeAppearance::Dark;c.alternatePreset=AlternateMaterialPreset::ClearGlass;c.clearGlassRenderer=ClearGlassRenderer::Auto;c.clearGlassRealOptics=true;c.appearanceGlass=true;c.liveBackdrop=true;c.islandStyle=JunkiNotchStyle::Pill;
 MediaState media;media.active=true;u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;
 check(!ShowContinuePlaying(u,c,media),"queue off by default");
 c.continuePlayingBeta=true;
 check(ShowContinuePlaying(u,c,media),"beta opt-in");
 c.continuePlayingBeta=false;
 check(!ShowContinuePlaying(u,c,media),"disable queue again");
 ContinueQueue test;test.bit=true;media.title=test.title=L"Same";media.artist=test.artist=L"Artist";
 media.appName=L"BitChord";media.aumid=L"Brave";
 check(!ContinueMatches(test,media),"same title and artist cannot bind another app");
 media.aumid=L"BitChord.exe";check(ContinueMatches(test,media),"BitChord confirms session");
 u.pendingQueue.width=200;u.continueSource=123;u.continueGeneration=4;
 u.pendingContinueRows[0]=ContinueTrack{};u.pendingContinueRows[0]->index=1;
 u.commitQueueHits();u.pendingContinueRows[0]=ContinueTrack{};u.pendingContinueRows[0]->index=2;
 u.continueGeneration=5;
 check(u.continueRows[0]->index==1&&u.shownQueueGeneration==4,"unpresented proposal cannot change action");
 u.commitQueueHits();check(u.continueRows[0]->index==2&&u.shownQueueGeneration==5,"successful Present commits new action");
 u.pendingQueue={};u.pendingContinueRows={};u.commitQueueHits();
 u.systemTransparencyEnabled=true;u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;u.studioSample=true;u.studioRasterScale=1;u.hMon=MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);MONITORINFO mi{};mi.cbSize=sizeof(mi);if(GetMonitorInfoW(u.hMon,&mi))u.monRect=mi.rcMonitor;
 g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();QueryPerformanceFrequency(&u.qpcFreq);
 if(!check(InitD2DResources(u)&&EnsureRenderSurface(u,c),"synthetic base surface initialized"))return 1;
 const auto inst=GetModuleHandleW(nullptr);WNDCLASSW wc{};wc.lpfnWndProc=Cursor269Proc;wc.hInstance=inst;wc.lpszClassName=L"JunkiCursor269Synthetic";
 if(!check(RegisterClassW(&wc)!=0,"owned offscreen fixture class"))return 1;
 u.lastWinX=u.lastWinY=-30000;
 u.hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,u.lastWinX,u.lastWinY,u.canvasPxW,u.canvasPxH,nullptr,nullptr,inst,nullptr);
 u.inputHwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,u.lastWinX,u.lastWinY,u.canvasPxW,u.canvasPxH,nullptr,nullptr,inst,nullptr);
 auto cleanup=[&](){PurgeClearDxgiBackdrop(u);DestroyRenderSurface(u);if(u.hwnd){SetWindowDisplayAffinity(u.hwnd,WDA_NONE);DestroyWindow(u.hwnd);}if(u.inputHwnd)DestroyWindow(u.inputHwnd);u.hwnd=nullptr;u.inputHwnd=nullptr;UnregisterClassW(wc.lpszClassName,inst);};
 if(!check(u.hwnd&&u.inputHwnd&&BlankClearGpuCoordinator(u),"owned coordinator blanked")){cleanup();return 1;}
 ShowWindow(u.hwnd,SW_SHOWNOACTIVATE);u.appliedDisplayAffinity=WDA_EXCLUDEFROMCAPTURE;u.displayAffinityExcluded=true;
 if(!check(SetWindowDisplayAffinity(u.hwnd,WDA_EXCLUDEFROMCAPTURE)&&VerifyDxgiExclusion(u.hwnd),"owned coordinator exact affinity")){cleanup();return 1;}
 u.studioSample=false;u.surfaceDirty=true;
 if(!check(EnsureRenderSurface(u,c)&&u.clearGpu.active&&u.clearGpu.directOutput&&VerifyClearDxgiExclusion(u),"actual Auto GPU presenter initialized but no DDA session")){cleanup();return 1;}
 const int width=u.canvasPxW,height=u.canvasPxH;u.activeBackdropKind=BackdropProviderKind::DesktopDuplication;
 const auto geom=[&](float w,float h){u.spW.Snap(w);u.spH.Snap(h);u.spBotR.Snap(24.f);u.spAlpha.Snap(1.f);return ComputeMaterialGeometry(u,c);};
 auto g=geom(320.f,150.f);
 std::vector<uint32_t> data(size_t(width)*height,0xff1234abu);D3D11_TEXTURE2D_DESC td{};td.Width=width;td.Height=height;td.MipLevels=1;td.ArraySize=1;td.Format=DXGI_FORMAT_B8G8R8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
 D3D11_SUBRESOURCE_DATA init{};init.pSysMem=data.data();init.SysMemPitch=width*4;
 ComPtr<ID3D11Texture2D> tex;ComPtr<IDXGIResource> res;
 if(!check(SUCCEEDED(u.clearGpu.device->CreateTexture2D(&td,&init,tex.Put()))&&SUCCEEDED(tex->QueryInterface(__uuidof(IDXGIResource),res.PutVoid())),"fabricated source texture only")){cleanup();return 1;}
 auto& bp=u.backdrop;SyntheticDup269* dup=nullptr;
 auto seed=[&](){bp.worker=std::make_shared<ClearDxgiWorker>(u.hwnd,u.hMon,bp.workerNextGeneration++,u.clearGpu.visualHwnd);bp.boundMon=u.hMon;bp.stageW=width;bp.stageH=height;bp.outRect={u.lastWinX,u.lastWinY,u.lastWinX+width,u.lastWinY+height};dup=new SyntheticDup269(res.Get());bp.directDupl=ComPtr<IDXGIOutputDuplication>(dup);};
 seed();
 auto info=[](bool desktop,bool pointer,bool hardware,bool masked){DXGI_OUTDUPL_FRAME_INFO f{};f.LastPresentTime.QuadPart=desktop?100:0;f.LastMouseUpdateTime.QuadPart=pointer?100:0;f.PointerPosition.Visible=hardware?TRUE:FALSE;f.ProtectedContentMaskedOut=masked?TRUE:FALSE;return f;};
 const RECT screen{u.lastWinX,u.lastWinY,u.lastWinX+width,u.lastWinY+height};
 const ClearDxgiCursorObservation absent{},here{true,{u.lastWinX+100,u.lastWinY+14,u.lastWinX+145,u.lastWinY+58}},next{true,{u.lastWinX+145,u.lastWinY+20,u.lastWinX+182,u.lastWinY+60}};
 auto poll=[&](DXGI_OUTDUPL_FRAME_INFO fi,const ClearDxgiCursorObservation& obs){dup->info=fi;bp.directLastPoll=0;bool got=false;return UpdateDirectOutputGpuBackdrop(u,g,got,&obs);};
 // DDA pointer position only valid on nonzero LastMouseUpdateTime. Test
 // first-present unknown, separated hardware, missing OS cursor, recrop,
 // mask reset and actual direct adapter duplication reset.
 ClearDxgiCursorState st{};st.observe(info(false,true,false,false),here);check(st.canvas(screen,u.lastWinX,u.lastWinY,false).empty(),"pointer-only before first desktop never invents image footprint");
 st={};st.observe(info(true,false,false,false),here);auto unknown=st.canvas(screen,u.lastWinX,u.lastWinY,false);check(!unknown.empty()&&unknown.first.left==100&&unknown.first.top==14,"unknown separate state on actual present conservatively guards showing OS cursor");
 st.observe(info(false,true,true,false),next);check(st.canvas(screen,u.lastWinX,u.lastWinY,false).same(unknown),"pointer-only update preserves prior image footprint even when hardware state changes");
 st.observe(info(true,false,false,false),next);check(st.canvas(screen,u.lastWinX,u.lastWinY,false).empty(),"known hardware-separate state persists on zero mouse-update present and clears old image guard");
 st.observe(info(true,true,false,false),absent);check(st.canvas(screen,u.lastWinX,u.lastWinY,false).empty(),"separate Visible false plus no OS cursor has no newly suspected cursor footprint");
 st={};st.observe(info(true,true,false,false),here);st.observe(info(true,false,false,false),next);auto moving=st.canvas(screen,u.lastWinX,u.lastWinY,false);check(!IsRectEmpty(&moving.first)&&!IsRectEmpty(&moving.second)&&moving.first.left==145&&moving.second.left==100,"adjacent visible cursor footprints remain disjoint bounded metadata across actual new desktop present");
 const RECT narrow{u.lastWinX+150,u.lastWinY+10,u.lastWinX+160,u.lastWinY+40};auto clipped=st.canvas(narrow,u.lastWinX,u.lastWinY,false);check(clipped.first.left==150&&clipped.first.right==160&&clipped.first.bottom==40&&IsRectEmpty(&clipped.second),"absolute cursor footprint clips to private ROI before converting to canvas");
 check(st.canvas(screen,u.lastWinX,u.lastWinY,true).same(moving),"mask transition retains only geometric exclusion across identical frames");
 st.observe(info(true,false,false,false),absent);st.observe(info(true,false,false,false),absent);check(st.canvas(screen,u.lastWinX,u.lastWinY,false).empty(),"two fresh desktop observations without OS cursor retire prior footprint");
 const RECT request=RequiredClearDxgiRegion(u,g,true,42.f,12.f);
 const LONG rx=u.lastWinX+(request.left+request.right)/2,ry=u.lastWinY+(request.top+request.bottom)/2;
 const ClearDxgiCursorObservation realHere{true,{rx-10,ry-10,rx+10,ry+10}},realNext{true,{rx+12,ry-8,rx+32,ry+12}};
 printf("DIRECT_CURSOR_QA requested=[%ld,%ld,%ld,%ld] synthetic=[%ld,%ld,%ld,%ld]\n",request.left,request.top,request.right,request.bottom,realHere.bounds.left-u.lastWinX,realHere.bounds.top-u.lastWinY,realHere.bounds.right-u.lastWinX,realHere.bounds.bottom-u.lastWinY);
 check(!poll(info(false,true,false,false),realHere)&&!bp.hasFrame&&bp.cursorGuard.empty(),"actual direct initial pointer-only no publication or guard");
 check(poll(info(true,true,false,false),realHere)&&bp.hasFrame&&!bp.cursorGuard.empty()&&dup->acquired==dup->released,"actual direct fresh possibly embedded frame publishes bounded guard with exact current ROI");
 if(bp.directHeldDesktop){
    auto old=bp.validCanvasPxRc;
    auto gen=bp.snapGen;
    dup->timeout=true;bp.directLastPoll=0;
    g=geom(540,225);
    bool got=false;
    check(UpdateDirectOutputGpuBackdrop(u,g,got)&&got&&bp.snapGen!=gen&&bp.validCanvasPxRc.left<old.left&&bp.snapBmp,"idle expansion recrops GPU and D2D");
    dup->timeout=false;
 }
 auto firstGuard=bp.cursorGuard;const auto firstGen=bp.snapGen;
 check(poll(info(false,true,false,false),realNext)&&bp.snapGen==firstGen&&bp.cursorGuard.same(firstGuard),"direct same-ROI pointer-only keeps exact prior frame guard without new publication");
 check(poll(info(true,true,true,false),realNext)&&bp.cursorGuard.empty()&&bp.snapGen!=firstGen,"direct fresh known separate hardware updates source and retires prior image guard");
 check(poll(info(true,true,false,false),realHere)&&!bp.cursorGuard.empty(),"actual direct new potentially embedded cursor refresh bypasses old dirty skip");
 const auto oldEpoch=bp.workerEpoch,oldGen=bp.snapGen;
 check(poll(info(false,true,false,true),realHere)&&bp.workerEpoch>oldEpoch&&bp.snapGen!=oldGen&&!bp.cursorGuard.empty()&&bp.lastProtectedMaskedOut,"new epoch purges pixels without a hole in background protection");
 check(poll(info(true,true,false,false),absent)&&bp.workerEpoch>oldEpoch,"fresh unmasked present with absent pointer still requires current source and epoch"); check(poll(info(true,false,false,false),absent)&&bp.cursorGuard.empty(),"next real present absent retires one-observation conservative metadata guard");
 PurgeClearDxgiBackdrop(u);seed();
 check(bp.cursorGuard.empty()&&!poll(info(false,true,false,false),realHere)&&!bp.hasFrame,"duplication recreate resets cursor metadata and first-presentation requirement");
 check(poll(info(true,true,true,false),realHere)&&bp.cursorGuard.empty()&&bp.hasFrame&&dup->acquired==dup->released,"fresh separate hardware frame after reset does not guard and release is balanced");
 // Pure CPU complement partitions a source rect exactly and does not
 // cover guard holes; rectangles are disjoint and clipped.
 {
  RECT full{0,0,64,40};ClearDxgiCursorGuard holes{{-5,3,20,18},{12,12,70,24}};
  auto parts=ClearDxgiCursorComplement(full,holes);unsigned invalid=0,covered=0;
  for(int yy=0;yy<40;yy++)for(int xx=0;xx<64;xx++){POINT p{xx,yy};unsigned count=0;for(auto& rc:parts)count+=PtInRect(&rc,p)!=FALSE;RECT a=holes.first,b=holes.second;InflateRect(&a,1,1);InflateRect(&b,1,1);bool blocked=PtInRect(&a,p)||PtInRect(&b,p);invalid+=count!=(blocked?0u:1u);covered+=count;}
  check(invalid==0&&covered>0&&parts.size()<=16,"actual CPU complement geometry covers source only once outside both clipped guard holes");
 }
 // Guarded shaders must not sample any RGB that belongs to the suspected
 // embedded cursor, including chromatic edge dispersion. Two owned fabricated
 // sources differing only in guard rect must render identically with guard.
 const auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,g.h,&u);
 // Actual D2D fallback: draw the production baked base, which removes
 // guarded regions before magnification/displacement, onto a wholly owned
 // D3D texture on the existing offscreen synthetic presenter device.
 {
  auto& gpu=u.clearGpu;auto* dc=gpu.context.Get();ComPtr<ID3D11DeviceContext> gc;gpu.device->GetImmediateContext(gc.Put());
  D3D11_TEXTURE2D_DESC td{};td.Width=width;td.Height=height;td.MipLevels=td.ArraySize=1;td.Format=DXGI_FORMAT_B8G8R8A8_UNORM;td.SampleDesc.Count=1;td.BindFlags=D3D11_BIND_RENDER_TARGET|D3D11_BIND_SHADER_RESOURCE;
  ComPtr<ID3D11Texture2D> owned,stage;ComPtr<IDXGISurface> surf;ComPtr<ID2D1Bitmap1> target;
  bool ready=SUCCEEDED(gpu.device->CreateTexture2D(&td,nullptr,owned.Put()))&&SUCCEEDED(owned->QueryInterface(__uuidof(IDXGISurface),surf.PutVoid()));
  const auto props=D2D1::BitmapProperties1(D2D1_BITMAP_OPTIONS_TARGET|D2D1_BITMAP_OPTIONS_CANNOT_DRAW,D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96);
  ready=ready&&SUCCEEDED(dc->CreateBitmapFromDxgiSurface(surf.Get(),&props,target.Put()));td.Usage=D3D11_USAGE_STAGING;td.BindFlags=0;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;ready=ready&&SUCCEEDED(gpu.device->CreateTexture2D(&td,nullptr,stage.Put()));if(!check(ready,"owned D2D fallback raster target created")){cleanup();return 1;}
  const int cx=std::clamp(int(g.cx),20,width-20),cy=std::clamp(int(g.topY+g.h*.5f),20,height-20);const ClearDxgiCursorGuard holes{{cx-10,cy-10,cx+12,cy+12},{}};
  auto a=data,b=data;for(int yy=holes.first.top;yy<holes.first.bottom;yy++)for(int xx=holes.first.left;xx<holes.first.right;xx++)b[size_t(yy)*width+xx]=0xff00ff00u;
  uint64_t gen=1000;
  auto paint=[&](const std::vector<uint32_t>& pixels,bool guarded){const auto bmpProps=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96);
   bp.snapBmp.Reset();if(FAILED(u.rt->CreateBitmap(D2D1::SizeU(width,height),pixels.data(),width*4,bmpProps,bp.snapBmp.Put())))return std::vector<uint32_t>{};bp.cursorGuard=guarded?holes:ClearDxgiCursorGuard{};
   if(!EnsureLiquidBaseBaked(u,c,g,mp,bp.snapBmp.Get(),gen++))return std::vector<uint32_t>{};
   dc->SetTarget(target.Get());dc->BeginDraw();dc->SetTransform(D2D1::Matrix3x2F::Identity());dc->Clear(D2D1::ColorF(0,0,0,0));dc->DrawBitmap(u.matCache.liquidBaseBmp.Get(),D2D1::RectF(0,0,float(width),float(height)),1,D2D1_BITMAP_INTERPOLATION_MODE_LINEAR);const bool ok=SUCCEEDED(dc->EndDraw());dc->SetTarget(nullptr);std::vector<uint32_t> result;
   if(ok){gc->CopyResource(stage.Get(),owned.Get());D3D11_MAPPED_SUBRESOURCE map{};if(SUCCEEDED(gc->Map(stage.Get(),0,D3D11_MAP_READ,0,&map))){result.resize(size_t(width)*height);for(int yy=0;yy<height;yy++)memcpy(result.data()+size_t(yy)*width,static_cast<const char*>(map.pData)+size_t(yy)*map.RowPitch,width*4);gc->Unmap(stage.Get(),0);}}return result;};
  const auto rawA=paint(a,false),rawB=paint(b,false),safeA=paint(a,true),safeB=paint(b,true);
  check(rawA.size()==size_t(width)*height&&rawB.size()==rawA.size()&&rawA!=rawB&&safeA.size()==rawA.size()&&safeA==safeB,"actual D2D baked source excludes embedded cursor RGB before optical displacement incl bilinear boundary");
  check(paint(a,false)==rawA,"unguarded D2D source unaffected by previous guard cache");
  dc->SetTarget(gpu.bitmap.Get());
 }
 {
  ComPtr<ID3D11Device> gd;ComPtr<ID3D11DeviceContext> gc;
  if(!check(SUCCEEDED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,gd.Put(),nullptr,gc.Put())),"owned WARP for shader cursor guard")){cleanup();return 1;}
  junki_wac::ShaderRenderer shader;
  if(!check(SUCCEEDED(shader.init(gd.Get()))&&shader.supportsClassic()&&shader.supportsDock(),"actual guarded shader variants initialize")){cleanup();return 1;}
  constexpr int W=560,H=260;D3D11_TEXTURE2D_DESC desc{};desc.Width=W;desc.Height=H;desc.MipLevels=desc.ArraySize=1;desc.Format=DXGI_FORMAT_B8G8R8A8_UNORM;desc.SampleDesc.Count=1;desc.BindFlags=D3D11_BIND_RENDER_TARGET;
  ComPtr<ID3D11Texture2D> target,readback;ComPtr<ID3D11RenderTargetView> rtv;if(FAILED(gd->CreateTexture2D(&desc,nullptr,target.Put()))||FAILED(gd->CreateRenderTargetView(target.Get(),nullptr,rtv.Put()))){cleanup();return 1;}desc.Usage=D3D11_USAGE_STAGING;desc.BindFlags=0;desc.CPUAccessFlags=D3D11_CPU_ACCESS_READ;if(FAILED(gd->CreateTexture2D(&desc,nullptr,readback.Put()))){cleanup();return 1;}
  RECT roi{10,0,W-10,H};const int rw=roi.right-roi.left;std::vector<uint32_t> clean(size_t(rw)*H);for(int yy=0;yy<H;yy++)for(int xx=0;xx<rw;xx++)clean[size_t(yy)*rw+xx]=0xff000000u|uint32_t((xx*5+yy*4)&255)<<16|uint32_t((yy*9)&255)<<8|uint32_t((xx/8)%2?30:150);
  auto read=[&](){std::vector<uint32_t> r;gc->CopyResource(readback.Get(),target.Get());D3D11_MAPPED_SUBRESOURCE map{};if(SUCCEEDED(gc->Map(readback.Get(),0,D3D11_MAP_READ,0,&map))){r.resize(size_t(W)*H);for(int y=0;y<H;y++)memcpy(r.data()+size_t(y)*W,static_cast<const char*>(map.pData)+size_t(y)*map.RowPitch,W*4);gc->Unmap(readback.Get(),0);}return r;};
  const ClearDxgiCursorGuard guard{{267,15,296,37},{267,181,296,211}};
  auto contaminated=clean;
  for(const auto& r:{guard.first,guard.second})for(int yy=r.top;yy<r.bottom;yy++)for(int xx=r.left;xx<r.right;xx++)contaminated[size_t(yy)*rw+xx-roi.left]=0xff00ff00u|((xx+yy)&1?0x00ff00ffu:0u);
  junki_wac::PacketKey key{79,3,0,0,W,H,1};const junki_wac::GlassStyle style{true,.15f,.7f,.8f,1.12f};
  auto draw=[&](const auto& source,const junki_wac::RoundedPillPx& p,bool nested,const ClearDxgiCursorGuard& gg){
   ++key.publication;if(FAILED(shader.upload(key,roi,reinterpret_cast<const uint8_t*>(source.data()),source.size()*4)))return std::vector<uint32_t>{};
   const float background[4]{.08f,.09f,.10f,1.f};gc->ClearRenderTargetView(rtv.Get(),background);
   if(!shader.render(rtv.Get(),key,roi,p,style,1.f,nested?1.f:0.f,gg))return std::vector<uint32_t>{};return read();
  };
  for(bool classic:{false,true})for(int kind:{0,1,2}){
   const junki_wac::RoundedPillPx p=kind==0?junki_wac::RoundedPillPx{72,classic?0.f:12.f,416,202,24,1,classic?10.f:0.f}:kind==1?junki_wac::RoundedPillPx{118,181,324,22,11,1,0}:junki_wac::RoundedPillPx{267,179,29,26,13,1,0};
   const bool nested=kind!=0;
   const auto rawA=draw(clean,p,nested,{}),rawB=draw(contaminated,p,nested,{}),safeA=draw(clean,p,nested,guard),safeB=draw(contaminated,p,nested,guard);
   unsigned oldDiff=0,newDiff=0,out=0;if(rawA.size()==size_t(W)*H&&rawB.size()==rawA.size()&&safeA.size()==rawA.size()&&safeB.size()==rawA.size())for(int yy=0;yy<H;yy++)for(int xx=0;xx<W;xx++){size_t i=size_t(yy)*W+xx;oldDiff+=rawA[i]!=rawB[i];newDiff+=safeA[i]!=safeB[i];if(safeA[i]!=rawA[i]&&(xx<p.left-p.ear-2||xx>p.left+p.width+p.ear+2||yy<p.top-2||yy>p.top+p.height+2))++out;}
   printf("CURSOR_GUARD_RASTER classic=%d kind=%d rawDiff=%u guardedDiff=%u outside=%u\n",int(classic),kind,oldDiff,newDiff,out);
   check(oldDiff>0&&newDiff==0&&out==0&&safeA.size()==size_t(W)*H,"actual guarded body/dock/lens shader prevents any owned sentinel contribution incl filter/dispersion boundary; no outside change");
   if(!nested&&safeA.size()==size_t(W)*H){
     for(int dx:{1,4,12,24,-24,0}){
     auto shifted=guard;OffsetRect(&shifted.first,dx,0);OffsetRect(&shifted.second,dx,0);
     if(!dx)shifted={};
     auto after=draw(clean,p,nested,shifted);
     int jump=0;
     if(after.size()==safeA.size())for(size_t j=0;j<after.size();++j)
        jump=std::max(jump,std::abs(int(after[j]>>24)-int(safeA[j]>>24)));
     printf("JUMP classic=%d dx=%d peakAlpha=%d\n",int(classic),dx,jump);
     check(after.size()==safeA.size()&&jump==0,"stable coverage through fast sweep, reversal and exit");
     }
     auto flat=clean;std::fill(flat.begin(),flat.end(),0xff465c77u);
     check(draw(flat,p,nested,{})==draw(flat,p,nested,guard),"flat color unchanged on hover");
   }
   check(draw(clean,p,nested,{})==rawA,"unguarded shader recovers bit-identical output after local guard");
   const auto previous=read();auto stale=key;++stale.maskEpoch;check(!shader.render(rtv.Get(),stale,roi,p,style,1.f,nested?1.f:0.f,guard)&&read()==previous,"stale mask epoch still rejected and no guarded draw modifies previous pixels");
  }
 }
 cleanup();printf("CURSOR269_RESULT passes=%d failures=%d\n",pass,fail);return fail?1:0;
}
int main(){return Cursor269Fixture();}
