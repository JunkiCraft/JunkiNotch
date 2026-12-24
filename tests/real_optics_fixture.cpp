#include "../junkinotch.wh.cpp"
#include <cstdio>

int main() {
    auto owner = std::make_unique<JunkiNotchUiController>();
    auto& u = *owner;
    u.mode = JunkiNotchVisualMode::Expanded;
    u.expandedActivity = ActivityId::Media;
    u.systemTransparencyEnabled = true;
    ModSettings c;
    c.appearanceGlass = true;
    c.theme = JunkiNotchTheme::LiquidGlass;
    c.themeAppearance = ThemeAppearance::Dark;
    c.liveBackdrop = true;
    c.diagnosticBackdrop = false;
    using T = JunkiNotchTheme;
    using P = AlternateMaterialPreset;
    using B = BackdropProviderKind;
    int failures = 0;
    auto check = [&](bool ok, const char* label) {
        printf("%s %s\n", ok ? "PASS" : "FAIL", label);
        failures += !ok;
    };
    auto decision = [&](bool diagnostic = false) {
        const auto mp = ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,
            u.systemTransparencyEnabled && !u.highContrastActive,false,.45f,172.f,&u);
        return ResolveCapturePolicyDecision(u,c,mp,diagnostic);
    };
    auto noMonitor = [](const CapturePolicyDecision& x) {
        return !x.allowDxgiCapture && x.provider != B::DesktopDuplication &&
            x.desiredAffinity == WDA_NONE;
    };
    auto desktop = [](const CapturePolicyDecision& x) {
        return x.allowDxgiCapture && x.provider == B::DesktopDuplication &&
            x.desiredAffinity == WDA_EXCLUDEFROMCAPTURE &&
            !x.allowHostComposition && !x.allowWindowCapture && !x.useWallpaperBackdrop;
    };
    check(!ModSettings{}.clearGlassRealOptics,"new settings default to no monitor capture");
    c.clearGlassRealOptics = true;
    c.alternatePreset = P::Original;
    c.theme = T::Solid;
    auto x = decision();
    check(noMonitor(x) && x.provider == B::None,"Original Solid unchanged");
    c.theme = T::Acrylic;
    x = decision();
    check(noMonitor(x) && x.provider == B::HostComposition,"Original Acrylic unchanged");
    c.theme = T::LiquidGlass;
    x = decision();
    check(noMonitor(x) && x.provider == B::HostComposition,"Original LiquidGlass unchanged");
    c.theme = T::Mica;
    x = decision();
    check(noMonitor(x) && x.provider == B::None,"Original Mica unchanged");
    c.alternatePreset = P::Matte;
    x = decision();
    check(noMonitor(x) && x.provider == B::None,"Matte unchanged despite opt-in");
    c.alternatePreset = P::Frosted;
    x = decision();
    check(noMonitor(x) && x.provider == B::HostComposition,"Frosted unchanged despite opt-in");
    c.alternatePreset = P::ClearGlass;
    c.theme = T::LiquidGlass;
    c.clearGlassRealOptics = false;
    x = decision();
    check(noMonitor(x)&&x.provider==B::None&&x.clearCaptureFreeSurface&&!x.allowHostComposition&&!x.useWallpaperBackdrop,"Clear default is capture-visible without alternate source");
    c.clearGlassRealOptics = true;
    check(desktop(decision()),"Safe explicit Clear opt-in chooses desktop with exact window exclusion");
    u.workstationLocked = true;
    check(noMonitor(decision()),"Locked session disables monitor capture");
    u.workstationLocked = false;
    u.hiddenByFullscreen = true;
    check(noMonitor(decision()),"Fullscreen suppression disables monitor capture");
    u.hiddenByFullscreen = false;
    u.screenshotHiding = true;
    check(noMonitor(decision()),"Screenshot suppression disables monitor capture");
    u.screenshotHiding = false;
    check(noMonitor(decision(true)),"Diagnostic backdrop disables monitor capture");
    u.highContrastActive = true;
    check(noMonitor(decision()),"High contrast disables monitor capture");
    u.highContrastActive = false;
    u.systemTransparencyEnabled = false;
    check(noMonitor(decision()),"System transparency off disables monitor capture");
    u.systemTransparencyEnabled = true;
    c.liveBackdrop = false;
    check(noMonitor(decision()),"Live backdrop off disables monitor capture");
    c.liveBackdrop = true;
    u.clearDxgiRetryAt = GetTickCount64() + 60000;
    check(noMonitor(decision()),"Retry cooldown prevents monitor reactivation");
    u.clearDxgiRetryAt = GetTickCount64() - 1;
    check(desktop(decision()),"Expired retry deadline re-enables safe opt-in");
    u.clearDxgiRetryAt = 0;
    u.hasQuickTheme = true;
    u.quickTheme = T::LiquidGlass;
    check(noMonitor(decision()),"Quick LiquidGlass theme never inherits Clear opt-in");
    u.hasQuickTheme = false;
    c.appearanceGlass = false;
    check(noMonitor(decision()),"Glass disabled prevents monitor capture");
    c.appearanceGlass = true;
    check(desktop(decision()),"Restoring all safe gates restores opt-in");
    c.clearGlassRealOptics = false;
    check(noMonitor(decision()),"Opt-out restores capturable affinity immediately");
    c.clearGlassRealOptics=true;
    const auto requested=decision();
    check(desktop(requested),"opt-in still requests exact exclusion");
    check(!VerifyDxgiExclusion(nullptr),"no native window cannot be verified as excluded");
    const bool applied=ApplyCapturePolicy(u,requested);
    check(!applied&&!u.displayAffinityExcluded&&u.activeBackdropKind==B::None&&u.clearDxgiRetryAt>GetTickCount64(),
          "failed exclusion never allows capture and enters safe cooldown");
    check(noMonitor(decision()),"failed exclusion falls back to normal capturable policy");
    u.hostComp.unavailable=true;u.hostComp.glassRequested=true;u.hostComp.retryGlassAt=GetTickCount64()+60000;
    auto fallback=decision();
    check(noMonitor(fallback)&&fallback.clearCaptureFreeSurface&&!fallback.allowWindowCapture&&!fallback.allowHostComposition&&!fallback.useWallpaperBackdrop,"real optics failure stays capture-free without alternate provider");
    u.hostComp.unavailable=false;

    u.clearDxgiRetryAt=0;
    u.canvasPxW=400;u.canvasPxH=180;u.lastWinX=-20;u.lastWinY=0;
    u.backdrop.outRect={0,0,1920,1080};
    u.spW.t=190;u.spH.t=100;
    MaterialGeometry g;g.cx=200;g.left=105;g.right=295;g.topY=0;g.h=100;g.bottom=100;g.w=190;g.dpiScale=1;
    auto roi=RequiredClearDxgiRegion(u,g);
    check(roi.left>=20&&roi.right<=400&&roi.top>=0&&roi.bottom<=180&&roi.right>roi.left&&roi.bottom>roi.top,
          "readback region clipped to selected monitor and canvas");
    check(!ClearDxgiFrameCovers(u,g),"no captured bitmap is never treated as valid coverage");
    u.spW.t=320;u.spH.t=165;
    const RECT actual=RequiredClearDxgiRegion(u,g,false),future=RequiredClearDxgiRegion(u,g,true);
    check(ClearDxgiRegionContains(future,actual)&&!ClearDxgiRegionContains(actual,future),
          "existing current optics survives future ROI expansion without sampling missing pixels");
    check(ClearDxgiPollInterval(32,true)==14&&ClearDxgiPollInterval(70,false)==30&&
          ClearDxgiPollInterval(80,true)==80&&ClearDxgiPollInterval(180,false)==180,
          "responsive default capture and explicit performance limits");
    DXGI_OUTDUPL_FRAME_INFO pointerFrame{};
    check(!ClearDxgiRequiresFreshRoi(false,false,true,pointerFrame),"stable masked pointer-only frame needs no ROI copy");
    check(ClearDxgiRequiresFreshRoi(false,true,true,pointerFrame),"mask transition always refreshes ROI");
    pointerFrame.LastPresentTime.QuadPart=1;
    check(ClearDxgiRequiresFreshRoi(false,false,true,pointerFrame),"masked desktop present still refreshes sanitized ROI");

    check(NoteClearDxgiMaskState(u,false),"first sanitized frame forces fresh ROI");
    u.backdrop.hasFrame=true;
    u.backdrop.rawSnapPixels.assign(4,255);u.backdrop.snapPixels.assign(4,255);
    const auto oldGen=u.backdrop.snapGen;
    check(NoteClearDxgiMaskState(u,true)&&!u.backdrop.hasFrame&&u.backdrop.lastProtectedMaskedOut&&
          u.backdrop.rawSnapPixels[0]==0&&u.backdrop.snapPixels[0]==0&&u.backdrop.snapGen!=oldGen,
          "mask transition discards previously sampled pixels and caches");
    check(!NoteClearDxgiMaskState(u,true)&&u.backdrop.maskStateKnown,
          "stable sanitized frame does not reset capture session");
    check(NoteClearDxgiMaskState(u,false)&&!u.backdrop.lastProtectedMaskedOut,
          "unmask transition requires fresh ROI rather than stale pixels");
    ReleaseDxgiCapture(u.backdrop);
    check(!u.backdrop.maskStateKnown&&!u.backdrop.lastProtectedMaskedOut,"teardown resets mask state");

    return failures ? 1 : 0;
}
