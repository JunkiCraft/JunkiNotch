#include "../junkinotch.wh.cpp"
#include <cstdio>
int main() {
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    auto owner=std::make_unique<JunkiNotchUiController>();
    auto& u=*owner; u.studioSample=true; u.studioRasterScale=1;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();
    ModSettings c; c.appearanceGlass=true; c.theme=JunkiNotchTheme::LiquidGlass;
    c.liveBackdrop=true; c.diagnosticBackdrop=false; c.topOffset=0;
    c.themeAppearance=ThemeAppearance::Dark;
    g_settings=c; QueryPerformanceFrequency(&u.qpcFreq);
    if(!InitD2DResources(u)||!EnsureRenderSurface(u,c))return 2;
    u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;
    u.spW.Snap(430);u.spH.Snap(180);u.spBotR.Snap(24);u.spAlpha.Snap(1);
    const auto g=ComputeMaterialGeometry(u,c);
    const auto rc=D2D1::RectF(0,0,float(u.canvasDipW),float(u.canvasDipH));
    int failures=0;
    auto sample=[&](const MaterialParameters& mp,bool fallback){
        u.rt->BeginDraw();u.rt->SetTransform(D2D1::Matrix3x2F::Identity());u.rt->Clear(D2D1::ColorF(0,0,0,0));
        if(fallback)RenderLiquidGlassSurface(u,c,g,mp,nullptr,0,rc);
        else FillVerticalGlassVeil(u.rt.Get(),u.matCache,g,mp,rc,1.f,1.f,true);
        if(FAILED(u.rt->EndDraw()))return -1;
        GdiFlush();auto* px=static_cast<const uint32_t*>(u.dibBits);
        int x=int(g.cx),y=int(g.topY+.85f*g.h);
        return int(px[y*u.canvasPxW+x]>>24);
    };
    for(int tint:{20,40,100}){
        c.appearanceTint=tint;
        auto mp=ResolveMaterialParameters(c.theme,c,true,false,.45f,g.h,&u);
        int expected=sample(mp,false),actual=sample(mp,true);
        bool ok=expected>=0&&actual>=0&&std::abs(expected-actual)<16;
        printf("%s no backdrop retains glass tint %d alpha %d vs %d\n",ok?"PASS":"FAIL",tint,actual,expected);
        failures+=!ok;
    }
    auto mp=ResolveMaterialParameters(c.theme,c,false,false,.45f,g.h,&u);
    auto alpha=sample(mp,true);bool off=alpha>=252;
    printf("%s transparency disabled remains opaque: %d\n",off?"PASS":"FAIL",alpha);failures+=!off;
    auto test=[&](bool ok,const char* desc){printf("%s %s\n",ok?"PASS":"FAIL",desc);failures+=!ok;};
    c.appearanceTint=20;
    mp=ResolveMaterialParameters(c.theme,c,true,false,.45f,g.h,&u);
    u.hostComp.unavailable=true;u.hostComp.glassRequested=true;
    const auto now=GetTickCount64();
    u.hostComp.retryGlassAt=now+10000;
    auto dec=ResolveCapturePolicyDecision(u,c,mp,false);
    test(dec.allowWindowCapture&&!dec.allowHostComposition&&!dec.allowDxgiCapture,"host failure keeps fallback during cooldown");
    test(!GlassHostRetryDue(u.hostComp,now)&&GlassHostRetryDue(u.hostComp,now+10000),"retry deadline checked exactly");
    u.hostComp.retryGlassAt=now;
    dec=ResolveCapturePolicyDecision(u,c,mp,false);
    test(dec.allowHostComposition&&!dec.allowDxgiCapture&&!dec.allowWindowCapture,"retry returns to native composition");
    c.liveBackdrop=false;dec=ResolveCapturePolicyDecision(u,c,mp,false);
    test(dec.useWallpaperBackdrop&&!dec.allowHostComposition&&!dec.allowWindowCapture,"disabled live backdrop stays disabled");
    c.liveBackdrop=true;u.workstationLocked=true;dec=ResolveCapturePolicyDecision(u,c,mp,false);
    test(!dec.allowHostComposition&&!dec.allowWindowCapture&&!dec.allowDxgiCapture,"locked session never starts capture");
    u.workstationLocked=false;mp.transparencyEnabled=false;dec=ResolveCapturePolicyDecision(u,c,mp,false);
    test(!dec.allowHostComposition&&!dec.allowWindowCapture&&!dec.allowDxgiCapture,"transparency off does not retry");
    return failures?1:0;
}
