#include "../junkinotch.wh.cpp"
#include <cstdio>

int main(){
    int failures=0;
    auto check=[&](bool b,const char* label){printf("%s %s\n",b?"PASS":"FAIL",label);failures+=!b;};
    const float f=std::sqrt(290.f*1.05f);
    auto sourceStep=[](Spring& s,float dt,float frequency){
        // Independent transcription of Wac physics.rs critical (zero bounce) branch.
        const float displacement=s.x-s.t,decay=std::exp(-frequency*dt),velocity=s.v;
        if(std::abs(displacement)>=.001f||std::abs(velocity)>=.001f*frequency){
            s.x=s.t+decay*(displacement+(velocity+frequency*displacement)*dt);
            s.v=decay*(velocity-(frequency*velocity+frequency*frequency*displacement)*dt);
        }
        if(std::abs(s.x-s.t)<.001f&&std::abs(s.v)<.001f*frequency)s.Snap(s.t);
    };
    check(std::abs(WacMorphFrequency(0)-f)<.00001f,"Wac morph stiffness is exactly 290*1.05");
    check(std::abs(WacMorphFrequency(1)-f*1.32f)<.00001f,"fast setting scales morph frequency without introducing bounce");
    check(std::abs(WacMorphFrequency(2)-f)<.00001f,"bouncy setting retains zero-bounce Wac content morph");

    bool analytic=true,monotone=true,settled=true,reversal=true;
    for(int hz:{60,120,144}){
        const float dt=1.f/hz;
        Spring actual,reference;actual.Snap(0);actual.t=1;reference=actual;
        float prev=actual.x;unsigned frames=0;
        for(unsigned i=0;i<unsigned(hz*3);++i){
            AdvanceWacContentMorph(actual,dt,0);sourceStep(reference,dt,f);
            analytic&=std::abs(actual.x-reference.x)<.00003f&&std::abs(actual.v-reference.v)<.0003f;
            monotone&=actual.x>=prev-.000001f&&actual.x<=1.f;
            prev=actual.x;frames=i+1;
            if(!WacContentMorphMoving(actual,0))break;
        }
        settled&=actual.x==1.f&&actual.v==0.f&&actual.t==1.f;
        printf("WAC_MORPH_OPEN hz=%d settleMs=%.3f x=%.6f v=%.6f\n",hz,1000.0*frames/hz,actual.x,actual.v);
        actual.Snap(0);actual.t=1;reference=actual;
        // Reverse while opening; do not zero momentum; later reverse again mid-close.
        for(unsigned i=0;i<unsigned(hz*2);++i){
            if(i==unsigned(hz/12)||i==unsigned(hz/4)){
                const float target=actual.t>.5f?0.f:1.f;
                const float oldX=actual.x,oldV=actual.v;
                actual.t=reference.t=target;
                reversal&=actual.x==oldX&&actual.v==oldV;
            }
            AdvanceWacContentMorph(actual,dt,0);sourceStep(reference,dt,f);
            reversal&=std::abs(actual.x-reference.x)<.00003f&&std::abs(actual.v-reference.v)<.0003f;
        }
        reversal&=actual.x==1.f&&actual.v==0.f;
    }
    check(analytic&&monotone&&settled,"critical morph matches Wac analytic source at 60/120/144 Hz, settles with no overshoot");
    check(reversal,"open-close-open reversal retains velocity and matches analytic source");
    Spring tail;tail.t=1.f;tail.x=.9995f;tail.v=.0005f;
    check(!WacContentMorphMoving(tail,0),"small position and velocity errors fall below .001 tolerance");
    AdvanceWacContentMorph(tail,1.f/144.f,0);
    check(tail.x==1.f&&tail.v==0.f,"inactive morph snaps exactly at endpoint");
    tail.x=.9995f;tail.v=f*.0011f;
    check(WacContentMorphMoving(tail,0),"velocity above .001*frequency keeps morph active");
    tail.x=.9989f;tail.v=0;
    check(WacContentMorphMoving(tail,0),"position error above .001 keeps morph active");

    auto smooth=[](float lo,float hi,float x){const float t=std::clamp((x-lo)/(hi-lo),0.f,1.f);return t*t*(3.f-2.f*t);};
    auto nearEqual=[](float a,float b){return std::abs(a-b)<.000005f;};
    bool referencePose=true,readyBoundary=true,bounds=true;
    for(int mode=0;mode<3;++mode)for(int m=-5;m<=105;++m)for(int h=24;h<=160;h+=4){
        const bool widget=mode==0,media=mode==1;
        const float t=std::clamp(m*.01f,0.f,1.f);
        const float panel=widget?smooth(118,140,float(h))*smooth(.50f,.90f,t):
            media?smooth(121,141,float(h))*smooth(.54f,.92f,t):smooth(48,64,float(h))*smooth(.42f,.90f,t);
        const float compact=widget?1.f-smooth(.05f,.30f,t):(1.f-panel)*(1.f-smooth(.38f,.82f,t));
        const float widgetAlpha=(1.f-panel)*(1.f-smooth(.06f,.38f,t));
        const auto p=WacContentPoseFor(float(m)*.01f,float(h),widget,media);
        referencePose&=nearEqual(p.panel,panel)&&nearEqual(p.compact,compact)&&nearEqual(p.widget,widgetAlpha);
        readyBoundary&=p.interactionsReady==(p.panel>=.65f)&&p.interactionsReady==(panel>=.65f);
        bounds&=p.panel>=0&&p.panel<=1&&p.compact>=0&&p.compact<=1&&p.widget>=0&&p.widget<=1;
    }
    check(referencePose&&bounds,"Wac widget/media/default panel and compact opacity gates match exact reference over 11,655 samples");
    check(readyBoundary,"interactions use exact panel opacity >= .65 threshold");
    auto midWidget=WacContentPoseFor(.70f,129.f,true,false);
    auto midMedia=WacContentPoseFor(.73f,131.f,false,true);
    auto midDefault=WacContentPoseFor(.66f,56.f,false,false);
    check(nearEqual(midWidget.panel,.25f)&&nearEqual(midMedia.panel,.25f)&&nearEqual(midDefault.panel,.25f),
          "combined height and morph gates multiply once: midpoint midpoint yields .25");
    check(WacContentPoseFor(1.f,117.9f,true,false).panel==0.f&&WacContentPoseFor(1.f,120.9f,false,true).panel==0.f&&
          WacContentPoseFor(1.f,47.9f,false,false).panel==0.f,
          "panel never appears before required shape height despite completed morph");
    check(WacContentPoseFor(.49f,180.f,true,false).panel==0.f&&WacContentPoseFor(.53f,180.f,false,true).panel==0.f&&
          WacContentPoseFor(.41f,180.f,false,false).panel==0.f,
          "panel never appears before required morph phase despite expanded geometry");
    check(!WacContentPoseFor(.74f,141.f,false,true).interactionsReady&&WacContentPoseFor(.80f,141.f,false,true).interactionsReady,
          "media panel controls become interaction-ready only after opacity crosses .65");
    check(WacContentPoseFor(0.f,34.f,false,true).compact==1.f&&WacContentPoseFor(0.f,34.f,false,true).widget==1.f&&
          WacContentPoseFor(1.f,180.f,false,true).compact==0.f&&WacContentPoseFor(1.f,180.f,false,true).widget==0.f,
          "compact and widget opacity endpoints are fully visible and fully hidden");
    check(nearEqual(WacContentPoseFor(.175f,180.f,true,false).compact,.5f),
          "expanded widget compact content fades on exact .05-.30 phase");

    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    ModSettings cfg;cfg.islandStyle=JunkiNotchStyle::Pill;cfg.appearanceGlass=true;
    cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;cfg.reducedMotionMode=ReducedMotionMode::Off;
    u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;
    u.wacPillMotionActive=true;
    check(WantsWacContentMorph(u,cfg),"Clear floating Pill uses Wac content morph when eligible");
    cfg.islandStyle=JunkiNotchStyle::Notch;
    check(!WantsWacContentMorph(u,cfg),"other notch path does not inherit Wac content opacity");
    cfg.islandStyle=JunkiNotchStyle::Pill;
    cfg.alternatePreset=AlternateMaterialPreset::Original;
    check(!WantsWacContentMorph(u,cfg),"original material retains old content transition");
    cfg.alternatePreset=AlternateMaterialPreset::Frosted;
    check(!WantsWacContentMorph(u,cfg),"Frosted retains old content transition");
    cfg.alternatePreset=AlternateMaterialPreset::Matte;
    check(!WantsWacContentMorph(u,cfg),"Matte retains old content transition");
    cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;
    u.hasQuickTheme=true;check(!WantsWacContentMorph(u,cfg),"quick theme override retains old content transition");u.hasQuickTheme=false;
    u.studioSample=true;check(!WantsWacContentMorph(u,cfg),"studio rendering retains old content transition");u.studioSample=false;
    u.highContrastActive=true;check(!WantsWacContentMorph(u,cfg),"high contrast retains old content transition");u.highContrastActive=false;
    cfg.reducedMotionMode=ReducedMotionMode::On;check(!WantsWacContentMorph(u,cfg),"reduced motion retains accessibility transition");cfg.reducedMotionMode=ReducedMotionMode::Off;
    u.mediaShowLyrics=true;check(!WantsWacContentMorph(u,cfg),"lyrics expanded path retains tuned transition");u.mediaShowLyrics=false;
    u.pageStart=1;check(!WantsWacContentMorph(u,cfg),"page transition retains tuned content path");u.pageStart=0;
    u.flow.transitioning=true;check(!WantsWacContentMorph(u,cfg),"flow transition retains old specialized content path");u.flow.transitioning=false;
    u.flow.quickOpen=true;check(!WantsWacContentMorph(u,cfg),"quick overlay retains specialized content path");u.flow.quickOpen=false;
    u.wacPillMotionActive=false;check(!WantsWacContentMorph(u,cfg),"inactive Wac Pill motion does not select Wac content");u.wacPillMotionActive=true;

    // Actual dispatcher, not a duplicate rendering branch.
    u.spW.Snap(190);u.spH.Snap(32);u.spBotR.Snap(16);u.spW.t=430;u.spH.t=180;u.spBotR.t=24;
    u.spAlpha.Snap(0);u.spAlpha.t=1;Spring expected=u.spAlpha;AdvanceWacContentMorph(expected,1.f/144.f,0);
    AdvanceJunkiNotchShape(u,cfg,1.f/144.f,true,true);
    check(nearEqual(u.spAlpha.x,expected.x)&&nearEqual(u.spAlpha.v,expected.v),"actual Wac shape dispatcher uses critical content morph");
    cfg.alternatePreset=AlternateMaterialPreset::Original;
    u.spW.Snap(190);u.spH.Snap(32);u.spW.t=430;u.spH.t=180;u.spAlpha.Snap(0);u.spAlpha.t=1;
    expected=u.spAlpha;StepSpring(expected,1.f/144.f,19.f*19.f,38.f);
    AdvanceJunkiNotchShape(u,cfg,1.f/144.f,true,true);
    check(nearEqual(u.spAlpha.x,expected.x)&&nearEqual(u.spAlpha.v,expected.v),"actual legacy opening dispatcher retains existing 19-rad/s alpha response");

    cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;u.mediaShowLyrics=true;
    u.spW.Snap(190);u.spH.Snap(32);u.spW.t=430;u.spH.t=180;u.spAlpha.Snap(0);u.spAlpha.t=1;
    expected=u.spAlpha;StepSpring(expected,1.f/144.f,19.f*19.f,38.f);
    AdvanceJunkiNotchShape(u,cfg,1.f/144.f,true,true);
    check(nearEqual(u.spAlpha.x,expected.x)&&nearEqual(u.spAlpha.v,expected.v),"Clear lyrics exclusion keeps legacy raw alpha motion (not only rendering)");
    u.mediaShowLyrics=false;

    // Actual production helper is used at both palette and transport draw sites.
    // Multiplying the two means the intended panel gate occurs exactly once.
    bool mediaOnce=true,utilityOnce=true,legacyUnchanged=true;
    for(int i=0;i<=100;++i){
        const float alpha=i*.01f;
        const auto pose=WacContentPoseFor(alpha,132.f,false,true);
        const auto mediaAlphas=ResolveWacPanelAlphas(true,true,pose,.23f,.47f);
        mediaOnce&=mediaAlphas.palette==1.f&&nearEqual(mediaAlphas.transport,pose.panel)&&
                   nearEqual(mediaAlphas.palette*mediaAlphas.transport,pose.panel);
        const auto utilAlphas=ResolveWacPanelAlphas(true,false,pose,.23f,.47f);
        utilityOnce&=nearEqual(utilAlphas.palette,pose.panel)&&utilAlphas.transport==1.f&&
                     nearEqual(utilAlphas.palette*utilAlphas.transport,pose.panel);
        for(bool isMedia:{false,true}){
            const auto legacy=ResolveWacPanelAlphas(false,isMedia,pose,.23f,.47f);
            legacyUnchanged&=nearEqual(legacy.palette,.23f)&&nearEqual(legacy.transport,.47f);
        }
    }
    check(mediaOnce,"media panel opacity is applied only in transport layer, never duplicated in palette");
    check(utilityOnce,"utility panel opacity is applied only in palette, never duplicated in transport");
    check(legacyUnchanged,"old-theme palette and transport alpha values pass through unchanged");
    const auto mediaQuarter=WacContentPoseFor(.73f,131.f,false,true);
    const auto alphas=ResolveWacPanelAlphas(true,true,mediaQuarter,.25f,.25f);
    check(nearEqual(alphas.palette*alphas.transport,.25f)&&!nearEqual(alphas.palette*alphas.transport,.0625f),
          "quarter-opacity Wac panel stays .25 rather than unintended double fade .0625");
    return failures?1:0;
}
