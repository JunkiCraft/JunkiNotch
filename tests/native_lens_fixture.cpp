#include "../junkinotch.wh.cpp"
#include <cstdio>
int main(){
    int failures=0,passes=0;auto check=[&](bool b,const char* label){printf("%s %s\n",b?"PASS":"FAIL",label);failures+=!b;passes+=b;};
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    ModSettings cfg;cfg.theme=JunkiNotchTheme::LiquidGlass;cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;
    cfg.themeAppearance=ThemeAppearance::Dark;cfg.appearanceGlass=true;cfg.liveBackdrop=true;cfg.islandStyle=JunkiNotchStyle::Pill;
    cfg.clearGlassRealOptics=false;cfg.clearGlassMagnify=150;
    u.systemTransparencyEnabled=true;u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;
    auto policy=[&](){const auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,u.systemTransparencyEnabled&&!u.highContrastActive,false,.45f,120.f,&u);return ResolveCapturePolicyDecision(u,cfg,mp,false);};
    auto captureFree=[&](){const auto d=policy();return d.clearCaptureFreeSurface&&!d.allowNativeClearLens&&!d.allowDxgiCapture&&!d.allowWindowCapture&&!d.allowHostComposition&&!d.useWallpaperBackdrop&&d.desiredAffinity==WDA_NONE;};
    check(!kNativeClearLensSafetyVerified,"native magnification unavailable until exclusion safety established");
    check(captureFree(),"capture-visible live Clear retains tint/rim, no native lens or other capture provider");
    cfg.liveBackdrop=false;check(captureFree(),"disabled live backdrop remains capture-free");cfg.liveBackdrop=true;
    cfg.clearGlassRealOptics=true;const auto advanced=policy();check(advanced.allowDxgiCapture&&advanced.desiredAffinity==WDA_EXCLUDEFROMCAPTURE&&!advanced.allowNativeClearLens,"advanced explicit Wac capture opt-in unchanged and native lens forbidden");
    u.clearDxgiRetryAt=GetTickCount64()+10000;check(captureFree(),"advanced retry cooldown remains capture-free with no alternate native lens");u.clearDxgiRetryAt=0;
    cfg.clearGlassRealOptics=false;u.workstationLocked=true;check(captureFree(),"lock remains capture-free");u.workstationLocked=false;
    u.hiddenByFullscreen=true;check(captureFree(),"fullscreen suppression remains capture-free");u.hiddenByFullscreen=false;
    u.screenshotHiding=true;check(captureFree(),"screenshot suppression remains capture-free");u.screenshotHiding=false;
    MaterialGeometry g{};g.isNotch=false;g.isFlushNotch=false;g.cx=160;g.left=80;g.right=240;g.topY=50;g.bottom=150;g.w=160;g.h=100;g.botR=25;g.dpiScale=1;
    NativeClearLensPlan plan{};const RECT monitor{0,0,480,320};
    check(MakeNativeClearLensPlan(g,80,60,monitor,1.5f,plan)&&plan.source.right-plan.source.left<plan.destination.right-plan.destination.left,"historical pure bounded geometry helper still valid (no native control or sampling)");
    g.isNotch=true;check(!MakeNativeClearLensPlan(g,80,60,monitor,1.5f,plan),"pure helper rejects unsupported contour");g.isNotch=false;
    check(!MakeNativeClearLensPlan(g,80,60,monitor,1.f,plan)&&!MakeNativeClearLensPlan(g,300,60,monitor,1.5f,plan),"pure helper rejects identity or out-of-monitor geometry");
    // No magnifier is initialized or exercised. A plain offscreen STATIC host is
    // an owned stale-handle sentinel, not a native lens and has no source pixels.
    const auto inst=GetModuleHandleW(nullptr);u.hwnd=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE|WS_EX_LAYERED,L"STATIC",L"",WS_POPUP,-30000,-30000,320,200,nullptr,nullptr,inst,nullptr);
    u.inputHwnd=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"",WS_POPUP,-30000,-30000,320,200,nullptr,nullptr,inst,nullptr);
    u.studioSample=false;u.clearCpuSurface=true;u.clearCaptureAffinityVerified=true;u.inputFrame=1;u.inputVisible=true;
    u.canvasPxW=u.canvasDipW=320;u.canvasPxH=u.canvasDipH=200;u.dpiScale=1;u.lastWinX=-30000;u.lastWinY=-30000;u.monRect={-30000,-30000,-29520,-29680};u.hMon=MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();
    if(u.hwnd)ShowWindow(u.hwnd,SW_SHOWNOACTIVATE);if(u.inputHwnd)ShowWindow(u.inputHwnd,SW_SHOWNOACTIVATE);
    check(u.hwnd&&u.inputHwnd,"owned offscreen ordinary windows prepared; no magnifier control");
    check(!SyncNativeClearLens(u,cfg,g,policy(),true)&&!u.nativeClearLens.host&&!u.nativeClearLens.control&&!u.nativeClearLens.initialized&&!u.nativeClearLens.visible,"production capture-visible call never creates native host");
    CapturePolicyDecision forced=policy();forced.allowNativeClearLens=true;
    check(!SyncNativeClearLens(u,cfg,g,forced,true)&&!u.nativeClearLens.host&&!u.nativeClearLens.control&&!u.nativeClearLens.initialized,"independent Sync gate refuses stale or manually enabled policy decision");
    HWND stale=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,L"STATIC",L"",WS_POPUP,-30000,-30000,40,40,nullptr,nullptr,inst,nullptr);
    u.nativeClearLens.host=stale;u.nativeClearLens.visible=true;
    check(stale&&!SyncNativeClearLens(u,cfg,g,forced,true)&&!IsWindow(stale)&&!u.nativeClearLens.host&&!u.nativeClearLens.visible,"disabled Sync retires an existing owned host even with forced policy flag");
    check(!g_nativeLensRuntime.users&&!g_nativeLensRuntime.classUsers&&!u.nativeClearLens.control&&!u.nativeClearLens.initialized,"release path neither initializes magnification runtime nor retains lease");
    DestroyNativeClearLens(u);if(u.inputHwnd)DestroyWindow(u.inputHwnd);if(u.hwnd)DestroyWindow(u.hwnd);u.hwnd=u.inputHwnd=nullptr;
    printf("NATIVE_LENS_DISABLED_RESULT passes=%d failures=%d (historical protected sentinel experiment not run; route disabled)\n",passes,failures);
    return failures?1:0;
}
