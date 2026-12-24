#include "../junkinotch.wh.cpp"
#include <cstdio>
#include <chrono>
#include <numeric>

static LRESULT CALLBACK GpuFixtureWndProc(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam) {
    if(message==WM_NCHITTEST)return HTTRANSPARENT;
    return DefWindowProcW(hwnd,message,wParam,lParam);
}

// Compare backend work for the identical moving synthetic Clear texture and geometry.
// DwmFlush is separately timed because it includes compositor/vblank waiting.
// Neither branch samples desktop pixels: GetDC below only provides a color-compatible
// destination DC to UpdateLayeredWindow, which reads the existing synthetic DIB.
static bool RunClearGpuBackendBenchmark(JunkiNotchUiController& u,ModSettings& c){
    using Clock=std::chrono::steady_clock;
    auto elapsed=[](auto a,auto b){return std::chrono::duration<double,std::milli>(b-a).count();};
    auto stats=[](std::vector<double> v,double p){std::sort(v.begin(),v.end());return v[std::min(v.size()-1,size_t(std::ceil(p*v.size()))-1)];};
    auto mean=[](const std::vector<double>& v){return std::accumulate(v.begin(),v.end(),0.0)/v.size();};
    constexpr int rounds=5,frames=24;
    bool okay=true;
    c.clearGlassRealOptics=true;
    uint64_t generation=1000;
    for(int round=0;round<rounds;++round)for(int side=0;side<2;++side){
        const bool gpu=(side+round)%2;
        // Both paths retain exactly the same optical preset; force only presenter fallback.
        u.clearGpuFailed=!gpu;u.surfaceDirty=true;
        if(!EnsureRenderSurface(u,c)||u.clearGpu.active!=gpu)return false;
        u.activeBackdropKind=BackdropProviderKind::DesktopDuplication;
        u.matCache.optScaleDiv=1;
        const int w=u.canvasPxW,h=u.canvasPxH;
        if(gpu){
            HRGN inputRegion=CreateRectRgn(0,0,w,std::min(h,200));
            if(!SetWindowRgn(u.inputHwnd,inputRegion,FALSE)){DeleteObject(inputRegion);return false;}
            ++u.inputRgnSerial; const RECT visualNeed{0,0,w,std::min(h,200)}; if(!GrowClearGpuVisualClip(u,visualNeed,true))return false;
        }
        SetWindowPos(u.hwnd,nullptr,0,0,w,h,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        if(!SetClearAffinity(u,WDA_EXCLUDEFROMCAPTURE)||!VerifyClearDxgiExclusion(u))return false;
        u.appliedDisplayAffinity=WDA_EXCLUDEFROMCAPTURE;u.displayAffinityExcluded=true;
        ShowWindow(u.hwnd,SW_SHOWNOACTIVATE);if(gpu)ShowWindow(u.clearGpu.visualHwnd,SW_SHOWNOACTIVATE);
        ComPtr<ID2D1Bitmap> textures[2];
        const auto props=D2D1::BitmapProperties(D2D1::PixelFormat(
            DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
        for(int k=0;k<2;++k){
            std::vector<uint32_t> synthetic(size_t(w)*h);
            for(int y=0;y<h;++y)for(int x=0;x<w;++x)
                synthetic[size_t(y)*w+x]=0xFF000000u|uint32_t((x*3+k*31)&255)<<16|uint32_t((y*5+k*53)&255)<<8|uint32_t(((x/12+y/12+k)&1)?220:32);
            if(FAILED(u.rt->CreateBitmap(D2D1::SizeU(w,h),synthetic.data(),w*4,props,textures[k].Put())))return false;
        }
        std::vector<double> draw,submit,completion,total;unsigned busy=0,accepted=0;
        auto frame=[&](int n,bool measured){
            const float f=float(std::max(0,n))/frames;
            const float t=f*f*(3.f-2.f*f);
            u.spW.Snap(190.f+240.f*t);u.spH.Snap(32.f+148.f*t);u.spBotR.Snap(24);u.spAlpha.Snap(1);
            auto geo=ComputeMaterialGeometry(u,c);
            auto material=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,geo.h,&u);
            const auto srcGen=++generation;
            const auto start=Clock::now();
            u.rt->BeginDraw();u.rt->SetTransform(D2D1::Matrix3x2F::Identity());u.rt->Clear(D2D1::ColorF(0,0,0,0));
            RenderLiquidGlassSurface(u,c,geo,material,textures[n&1].Get(),srcGen,D2D1::RectF(0,0,float(u.canvasDipW),float(u.canvasDipH)));
            const auto drawHr=u.rt->EndDraw();if(!gpu)GdiFlush();
            const auto drew=Clock::now();
            if(FAILED(drawHr)||!u.matCache.liquidFinalBmp||u.matCache.liquidFinalSrcGen!=srcGen)return false;
            if(gpu){
                auto hr=PresentClearGpu(u);
                if(hr==DXGI_ERROR_WAS_STILL_DRAWING){if(measured)++busy;DwmFlush();hr=PresentClearGpu(u);}
                if(FAILED(hr))return false;
            }else{
                HDC colorDC=GetDC(nullptr);if(!colorDC)return false;
                POINT origin{0,0};SIZE sz{w,h};BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
                const BOOL done=UpdateLayeredWindow(u.hwnd,colorDC,nullptr,&sz,u.memDC,&origin,0,&blend,ULW_ALPHA);
                ReleaseDC(nullptr,colorDC);if(!done)return false;
            }
            const auto submitted=Clock::now();
            if(FAILED(DwmFlush()))return false;
            const auto finished=Clock::now();
            if(!VerifyClearDxgiExclusion(u))return false;
            if(measured){draw.push_back(elapsed(start,drew));submit.push_back(elapsed(drew,submitted));
                completion.push_back(elapsed(submitted,finished));total.push_back(elapsed(start,finished));++accepted;}
            return true;
        };
        for(int i=0;i<3;++i)if(!frame(0,false))return false;
        for(int i=1;i<=frames;++i){if(!frame(i,true)){okay=false;break;}}
        if(!okay||total.size()!=frames)return false;
        printf("GPU_BENCH round=%d backend=%s size=%dx%d frames=%u busy=%u draw=%.3f submit=%.3f dwm=%.3f total=%.3f p95=%.3f\n",
            round+1,gpu?"gpu":"gdi",w,h,accepted,busy,mean(draw),mean(submit),mean(completion),mean(total),stats(total,.95));
        fflush(stdout);
    }
    return okay;
}
int main(){
    int failures=0;
    auto check=[&](bool result,const char* label){
        printf("%s %s\n",result?"PASS":"FAIL",label);
        failures+=!result;
    };
    auto owner=std::make_unique<JunkiNotchUiController>();
    auto& u=*owner;
    ModSettings c;c.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;
    c.theme=JunkiNotchTheme::LiquidGlass;c.themeAppearance=ThemeAppearance::Dark;
    c.alternatePreset=AlternateMaterialPreset::ClearGlass;c.appearanceGlass=true;
    c.liveBackdrop=true;c.clearGlassRealOptics=true;
    u.systemTransparencyEnabled=true;
    u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;
    u.studioSample=true;u.studioRasterScale=1;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();
    QueryPerformanceFrequency(&u.qpcFreq);
    if(!InitD2DResources(u)||!EnsureRenderSurface(u,c)){puts("FAIL offscreen GDI resources");return 2;}
    check(u.gdiRt&&u.memDC&&u.dibBits&&!u.clearGpu.active,"ordinary offscreen renderer uses GDI resources");
    const auto inst=GetModuleHandleW(nullptr);
    WNDCLASSW wc{};wc.lpfnWndProc=GpuFixtureWndProc;wc.hInstance=inst;wc.lpszClassName=L"JunkiGpuFixturePureSynthetic";
    if(!RegisterClassW(&wc)){puts("FAIL synthetic window class");return 3;}
    const LONG_PTR styles=WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE;
    u.hwnd=CreateWindowExW(static_cast<DWORD>(styles),wc.lpszClassName,L"",WS_POPUP,10,70,
                          u.canvasPxW,u.canvasPxH,nullptr,nullptr,inst,nullptr);
    u.inputHwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,
                          wc.lpszClassName,L"",WS_POPUP,10,70,u.canvasPxW,u.canvasPxH,nullptr,nullptr,inst,nullptr);
    if(!u.hwnd||!u.inputHwnd){if(u.hwnd)DestroyWindow(u.hwnd);if(u.inputHwnd)DestroyWindow(u.inputHwnd);UnregisterClassW(wc.lpszClassName,inst);puts("FAIL synthetic window pair");return 4;}
    const auto inputStyles=GetWindowLongPtrW(u.inputHwnd,GWL_EXSTYLE);
    const auto cleanup=[&]{
        DestroyRenderSurface(u);
        ShowWindow(u.hwnd,SW_HIDE);SetWindowDisplayAffinity(u.hwnd,WDA_NONE);DestroyWindow(u.hwnd);
        DestroyWindow(u.inputHwnd);u.hwnd=nullptr;u.inputHwnd=nullptr;
        UnregisterClassW(wc.lpszClassName,inst);
    };
    // Gate tests before any graphics resource switch; synthetic windows never invoke capture.
    check(!WantsClearGpuPresenter(u,c),"studio mode retains GDI");
    u.studioSample=false;
    check(WantsClearGpuPresenter(u,c),"opt-in Clear with input sibling allows GPU presenter");
    c.clearGlassRealOptics=false;
    check(!WantsClearGpuPresenter(u,c),"opt-out retains GDI presenter");
    c.clearGlassRealOptics=true;c.alternatePreset=AlternateMaterialPreset::Original;
    check(!WantsClearGpuPresenter(u,c),"original LiquidGlass retains GDI presenter");
    c.alternatePreset=AlternateMaterialPreset::Frosted;
    check(!WantsClearGpuPresenter(u,c),"Frosted retains GDI presenter");
    c.alternatePreset=AlternateMaterialPreset::Matte;
    check(!WantsClearGpuPresenter(u,c),"Matte retains GDI presenter");
    c.alternatePreset=AlternateMaterialPreset::ClearGlass;c.liveBackdrop=false;
    check(!WantsClearGpuPresenter(u,c),"live backdrop off retains GDI");
    c.liveBackdrop=true;u.systemTransparencyEnabled=false;
    check(!WantsClearGpuPresenter(u,c),"transparency off retains GDI");
    u.systemTransparencyEnabled=true;u.highContrastActive=true;
    check(!WantsClearGpuPresenter(u,c),"high contrast retains GDI");
    u.highContrastActive=false;c.diagnosticBackdrop=true;
    check(!WantsClearGpuPresenter(u,c),"diagnostics retains GDI");
    c.diagnosticBackdrop=false;u.hasQuickTheme=true;u.quickTheme=JunkiNotchTheme::LiquidGlass;
    check(!WantsClearGpuPresenter(u,c),"quick override retains GDI");
    u.hasQuickTheme=false;u.clearGpuFailed=true;
    check(!WantsClearGpuPresenter(u,c),"failed GPU presenter remains on GDI");
    u.clearGpuFailed=false;
    auto input=u.inputHwnd;u.inputHwnd=nullptr;
    check(!WantsClearGpuPresenter(u,c),"missing input sibling retains GDI");
    u.inputHwnd=input;

    check(BlankClearGpuCoordinator(u),"coordinator starts with ordinary transparent layered DIB (no LWA mode)");
    ShowWindow(u.hwnd,SW_SHOWNOACTIVATE);
    const bool initialAffinity=SetWindowDisplayAffinity(u.hwnd,WDA_EXCLUDEFROMCAPTURE)&&VerifyDxgiExclusion(u.hwnd);
    check(initialAffinity,"synthetic layered window exact exclusion");
    if(!initialAffinity){cleanup();return 1;}
    const auto baseStyle=GetWindowLongPtrW(u.hwnd,GWL_EXSTYLE);
    // Exercise legacy style setter on separate disposable HWND. Do not perturb the
    // production coordinator: it must remain layered for the entire GPU lifecycle.
    const HWND styleTest=CreateWindowExW(static_cast<DWORD>(styles),wc.lpszClassName,L"",WS_POPUP,
                                       -30000,-30000,160,54,nullptr,nullptr,inst,nullptr);
    const LONG_PTR styleBase=GetWindowLongPtrW(styleTest,GWL_EXSTYLE);
    check(styleTest&&SetClearGpuWindowStyle(styleTest,true),"GPU window style setter succeeds");
    const auto gpuStyle=GetWindowLongPtrW(styleTest,GWL_EXSTYLE);
    check(!(gpuStyle&WS_EX_LAYERED)&&((gpuStyle^styleBase)&~WS_EX_LAYERED)==0,
          "GPU style changes only layered bit");
    check(styleTest&&SetWindowDisplayAffinity(styleTest,WDA_EXCLUDEFROMCAPTURE)&&VerifyDxgiExclusion(styleTest),
          "composition style supports exact exclusion");
    check(styleTest&&SetClearGpuWindowStyle(styleTest,false),"GDI style setter succeeds");
    check(styleTest&&GetWindowLongPtrW(styleTest,GWL_EXSTYLE)==styleBase,"GDI style restored exactly");
    if(styleTest){SetWindowDisplayAffinity(styleTest,WDA_NONE);DestroyWindow(styleTest);}
    check(GetWindowLongPtrW(u.hwnd,GWL_EXSTYLE)==baseStyle&&VerifyDxgiExclusion(u.hwnd),
          "style probe leaves real coordinator layered and excluded");
    check(GetWindowLongPtrW(u.inputHwnd,GWL_EXSTYLE)==inputStyles,"independent input sibling styles never changed");

    // Switch through the production surface allocator, which resets all target-dependent resources.
    // No call to UpdateDxgiBackdrop or RenderJunkiNotch; synthetic source only.
    u.appliedDisplayAffinity=WDA_EXCLUDEFROMCAPTURE;u.displayAffinityExcluded=true;
    c.lyricsCompactEnabled=false;c.islandScale=100;
    u.surfaceDirty=true;
    const bool switched=EnsureRenderSurface(u,c)&&u.clearGpu.active;
    printf("GPU_ALLOC active=%d failed=%d hr=0x%08X cpu=%d coordinatorStyle=0x%llX visual=%p\n",int(u.clearGpu.active),int(u.clearGpuFailed),static_cast<unsigned>(u.clearGpuError),int(u.clearCpuSurface),static_cast<unsigned long long>(GetWindowLongPtrW(u.hwnd,GWL_EXSTYLE)),static_cast<void*>(u.clearGpu.visualHwnd));
    check(switched&&u.clearGpu.styleApplied&&u.clearGpu.swap&&u.clearGpu.context&&u.rt&&
          !u.gdiRt&&!u.memDC&&!u.dibBits,
          "production allocator chooses real GPU surface with no GDI/DIB target");
    if(switched){
        check(VerifyClearDxgiExclusion(u),"GPU allocation preserves exact exclusion on both windows");
        const HWND firstVisual=u.clearGpu.visualHwnd;
        const LONG_PTR visualStyle=GetWindowLongPtrW(firstVisual,GWL_EXSTYLE);
        check(firstVisual&&firstVisual!=u.hwnd&&firstVisual!=u.inputHwnd&&IsWindow(firstVisual)&&
              (visualStyle&WS_EX_NOREDIRECTIONBITMAP)&&!(visualStyle&WS_EX_LAYERED)&&GetWindowLongPtrW(u.hwnd,GWL_EXSTYLE)==baseStyle,
              "GPU uses distinct creation-time nonredirected visual; coordinator stays layered");
        HRGN inputRegion=CreateRectRgn(0,0,u.canvasPxW,180);
        if(!SetWindowRgn(u.inputHwnd,inputRegion,FALSE))DeleteObject(inputRegion);
        ++u.inputRgnSerial;
        const RECT syntheticNeed{0,0,u.canvasPxW,180};
        check(GrowClearGpuVisualClip(u,syntheticNeed,true),"GPU visual envelope grows before synthetic present");
        HRGN actual=CreateRectRgn(0,0,0,0),expect=CreateRectRgn(0,0,0,0);
        const bool regionsMatch=GetWindowRgn(u.clearGpu.visualHwnd,actual)!=ERROR&&GetWindowRgn(u.inputHwnd,expect)!=ERROR&&
                                EqualRgn(actual,expect)!=FALSE&&u.clearGpu.clipExpanded;
        check(regionsMatch&&!u.clearGpuFailed,"initial synthetic visual envelope covers independent input region");
        DeleteObject(actual);DeleteObject(expect);
        SetWindowPos(u.hwnd,nullptr,0,0,u.canvasPxW,u.canvasPxH,SWP_NOMOVE|SWP_NOZORDER|SWP_NOACTIVATE);
        ShowWindow(u.hwnd,SW_SHOWNOACTIVATE);ShowWindow(u.clearGpu.visualHwnd,SW_SHOWNOACTIVATE);
        u.activeBackdropKind=BackdropProviderKind::DesktopDuplication;
        u.matCache.optScaleDiv=1;
        const int w=u.canvasPxW,h=u.canvasPxH;
        const auto props=D2D1::BitmapProperties(D2D1::PixelFormat(
            DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
        std::vector<uint32_t> synthetic(static_cast<size_t>(w)*h);
        for(int y=0;y<h;++y)for(int x=0;x<w;++x)
            synthetic[size_t(y)*w+x]=0xFF000000u|uint32_t((x*3)&255)<<16|uint32_t((y*5)&255)<<8|uint32_t(((x/12+y/12)&1)?220:32);
        ComPtr<ID2D1Bitmap> src;
        const bool sourceReady=SUCCEEDED(u.rt->CreateBitmap(D2D1::SizeU(w,h),synthetic.data(),w*4,props,src.Put()));
        check(sourceReady,"synthetic bitmap created on actual GPU target");
        bool rendered=sourceReady,presented=true,excluded=true;
        unsigned accepted=0, busy=0;
        if(sourceReady){
            for(int i=0;i<15;++i){
                u.spW.Snap(190+float(i)*10.f);u.spH.Snap(32+float(i)*8.f);u.spBotR.Snap(24);u.spAlpha.Snap(1);
                const auto geo=ComputeMaterialGeometry(u,c);
                const auto material=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,geo.h,&u);
                u.rt->BeginDraw();u.rt->SetTransform(D2D1::Matrix3x2F::Identity());u.rt->Clear(D2D1::ColorF(0,0,0,0));
                RenderLiquidGlassSurface(u,c,geo,material,src.Get(),uint64_t(i+1),
                    D2D1::RectF(0,0,float(u.canvasDipW),float(u.canvasDipH)));
                const auto drawHr=u.rt->EndDraw();
                rendered&=SUCCEEDED(drawHr)&&u.matCache.liquidFinalBmp&&u.matCache.liquidFinalSrcGen==uint64_t(i+1);
                if(FAILED(drawHr))break;
                auto hr=PresentClearGpu(u);
                if(hr==DXGI_ERROR_WAS_STILL_DRAWING){++busy;DwmFlush();hr=PresentClearGpu(u);}
                presented&=SUCCEEDED(hr);
                accepted+=SUCCEEDED(hr);
                excluded&=VerifyClearDxgiExclusion(u);
                presented&=SUCCEEDED(DwmFlush());
            }
        }
        printf("GPU synthetic presents accepted=%u busy=%u\n",accepted,busy);
        check(rendered,"actual Clear optical renderer succeeds on GPU target");
        check(presented&&accepted==15,"15 actual GPU presents with DWM completion succeed");
        check(SettleClearGpuVisualClip(u)&&!u.clearGpu.clipExpanded&&u.clearGpu.regionSerial==u.inputRgnSerial,"GPU settles visual clipping only after presentation");
        check(excluded&&VerifyClearDxgiExclusion(u),"GPU presentations never lose exact exclusion");
        src.Reset();
        c.clearGlassRealOptics=false;u.surfaceDirty=true;
        check(EnsureRenderSurface(u,c)&&u.gdiRt&&u.memDC&&u.dibBits&&!u.clearGpu.active&&u.clearCpuSurface,
              "turning off advanced real optics selects explicit software CPU GDI through production allocator");
        check(GetWindowLongPtrW(u.hwnd,GWL_EXSTYLE)==baseStyle&&!u.clearGpu.visualHwnd&&!IsWindow(firstVisual),
              "GPU teardown destroys dedicated visual and preserves coordinator style");
        check(VerifyDxgiExclusion(u.hwnd),"teardown preserves exclusion until fallback frame/affinity handoff");
        check(GetWindowLongPtrW(u.inputHwnd,GWL_EXSTYLE)==inputStyles,
              "production GPU lifecycle leaves input sibling styles unchanged");
        check(PresentClearGpu(u)==E_UNEXPECTED,"GPU present helper rejects inactive backend");
        // Exercise the actual affinity-loss path on a second synthetic GPU layer.
        c.clearGlassRealOptics=true;u.clearGpuFailed=false;u.surfaceDirty=true;
        const bool reentered=EnsureRenderSurface(u,c)&&u.clearGpu.active;
        check(reentered&&VerifyClearDxgiExclusion(u),"GPU can re-enter after ordinary GDI fallback");
        if(reentered){
            HRGN inputRegion2=CreateRectRgn(0,0,u.canvasPxW,std::min(u.canvasPxH,180));
            if(!SetWindowRgn(u.inputHwnd,inputRegion2,FALSE))DeleteObject(inputRegion2);
            ++u.inputRgnSerial;const RECT detachNeed{0,0,u.canvasPxW,std::min(u.canvasPxH,180)};check(GrowClearGpuVisualClip(u,detachNeed,true),"GPU re-entry has bounded synthetic envelope");
            ShowWindow(u.hwnd,SW_SHOWNOACTIVATE);ShowWindow(u.clearGpu.visualHwnd,SW_SHOWNOACTIVATE);ShowWindow(u.inputHwnd,SW_SHOWNOACTIVATE);u.inputVisible=true;
            u.rt->BeginDraw();u.rt->Clear(D2D1::ColorF(.15f,.25f,.45f,.8f));const auto drawHr=u.rt->EndDraw();
            auto hr=PresentClearGpu(u);if(hr==DXGI_ERROR_WAS_STILL_DRAWING){DwmFlush();hr=PresentClearGpu(u);}
            check(SUCCEEDED(drawHr)&&SUCCEEDED(hr)&&SUCCEEDED(DwmFlush())&&
                  IsWindowVisible(u.hwnd)&&IsWindowVisible(u.clearGpu.visualHwnd)&&IsWindowVisible(u.inputHwnd),
                  "synthetic GPU layer and input sibling are visible before affinity loss");
            u.clearDxgiFramePresented=true;
            check(SetWindowDisplayAffinity(u.clearGpu.visualHwnd,WDA_NONE)&&VerifyDxgiExclusion(u.hwnd)&&!VerifyClearDxgiExclusion(u),
                  "simulate loss of only visual exclusion while coordinator remains excluded");
            const HWND detachedVisual=u.clearGpu.visualHwnd;
            PrepareClearDxgiExit(u);
            check(!IsWindowVisible(u.hwnd)&&!IsWindowVisible(u.clearGpu.visualHwnd)&&!IsWindowVisible(u.inputHwnd),
                  "lost-affinity path immediately hides both synthetic windows");
            check(u.clearGpu.detached&&u.clearGpuFailed&&u.surfaceDirty&&
                  PresentClearGpu(u)==E_UNEXPECTED,
                  "lost-affinity path detaches GPU and rejects all subsequent present");
            check(EnsureRenderSurface(u,c)&&u.gdiRt&&u.memDC&&u.dibBits&&!u.clearGpu.active&&
                  GetWindowLongPtrW(u.hwnd,GWL_EXSTYLE)==baseStyle&&!u.clearGpu.visualHwnd&&!IsWindow(detachedVisual),
                  "lost-affinity fallback restores layered GDI surface");
            check(!IsWindowVisible(u.hwnd)&&!IsWindowVisible(u.clearGpu.visualHwnd)&&!IsWindowVisible(u.inputHwnd),
                  "old detached content cannot reappear before a fresh fallback frame");
        }
    }
    // Opt-in benchmark run, controlled by runner (keeps ordinary fixture short).
    wchar_t benchFlag[8]{};
    if(switched&&GetEnvironmentVariableW(L"JUNKI_SYNTHETIC_GPU_BENCH",benchFlag,8)>0&&benchFlag[0]==L'1')
        check(RunClearGpuBackendBenchmark(u,c),"paired actual GPU/GDI benchmark completed");
    cleanup();
    return failures?1:0;
}
