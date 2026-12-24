#include "../junkinotch.wh.cpp"
#include <cstdio>
int main(){
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    auto owner=std::make_unique<JunkiNotchUiController>(); auto& u=*owner;
    u.studioSample=true;u.studioRasterScale=1;g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();
    JunkiNotchPreviewFrame in; auto& c=in.settings;
    c.enableMedia=c.enableTimer=c.enableFileShelf=c.dockEnabled=true;
    c.liveBackdrop=false;c.diagnosticBackdrop=true;c.reducedMotionMode=ReducedMotionMode::On;
    c.sizingMode=SizingMode::Auto;c.resolvedLang=UiLang::En;c.appearancePageIcons=true;
    g_settings=c;QueryPerformanceFrequency(&u.qpcFreq);
    if(!InitD2DResources(u)||!EnsureRenderSurface(u,c))return 2;
    auto& m=in.media; m.active=m.canToggle=m.canPrev=m.canNext=m.canSeek=m.hasTimeline=true;
    m.title=L"Studio Track";m.artist=L"Synthetic Artist";m.durationSec=180;m.trackGeneration=10;m.sourceEpoch=1;m.paused=true;
    g_mediaState=m;u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;u.mouseInside=true;
    u.spContentFade.Snap(1);u.spBodyY.Snap(0);u.spAlpha.Snap(1);
    int failures=0;
    auto test=[&](bool ok,const char* name){printf("%s %s\n",ok?"PASS":"FAIL",name);failures+=!ok;};
    auto pose=[&](){
        u.mediaPaneReveal.Snap(u.mediaInlineLyrics?1.f:0.f);
        float w,h,r,a;ComputeTargetGeometry(u,c,m,w,h,r,a);
        u.spW.Snap(w);u.spH.Snap(h);u.spBotR.Snap(r);u.spAlpha.Snap(a);
        RenderJunkiNotch(u,false,&in);GdiFlush();
    };
    auto hits=[&](HitId id,bool enabled=false){return std::count_if(u.pendingHits.begin(),u.pendingHits.end(),[&](const auto& hit){return hit.id==id&&(!enabled||hit.enabled);});};
    pose();test(hits(HitId::PanelPage)>0&&hits(HitId::MediaInlineLyrics,true)==1,"closed lyrics has dock arrows/dots and enabled toggle");
    HandleClickAction(u,{HitId::MediaInlineLyrics,0,{},true},0);
    pose();test(hits(HitId::PanelPage)==0&&hits(HitId::MediaInlineLyrics,true)==1,"open lyrics hides all dock targets and keeps toggle");
    u.panelHover=true;u.panelMenuPinned=true;u.panelMenuProgress=1;
    pose();test(hits(HitId::PanelPage)==0,"hover cannot show hidden dock");
    u.lastGeom=ComputeMaterialGeometry(u,c);u.inputFrame=1;u.frameScale=1;
    ConsumeDockWheel(u,c,u.lastGeom.cx,u.lastGeom.topY+70,HitId::JunkiNotchBody,-WHEEL_DELTA,false);
    test(u.panelPage==0,"wheel cannot leave the lyrics page");
    u.panelPage=u.previousPage=0;u.pageStart=0;u.pageSlide.Snap(0);
    HandleClickAction(u,{HitId::PanelPage,1,{},true},0);
    test(u.panelPage==0,"stale next-page action cannot leave lyrics");
    u.panelPage=u.previousPage=0;u.pageStart=0;u.pageSlide.Snap(0);u.mediaInlineLyrics=true;
    pose();const float activeWidth=u.spW.x;
    m={};g_mediaState=m;pose();
    test(u.spW.x>=activeWidth-1.f&&hits(HitId::MediaInlineLyrics,true)==1&&hits(HitId::PanelPage)==0,"no media keeps lyrics open, close control accessible");
    HandleClickAction(u,{HitId::MediaInlineLyrics,0,{},true},0);
    u.panelHover=false;u.panelMenuPinned=false;u.panelMenuProgress=0;
    pose();test(hits(HitId::PanelPage)>0&&hits(HitId::MediaInlineLyrics,true)==1,"closing lyrics restores navigation even without media");
    HandleClickAction(u,{HitId::PanelPage,1,{},true},0);
    test(u.panelPage==1,"ordinary dock navigation works after closing");
    // The newly enabled empty player lyrics action must animate like its active counterpart.
    u.panelPage=u.previousPage=0;u.pageStart=0;u.mode=JunkiNotchVisualMode::Expanded;
    u.expandedActivity=ActivityId::Media;u.mouseInside=true;u.hoveredId=HitId::MediaInlineLyrics;
    u.pressedId=HitId::None;u.musicControlMotion={};u.flow.suppressHits=false;
    g_settings=c;g_settings.weatherEnabled=g_settings.widgetsEnabled=false;
    StepAllAnimations(u);
    test(u.musicControlMotion.scale(HitId::MediaInlineLyrics,true)>1.f,
        "empty player enabled lyrics hover uses the same motion as active music");
    test(u.musicControlMotion.scale(HitId::MediaNext,true)==1.f,
        "empty player disabled transport remains neutral");
    u.pressedId=HitId::MediaInlineLyrics;
    StepAllAnimations(u);
    test(u.musicControlMotion.scale(HitId::MediaInlineLyrics,true)<1.f,
        "empty player lyrics press compresses the enabled glyph");
    u.pressedId=HitId::None;u.hoveredId=HitId::MediaNext;
    StepAllAnimations(u);
    test(u.musicControlMotion.scale(HitId::MediaNext,true)==1.f&&
         u.musicControlMotion.scale(HitId::MediaInlineLyrics,true)==1.f,
        "disabled next cannot animate and previous hover resets");
    return failures?1:0;
}
