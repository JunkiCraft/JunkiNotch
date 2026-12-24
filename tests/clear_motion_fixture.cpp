#include "../junkinotch.wh.cpp"
#include <cstdio>
int main() {
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    u.studioSample=true;u.studioRasterScale=1;u.mode=JunkiNotchVisualMode::Expanded;
    u.expandedActivity=ActivityId::Media;u.systemTransparencyEnabled=true;
    ModSettings cfg;cfg.appearanceGlass=true;cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;
    cfg.clearGlassRealOptics=true;cfg.liveBackdrop=true;cfg.themeAppearance=ThemeAppearance::Dark;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();g_settings=cfg;
    QueryPerformanceFrequency(&u.qpcFreq);
    if(!InitD2DResources(u)||!EnsureRenderSurface(u,cfg))return 3;
    u.matCache.optScaleDiv=1;u.spW.Snap(430);u.spH.Snap(172);u.spBotR.Snap(24);u.spAlpha.Snap(1);
    auto g=ComputeMaterialGeometry(u,cfg);
    auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.45f,g.h,&u);
    float bevel=0,disp=0;int fail=0;
    auto test=[&](bool ok,const char* name){std::printf("%s %s\n",ok?"PASS":"FAIL",name);fail+=!ok;};
    test(UpdateLiquidOpticalMaps(u,g,mp,bevel,disp),"native full-resolution optical map");
    const auto fullCount=u.matCache.dispPixels.size();
    u.activeBackdropKind=BackdropProviderKind::DesktopDuplication;
    test(UpdateLiquidOpticalMaps(u,g,mp,bevel,disp),"real Clear interpolated optical map");
    const auto halfCount=u.matCache.dispPixels.size();
    test(halfCount<fullCount/3&&disp>0,"real Clear reduces optical-map pixels while retaining edge displacement");
    std::printf("MAP_PIXELS native=%zu real_clear=%zu\n",fullCount,halfCount);
    const auto key=u.matCache.optLumKey;const auto oldSpec=u.matCache.specPixels;
    mp.bgLuminance=.91f;
    test(UpdateLiquidOpticalMaps(u,g,mp,bevel,disp)&&u.matCache.optLumKey==key&&u.matCache.specPixels==oldSpec,
         "Clear highlights do not re-shade or upload for ambient-luminance changes");
    for(int i=0;i<120;++i){
        float t=(i<60?i:119-i)/59.f;
        u.spW.Snap(190.f+t*300.f);u.spH.Snap(38.f+t*180.f);u.spBotR.Snap(18.f+t*10.f);
        auto pose=ComputeMaterialGeometry(u,cfg);
        auto mat=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.2f+.6f*t,pose.h,&u);
        if(!UpdateLiquidOpticalMaps(u,pose,mat,bevel,disp)||disp<=0||!u.matCache.specularBmp||!u.matCache.dispMapBmp){++fail;break;}
    }
    test(!fail,"120 changing optical geometries preserve maps and displacement");
    u.activeBackdropKind=BackdropProviderKind::None;
    test(UpdateLiquidOpticalMaps(u,g,mp,bevel,disp)&&u.matCache.dispPixels.size()==fullCount,"other/native path restores configured full-resolution map");
    // A late frame must wait for a future refresh phase, not schedule a catch-up burst.
    for (DWORD hz : {60u,75u,120u,144u}) {
        const LONGLONG qpc=10000000, origin=10000000;
        const double period=10000000.0/double(hz);
        bool valid=true;
        for (int i=0;i<400;++i) {
            const LONGLONG now=origin+LONGLONG(std::llround(double(i)*period+0.83*period));
            const LONGLONG due=ClearGpuAnimationWait100ns(hz,qpc,origin,now);
            const double target=double(now-origin+due)/period;
            valid=valid&&due>=10000&&due<=period+10001&&std::abs(target-std::round(target))<0.00005;
        }
        test(valid,"Clear late-frame scheduler aligns to future refresh without catch-up");
    }
    return fail?1:0;
}
