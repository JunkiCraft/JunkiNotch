#include "../junkinotch.wh.cpp"
#include <cstdio>

int main(){
    int failures=0;
    auto check=[&](bool result,const char* label){printf("%s %s\n",result?"PASS":"FAIL",label);failures+=!result;};
    // Exact analytic response uses current position/velocity across retargets.
    constexpr float k=290.f, damping=.66f;
    const float frequency=std::sqrt(k),c=2.f*damping*frequency;
    Spring actual,expected;actual.x=190;actual.t=430;actual.v=17;expected=actual;
    AdvanceWacPillShapeChannel(actual,1.f/144.f,0);StepSpring(expected,1.f/144.f,k,c);
    check(std::abs(actual.x-expected.x)<.0001f&&std::abs(actual.v-expected.v)<.001f,
          "Wac default spring matches reference stiffness/bounce analytic step");
    actual.t=190;expected=actual;StepSpring(expected,1.f/144.f,k,c);AdvanceWacPillShapeChannel(actual,1.f/144.f,0);
    check(std::abs(actual.x-expected.x)<.0001f&&std::abs(actual.v-expected.v)<.001f,
          "retarget during motion preserves velocity without snapping");
    Spring rest;rest.x=100.04f;rest.t=100.f;rest.v=.4f;
    AdvanceWacPillShapeChannel(rest,1.f/144.f,0);
    check(rest.x==100.f&&rest.v==0,"settled spring snaps tiny position and velocity tail");
    rest.x=100.04f;rest.t=100.f;rest.v=2.f;
    AdvanceWacPillShapeChannel(rest,1.f/144.f,0);
    check(rest.v!=0,"near-target spring with actual velocity stays active");
    Spring normal,fast;normal.x=fast.x=190;normal.t=fast.t=430;
    AdvanceWacPillShapeChannel(normal,.016f,0);AdvanceWacPillShapeChannel(fast,.016f,1);
    check(fast.x>normal.x,"fast motion setting increases spring response");

    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    ModSettings cfg;cfg.islandStyle=JunkiNotchStyle::Pill;cfg.appearanceGlass=true;
    cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;u.mode=JunkiNotchVisualMode::Expanded;
    check(UsesWacPillShapeMotion(u,cfg),"Wac shape motion scoped to the Clear floating Pill");
    cfg.islandStyle=JunkiNotchStyle::Notch;
    check(!UsesWacPillShapeMotion(u,cfg),"Notch does not inherit Wac Pill spring");
    cfg.islandStyle=JunkiNotchStyle::Pill;cfg.alternatePreset=AlternateMaterialPreset::Original;
    check(!UsesWacPillShapeMotion(u,cfg),"legacy theme does not inherit Wac Pill spring");
    cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;u.hasQuickTheme=true;
    check(!UsesWacPillShapeMotion(u,cfg),"quick theme override keeps existing motion");
    u.hasQuickTheme=false;u.studioSample=true;
    check(!UsesWacPillShapeMotion(u,cfg),"studio preview retains existing motion");
    u.studioSample=false;
    u.spW.Snap(190);u.spH.Snap(32);u.spBotR.Snap(16);
    u.spW.t=430;u.spH.t=180;u.spBotR.t=24;
    auto ew=u.spW,eh=u.spH,er=u.spBotR;
    AdvanceWacPillShapeChannel(ew,1.f/144.f,0);AdvanceWacPillShapeChannel(eh,1.f/144.f,0);AdvanceWacPillShapeChannel(er,1.f/144.f,0);
    AdvanceJunkiNotchShape(u,cfg,1.f/144.f,true,true);
    check(std::abs(u.spW.x-ew.x)<.0001f&&std::abs(u.spH.x-eh.x)<.0001f&&std::abs(u.spBotR.x-er.x)<.0001f,
          "actual animation dispatcher advances all three Pill shape channels with Wac spring");

    struct Timing {double t90=0,settle=0;float wOver=0,hOver=0;unsigned changed=0,source=0,size=0,region=0;};
    auto trajectory=[&](int hz,bool wac){
        Spring w,h,r;w.Snap(190);h.Snap(32);r.Snap(16);w.t=430;h.t=180;r.t=24;
        const float dt=1.f/hz;Timing result;NativeClearLensPlan old{};bool first=true;
        const RECT monitor{0,0,800,450};
        for(int frame=1;frame<=hz*5;++frame){
            if(wac){AdvanceWacPillShapeChannel(w,dt,0);AdvanceWacPillShapeChannel(h,dt,0);AdvanceWacPillShapeChannel(r,dt,0);}
            else{StepSpring(w,dt,20.f*20.f,2*.91f*20.f);StepSpring(h,dt,16.f*16.f,2*.82f*16.f);StepSpring(r,dt,28.f*28.f,2*.95f*28.f);}
            if(!result.t90&&w.x>=190+240*.9f&&h.x>=32+148*.9f)result.t90=frame*1000./hz;
            result.wOver=std::max(result.wOver,w.x-w.t);result.hOver=std::max(result.hOver,h.x-h.t);
            MaterialGeometry g;g.isNotch=false;g.isFlushNotch=false;g.dpiScale=1;
            g.cx=400;g.w=w.x;g.h=h.x;g.left=g.cx-g.w*.5f;g.right=g.cx+g.w*.5f;g.topY=20;g.bottom=g.topY+g.h;g.botR=r.x;
            NativeClearLensPlan plan{};
            if(wac?MakeStableNativeClearLensPlan(g,0,0,800,450,monitor,32.f,1.12f,plan):MakeNativeClearLensPlan(g,0,0,monitor,1.12f,plan)){
                const auto change=NativeClearLensChanges(old,plan,first,false);
                result.changed+=first||!SameNativeClearLensPlan(old,plan);result.source+=change.source;
                result.size+=change.childSize;result.region+=change.region;old=plan;first=false;
            }
            if(w.IsSettled(.12f)&&h.IsSettled(.12f)&&r.IsSettled(.12f)){result.settle=frame*1000./hz;break;}
        }
        return result;
    };
    bool faster=true,bounded=true;
    for(int hz:{60,120,144}){
        auto old=trajectory(hz,false),updated=trajectory(hz,true);
        printf("PILL_MOTION hz=%d old90=%.1f new90=%.1f oldSettle=%.1f newSettle=%.1f oldOver=%.2f/%.2f newOver=%.2f/%.2f oldPlans=%u newPlans=%u oldSource=%u newSource=%u newResize=%u newRegion=%u\n",
               hz,old.t90,updated.t90,old.settle,updated.settle,old.wOver,old.hOver,updated.wOver,updated.hOver,old.changed,updated.changed,old.source,updated.source,updated.size,updated.region);
        faster&=old.t90>0&&updated.t90>0&&updated.t90<old.t90*.85;
        bounded&=updated.settle>0&&updated.settle<900&&updated.wOver<18&&updated.hOver<12;
        check(updated.source==1&&updated.size==1&&updated.region>1,"stable Wac expansion changes clip but not native source/child after startup");
    }
    check(faster,"Wac Pill reaches 90 percent of opening at least 15 percent sooner at 60/120/144 Hz");
    check(bounded,"Wac spring settles within 900ms with bounded intentional bounce");

    NativeClearLensPlan base{{100,100,300,200},{111,105,289,195},1.12f,40};
    auto change=NativeClearLensChanges(base,base,false,false);
    check(!change.hostPosition&&!change.childSize&&!change.region&&!change.transform&&!change.source&&!change.order,
          "identical native lens plan performs no unnecessary native mutations");
    change=NativeClearLensChanges(base,base,true,false);
    check(change.hostPosition&&change.childSize&&change.region&&change.transform&&change.source&&change.order,
          "native startup applies complete plan before reveal");
    change=NativeClearLensChanges(base,base,false,true);
    check(change.hostPosition&&change.order&&!change.childSize&&!change.region&&!change.transform&&!change.source,
          "z-order-only repair never resizes, reclips or refreshes identical source");
    auto next=base;OffsetRect(&next.destination,1,2);OffsetRect(&next.source,1,2);
    change=NativeClearLensChanges(base,next,false,false);
    check(change.hostPosition&&change.source&&!change.childSize&&change.region&&!change.transform&&!change.order,
          "nonstable position move updates host, source and conservative clip without resizing");
    next=base;++next.cornerDiameter;
    change=NativeClearLensChanges(base,next,false,false);
    check(change.region&&!change.hostPosition&&!change.childSize&&!change.transform&&!change.source&&!change.order,
          "corner-only change touches region only");
    next=base;++next.source.left;
    change=NativeClearLensChanges(base,next,false,false);
    check(change.source&&!change.hostPosition&&!change.childSize&&!change.region&&!change.transform&&!change.order,
          "source-only change avoids all HWND mutations");
    next=base;next.zoom=1.2f;
    change=NativeClearLensChanges(base,next,false,false);
    check(change.transform&&change.source&&!change.hostPosition&&!change.childSize&&!change.region&&!change.order,
          "transform-only change refreshes source but not window geometry");
    next=base;next.destination.right+=4;
    change=NativeClearLensChanges(base,next,false,false);
    check(change.hostPosition&&change.childSize&&change.region&&!change.transform&&!change.source&&!change.order,
          "size-only change updates three geometric fields without rewriting unchanged source");
    // Fixed host+source across markedly different body aspect ratios.
    const RECT own{0,0,800,450};NativeClearLensPlan stableBase{},stableNext{};
    MaterialGeometry body;body.isNotch=false;body.isFlushNotch=false;body.dpiScale=1;body.cx=400;body.topY=20;
    auto stableShape=[&](float width,float height,float radius,float zoom,NativeClearLensPlan& out){
        body.w=width;body.h=height;body.left=body.cx-width*.5f;body.right=body.cx+width*.5f;body.bottom=body.topY+height;body.botR=radius;
        return MakeStableNativeClearLensPlan(body,0,0,800,450,own,32.f,zoom,out);
    };
    check(stableShape(190,32,16,1.12f,stableBase),"stable plan accepts compact Pill");
    bool stablePoses=true;
    for(const auto dims:{std::array<float,3>{430,180,24},std::array<float,3>{230,84,24},std::array<float,3>{126,144,25}}){
        const bool ready=stableShape(dims[0],dims[1],dims[2],1.12f,stableNext);
        const auto mutations=NativeClearLensChanges(stableBase,stableNext,false,false);
        const auto surface=NativeClearLensSurface(stableNext);
        stablePoses&=ready&&EqualRect(&stableBase.source,&stableNext.source)&&EqualRect(&stableBase.surface,&stableNext.surface)&&
            !mutations.hostPosition&&!mutations.childSize&&!mutations.transform&&!mutations.source&&!mutations.order&&mutations.region&&
            ClearDxgiRegionContains(own,surface)&&ClearDxgiRegionContains(surface,stableNext.source)&&ClearDxgiRegionContains(surface,stableNext.destination);
    }
    check(stablePoses,"three stable aspect ratios share one host/child/source; only authoritative binary clip changes");
    check(stableShape(190,32,16,1.28f,stableNext)&&NativeClearLensChanges(stableBase,stableNext,false,false).source,
          "changing native zoom deliberately changes fixed source");
    u.spW.Snap(190);u.spH.Snap(32);u.spBotR.Snap(16);
    check(!NativeLensShapeMoving(u),"settled shape permits regular native content timer");
    u.spW.t=191;check(NativeLensShapeMoving(u),"width animation suppresses duplicate content timer");
    u.spW.Snap(190);u.spH.v=2;check(NativeLensShapeMoving(u),"height velocity suppresses duplicate content timer");
    u.spH.Snap(32);u.spBotR.t=17;check(NativeLensShapeMoving(u),"corner animation suppresses duplicate content timer");
    check(WacSoftenUndershoot(200.f,190.f,5.f)==200.f,"Wac compression leaves values above compact rest unchanged");
    check(std::abs(WacSoftenUndershoot(180.f,190.f,5.f)-(190.f-10.f/3.f))<.001f,
          "compact width undershoot follows reference rubber-band formula");
    check(WacSoftenUndershoot(-1000.f,190.f,5.f)>185.f&&WacSoftenUndershoot(-1000.f,32.f,3.f)>29.f,
          "width and height compression remain bounded near compact floor");

    // Synthetic D2D target: no native magnifier is initialized, no desktop pixels read.
    // Verify full-res spec-only foreground raster independently of binary native lens clipping.
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    const auto& luts=GetLiquidOpticalLuts();
    bool allRim=true,allClip=true,allFringe=true;
    for(float scale:{1.f,1.25f,1.5f}){
        auto renderOwner=std::make_unique<JunkiNotchUiController>();auto& ru=*renderOwner;
        ru.studioSample=true;ru.studioRasterScale=scale;
        ru.mode=JunkiNotchVisualMode::Expanded;ru.expandedActivity=ActivityId::Media;
        ModSettings materialCfg;materialCfg.islandStyle=JunkiNotchStyle::Pill;
        materialCfg.theme=JunkiNotchTheme::LiquidGlass;materialCfg.alternatePreset=AlternateMaterialPreset::ClearGlass;
        materialCfg.appearanceGlass=true;materialCfg.themeAppearance=ThemeAppearance::Dark;materialCfg.companionEnabled=false;
        QueryPerformanceFrequency(&ru.qpcFreq);
        if(!InitD2DResources(ru)||!EnsureRenderSurface(ru,materialCfg)){allRim=false;allClip=false;allFringe=false;continue;}
        ru.matCache.optScaleDiv=2;const int W=ru.canvasPxW,H=ru.canvasPxH;
        struct Shape {float w,h,r;};
        for(const auto shape:{Shape{430.35f,180.65f,24.f},Shape{193.35f,37.65f,18.f},Shape{280.7f,75.4f,30.f}}){
            ru.spW.Snap(shape.w);ru.spH.Snap(shape.h);ru.spBotR.Snap(shape.r);
            const auto geo=ComputeMaterialGeometry(ru,materialCfg);
            const auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(ru,materialCfg),materialCfg,true,false,.45f,geo.h,&ru);
            float bevel=0,disp=0;
            const bool ready=UpdateLiquidOpticalMaps(ru,geo,mp,bevel,disp,true);
            auto& mc=ru.matCache;
            const bool full=ready&&mc.optHalfW==W&&mc.optHalfH==H&&mc.specPixels.size()==size_t(W)*H&&
                mc.dispPixels.empty()&&!mc.dispMapBmp;
            unsigned mismatch=0,nonzero=0;
            if(full){
                const float invScale=1.f/geo.dpiScale,invBevel=1.f/bevel;
                for(int y=0;y<H;++y)for(int x=0;x<W;++x){
                    float nx=0,ny=0;const float dipX=(x+.5f)*invScale,dipY=(y+.5f)*invScale;
                    const float dist=EvalMaterialSdf(dipX,dipY,geo,true,nx,ny);
                    uint32_t expected=0;
                    if(dist<0.f&&dist>-bevel){
                        const float s=ClampVal(1.f+dist*invBevel,0.f,1.f);
                        const auto idx=uint8_t(ClampVal(int(s*255.f+.5f),0,255));
                        const float absNy=std::abs(ny);
                        const float directional=(absNy<=0.f?0.f:absNy>=1.f?1.f:std::pow(absNy,2.4f))*(ny>0.f?.42f:1.f);
                        const auto a=uint32_t(std::lround(255.f*ClampVal(mp.specularStrength*directional*luts.clearRim[idx],0.f,.88f)));
                        expected=a*0x01010101u;
                    }
                    mismatch+=mc.specPixels[size_t(y)*W+x]!=expected;nonzero+=expected!=0;
                }
            }
            allRim&=full&&mismatch==0&&nonzero>0;
            // Clear body geometry rendered with actual D2D per-primitive antialias.
            auto* body=GetCachedBodyGeometry(ru,geo);
            ru.rt->BeginDraw();ru.rt->SetTransform(D2D1::Matrix3x2F::Scale(scale,scale));
            ru.rt->Clear(D2D1::ColorF(0,0,0,0));
            if(body&&mc.brScratch){mc.brScratch->SetColor(D2D1::ColorF(1,1,1,1));ru.rt->FillGeometry(body,mc.brScratch.Get());}
            const HRESULT draw=ru.rt->EndDraw();GdiFlush();
            NativeClearLensPlan plan{};RECT canvas{0,0,W,H};
            bool planned=MakeStableNativeClearLensPlan(geo,0,0,W,H,canvas,float(materialCfg.compactHeight),1.12f,plan);
            HRGN nativeRegion=planned?CreateNativeClearLensRegion(plan):nullptr;
            unsigned included=0,protrude=0,fringe=0,touchesFringe=0,unmagnifiedInterior=0;
            if(SUCCEEDED(draw)&&ru.dibBits&&nativeRegion){
                const auto* px=static_cast<const uint32_t*>(ru.dibBits);
                for(int y=0;y<H;++y)for(int x=0;x<W;++x){
                    unsigned alpha=px[size_t(y)*W+x]>>24;
                    const auto surface=NativeClearLensSurface(plan);
                    const bool inside=PtInRegion(nativeRegion,x-surface.left,y-surface.top)!=FALSE;
                    included+=inside;protrude+=inside&&alpha==0;
                    const bool isFringe=alpha>8&&alpha<247;
                    fringe+=isFringe;touchesFringe+=inside&&isFringe;
                    unmagnifiedInterior+=!inside&&alpha>=247;
                }
            }
            allClip&=body&&SUCCEEDED(draw)&&nativeRegion&&included>0&&protrude==0;
            allFringe&=fringe>0&&touchesFringe==0;
            if(nativeRegion)DeleteObject(nativeRegion);
            printf("PILL_RIM dpi=%d size=%.2fx%.2f specPixels=%u mismatches=%u full=%d nativeIncluded=%u protrusion=%u fringe=%u lensTouchesFringe=%u rawInterior=%u\n",
                int(scale*100),shape.w,shape.h,nonzero,mismatch,int(full),included,protrude,fringe,touchesFringe,unmagnifiedInterior);
        }
        DestroyRenderSurface(ru);
    }
    check(allRim,"full physical-pixel spec-only map matches scalar SDF reference at 100/125/150 DPI, including shrink cleanup");
    check(allClip,"native binary lens region never protrudes outside actual rendered synthetic Pill silhouette");
    check(allFringe,"native region remains inward of antialiased outer fringe (not a claim of native per-pixel AA)");
    return failures?1:0;
}
