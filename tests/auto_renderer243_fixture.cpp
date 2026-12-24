#include "../junkinotch.wh.cpp"
#include <cstdio>
static LRESULT CALLBACK AutoRenderer243Proc(HWND w,UINT m,WPARAM wp,LPARAM lp){if(m==WM_NCHITTEST)return HTTRANSPARENT;return DefWindowProcW(w,m,wp,lp);}
static int AutoRenderer243Fixture(){
    int failures=0,passes=0;
    auto check=[&](bool b,const char* s){printf("%s %s\n",b?"PASS":"FAIL",s);failures+=!b;passes+=b;return b;};
    using R=ClearGlassRenderer;
    check(static_cast<int>(R::DiscreteGpu)==0&&static_cast<int>(R::CpuGdi)==1&&static_cast<int>(R::Auto)==2,"persisted renderer enum values preserve existing dGPU and CPU choices");
    check(ModSettings{}.clearGlassRenderer==R::Auto&&!ModSettings{}.clearGlassRealOptics,"new configuration defaults Auto without enabling capture opt-in");
    check(ParseClearGlassRenderer(-1)==R::Auto&&ParseClearGlassRenderer(INT_MIN)==R::Auto&&ParseClearGlassRenderer(99)==R::Auto&&ParseClearGlassRenderer(INT_MAX)==R::Auto,"invalid values normalize to Auto, not another explicit preference");
    check(UsesClearGpuRenderer(R::Auto)&&UsesClearGpuRenderer(R::DiscreteGpu)&&!UsesClearGpuRenderer(R::CpuGdi),"Auto and discrete choose GPU-capable paths; CPU remains explicit");
    // Exercise the actual reader boundary using synthetic Studio overlay data only;
    // do not write or read the user's Windows registry settings.
    const auto oldLoading=StudioData::loading;auto oldDiff=StudioData::diff;auto oldBase=StudioData::base;auto oldCurrent=StudioData::current;
    StudioData::loading=true;StudioData::diff.clear();StudioData::base.clear();StudioData::current.clear();
    auto load=[](){return ParseClearGlassRenderer(SettingsStore::ReadIntMig(nullptr,L"materials.clearGlassRenderer",nullptr,2));};
    check(load()==R::Auto,"missing persisted renderer loads Auto");
    const std::pair<const wchar_t*,R> rendererValues[]={{L"0",R::DiscreteGpu},{L"1",R::CpuGdi},{L"2",R::Auto},{L"invalid",R::Auto},{L"-7",R::Auto},{L"99",R::Auto}};
    for(const auto& value:rendererValues){
        StudioData::diff[L"materials.clearGlassRenderer"]={L"0",value.first};
        check(load()==value.second,"actual settings-reader overlay parses saved renderer value safely");
    }
    StudioData::loading=oldLoading;StudioData::diff=std::move(oldDiff);StudioData::base=std::move(oldBase);StudioData::current=std::move(oldCurrent);
    // Auto direct output cadence follows display refresh for quality, while
    // explicit low-power and the old cross-adapter worker remain unchanged.
    check(DirectOutputGpuPollInterval(70,false,144)==20&&DirectOutputGpuPollInterval(70,false,60)==20,"Auto quality idle refresh is 20ms regardless of monitor Hz");
    check(DirectOutputGpuPollInterval(32,true,144)==8&&DirectOutputGpuPollInterval(32,true,120)==8&&DirectOutputGpuPollInterval(32,true,60)==16&&DirectOutputGpuPollInterval(32,true,30)==20,"Auto quality active polling follows refresh, bounded 8-20ms");
    check(DirectOutputGpuPollInterval(100,false,144)==33&&DirectOutputGpuPollInterval(45,true,144)==20&&DirectOutputGpuPollInterval(45,true,60)==20,"Auto balanced cadence retains a lower-load 33ms idle/20ms active profile");
    check(DirectOutputGpuPollInterval(180,false,144)==180&&DirectOutputGpuPollInterval(80,true,144)==80,"explicit low-power capture cadence remains unchanged");
    check(ClearDxgiPollInterval(70,false)==30&&ClearDxgiPollInterval(32,true)==14&&ClearDxgiPollInterval(100,false)==48&&ClearDxgiPollInterval(45,true)==24,"dGPU CPU-readback worker cadence is untouched by Auto optimization");
    // Synthetic metadata describes geometric dirty/move rectangles only, no
    // actual desktop frame or pixels are acquired. Move source and destination
    // are both relevant, since a move may erase the old location inside the ROI.
    const RECT roi{10,20,110,120},disjoint{130,140,160,170},touch{110,20,120,40},intersect{109,119,120,130};
    const DXGI_OUTDUPL_MOVE_RECT away{{160,170},{200,210,220,230}},into{{160,170},{90,100,120,130}},from{{90,100},{200,210,230,240}};
    check(!DirectOutputGpuMetadataAffectsRoi(roi,&disjoint,1,&away,1),"valid dirty and moved regions outside ROI permit skipping GPU crop copy");
    check(!DirectOutputGpuMetadataAffectsRoi(roi,&touch,1,nullptr,0),"touching rectangle edges without overlap do not force copy");
    check(DirectOutputGpuMetadataAffectsRoi(roi,&intersect,1,nullptr,0),"dirty rectangle intersecting one ROI pixel forces GPU copy");
    check(DirectOutputGpuMetadataAffectsRoi(roi,nullptr,0,&into,1)&&DirectOutputGpuMetadataAffectsRoi(roi,nullptr,0,&from,1),"move destination into ROI or move source out of ROI both force copy");
    check(DirectOutputGpuMetadataAffectsRoi(roi,nullptr,1,nullptr,0)&&DirectOutputGpuMetadataAffectsRoi(roi,nullptr,0,nullptr,1),"unavailable nonempty metadata is conservative, never assumed disjoint");
    const RECT malformed{130,140,120,170},emptyRoi{0,0,0,0};
    const DXGI_OUTDUPL_MOVE_RECT overflow{{LONG_MAX-1,170},{200,210,220,230}};
    check(DirectOutputGpuMetadataAffectsRoi(roi,&malformed,1,nullptr,0)&&DirectOutputGpuMetadataAffectsRoi(emptyRoi,&disjoint,1,nullptr,0)&&DirectOutputGpuMetadataAffectsRoi(roi,nullptr,0,&overflow,1),"malformed/empty/overflow metadata forces conservative refresh");
    DXGI_OUTDUPL_FRAME_INFO fi{};
    check(DirectOutputGpuFrameAffectsRoi(nullptr,fi,roi),"missing DDA metadata API cannot authorize skipping current ROI");
    check(ClearDxgiRequiresFreshRoi(true,false,false,fi)&&ClearDxgiRequiresFreshRoi(false,true,false,fi),"geometry/request or mask epoch changes always require a fresh ROI even without desktop dirty metadata");
    check(!ClearDxgiRequiresFreshRoi(false,false,true,fi),"pointer-only notification without desktop update does not imply new masked pixels");
    fi.LastPresentTime.QuadPart=1;check(ClearDxgiRequiresFreshRoi(false,false,true,fi),"masked desktop update always requires refreshed sanitized ROI");
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    ModSettings cfg;cfg.theme=JunkiNotchTheme::LiquidGlass;cfg.themeAppearance=ThemeAppearance::Dark;cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;
    cfg.clearGlassRealOptics=true;cfg.appearanceGlass=true;cfg.liveBackdrop=true;cfg.clearGlassRenderer=R::Auto;
    u.systemTransparencyEnabled=true;u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;u.studioSample=true;u.studioRasterScale=1;
    u.hMon=MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);MONITORINFO mi{};mi.cbSize=sizeof(mi);if(GetMonitorInfoW(u.hMon,&mi))u.monRect=mi.rcMonitor;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();QueryPerformanceFrequency(&u.qpcFreq);
    if(!check(InitD2DResources(u)&&EnsureRenderSurface(u,cfg)&&!u.clearGpu.active,"synthetic studio preview starts GDI even when Auto is default"))return 1;
    const auto inst=GetModuleHandleW(nullptr);WNDCLASSW wc{};wc.lpfnWndProc=AutoRenderer243Proc;wc.hInstance=inst;wc.lpszClassName=L"JunkiAutoRenderer243Owned";
    if(!check(RegisterClassW(&wc)!=0,"owned fixture native class registered"))return 1;
    u.lastWinX=-30000;u.lastWinY=-30000;
    u.hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,u.lastWinX,u.lastWinY,u.canvasPxW,u.canvasPxH,nullptr,nullptr,inst,nullptr);
    u.inputHwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,u.lastWinX,u.lastWinY,u.canvasPxW,u.canvasPxH,nullptr,nullptr,inst,nullptr);
    auto cleanup=[&]{PurgeClearDxgiBackdrop(u);DestroyRenderSurface(u);if(u.hwnd){SetWindowDisplayAffinity(u.hwnd,WDA_NONE);DestroyWindow(u.hwnd);}if(u.inputHwnd)DestroyWindow(u.inputHwnd);u.hwnd=nullptr;u.inputHwnd=nullptr;UnregisterClassW(wc.lpszClassName,inst);};
    if(!check(u.hwnd&&u.inputHwnd&&BlankClearGpuCoordinator(u),"offscreen coordinator/input pair is initially blank")){cleanup();return 1;}
    ShowWindow(u.hwnd,SW_SHOWNOACTIVATE);u.appliedDisplayAffinity=WDA_EXCLUDEFROMCAPTURE;u.displayAffinityExcluded=true;
    if(!check(SetWindowDisplayAffinity(u.hwnd,WDA_EXCLUDEFROMCAPTURE)&&VerifyDxgiExclusion(u.hwnd),"owned coordinator uses exact exclusion before any GPU initialization")){cleanup();return 1;}
    u.studioSample=false;u.surfaceDirty=true;u.hMon=GetTargetMonitorHandle(cfg.monitorIndex);
    auto actualLuid=[&](ID3D11Device* dev,LUID& out){if(!dev)return false;ComPtr<IDXGIDevice> dx;ComPtr<IDXGIAdapter> ad;DXGI_ADAPTER_DESC desc{};if(FAILED(dev->QueryInterface(__uuidof(IDXGIDevice),dx.PutVoid()))||FAILED(dx->GetAdapter(ad.Put()))||FAILED(ad->GetDesc(&desc)))return false;out=desc.AdapterLuid;return true;};
    auto sameLuid=[](LUID a,LUID b){return a.HighPart==b.HighPart&&a.LowPart==b.LowPart;};
    std::wstring outputName,discreteName;auto outputAdapter=SelectClearOutputAdapter(u.hMon,outputName);auto discreteAdapter=SelectClearDiscreteAdapter(discreteName);
    DXGI_ADAPTER_DESC1 outputDesc{},discreteDesc{};
    if(!check(outputAdapter&&SUCCEEDED(outputAdapter->GetDesc1(&outputDesc)),"actual monitor owner is selectable for Auto on this machine")){cleanup();return 1;}
    const bool hasDiscrete=discreteAdapter&&SUCCEEDED(discreteAdapter->GetDesc1(&discreteDesc));
    printf("AUTO_RENDERER output=%ls vendor=0x%x discrete=%ls vendor=0x%x\n",outputName.c_str(),outputDesc.VendorId,discreteName.c_str(),discreteDesc.VendorId);
    if(!check(EnsureRenderSurface(u,cfg)&&u.clearGpu.active&&u.clearGpu.directOutput&&u.clearGpu.wacShader&&VerifyClearDxgiExclusion(u),"Auto initializes actual output-GPU exact presenter with both HWNDs excluded")){cleanup();return 1;}
    LUID luid{};check(actualLuid(u.clearGpu.device.Get(),luid)&&sameLuid(luid,outputDesc.AdapterLuid),"Auto device LUID is monitor owner, not arbitrary fastest adapter");
    check(ClearGpuRendererMatches(u,cfg)&&!u.backdrop.directDupl&&!u.backdrop.worker,"matching Auto presenter has no active capture until requested by policy/geometry");
    // Fully fabricated crop packet: no worker thread, DDA, actual desktop data, or monitor readback.
    auto seedSynthetic=[&](){
        auto& bp=u.backdrop;bp.worker=std::make_shared<ClearDxgiWorker>(u.hwnd,u.hMon,77,u.clearGpu.visualHwnd);bp.boundMon=u.hMon;bp.stageW=u.canvasPxW;bp.stageH=u.canvasPxH;bp.outRect={u.lastWinX,u.lastWinY,u.lastWinX+u.canvasPxW,u.lastWinY+u.canvasPxH};
        ClearDxgiPacket p;p.roi={0,0,32,32};p.generation=77;p.maskEpoch=bp.worker->mailbox.maskEpoch();p.masked=bp.worker->mailbox.masked();p.originX=u.lastWinX;p.originY=u.lastWinY;p.canvasW=u.canvasPxW;p.canvasH=u.canvasPxH;p.pixels.resize(32*32*4,0xab);p.luma=.25f;
        if(!bp.worker->mailbox.publish(std::move(p))||!AdoptClearDxgiPacket(u)||!bp.hasFrame||!bp.snapBmp)return std::shared_ptr<ClearDxgiWorker>{};
        return bp.worker;
    };
    auto purged=[&](const std::shared_ptr<ClearDxgiWorker>& old){ClearDxgiPacket pkt;return old&&!u.backdrop.worker&&!u.backdrop.snapBmp&&!u.backdrop.hasFrame&&!u.backdrop.directDupl&&old->cancelled.load()&&!old->mailbox.take(pkt);};
    auto old=seedSynthetic();check(bool(old),"synthetic source seeded before monitor mismatch test");
    u.clearGpu.monitor=nullptr;u.surfaceDirty=false;
    check(EnsureRenderSurface(u,cfg)&&u.clearGpu.active&&u.clearGpu.directOutput&&u.clearGpu.monitor==u.hMon&&purged(old),"mismatched Auto presenter monitor forces rebuild and source purge even without surfaceDirty");
    old=seedSynthetic();check(bool(old),"synthetic ROI metadata and texture published before renderer change");
    cfg.clearGlassRenderer=R::DiscreteGpu;
    check(!ClearGpuRendererMatches(u,cfg),"changing Auto to explicit dGPU makes old presenter nonmatching even without resize");
    const bool switchedDgpu=EnsureRenderSurface(u,cfg);
    check(switchedDgpu&&purged(old),"Auto->dGPU transition purges old capture mailbox and snapshot before rebuilding");
    if(hasDiscrete){
        check(u.clearGpu.active&&!u.clearGpu.directOutput&&ClearGpuRendererMatches(u,cfg)&&actualLuid(u.clearGpu.device.Get(),luid)&&sameLuid(luid,discreteDesc.AdapterLuid)&&VerifyClearDxgiExclusion(u),"explicit dGPU route is dedicated adapter worker path, not output GPU");
    }else check(!u.clearGpu.active&&u.clearCpuSurface,"unavailable explicit dGPU falls back to safe CPU instead of silent output GPU");
    old={};if(u.clearGpu.active)old=seedSynthetic();
    cfg.clearGlassRenderer=R::CpuGdi;
    check(EnsureRenderSurface(u,cfg)&&!u.clearGpu.active&&u.clearCpuSurface&&u.gdiRt&&u.memDC,"explicit CPU selection rebuilds software/GDI path");
    check(!old||purged(old),"dGPU->CPU retires synthetic source before releasing GPU");
    cfg.clearGlassRenderer=R::Auto;
    check(EnsureRenderSurface(u,cfg)&&u.clearGpu.active&&u.clearGpu.directOutput&&actualLuid(u.clearGpu.device.Get(),luid)&&sameLuid(luid,outputDesc.AdapterLuid)&&VerifyClearDxgiExclusion(u),"CPU->Auto restores exact monitor-owner GPU without stale state");
    // Capture policy is checked synthetically only; never call UpdateDxgiBackdrop.
    auto policy=[&](bool diag=false){const auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,u.systemTransparencyEnabled&&!u.highContrastActive,false,.45f,172.f,&u);return ResolveCapturePolicyDecision(u,cfg,mp,diag);};
    auto denied=[](const CapturePolicyDecision& d){return !d.allowDxgiCapture&&d.provider!=BackdropProviderKind::DesktopDuplication&&d.desiredAffinity==WDA_NONE;};
    check(policy().allowDxgiCapture,"Auto advanced mode still requires existing explicit capture authorization");
    u.workstationLocked=true;check(denied(policy()),"lock preserves capture stop and affinity policy");u.workstationLocked=false;
    u.hiddenByFullscreen=true;check(denied(policy()),"fullscreen preserves capture stop and affinity policy");u.hiddenByFullscreen=false;
    u.screenshotHiding=true;check(denied(policy()),"screenshot workflow preserves capture stop and affinity policy");u.screenshotHiding=false;
    cfg.clearGlassRealOptics=false;check(denied(policy())&&!WantsClearGpuPresenter(u,cfg),"opt-out remains capture-visible CPU path even when saved renderer is Auto");cfg.clearGlassRealOptics=true;
    cfg.alternatePreset=AlternateMaterialPreset::Original;check(denied(policy())&&!WantsClearGpuPresenter(u,cfg),"legacy theme never activates Auto's direct DDA route");cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;
    u.highContrastActive=true;check(denied(policy())&&!WantsClearGpuPresenter(u,cfg),"high contrast remains capture-free legacy route");u.highContrastActive=false;
    // Missing output/monitor diagnostic: only local state token, no physical monitor or sleep operation.
    old=seedSynthetic();cfg.clearGlassRenderer=R::CpuGdi;
    check(EnsureRenderSurface(u,cfg)&&!u.clearGpu.active&&purged(old),"final GPU stop purges synthetic source before failure simulation");
    const auto validMonitor=u.hMon;u.hMon=nullptr;
    const HRESULT noOutput=InitClearGpuPresenter(u,R::Auto);
    check(FAILED(noOutput)&&!u.clearGpu.active,"Auto allocator with missing target refuses substitute adapter");
    u.hMon=validMonitor;cfg.clearGlassRenderer=R::Auto;u.clearRendererRequest=R::Auto;u.clearRendererRequestKnown=true;
    NoteClearGpuFailure(u,ClearGpuFailureStage::Initialize,noOutput);
    check(!WantsClearGpuPresenter(u,cfg)&&WantsClearCpuRenderer(u,cfg)&&EnsureRenderSurface(u,cfg)&&!u.clearGpu.active&&u.clearCpuSurface&&u.gdiRt,"recorded Auto initialization failure follows actual software CPU fallback path");
    cleanup();
    printf("AUTO_RENDERER243_RESULT passes=%d failures=%d\n",passes,failures);
    return failures?1:0;
}
int main(){return AutoRenderer243Fixture();}
