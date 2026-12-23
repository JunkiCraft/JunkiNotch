#include "../junkinotch.wh.cpp"
#include <fstream>
#include <cstdio>
int main(){
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;u.studioSample=true;u.studioRasterScale=1;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();
    JunkiNotchPreviewFrame in;auto& c=in.settings;c.enableMedia=c.artwork=true;c.liveBackdrop=false;c.diagnosticBackdrop=true;c.theme=JunkiNotchTheme::LiquidGlass;c.appearanceGlass=true;c.appearanceTint=20;c.reducedMotionMode=ReducedMotionMode::Off;c.sizingMode=SizingMode::Auto;c.islandStyle=JunkiNotchStyle::Notch;c.topOffset=0;c.dockEnabled=true;c.resolvedLang=UiLang::En;
    g_settings=c;QueryPerformanceFrequency(&u.qpcFreq);if(!InitD2DResources(u)||!EnsureRenderSurface(u,c))return 2;
    auto& m=in.media;m.active=m.canToggle=m.canPrev=m.canNext=m.canSeek=m.hasTimeline=true;m.title=L"Studio Track";m.artist=L"Synthetic Artist";m.durationSec=180;m.trackGeneration=10;m.sourceEpoch=1;m.playing=false;m.paused=true;m.positionSec=24.;m.dominantColor=D2D1::ColorF(.35f,.4f,.8f,1.f);g_mediaState=m;
    in.hardware.hasBattery=true;in.hardware.batteryPercent=70;in.hardware.audioReady=true;in.hardware.volume=.7f;
    u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;u.compactPrimary=ActivityId::Media;u.mouseInside=true;u.panelPage=0;u.spContentFade.Snap(1.f);u.spBodyY.Snap(0.f);u.mediaPaneReveal.Snap(0);u.mediaInlineLyrics=false;
    u.lyricsTrackKey=MakeTrackLyricsKey(m);u.lyricTrackGeneration=m.trackGeneration;u.lyricSourceEpoch=m.sourceEpoch;u.shownTrack=m.trackGeneration;u.lyricsData.trackKey=u.lyricsTrackKey;u.lyricsData.trackGeneration=m.trackGeneration;u.lyricsData.sourceEpoch=m.sourceEpoch;u.lyricsData.status=LyricsStatus::Synced;u.lyricsData.lines={{0,10,L"Synthetic line one",{},false,-1},{10,20,L"Synthetic line two",{},false,-1},{20,32,L"Synthetic line three",{},false,-1},{32,44,L"Synthetic line four",{},false,-1}};u.lyricActiveIdx=2;u.lyricNextIdx=3;
    float w,h,r,a;ComputeTargetGeometry(u,c,m,w,h,r,a);u.spW.Snap(w);u.spH.Snap(h);u.spBotR.Snap(r);u.spAlpha.Snap(a);
    constexpr int fw=600,fh=210;std::ofstream video("lyrics-reversal.bgra",std::ios::binary);
    bool stable=true,notBlank=true,hits=true,lyricsPreserved=true;int toggles=0;float prevWidth=u.spW.x,maxStep=0,minHeight=u.spH.x,maxHeight=u.spH.x;
    for(int n=0;n<100;n++){
        if(n<45&&n%5==0){
            HandleClickAction(u,{HitId::MediaInlineLyrics,0,{},true},0);++toggles;
        }
        ComputeTargetGeometry(u,c,m,w,h,r,a);u.spW.t=w;u.spH.t=h;u.spBotR.t=r;u.spAlpha.t=a;u.mediaPaneReveal.t=u.mediaInlineLyrics?1.f:0.f;
        AdvanceJunkiNotchShape(u,c,1.f/60,true,true);AdvanceInlineLyricsPose(u,c,m,1.f/60,false);
        const auto g=ComputeMaterialGeometry(u,c);maxStep=std::max(maxStep,std::abs(g.w-prevWidth));prevWidth=g.w;minHeight=std::min(minHeight,g.h);maxHeight=std::max(maxHeight,g.h);
        stable&=g.cx==u.canvasDipW*.5f&&g.topY==0.f&&u.mode==JunkiNotchVisualMode::Expanded;
        RenderJunkiNotch(u,false,&in);GdiFlush();if(!u.dibBits||u.canvasPxW<fw||u.canvasPxH<fh)return 3;
        auto* px=static_cast<const uint32_t*>(u.dibBits);notBlank&=(px[u.canvasPxW*20+int(g.cx)]>>24)>180;
        int count=0;for(const auto& hit:u.pendingHits)if(hit.id==HitId::MediaInlineLyrics&&hit.enabled)++count;hits&=count==1;
        lyricsPreserved&=u.lyricsData.status==LyricsStatus::Synced&&u.lyricsData.lines.size()==4;
        for(int y=0;y<fh;y++)video.write(reinterpret_cast<const char*>(px+u.canvasPxW*y+int(g.cx)-fw/2),fw*4);
    }
    const bool navHidden=std::none_of(u.pendingHits.begin(),u.pendingHits.end(),[](const auto& hit){return hit.id==HitId::PanelPage;});
    std::printf("%s lyrics mode hides page navigation hit targets\n",navHidden?"PASS":"FAIL");
    const bool done=toggles==9&&u.mediaInlineLyrics&&std::abs(u.spW.x-u.spW.t)<.2f&&std::abs(u.mediaPaneReveal.x-1.f)<.002f;
    std::printf("%s rendered 100 frames, center/top anchored and no blank panel\n",stable&&notBlank?"PASS":"FAIL");
    std::printf("%s every render has one visible lyrics toggle hit and retained lyrics\n",hits&&lyricsPreserved?"PASS":"FAIL");
    std::printf("%s nine reversals settle into final open pose, max width step %.2f DIP\n",done&&maxStep<24.f?"PASS":"FAIL",maxStep);
    std::printf("%s lyrics toggle keeps panel height within %.2f DIP\n",maxHeight-minHeight<5.f?"PASS":"FAIL",maxHeight-minHeight);
    return stable&&notBlank&&hits&&lyricsPreserved&&done&&maxStep<24.f&&maxHeight-minHeight<5.f&&navHidden?0:1;
}