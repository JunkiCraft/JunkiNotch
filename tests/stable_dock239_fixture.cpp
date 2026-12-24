#include "../junkinotch.wh.cpp"
#include <cstdio>
static int StableDock239Fixture(){
    int failures=0,passes=0;
    auto check=[&](bool b,const char* text){printf("%s %s\n",b?"PASS":"FAIL",text);failures+=!b;passes+=b;};
    auto eq=[](float a,float b){return std::fabs(a-b)<.002f;};
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    ModSettings cfg;cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;cfg.theme=JunkiNotchTheme::LiquidGlass;
    cfg.clearGlassRealOptics=true;cfg.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;
    cfg.appearanceGlass=true;cfg.liveBackdrop=true;cfg.reducedMotionMode=ReducedMotionMode::Off;
    cfg.compactWidth=204;cfg.compactHeight=34;cfg.dockEnabled=true;cfg.appearancePageIcons=true;
    u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;u.framePrimary=ActivityId::Media;
    u.canvasDipW=604;u.canvasDipH=364;u.dpiScale=1.f;u.monRect={0,0,1920,1080};u.systemTransparencyEnabled=true;
    MediaState media{};
    struct Pose{float w,h,r,a;};
    auto target=[&](const ModSettings& s,float reveal){u.panelMenuProgress=reveal;Pose p{};ComputeTargetGeometry(u,s,media,p.w,p.h,p.r,p.a);return p;};
    auto same=[&](const Pose& a,const Pose& b){return eq(a.w,b.w)&&eq(a.h,b.h)&&eq(a.r,b.r)&&eq(a.a,b.a);};
    for(auto style:{JunkiNotchStyle::Pill,JunkiNotchStyle::Notch}){
        cfg.islandStyle=style;
        auto legacy=cfg;legacy.alternatePreset=AlternateMaterialPreset::Original;
        auto disabled=cfg;disabled.dockEnabled=false;
        for(bool active:{false,true})for(int page:{0,2}){
            media.active=active;media.playing=active;u.panelPage=page;u.mediaShowLyrics=false;u.mediaInlineLyrics=false;u.mediaPaneReveal.Snap(0.f);
            check(UsesStableWacMediaDock(u,cfg),"exact Wac expanded media with navigation available reserves fixed dock lane");
            const auto closed=target(cfg,0.f),half=target(cfg,.5f),opened=target(cfg,1.f);
            const auto bare=target(disabled,0.f),legacyClosed=target(legacy,0.f),legacyOpen=target(legacy,1.f);
            printf("STABLE_DOCK shape=%s media=%d page=%d closed=%.1f half=%.1f open=%.1f bare=%.1f legacy=%.1f->%.1f\n",style==JunkiNotchStyle::Pill?"floating":"classic",active,page,closed.h,half.h,opened.h,bare.h,legacyClosed.h,legacyOpen.h);
            check(same(closed,half)&&same(half,opened),"production target geometry does not change with dock reveal (reproduces former 172->202 zoom)");
            check(eq(opened.h,bare.h+30.f),"fixed dock lane adds exactly 30 DIP over original undocked media body");
            check(eq(MediaDockVisibleReserve(bare.h,opened.h,true),0.f)&&eq(MediaDockVisibleReserve(opened.h,opened.h,true),30.f),"content reservation enters only as stable lane becomes visible");
            check(eq(MediaDockVisibleReserve(opened.h-15.f,opened.h,true),15.f)&&eq(MediaDockVisibleReserve(opened.h+6.f,opened.h,true),30.f),"visible reserve is clamped throughout expansion and bounce");
            check(eq(legacyOpen.h,legacyClosed.h+30.f),"legacy theme still expands with dock reveal rather than changing unrelated geometry");
            bool stable=true,steady=true;const float base=opened.h-30.f;
            for(int i=0;i<=60;++i){
                const float p=i<=30?float(i)/30.f:float(60-i)/30.f;
                const auto pose=target(cfg,p);const float reserve=MediaDockHeightReserve(u,cfg);
                stable &= same(pose,opened)&&eq(reserve,30.f)&&eq(pose.h-reserve,base);
                steady &= eq(MediaDockCenterY(pose.h,p,true),opened.h-15.f);
            }
            check(stable,"61 reveal/reversal poses share same dimensions and invariant hover base");
            check(steady,"dock controls stay centered in fixed reserved lane; only opacity/local reveal changes");
            bool hover=false,stableHover=true;
            for(int i=0;i<120;++i){
                const auto pose=target(cfg,float(i%31)/30.f);
                hover=InStableMediaDockHoverBand(0.f,base-23.f,pose.h-MediaDockHeightReserve(u,cfg),pose.h,hover);
                stableHover &= hover;
            }
            check(stableHover,"stationary cursor 23 DIP above invariant base cannot toggle dock through retargeting");
        }
        media.active=true;media.playing=true;u.panelPage=0;
        u.mediaShowLyrics=true;
        check(!UsesStableWacMediaDock(u,cfg)&&same(target(cfg,0.f),target(cfg,1.f))&&eq(MediaDockHeightReserve(u,cfg),0.f),"full lyrics lock removes navigation and its reserved lane");
        u.mediaShowLyrics=false;u.mediaInlineLyrics=true;u.mediaPaneReveal.Snap(1.f);
        check(!UsesStableWacMediaDock(u,cfg)&&same(target(cfg,0.f),target(cfg,1.f))&&eq(MediaDockHeightReserve(u,cfg),0.f),"inline lyric navigation lock also removes reserved lane");
        u.mediaInlineLyrics=false;u.mediaPaneReveal.Snap(0.f);
        check(!UsesStableWacMediaDock(u,disabled)&&same(target(disabled,0.f),target(disabled,1.f))&&eq(MediaDockHeightReserve(u,disabled),0.f),"dock disabled leaves prior body dimensions");
        check(!UsesStableWacMediaDock(u,legacy)&&eq(MediaDockCenterY(202.f,0.f,false),195.f)&&eq(MediaDockCenterY(202.f,1.f,false),180.f),"legacy icon center follows original reveal motion");
        cfg.appearancePageIcons=false;check(!UsesStableWacMediaDock(u,cfg),"invisible page icons do not opt into fixed dock reservation");cfg.appearancePageIcons=true;
        cfg.reducedMotionMode=ReducedMotionMode::On;check(!UsesStableWacMediaDock(u,cfg),"reduced motion preserves accessibility behavior");cfg.reducedMotionMode=ReducedMotionMode::Off;
        cfg.compactHeight=42;check(!UsesStableWacMediaDock(u,cfg),"custom compact height is outside stock dock geometry policy");cfg.compactHeight=34;
        cfg.compactWidth=320;check(!UsesStableWacMediaDock(u,cfg),"custom compact width is outside stock dock geometry policy");cfg.compactWidth=204;
        u.textScaleFactor=1.25f;check(!UsesStableWacMediaDock(u,cfg),"large text scale stays on legacy accessible layout");u.textScaleFactor=1.f;
        u.monRect={0,0,800,360};check(!UsesStableWacMediaDock(u,cfg),"small monitor keeps dynamic dock to avoid reserved-area clipping");u.monRect={0,0,1920,1080};
        u.highContrastActive=true;check(!UsesStableWacMediaDock(u,cfg),"high contrast retains accessible legacy path");u.highContrastActive=false;
        cfg.clearGlassRealOptics=false;check(!UsesStableWacMediaDock(u,cfg),"capture-visible Clear remains legacy dock behavior");cfg.clearGlassRealOptics=true;
        cfg.clearGlassRenderer=ClearGlassRenderer::CpuGdi;check(!UsesStableWacMediaDock(u,cfg),"CPU Clear remains legacy dock behavior");cfg.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;
    }
    printf("STABLE_DOCK239_RESULT passes=%d failures=%d\n",passes,failures);
    return failures?1:0;
}
int main(){return StableDock239Fixture();}
