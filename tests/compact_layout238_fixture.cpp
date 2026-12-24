#include "../junkinotch.wh.cpp"
#include <cstdio>
static int CompactLayout238Fixture(){
    int failures=0,passes=0;
    auto check=[&](bool b,const char* text){printf("%s %s\n",b?"PASS":"FAIL",text);failures+=!b;passes+=b;};
    auto eq=[](float a,float b){return std::fabs(a-b)<.002f;};
    constexpr float cx=310.f,top=8.f,ringW=17.5f,waveW=19.f,gap=8.f;
    // Artificial measured run widths span short 24h, long two-digit 12h plus PM,
    // and wider localized period text. No current local time or screen needed.
    const float widths[]={36.f,48.f,58.f,72.f};
    for(float tw:widths){
        bool exact=true,centered=true,clear=true,deterministic=true;
        for(bool ring:{false,true})for(bool wave:{false,true}){
            auto p=WacCompactClockLayout(cx,tw,ring,wave,true);
            auto same=WacCompactClockLayout(cx,tw,ring,wave,true);
            const float left=ring?p.ringX-ringW*.5f:p.textX;
            const float right=wave?p.waveX+waveW*.5f:p.textX+tw;
            const float expected=tw+(ring?ringW+gap:0.f)+(wave?waveW+gap:0.f);
            exact &= p.showRing==ring&&p.showWave==wave&&eq(right-left,expected);
            centered &= eq((left+right)*.5f,cx);
            clear &= (!ring||eq(p.textX-(p.ringX+ringW*.5f),gap))&&(!wave||eq(p.waveX-waveW*.5f-(p.textX+tw),gap));
            deterministic &= eq(p.ringX,same.ringX)&&eq(p.textX,same.textX)&&eq(p.waveX,same.waveX);
        }
        printf("WAC_CLOCK syntheticTextWidth=%.1f DIP\n",tw);
        check(exact,"clock group reserves measured time+period and exact optional ring/wave widths");
        check(centered,"every ring/wave combination centers complete clock group on island");
        check(clear,"optional ring and waveform stay eight DIP clear of measured text");
        check(deterministic,"same clock pose independent of opening/closing direction");
    }
    for(bool ring:{false,true})for(bool wave:{false,true}){
        auto p=WacCompactClockLayout(cx,58.f,ring,wave,false);
        check(p.showRing==ring&&!p.showWave&&(!ring||eq(p.ringX,cx)),"date/time off retains only centered opted-in ring");
    }
    ComPtr<IDWriteFactory> dw;ComPtr<IDWriteTextFormat> tf,pf;
    const bool typography=SUCCEEDED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED,__uuidof(IDWriteFactory),reinterpret_cast<IUnknown**>(dw.Put())))&&
        SUCCEEDED(dw->CreateTextFormat(L"Segoe UI",nullptr,DWRITE_FONT_WEIGHT_BOLD,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,15.f,L"",tf.Put()))&&
        SUCCEEDED(dw->CreateTextFormat(L"Segoe UI",nullptr,DWRITE_FONT_WEIGHT_SEMI_BOLD,DWRITE_FONT_STYLE_NORMAL,DWRITE_FONT_STRETCH_NORMAL,12.f,L"",pf.Put()));
    check(typography,"DirectWrite produces stock compact clock and period faces");
    if(typography){
        tf->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);pf->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        struct Sample{const wchar_t* time;const wchar_t* period;};
        const Sample samples[]={{L"9:41",L"AM"},{L"12:59",L"PM"},{L"23:59",L""},{L"12:59",L"p. m."},{L"12:59",L"\x4e0b\x5348"}};
        for(const auto& sample:samples){
            const float time=MeasureTextDip(dw.Get(),tf.Get(),sample.time),period=MeasureTextDip(dw.Get(),pf.Get(),sample.period);
            const float total=time+(*sample.period?4.f+period:0.f);
            auto p=WacCompactClockLayout(cx,total,true,true,true);
            const float left=p.ringX-ringW*.5f,right=p.waveX+waveW*.5f;
            printf("WAC_CLOCK_DWRITE time=%.2f period=%.2f total=%.2f group=%.2f\n",time,period,total,right-left);
            check(time>0.f&&(!*sample.period||period>0.f)&&eq((left+right)*.5f,cx)&&eq(p.textX-(p.ringX+ringW*.5f),gap)&&eq(p.waveX-waveW*.5f-(p.textX+total),gap),"measured DirectWrite clock/period group centers with no overlapping adjacent symbols");
        }
    }
    for(float h:{26.f,28.f,42.f}){
        check(eq(WacCompactRestCenter(top,h,h,top+15),top+h*.5f),"compact clock/eyes center uses actual cached rest height");
        check(eq(WacCompactRestCenter(top,172.f,h,top+15),top+h*.5f),"expanded outgoing clock/eyes remain at original compact center");
        check(eq(WacCompactRestCenter(top,h-3.f,h,top+15),top+(h-3.f)*.5f),"undershoot fits current visible compact height rather than jumping");
        bool continuous=true;
        float prev=WacCompactRestCenter(top,h-3.f,h,top+15);
        for(float v=h-2.5f;v<=172.f;v+=.5f){float next=WacCompactRestCenter(top,v,h,top+15);continuous &= next>=prev-.001f&&next-prev<=.251f;prev=next;}
        check(continuous,"clock center follows shrinking silhouette and freezes smoothly at rest height");
    }
    check(eq(WacCompactRestCenter(top,100.f,0.f,top+17.f),top+17.f),"missing rest cache preserves caller legacy center");
    check(eq(WacCompactRestCenter(top,6.f,6.f,top+3.f),top+3.f),"autohide lip outside cached clock domain retains legacy center");
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    ModSettings cfg;cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;cfg.theme=JunkiNotchTheme::LiquidGlass;
    cfg.clearGlassRealOptics=true;cfg.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;
    cfg.appearanceGlass=true;cfg.liveBackdrop=true;cfg.reducedMotionMode=ReducedMotionMode::Off;
    cfg.compactWidth=204;cfg.compactHeight=34;
    u.systemTransparencyEnabled=true;u.compactSecondary=ActivityId::None;
    for(auto style:{JunkiNotchStyle::Pill,JunkiNotchStyle::Notch}){
        cfg.islandStyle=style;
        check(WacOrdinaryCompactClockEligible(u,cfg),"stock exact Wac clock layout enabled for both shapes");
        cfg.compactWidth=220;check(!WacOrdinaryCompactClockEligible(u,cfg),"custom width retains legacy clock behavior");cfg.compactWidth=204;
        cfg.compactHeight=42;check(!WacOrdinaryCompactClockEligible(u,cfg),"custom height retains legacy clock behavior");cfg.compactHeight=34;
        u.compactSecondary=ActivityId::Timer;check(!WacOrdinaryCompactClockEligible(u,cfg),"secondary activity retains multi-slot layout");u.compactSecondary=ActivityId::None;
        u.highContrastActive=true;check(!WacOrdinaryCompactClockEligible(u,cfg),"high contrast excludes stock clock polish");u.highContrastActive=false;
        u.compactPrimary=ActivityId::Timer;check(!WacOrdinaryCompactClockEligible(u,cfg),"timer does not inherit clock layout");u.compactPrimary=ActivityId::Media;
        cfg.lyricsCompactEnabled=false;check(WacOrdinaryCompactClockEligible(u,cfg),"ordinary single-media clock eligible");cfg.lyricsCompactEnabled=true;
        u.mediaLaneChosen=true;u.mediaInlineLyrics=true;check(!WacOrdinaryCompactClockEligible(u,cfg),"active compact lyric lane retains legacy layout");u.mediaInlineLyrics=false;
        check(WacOrdinaryCompactClockEligible(u,cfg),"chosen ordinary clock remains eligible with lyrics setting enabled");
        u.mediaLaneChosen=false;u.compactPrimary=ActivityId::None;
        u.textScaleFactor=1.25f;check(!WacOrdinaryCompactClockEligible(u,cfg),"enlarged accessibility text retains legacy layout");u.textScaleFactor=1.f;
        cfg.clearGlassRealOptics=false;check(!WacOrdinaryCompactClockEligible(u,cfg),"capture-visible mode retains legacy clock layout");cfg.clearGlassRealOptics=true;
    }
    printf("COMPACT_LAYOUT238_RESULT passes=%d failures=%d\n",passes,failures);
    return failures?1:0;
}
int main(){return CompactLayout238Fixture();}
