#include "../junkinotch.wh.cpp"
#include <cstdio>
#include <chrono>

static LRESULT CALLBACK ClearVisualFixtureProc(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam){
    if(message==WM_NCHITTEST)return HTTRANSPARENT;
    return DefWindowProcW(hwnd,message,wParam,lParam);
}

// Production Pro225 clips its main HWND; Pro226 uses a dedicated visual HWND.
// Keep the same regression source compilable against both implementations.
template<class Ui> static HWND CreateClearFixtureVisual(Ui& u,HINSTANCE instance,const wchar_t* cls,int w,int h){
    if constexpr(requires { u.clearGpu.visualHwnd; }){
        u.clearGpu.visualHwnd=CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT,
            cls,L"",WS_POPUP,-30000,-30000,w,h,nullptr,nullptr,instance,nullptr);
        return u.clearGpu.visualHwnd;
    }else{
        (void)instance;(void)cls;(void)w;(void)h;return u.hwnd;
    }
}
template<class Ui> static void DestroyClearFixtureVisual(Ui& u){
    if constexpr(requires { u.clearGpu.visualHwnd; }){
        if(u.clearGpu.visualHwnd&&u.clearGpu.visualHwnd!=u.hwnd)DestroyWindow(u.clearGpu.visualHwnd);
        u.clearGpu.visualHwnd=nullptr;
    }
}
int main(){
    int failures=0;
    auto check=[&](bool b,const char* what){printf("%s %s\n",b?"PASS":"FAIL",what);failures+=!b;};
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    u.studioSample=true;u.studioRasterScale=1;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();
    u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;
    ModSettings cfg;cfg.appearanceGlass=true;cfg.theme=JunkiNotchTheme::LiquidGlass;
    cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;cfg.clearGlassRenderer=ClearGlassRenderer::CpuGdi;
    cfg.clearGlassRealOptics=true;cfg.themeAppearance=ThemeAppearance::Dark;cfg.liveBackdrop=true;cfg.topOffset=0;
    cfg.companionEnabled=false;cfg.clearGlassTint=15;cfg.clearGlassSpecular=70;cfg.clearGlassRefraction=80;
    QueryPerformanceFrequency(&u.qpcFreq);
    if(!InitD2DResources(u)||!EnsureRenderSurface(u,cfg)){puts("FAIL synthetic rendering setup");return 2;}
    u.activeBackdropKind=BackdropProviderKind::DesktopDuplication;u.matCache.optScaleDiv=1;
    const int W=u.canvasPxW,H=u.canvasPxH;
    constexpr uint32_t background=0xFFE0D0B0u;
    std::vector<uint32_t> pixels(size_t(W)*H,background);
    const auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
    ComPtr<ID2D1Bitmap> source;
    if(FAILED(u.rt->CreateBitmap(D2D1::SizeU(W,H),pixels.data(),W*4,props,source.Put()))){puts("FAIL synthetic uniform desktop texture");return 3;}
    D2D1_RECT_F canvas=D2D1::RectF(0,0,float(u.canvasDipW),float(u.canvasDipH));
    uint64_t gen=1;
    auto raster=[&](const MaterialGeometry& g,ID2D1Bitmap* bmp,bool host=false){
        const auto material=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.75f,g.h,&u);
        auto* shape=GetCachedBodyGeometry(u,g);
        if(!shape||!u.matCache.clipLayer||!material.clearGlass())return false;
        u.rt->BeginDraw();u.rt->SetTransform(D2D1::Matrix3x2F::Identity());u.rt->Clear(D2D1::ColorF(0,0,0,0));
        auto lp=D2D1::LayerParameters(D2D1::InfiniteRect(),shape,D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                     D2D1::Matrix3x2F::Identity(),1.f,nullptr,D2D1_LAYER_OPTIONS_NONE);
        u.rt->PushLayer(&lp,u.matCache.clipLayer.Get());
        if(host)RenderHostCompositionGlassSurface(u,g,material,JunkiNotchTheme::LiquidGlass,canvas);
        else RenderLiquidGlassSurface(u,cfg,g,material,bmp,gen++,canvas);
        u.rt->PopLayer();
        const auto hr=u.rt->EndDraw();GdiFlush();
        return SUCCEEDED(hr)&&u.dibBits;
    };
    auto geometry=[&](float w,float h){
        u.spW.Snap(w);u.spH.Snap(h);u.spBotR.Snap(24.f);u.spAlpha.Snap(1.f);
        return ComputeMaterialGeometry(u,cfg);
    };
    auto g=geometry(193.35f,37.65f);
    check(raster(g,source.Get()),"actual Clear body rendered from owned uniform synthetic pixels");

    // Verify the rendered AA fringe survives moving and settled *native visual* clipping.
    // These HWNDs stay offscreen and contain no captured desktop imagery.
    const auto hInst=GetModuleHandleW(nullptr);
    WNDCLASSW wc{};wc.lpfnWndProc=ClearVisualFixtureProc;wc.hInstance=hInst;wc.lpszClassName=L"JunkiClearVisualFixture";
    if(!RegisterClassW(&wc)){puts("FAIL offscreen fixture window class");return 4;}
    u.hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT,
                         wc.lpszClassName,L"",WS_POPUP,-30000,-30000,W,H,nullptr,nullptr,hInst,nullptr);
    u.inputHwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
                         wc.lpszClassName,L"",WS_POPUP,-30000,-30000,W,H,nullptr,nullptr,hInst,nullptr);
    if(!u.hwnd||!u.inputHwnd){if(u.hwnd)DestroyWindow(u.hwnd);if(u.inputHwnd)DestroyWindow(u.inputHwnd);UnregisterClassW(wc.lpszClassName,hInst);puts("FAIL offscreen HWND pair");return 5;}
    HWND visualWindow=CreateClearFixtureVisual(u,hInst,wc.lpszClassName,W,H);
    if(!visualWindow){DestroyWindow(u.inputHwnd);DestroyWindow(u.hwnd);UnregisterClassW(wc.lpszClassName,hInst);puts("FAIL visual HWND");return 6;}
    ShowWindow(u.hwnd,SW_SHOWNOACTIVATE);u.lastWinX=-30000;u.lastWinY=-30000;
    u.frameScale=1;u.inputFrame=1;u.clearGpu.active=true; // Native clip test only, no GPU capture/presenter creation.
    SyncInteractiveWindowRegion(u,g);
    HRGN input=CreateRectRgn(0,0,0,0),visual=CreateRectRgn(0,0,0,0);
    const bool inputReady=GetWindowRgn(u.inputHwnd,input)!=ERROR;
    check(inputReady,"production pixel-centre input hit region built");
    const auto frame=static_cast<const uint32_t*>(u.dibBits);
    auto countOutside=[&](HRGN region){
        int cut=0,fringe=0,solid=0;
        for(int y=0;y<H;++y)for(int x=0;x<W;++x){
            const unsigned alpha=frame[size_t(y)*W+x]>>24;
            if(alpha>8&&alpha<247){++fringe;if(!PtInRegion(region,x,y))++cut;}
            if(alpha>=247&&!PtInRegion(region,x,y))++solid;
        }
        printf("AA total=%d clipped=%d opaque_clipped=%d\n",fringe,cut,solid);
        return std::array<int,3>{fringe,cut,solid};
    };
    const auto hitCut=countOutside(input);
    check(hitCut[0]>0&&hitCut[1]>0,"pixel-centre hit region excludes some antialiased visual fringe (test exercises edge)");
    check(GrowClearGpuVisualClip(u,ClearGpuVisualEnvelope(u,g),true)&&GetWindowRgn(visualWindow,visual)!=ERROR,
          "moving visual envelope created");
    const auto movingCut=countOutside(visual);
    check(movingCut[1]==0&&movingCut[2]==0,"moving native region preserves all visible AA and opaque content");
    // A fresh synthetic frame was rendered immediately above. Settle uses production native region logic.
    check(SettleClearGpuVisualClip(u)&&GetWindowRgn(visualWindow,visual)!=ERROR,"production settled visual region applied");
    const auto settledCut=countOutside(visual);
    check(settledCut[1]==0&&settledCut[2]==0,"settled native visual region preserves antialiased corners");
    HRGN currentInput=CreateRectRgn(0,0,0,0);
    check(GetWindowRgn(u.inputHwnd,currentInput)!=ERROR&&EqualRgn(input,currentInput)!=FALSE,
          "visual AA fix must not enlarge exact input hit region");
    DeleteObject(input);DeleteObject(visual);DeleteObject(currentInput);
    u.clearGpu.active=false;u.clearGpu.clipValid=false;
    DestroyClearFixtureVisual(u);ShowWindow(u.hwnd,SW_HIDE);DestroyWindow(u.inputHwnd);DestroyWindow(u.hwnd);u.inputHwnd=nullptr;u.hwnd=nullptr;
    UnregisterClassW(wc.lpszClassName,hInst);

    // Missing-source visual appearance compared against the exact same owned synthetic background.
    // Compare composed RGB rather than raw alpha: null-source Clear should show desktop through.
    auto composite=[&](uint32_t pixel){
        std::array<int,3> rgb{};const unsigned a=pixel>>24;
        for(int i=0;i<3;++i){unsigned shift=16-8*i;rgb[i]=int((pixel>>shift)&255)+int(((background>>shift)&255)*(255-a)+127)/255;}
        return rgb;
    };
    auto atCenter=[&](const MaterialGeometry& geo){return static_cast<const uint32_t*>(u.dibBits)[size_t(int(geo.topY+geo.h*.5f))*W+int(geo.cx)];};
    auto delta=[](const auto& a,const auto& b){int d=0;for(int i=0;i<3;++i)d=std::max(d,std::abs(a[i]-b[i]));return d;};
    g=geometry(360,130);
    u.backdrop.hasFrame=true;raster(g,source.Get());
    const auto steady=composite(atCenter(g));
    check(raster(g,nullptr),"safe ROI-gap placeholder rendered");
    const auto roiGap=composite(atCenter(g));
    u.backdrop.hasFrame=false;
    check(raster(g,nullptr),"safe no-first-frame placeholder rendered");
    const auto coldGap=composite(atCenter(g));
    printf("CLEAR_CENTER steady=%d,%d,%d roiGap=%d,%d,%d coldGap=%d,%d,%d roiDelta=%d coldDelta=%d\n",
        steady[0],steady[1],steady[2],roiGap[0],roiGap[1],roiGap[2],coldGap[0],coldGap[1],coldGap[2],
        delta(steady,roiGap),delta(steady,coldGap));
    check(delta(steady,roiGap)<=15,"ROI-gap placeholder does not flash a dark layer over same backdrop");
    check(delta(steady,coldGap)<=std::max(3,delta(steady,roiGap)+3),"first-frame loss matches ordinary ROI-gap tint over same backdrop");
    cfg.clearGlassStreamCompatibility=true;u.activeBackdropKind=BackdropProviderKind::HostComposition;
    check(raster(g,nullptr,true),"stream-compatible overlay rendered using host-composition veil");
    const auto host=composite(atCenter(g));
    check(delta(steady,host)<=15,"stream-compatible veil stays consistent on same backdrop");
    cfg.clearGlassStreamCompatibility=false;u.activeBackdropKind=BackdropProviderKind::DesktopDuplication;

    std::array<int,3> previous{};int maxJump=0;bool outsideClear=true,rendered=true;
    const auto start=std::chrono::steady_clock::now();
    for(int i=0;i<16;++i){
        const float t=float(i)/15;g=geometry(190+240*t,32+148*t);
        const bool gap=i==8;
        u.backdrop.hasFrame=!gap;
        rendered&=raster(g,gap?nullptr:source.Get());
        const auto value=composite(atCenter(g));
        if(i)maxJump=std::max(maxJump,delta(previous,value));
        previous=value;
        const auto* px=static_cast<const uint32_t*>(u.dibBits);
        for(int y=H-12;y<H;++y)for(int x=0;x<W;++x)outsideClear&=(px[size_t(y)*W+x]>>24)==0;
    }
    const auto end=std::chrono::steady_clock::now();
    printf("SYNTHETIC_EXPAND maxCenterJump=%d meanDrawMs=%.3f (diagnostic, not benchmark)\n",
           maxJump,std::chrono::duration<double,std::milli>(end-start).count()/16.);
    check(rendered&&outsideClear,"expanding synthetic Clear stays transparent outside body");
    check(maxJump<=5,"one missed source frame does not interrupt expansion luminance");
    return failures?1:0;
}
