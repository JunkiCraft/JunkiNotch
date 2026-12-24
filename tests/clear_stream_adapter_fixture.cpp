#include "../junkinotch.wh.cpp"
#include <cstdio>

static LRESULT CALLBACK StreamCompatFixtureProc(HWND hwnd,UINT message,WPARAM wParam,LPARAM lParam){
    if(message==WM_NCHITTEST)return HTTRANSPARENT;
    return DefWindowProcW(hwnd,message,wParam,lParam);
}

int main(){
    int failures=0;
    auto check=[&](bool result,const char* label){
        printf("%s %s\n",result?"PASS":"FAIL",label);failures+=!result;
    };
    auto owner=std::make_unique<JunkiNotchUiController>();
    auto& u=*owner;
    u.mode=JunkiNotchVisualMode::Expanded;
    u.expandedActivity=ActivityId::Media;
    u.systemTransparencyEnabled=true;
    ModSettings cfg;
    cfg.appearanceGlass=true;cfg.theme=JunkiNotchTheme::LiquidGlass;
    cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;cfg.themeAppearance=ThemeAppearance::Dark;
    cfg.liveBackdrop=true;cfg.clearGlassRealOptics=true;
    auto policy=[&](){
        auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,u.systemTransparencyEnabled&&!u.highContrastActive,false,.45f,172.f,&u);
        return ResolveCapturePolicyDecision(u,cfg,mp,false);
    };
    auto noDxgi=[](const CapturePolicyDecision& x){
        return !x.allowDxgiCapture&&x.provider!=BackdropProviderKind::DesktopDuplication&&x.desiredAffinity==WDA_NONE;
    };

    DXGI_ADAPTER_DESC1 desc{};
    desc.DedicatedVideoMemory=4ull*1024*1024*1024;
    desc.VendorId=0x10de;
    check(IsClearDiscreteAdapterDescription(desc,true,false),"known NVIDIA non-UMA adapter accepted");
    desc.VendorId=0x8086;
    check(IsClearDiscreteAdapterDescription(desc,true,false),"known Intel discrete adapter accepted without vendor whitelist");
    check(!IsClearDiscreteAdapterDescription(desc,true,true),"known Intel UMA adapter rejected regardless claimed memory");
    check(!IsClearDiscreteAdapterDescription(desc,false,false),"unknown architecture is rejected rather than silently using iGPU");
    desc.Flags=DXGI_ADAPTER_FLAG_SOFTWARE;
    check(!IsClearDiscreteAdapterDescription(desc,true,false),"software adapter is rejected for discrete renderer");
    desc.Flags=0;desc.DedicatedVideoMemory=0;
    check(!IsClearDiscreteAdapterDescription(desc,true,false),"zero dedicated memory cannot be selected as discrete");
    std::wstring adapterName;
    auto selected=SelectClearDiscreteAdapter(adapterName);
    if(selected){
        DXGI_ADAPTER_DESC1 hardware{};
        check(SUCCEEDED(selected->GetDesc1(&hardware))&&hardware.DedicatedVideoMemory>0&&
              !(hardware.Flags&DXGI_ADAPTER_FLAG_SOFTWARE)&&!adapterName.empty(),
              "actual selector returns available dedicated hardware descriptor");
        printf("Selected discrete adapter: %ls\n",adapterName.c_str());
    }else{
        check(adapterName.empty(),"absence of eligible discrete adapter reports no silent iGPU fallback");
    }

    check(ModSettings{}.clearGlassRenderer==ClearGlassRenderer::Auto,
          "new Clear renderer defaults to automatic");
    check(!ModSettings{}.clearGlassRealOptics,"advanced capture-excluded refraction is opt-in");
    // Exercise the real settings overlay decoder without writing registry/files or reading user keys.
    const auto oldLoading=StudioData::loading;auto oldDiff=StudioData::diff;
    auto oldBase=StudioData::base;auto oldCurrent=StudioData::current;
    StudioData::loading=true;StudioData::diff.clear();
    StudioData::diff[L"materials.clearGlassRealOptics"]={L"0",L"1"};
    StudioData::diff[L"materials.clearGlassStreamCompatibility"]={L"0",L"1"};
    check(!SettingsStore::ReadClearCaptureExcludedOptIn(nullptr),
          "legacy Real+Stream settings cannot opt user into capture-excluded refraction");
    StudioData::diff[L"materials.clearGlassStreamCompatibility"]={L"1",L"0"};
    check(!SettingsStore::ReadClearCaptureExcludedOptIn(nullptr),
          "legacy Real alone also upgrades to visible default");
    StudioData::diff[L"materials.clearGlassCaptureExcludedOptIn"]={L"0",L"1"};
    check(SettingsStore::ReadClearCaptureExcludedOptIn(nullptr),
          "new explicit advanced opt-in loads independently of legacy keys");
    StudioData::diff[L"materials.clearGlassCaptureExcludedOptIn"]={L"0",L"invalid"};
    check(!SettingsStore::ReadClearCaptureExcludedOptIn(nullptr),
          "malformed new opt-in setting uses safe visible default");
    auto loadRenderer=[](){
        return ParseClearGlassRenderer(SettingsStore::ReadIntMig(nullptr,L"materials.clearGlassRenderer",nullptr,2));
    };
    StudioData::diff[L"materials.clearGlassRenderer"]={L"0",L"1"};
    check(loadRenderer()==ClearGlassRenderer::CpuGdi,"saved CPU renderer setting decoded");
    StudioData::diff[L"materials.clearGlassRenderer"]={L"1",L"0"};
    check(loadRenderer()==ClearGlassRenderer::DiscreteGpu,"saved discrete renderer setting decoded");
    StudioData::diff[L"materials.clearGlassRenderer"]={L"0",L"invalid"};
    check(loadRenderer()==ClearGlassRenderer::Auto,"malformed renderer text uses Auto default");
    StudioData::diff[L"materials.clearGlassRenderer"]={L"0",L"99"};
    check(loadRenderer()==ClearGlassRenderer::Auto,"out-of-range renderer setting uses Auto instead of changing explicit preferences");
    StudioData::loading=oldLoading;StudioData::diff=std::move(oldDiff);
    StudioData::base=std::move(oldBase);StudioData::current=std::move(oldCurrent);

    cfg.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;
    check(policy().allowDxgiCapture,"discrete real optics can use monitor capture with explicit opt-in");
    cfg.clearGlassRenderer=ClearGlassRenderer::CpuGdi;
    check(policy().allowDxgiCapture,"CPU real optics retains independent capture opt-in");
    cfg.clearGlassRealOptics=false;
    auto stream=policy();
    check(noDxgi(stream)&&stream.clearCaptureFreeSurface&&!stream.allowWindowCapture&&!stream.allowHostComposition&&!stream.useWallpaperBackdrop,
          "visible Clear has no alternate source and requests WDA_NONE");
    check(!cfg.clearGlassRealOptics,"visible mode remains without advanced opt-in");
    u.hostComp.unavailable=true;u.hostComp.glassRequested=true;u.hostComp.retryGlassAt=GetTickCount64()+60000;
    stream=policy();
    check(noDxgi(stream)&&stream.clearCaptureFreeSurface&&!stream.allowWindowCapture&&!stream.allowHostComposition&&!stream.useWallpaperBackdrop,"visible Clear never uses WGC/host/wallpaper");
    u.hostComp.unavailable=false;
    cfg.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;
    check(noDxgi(policy()),"visible default never starts capture from saved discrete preference");
    cfg.clearGlassRealOptics=true;
    check(policy().allowDxgiCapture,"new explicit advanced opt-in restores real capture");
    cfg.clearGlassRealOptics=false;
    check(noDxgi(policy()),"turning advanced opt-in off restores capture-visible Clear");
    cfg.clearGlassRealOptics=true;

    // Synthetic native window only; never call UpdateDxgiBackdrop, worker start, or any capture.
    const auto inst=GetModuleHandleW(nullptr);
    WNDCLASSW wc{};wc.lpfnWndProc=StreamCompatFixtureProc;wc.hInstance=inst;wc.lpszClassName=L"JunkiStreamCompatFixture";
    if(!RegisterClassW(&wc)){puts("FAIL synthetic stream window registration");return 2;}
    u.hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW|WS_EX_TRANSPARENT,
                         wc.lpszClassName,L"",WS_POPUP,20,100,160,54,nullptr,nullptr,inst,nullptr);
    if(!u.hwnd){UnregisterClassW(wc.lpszClassName,inst);puts("FAIL synthetic stream window");return 3;}
    u.inputHwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
                         wc.lpszClassName,L"",WS_POPUP,20,100,160,54,nullptr,nullptr,inst,nullptr);
    if(!u.inputHwnd){DestroyWindow(u.hwnd);u.hwnd=nullptr;UnregisterClassW(wc.lpszClassName,inst);puts("FAIL synthetic input sibling");return 4;}
    cfg.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;cfg.clearGlassRealOptics=true;
    check(WantsClearGpuPresenter(u,cfg),"discrete preference permits GPU presentation with live Clear opt-in");
    cfg.clearGlassRenderer=ClearGlassRenderer::CpuGdi;
    check(!WantsClearGpuPresenter(u,cfg)&&WantsClearCpuRenderer(u,cfg),
          "explicit CPU preference selects CPU renderer instead of GPU");
    cfg.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;u.clearGpuFailed=true;
    check(!WantsClearGpuPresenter(u,cfg)&&WantsClearCpuRenderer(u,cfg),
          "discrete failure selects CPU fallback, never implicit integrated GPU");
    u.clearGpuFailed=false;cfg.clearGlassRealOptics=false;
    check(!WantsClearGpuPresenter(u,cfg)&&WantsClearCpuRenderer(u,cfg),
          "visible Clear chooses explicit capturable CPU software renderer");
    cfg.alternatePreset=AlternateMaterialPreset::Original;
    check(!WantsClearGpuPresenter(u,cfg)&&!WantsClearCpuRenderer(u,cfg),"legacy preset retains normal renderer despite Clear preference");
    cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;
    cfg.clearGlassRealOptics=true;
    // Supply a synthetic layered DIB, never copy desktop pixels.
    HDC colorDC=GetDC(nullptr),memDC=colorDC?CreateCompatibleDC(colorDC):nullptr;
    BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=160;
    bmi.bmiHeader.biHeight=-54;bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
    void* syntheticPixels=nullptr;
    HBITMAP dib=colorDC?CreateDIBSection(colorDC,&bmi,DIB_RGB_COLORS,&syntheticPixels,nullptr,0):nullptr;
    HGDIOBJ oldBmp=memDC&&dib?SelectObject(memDC,dib):nullptr;
    auto syntheticFallback=[&](uint32_t color){
        if(!colorDC||!memDC||!dib||!syntheticPixels||!oldBmp||oldBmp==HGDI_ERROR)return false;
        std::fill_n(static_cast<uint32_t*>(syntheticPixels),160*54,color);
        POINT origin{};SIZE sz{160,54};BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
        return UpdateLayeredWindow(u.hwnd,colorDC,nullptr,&sz,memDC,&origin,0,&blend,ULW_ALPHA)!=FALSE;
    };
    check(syntheticFallback(0xFF5588AAu),"initial layered synthetic fixture frame is presented");
    ShowWindow(u.hwnd,SW_SHOWNOACTIVATE); // settle requires visible coordinator after actual synthetic present
    // Pure target envelope + actual native region operations, synthetic only.
    u.canvasPxW=400;u.canvasPxH=180;u.spW.t=320;u.spH.t=155;
    MaterialGeometry geom;geom.cx=200;geom.left=105;geom.right=295;geom.topY=4;
    geom.w=190;geom.h=32;geom.bottom=36;geom.dpiScale=1;
    const RECT envelope=ClearGpuVisualEnvelope(u,geom);
    check(envelope.left<=40&&envelope.right>=360&&envelope.bottom>=159&&
          envelope.left>=0&&envelope.top>=0&&envelope.right<=400&&envelope.bottom<=180,
          "visual envelope includes target width/height and remains bounded by canvas");
    u.clearGpu.visualHwnd=CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,
        wc.lpszClassName,L"",WS_POPUP,-30000,-30000,160,54,nullptr,nullptr,inst,nullptr);
    check(u.clearGpu.visualHwnd!=nullptr,"synthetic distinct visual HWND created");
    u.clearGpu.active=true; // fake active flag; no GPU resource or native capture thread.
    const RECT small{20,8,140,42},large{0,0,160,54};
    HRGN inputShape=CreateRectRgnIndirect(&small);
    if(!SetWindowRgn(u.inputHwnd,inputShape,FALSE))DeleteObject(inputShape);
    ++u.inputRgnSerial;
    check(GrowClearGpuVisualClip(u,small,true)&&u.clearGpu.clipExpanded&&
          EqualRect(&u.clearGpu.visualClip,&small),"initial moving visual clip covers synthetic shape");
    check(GrowClearGpuVisualClip(u,large,true)&&EqualRect(&u.clearGpu.visualClip,&large),
          "moving visual clip grows to contain target shape");
    check(GrowClearGpuVisualClip(u,small,true)&&EqualRect(&u.clearGpu.visualClip,&large),
          "moving clip cannot shrink and cut off prior presented frame");
    HRGN exactInput=CreateRectRgn(0,0,0,0),actualVisual=CreateRectRgn(0,0,0,0);
    RECT inputBounds{},visualBounds{};
    check(GetWindowRgn(u.inputHwnd,exactInput)!=ERROR&&GetRgnBox(exactInput,&inputBounds)!=ERROR&&
          EqualRect(&inputBounds,&small),"input sibling retains exact compact hit region during visual expansion");
    check(GetWindowRgn(u.clearGpu.visualHwnd,actualVisual)!=ERROR&&GetRgnBox(actualVisual,&visualBounds)!=ERROR&&
          EqualRect(&visualBounds,&large),"actual native visual region remains grown during motion");
    check(syntheticFallback(0xFF5588AAu)&&SettleClearGpuVisualClip(u)&&!u.clearGpu.clipExpanded&&
          u.clearGpu.visualClip.left<=small.left&&u.clearGpu.visualClip.top<=small.top&&
          u.clearGpu.visualClip.right>=small.right&&u.clearGpu.visualClip.bottom>=small.bottom&&u.clearGpu.regionSerial==u.inputRgnSerial,
          "settled synthetic present allows clip to shrink after compositor flush");
    check(GetWindowRgn(u.clearGpu.visualHwnd,actualVisual)!=ERROR&&GetRgnBox(actualVisual,&visualBounds)!=ERROR&&
          visualBounds.left>=small.left-2&&visualBounds.top>=small.top-2&&
          visualBounds.right<=small.right+2&&visualBounds.bottom<=small.bottom+2,
          "settled visual clip is bounded to input plus antialias margin");
    DeleteObject(exactInput);DeleteObject(actualVisual);
    u.clearGpu.active=false;u.clearGpu.clipValid=false;
    if(u.clearGpu.visualHwnd)DestroyWindow(u.clearGpu.visualHwnd);u.clearGpu.visualHwnd=nullptr;
    SetWindowRgn(u.hwnd,nullptr,FALSE);
    ShowWindow(u.hwnd,SW_SHOWNOACTIVATE);
    check(SetWindowDisplayAffinity(u.hwnd,WDA_EXCLUDEFROMCAPTURE)&&VerifyDxgiExclusion(u.hwnd),
          "fixture window starts with verified exact exclusion");
    u.appliedDisplayAffinity=WDA_EXCLUDEFROMCAPTURE;u.displayAffinityExcluded=true;
    u.activeBackdropKind=BackdropProviderKind::DesktopDuplication;u.clearDxgiFramePresented=true;
    u.backdrop.worker=std::make_shared<ClearDxgiWorker>(nullptr,nullptr,77);
    auto retired=u.backdrop.worker;
    u.backdrop.hasFrame=true;u.backdrop.snapPixels.assign(16,0xab);u.backdrop.rawSnapPixels.assign(16,0xcd);
    u.backdrop.validCanvasPxRc={0,0,2,2};

    cfg.clearGlassRealOptics=false;
    stream=policy();
    ApplyCapturePolicy(u,stream);
    check(!u.backdrop.worker&&!u.backdrop.hasFrame&&u.backdrop.snapPixels.empty()&&
          u.backdrop.rawSnapPixels.empty()&&IsRectEmpty(&u.backdrop.validCanvasPxRc),
          "capture-visible transition purges old excluded capture ROI and retires worker");
    ClearDxgiPacket late;late.generation=77;late.maskEpoch=1;late.roi={0,0,2,2};late.pixels.assign(16,0xff);
    check(!retired->mailbox.publish(std::move(late)),"retired monitor worker rejects packet after advanced opt-out");
    check(u.clearDxgiReleaseAffinityPending&&VerifyDxgiExclusion(u.hwnd)&&!u.displayAffinityExcluded,
          "old presented surface remains excluded pending fresh capturable fallback frame");
    const auto fallbackProvider=u.activeBackdropKind;
    u.activeBackdropKind=BackdropProviderKind::DesktopDuplication;
    check(!CompleteClearDxgiExitAfterFallback(u)&&VerifyDxgiExclusion(u.hwnd),
          "completion helper refuses release while monitor capture remains active");
    u.activeBackdropKind=fallbackProvider;    // Re-opt-in before fallback presentation should cancel the pending affinity release.
    cfg.clearGlassRealOptics=true;
    auto resume=policy();
    check(resume.allowDxgiCapture&&resume.desiredAffinity==WDA_EXCLUDEFROMCAPTURE,
          "restoring real optics retains requested exact exclusion");
    check(ApplyCapturePolicy(u,resume)&&VerifyDxgiExclusion(u.hwnd)&&
          !u.clearDxgiReleaseAffinityPending,
          "re-opt-in cancels queued release without restarting retired worker");
    // Switch again, then actually present a fresh synthetic noncaptured surface.
    // Helper completion must be after presentation, not merely a preference flip.
    cfg.clearGlassRealOptics=false;
    ApplyCapturePolicy(u,policy());
    check(u.clearDxgiReleaseAffinityPending&&VerifyDxgiExclusion(u.hwnd),
          "visible default again retains WDA until fresh fallback presentation");
    const bool freshPresented=syntheticFallback(0xFF884466u);
    check(freshPresented,"fresh capturable fallback is presented from synthetic DIB");
    if(freshPresented){
        u.clearDxgiFramePresented=false;
        DWORD actual=~DWORD(0);
        check(CompleteClearDxgiExitAfterFallback(u)&&GetWindowDisplayAffinity(u.hwnd,&actual)&&
              actual==WDA_NONE&&u.appliedDisplayAffinity==WDA_NONE&&!u.clearDxgiReleaseAffinityPending&&u.clearCaptureAffinityVerified,
              "fresh fallback completion releases exact WDA_NONE for desktop capture");
    }

    if(memDC&&oldBmp&&oldBmp!=HGDI_ERROR)SelectObject(memDC,oldBmp);if(dib)DeleteObject(dib);if(memDC)DeleteDC(memDC);if(colorDC)ReleaseDC(nullptr,colorDC);
    // Test window cleanup only; no application window or actual desktop was modified.
    ShowWindow(u.hwnd,SW_HIDE);SetWindowDisplayAffinity(u.hwnd,WDA_NONE);DestroyWindow(u.hwnd);
    DestroyWindow(u.inputHwnd);u.inputHwnd=nullptr;u.hwnd=nullptr;UnregisterClassW(wc.lpszClassName,inst);
    return failures?1:0;
}
