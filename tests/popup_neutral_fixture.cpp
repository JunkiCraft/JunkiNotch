#include "../junkinotch.wh.cpp"
#include <cstdio>
static int PopupNeutralFixture(){
    unsigned pass=0,fail=0;
    auto check=[&](bool b,const char* what){printf("%s %s\n",b?"PASS":"FAIL",what);pass+=b;fail+=!b;return b;};
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    u.studioSample=true;u.studioRasterScale=1;u.systemTransparencyEnabled=true;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();QueryPerformanceFrequency(&u.qpcFreq);
    ModSettings cfg;cfg.appearanceGlass=true;cfg.theme=JunkiNotchTheme::LiquidGlass;
    cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;cfg.clearGlassRealOptics=true;cfg.liveBackdrop=true;
    cfg.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;cfg.islandStyle=JunkiNotchStyle::Pill;
    cfg.clearGlassTint=15;cfg.clearGlassSpecular=0;cfg.clearGlassRefraction=0;cfg.clearGlassMagnify=100;
    cfg.companionEnabled=false;cfg.islandOpacity=100;
    u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;
    if(!check(InitD2DResources(u)&&EnsureRenderSurface(u,cfg),"offscreen owned GDI fixture initialized"))return 1;
    u.spW.Snap(396);u.spH.Snap(172);u.spBotR.Snap(24);u.spAlpha.Snap(1);
    const auto g=ComputeMaterialGeometry(u,cfg);
    const auto canvas=D2D1::RectF(0,0,float(u.canvasDipW),float(u.canvasDipH));
    const int w=u.canvasPxW,h=u.canvasPxH;
    std::vector<uint32_t> forbidden(size_t(w)*h,0xffff00ffu); // synthetic stale-source sentinel
    const auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
    ComPtr<ID2D1Bitmap> stale;
    if(!check(SUCCEEDED(u.rt->CreateBitmap(D2D1::SizeU(w,h),forbidden.data(),w*4,props,stale.Put())),"owned stale sentinel bitmap created"))return 1;
    auto neutralPolicy=[](const CapturePolicyDecision& dec){
        return dec.provider==BackdropProviderKind::None&&!dec.allowDxgiCapture&&!dec.allowHostComposition&&!dec.allowWindowCapture&&
               !dec.useWallpaperBackdrop&&dec.desiredAffinity==WDA_NONE;
    };
    auto material=[&](bool light){
        cfg.themeAppearance=light?ThemeAppearance::Light:ThemeAppearance::Dark;
        return ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,light,light?.75f:.25f,g.h,&u);
    };
    auto sample=[&](const MaterialParameters& mp,BackdropProviderKind provider,ID2D1Bitmap* src,bool direct){
        u.activeBackdropKind=provider;
        auto* shape=GetCachedBodyGeometry(u,g);
        if(!shape||!u.matCache.clipLayer)return std::pair<bool,uint32_t>{false,0};
        u.rt->BeginDraw();u.rt->SetTransform(D2D1::Matrix3x2F::Scale(g.dpiScale,g.dpiScale));u.rt->Clear(D2D1::ColorF(0,0,0,0));
        auto lp=D2D1::LayerParameters(D2D1::InfiniteRect(),shape,D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                                 D2D1::Matrix3x2F::Identity(),1.f,nullptr,D2D1_LAYER_OPTIONS_NONE);
        u.rt->PushLayer(&lp,u.matCache.clipLayer.Get());
        if(direct)FillVerticalGlassVeil(u.rt.Get(),u.matCache,g,mp,canvas,1.f,1.f,true);
        else RenderLiquidGlassSurface(u,cfg,g,mp,src,0x1234,canvas);
        u.rt->PopLayer();
        if(FAILED(u.rt->EndDraw()))return std::pair<bool,uint32_t>{false,0};
        GdiFlush();int x=int(g.cx*g.dpiScale),y=int((g.topY+g.h*.5f)*g.dpiScale);
        return std::pair<bool,uint32_t>{true,static_cast<uint32_t*>(u.dibBits)[size_t(y)*w+x]};
    };
    for(bool light:{false,true}){
        auto mp=material(light);auto normal=ResolveCapturePolicyDecision(u,cfg,mp,false);
        check(normal.allowDxgiCapture&&normal.provider==BackdropProviderKind::DesktopDuplication&&normal.desiredAffinity==WDA_EXCLUDEFROMCAPTURE,
              light?"healthy Light real-opt-in selects only DDA":"healthy Dark real-opt-in selects only DDA");
        const auto noFrame=sample(mp,BackdropProviderKind::DesktopDuplication,nullptr,true);
        u.clearDxgiRetryAt=GetTickCount64()+15000;
        auto fallback=ResolveCapturePolicyDecision(u,cfg,mp,false);
        check(neutralPolicy(fallback),light?"Light cooldown no alternate backdrop":"Dark cooldown no alternate backdrop");
        auto cooling=sample(mp,fallback.provider,nullptr,false);
        auto ignored=sample(mp,fallback.provider,stale.Get(),false);
        printf("POPUP_NEUTRAL %s selected=%08X cooldown=%08X staleSentinel=%08X provider=%d retryRemaining=%llu\n",
            light?"light":"dark",noFrame.second,cooling.second,ignored.second,int(fallback.provider),
            static_cast<unsigned long long>(u.clearDxgiRetryAt-GetTickCount64()));
        check(noFrame.first&&cooling.first&&noFrame.second==cooling.second,
              light?"Light cooldown same exact selected transparent tint":"Dark cooldown same exact selected transparent tint");
        check(ignored.first&&ignored.second==noFrame.second,
              light?"Light cooldown ignores stale source":"Dark cooldown ignores stale source");
        u.hostComp.unavailable=true;u.hostComp.glassRequested=true;u.hostComp.retryGlassAt=GetTickCount64()+10000;
        check(neutralPolicy(ResolveCapturePolicyDecision(u,cfg,mp,false)),"native-host failure cannot restore wallpaper during real cooldown");
        u.hostComp.unavailable=false;u.clearDxgiRetryAt=0;
    }
    const auto mp=material(false);
    u.clearDxgiRetryAt=GetTickCount64()+15000;
    cfg.clearGlassRenderer=ClearGlassRenderer::CpuGdi;check(neutralPolicy(ResolveCapturePolicyDecision(u,cfg,mp,false)),"real CPU opt-in cooldown shares same neutral safe policy");
    u.clearDxgiRetryAt=0;
    check(ResolveCapturePolicyDecision(u,cfg,mp,false).allowDxgiCapture,"healthy real CPU path still permits established DDA");
    cfg.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;u.clearDxgiRetryAt=GetTickCount64()+15000;
    cfg.clearGlassRealOptics=false;
    auto stream=ResolveCapturePolicyDecision(u,cfg,mp,false);
    check(neutralPolicy(stream)&&stream.clearCaptureFreeSurface,"default Clear keeps capture-free tint and capturable WDA_NONE instead of acrylic");
    const auto streamTint=sample(mp,stream.provider,nullptr,false);
    const auto directTint=sample(mp,BackdropProviderKind::DesktopDuplication,nullptr,true);
    const auto staleStream=sample(mp,stream.provider,stale.Get(),false);
    check(streamTint.first&&directTint.first&&streamTint.second==directTint.second,"capture-visible Clear uses same selected transparent tint");
    check(staleStream.first&&staleStream.second==directTint.second,"capture-visible Clear ignores stale source");
    cfg.clearGlassSpecular=70;
    auto streamMaterial=material(false);
    const auto rimCenter=sample(streamMaterial,stream.provider,nullptr,false);
    const auto* frame=static_cast<const uint32_t*>(u.dibBits);
    const int cx=int(g.cx*g.dpiScale),middle=int((g.topY+g.h*.5f)*g.dpiScale);
    const int top=int(g.topY*g.dpiScale)+2,bottom=int(g.bottom*g.dpiScale)-3,left=int(g.left*g.dpiScale)+2;
    const unsigned topAlpha=frame[size_t(top)*w+cx]>>24,bottomAlpha=frame[size_t(bottom)*w+cx]>>24,
        sideAlpha=frame[size_t(middle)*w+left]>>24,centerAlpha=rimCenter.second>>24;
    printf("STREAM_RIM top=%u bottom=%u side=%u center=%u outside=%u\n",topAlpha,bottomAlpha,sideAlpha,centerAlpha,frame[size_t(h-1)*w]>>24);
    check(rimCenter.first&&centerAlpha==(directTint.second>>24)&&topAlpha>bottomAlpha&&bottomAlpha>sideAlpha&&sideAlpha==centerAlpha,
          "capture-free Clear keeps directional bright top/secondary bottom and clear sides");
    check((frame[size_t(h-1)*w]>>24)==0&&centerAlpha<255,"capture-visible stays transparent outside body and nonopaque inside");
    check(!u.matCache.dispMapBmp&&u.matCache.dispPixels.empty()&&u.matCache.specularBmp,"capture-free directional rim creates no displacement map");
    // The legacy CPU advanced optical map must rebuild after spec-only mode,
    // then visible mode must not sample even a retained synthetic base.
    cfg.clearGlassRealOptics=true;
    auto advancedSample=sample(streamMaterial,BackdropProviderKind::DesktopDuplication,stale.Get(),false);
    check(advancedSample.first&&(advancedSample.second>>24)>=250&&u.matCache.dispMapBmp&&!u.matCache.dispPixels.empty(),
          "explicit advanced synthetic optics rebuilds full displacement map after spec-only pass");
    cfg.clearGlassRealOptics=false;
    auto backVisible=sample(streamMaterial,BackdropProviderKind::None,stale.Get(),false);
    check(backVisible.first&&(backVisible.second>>24)==centerAlpha,"returning to visible Clear ignores previous synthetic optical source");
    cfg.clearGlassSpecular=0;
    auto native=ResolveCapturePolicyDecision(u,cfg,mp,false);
    check(neutralPolicy(native)&&native.clearCaptureFreeSurface,"non-opt-in Clear never selects native blur");
    cfg.clearGlassRealOptics=true;cfg.liveBackdrop=false;
    auto wall=ResolveCapturePolicyDecision(u,cfg,mp,false);
    check(neutralPolicy(wall)&&wall.clearCaptureFreeSurface,"explicit live-backdrop OFF keeps capture-visible Clear, no wallpaper");
    cfg.liveBackdrop=true;
    u.workstationLocked=true;check(neutralPolicy(ResolveCapturePolicyDecision(u,cfg,mp,false)),"locked real opt-in cannot select alternate provider");u.workstationLocked=false;
    u.hiddenByFullscreen=true;check(neutralPolicy(ResolveCapturePolicyDecision(u,cfg,mp,false)),"fullscreen real opt-in cannot select alternate provider");u.hiddenByFullscreen=false;
    u.screenshotHiding=true;check(neutralPolicy(ResolveCapturePolicyDecision(u,cfg,mp,false)),"screenshot-suppressed real opt-in cannot select alternate provider");u.screenshotHiding=false;
    // No actual Desktop Duplication worker: a synthetic pending message exercises purge and same-frame transition.
    u.activeBackdropKind=BackdropProviderKind::DesktopDuplication;u.backdrop.worker=std::make_shared<ClearDxgiWorker>(nullptr,nullptr,17,nullptr);
    u.backdrop.hasFrame=true;u.backdrop.snapBmp=stale;
    const auto oldWorker=u.backdrop.worker;ClearDxgiPacket packet;packet.generation=17;packet.maskEpoch=1;packet.pixels.assign(16,0x7f);
    oldWorker->mailbox.publish(std::move(packet));
    auto cooldown=ResolveCapturePolicyDecision(u,cfg,mp,false);
    ApplyCapturePolicy(u,cooldown);
    ClearDxgiPacket result;
    check(!u.backdrop.worker&&!u.backdrop.hasFrame&&!u.backdrop.snapBmp&&oldWorker->cancelled.load()&&!oldWorker->mailbox.take(result),
          "cooldown purges prior synthetic capture and stops mailbox");
    check(u.activeBackdropKind==BackdropProviderKind::None,"cooldown active provider is None after purge");
    u.clearDxgiRetryAt=GetTickCount64()-1;
    const auto retry=ResolveCapturePolicyDecision(u,cfg,mp,false);
    check(retry.allowDxgiCapture&&retry.provider==BackdropProviderKind::DesktopDuplication&&retry.desiredAffinity==WDA_EXCLUDEFROMCAPTURE,
          "elapsed original retry deadline restores DDA policy only");
    printf("POPUP_NEUTRAL_RESULT pass=%u fail=%u\n",pass,fail);
    return fail?1:0;
}
int main(){return PopupNeutralFixture();}
