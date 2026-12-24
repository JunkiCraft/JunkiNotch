#include "../junkinotch.wh.cpp"
#include <cstdio>
static int CompactWac237Fixture(){
    int failures=0,passes=0;
    auto check=[&](bool b,const char* text){printf("%s %s\n",b?"PASS":"FAIL",text);failures+=!b;passes+=b;};
    auto eq=[](float a,float b){return std::fabs(a-b)<.001f;};
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    ModSettings cfg;cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;cfg.theme=JunkiNotchTheme::LiquidGlass;
    cfg.clearGlassRealOptics=true;cfg.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;
    cfg.appearanceGlass=true;cfg.liveBackdrop=true;cfg.reducedMotionMode=ReducedMotionMode::Off;
    cfg.compactWidth=204;cfg.compactHeight=34;cfg.idleBehavior=IdleBehavior::Notch;
    cfg.companionEnabled=false;cfg.lyricsCompactEnabled=false;cfg.eyesEnabled=false;
    u.mode=JunkiNotchVisualMode::Compact;u.canvasDipW=604;u.canvasDipH=364;u.dpiScale=1.f;
    u.systemTransparencyEnabled=true;
    MediaState media{};
    struct Size {float w,h,r,a;};
    auto targets=[&](const ModSettings& c){Size s{};ComputeTargetGeometry(u,c,media,s.w,s.h,s.r,s.a);return s;};
    auto legacy=[&](){auto c=cfg;c.alternatePreset=AlternateMaterialPreset::Original;return targets(c);};
    auto same=[&](const Size& a,const Size& b){return eq(a.w,b.w)&&eq(a.h,b.h)&&eq(a.r,b.r)&&eq(a.a,b.a);};
    auto idle=[&](){u.compactPrimary=ActivityId::None;u.compactSecondary=ActivityId::None;media={};u.compactLyricsWidthCur=0;u.compactShapeWidth=0;u.mouseInside=false;u.prevCapsOn=false;u.focusActive=false;u.timerRunning=false;u.pomodoroMode=false;};
    auto playback=[&](){idle();u.compactPrimary=ActivityId::Media;media.active=true;media.playing=true;};
    for(const auto style:{JunkiNotchStyle::Pill,JunkiNotchStyle::Notch}){
        cfg.islandStyle=style;idle();cfg.eyesEnabled=false;
        check(IsWacExactCompactStyle(cfg),"exact Clear Wac compact policy enabled for this shape");
        auto s=targets(cfg);printf("COMPACT style=%s idle=%.1fx%.1f r=%.1f\n",style==JunkiNotchStyle::Pill?"floating":"classic",s.w,s.h,s.r);
        check(eq(s.h,26.f)&&eq(s.w,120.f)&&eq(s.a,0.f),"default idle clock surface uses 26 DIP without changing stock width");
        cfg.eyesEnabled=true;s=targets(cfg);
        check(eq(s.h,28.f)&&eq(s.w,150.f),"idle eyes use 28 DIP without changing stock width");
        cfg.eyesEnabled=false;playback();s=targets(cfg);
        check(eq(s.h,28.f),"single playing non-lyric media uses 28 DIP");
        media.playing=false;media.paused=true;s=targets(cfg);
        check(eq(s.h,28.f),"single paused non-lyric media retains 28 DIP");
        cfg.compactHeight=42;check(eq(targets(cfg).h,42.f),"explicit media compact height is preserved");
        idle();check(eq(targets(cfg).h,42.f),"explicit idle compact height is preserved");
        cfg.compactHeight=34;cfg.compactWidth=372;
        check(eq(targets(cfg).w,372.f),"explicit idle width remains intact");
        playback();check(eq(targets(cfg).w,372.f),"explicit media width remains intact");
        cfg.compactWidth=204;
        u.compactSecondary=ActivityId::Timer;
        check(same(targets(cfg),legacy()),"secondary slot retains prior multi-activity dimensions");
        playback();u.compactLyricsWidthCur=355;u.compactShapeWidth=370;cfg.lyricsCompactEnabled=true;
        check(same(targets(cfg),legacy()),"compact lyric lane preserves prior dimensions");
        cfg.lyricsCompactEnabled=false;idle();
        cfg.enableTimer=true;u.pomodoroMode=true;u.timerRunning=true;u.compactPrimary=ActivityId::Timer;
        check(same(targets(cfg),legacy()),"running Pomodoro clock retains prior dimensions");
        idle();cfg.enableCapsLockOsd=true;cfg.capsLockPersistentIndicator=true;u.prevCapsOn=true;
        check(same(targets(cfg),legacy()),"persistent badge retains prior dimensions");
        idle();cfg.idleBehavior=IdleBehavior::Autohide;
        s=targets(cfg);check(eq(s.h,6.f)&&eq(s.a,0.f),"autohide preserves 6 DIP lip");
        cfg.idleBehavior=IdleBehavior::Notch;playback();u.mouseInside=true;
        check(same(targets(cfg),legacy()),"peek retains prior geometry");
        idle();

        // Geometry helper uses actual compact target, not the user's raw config default.
        u.wacPillMotionActive=true;u.wacHeightApproachingFromAbove=true;u.wacCompactRestHeight=28.f;u.spW.Snap(190);u.spBotR.Snap(14);
        u.spH.x=21.f;u.spH.t=28.f;u.spH.v=-90.f;
        const float rawH=u.spH.x,rawV=u.spH.v;
        const float expected=WacSoftenUndershoot(rawH,28.f,3.f);
        check(eq(WacCompactDisplayHeight(u,cfg,rawH),expected)&&expected>25.f&&expected<28.f,
              "display compression uses actual compact target and bounded 3 DIP undershoot");
        auto g=ComputeMaterialGeometry(u,cfg);
        check(eq(g.h,expected)&&eq(u.spH.x,rawH)&&eq(u.spH.v,rawV),
              "production material geometry keeps same raw spring state and bounds visible compact undershoot");
        check(eq(g.bottom-g.topY,g.h),"material shape and hit geometry share compressed height");
        check(eq(WacCompactDisplayHeight(u,cfg,30.f),30.f),"opening overshoot above target remains uncompressed");
        u.spH.t=26.f;
        check(eq(WacCompactDisplayHeight(u,cfg,20.f),WacSoftenUndershoot(20.f,26.f,3.f)),
              "retargeting idle clock changes compact rest immediately rather than using stale default");
        u.wacHeightApproachingFromAbove=false;
        check(eq(WacCompactDisplayHeight(u,cfg,20.f),20.f),"upward retarget from a smaller surface is not jumped toward compact target");
        u.wacHeightApproachingFromAbove=true;
        u.spH.t=42.f;
        check(eq(WacCompactDisplayHeight(u,cfg,30.f),WacSoftenUndershoot(30.f,42.f,3.f)),
              "explicit custom compact target also bounds collapse undershoot");
        u.spH.t=6.f;
        check(eq(WacCompactDisplayHeight(u,cfg,6.f),6.f),"short autohide lip bypasses compact compression");

        // Expanding media retains cached measured compact rest, not config=34.
        u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;u.framePrimary=ActivityId::Media;
        u.wacCompactRestHeight=28.f;u.spH.x=22.f;u.spH.t=180.f;u.spH.v=35.f;
        check(eq(WacCompactDisplayHeight(u,cfg,22.f),WacSoftenUndershoot(22.f,28.f,3.f)),
              "expanding media uses cached actual compact rest for retarget continuity");
        check(eq(WacCompactDisplayHeight(u,cfg,60.f),60.f),"expanded height above rest remains untouched");
        u.mode=JunkiNotchVisualMode::Compact;u.framePrimary=ActivityId::None;
        u.wacPillMotionActive=false;u.wacHeightApproachingFromAbove=false;
    }
    idle();cfg.islandStyle=JunkiNotchStyle::Pill;cfg.clearGlassRealOptics=false;
    check(!IsWacExactCompactStyle(cfg)&&same(targets(cfg),legacy()),"non-exact capture-visible Clear retains prior compact size");
    cfg.clearGlassRealOptics=true;cfg.clearGlassRenderer=ClearGlassRenderer::CpuGdi;
    check(!IsWacExactCompactStyle(cfg)&&same(targets(cfg),legacy()),"CPU Clear retains prior compact size");
    cfg.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;cfg.alternatePreset=AlternateMaterialPreset::Frosted;
    check(!IsWacExactCompactStyle(cfg)&&same(targets(cfg),legacy()),"legacy themes are not resized by Wac compact policy");
    printf("COMPACT_WAC237_RESULT passes=%d failures=%d\n",passes,failures);
    return failures?1:0;
}
int main(){return CompactWac237Fixture();}
