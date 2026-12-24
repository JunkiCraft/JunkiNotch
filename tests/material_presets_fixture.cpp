#include "../junkinotch.wh.cpp"
#include <cstdio>
int main(){
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;u.studioSample=true;
    u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;
    ModSettings cfg;cfg.appearanceGlass=true;cfg.appearanceTint=20;cfg.liveBackdrop=true;
    int count=0;
    for(auto theme:{JunkiNotchTheme::Solid,JunkiNotchTheme::Acrylic,JunkiNotchTheme::LiquidGlass,JunkiNotchTheme::Mica})
      for(auto app:{ThemeAppearance::Light,ThemeAppearance::Dark,ThemeAppearance::Auto})
        for(bool trans:{false,true})for(bool glass:{false,true}){
          cfg.theme=theme;cfg.themeAppearance=app;cfg.appearanceGlass=glass;
          auto effective=ResolveEffectiveTheme(u,cfg);
          auto mp=ResolveMaterialParameters(effective,cfg,trans,false,.45f,172.f,&u);
          auto cap=ResolveCapturePolicyDecision(u,cfg,mp,false);
          const auto& c=mp.tintColor;
          printf("LEGACY %d %d %d %d %d %d %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %.6f %d %d %d %d\n",int(theme),int(app),trans,glass,int(effective),mp.isLight,mp.blurRadiusDip,mp.luminosityOpacity,mp.tintOpacity,c.r,c.g,c.b,mp.noiseOpacity,mp.borderAlpha,mp.materialOpacity,mp.specularStrength,mp.refractionStrength,int(cap.provider),cap.allowHostComposition,cap.allowWindowCapture,cap.allowDxgiCapture);
          ++count;
        }
    printf("PASS %d legacy material configurations\n",count);
    int fail=0;
    auto test=[&](bool ok,const char* name){printf("%s %s\n",ok?"PASS":"FAIL",name);fail+=!ok;};
    using P=AlternateMaterialPreset;using T=JunkiNotchTheme;
    test(ParseAlternateMaterialPreset(L"missing")==P::Original&&ParseAlternateMaterialPreset(L"wac_matte")==P::Matte&&ParseAlternateMaterialPreset(L"wac_frosted")==P::Frosted,"stable IDs and default fallback");
    cfg.theme=T::Mica;cfg.appearanceGlass=true;cfg.themeAppearance=ThemeAppearance::Dark;cfg.islandOpacity=100;
    cfg.alternatePreset=P::Matte;auto matte=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.45f,172.f,&u);
    test(matte.theme==T::Solid&&matte.alternatePreset==P::Matte&&matte.borderAlpha==0&&matte.tintColor.r>.06f&&!matte.useLiveBackdrop,"Matte is distinct borderless graphite, no capture");
    cfg.alternatePreset=P::Frosted;auto frost=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.45f,172.f,&u);
    test(frost.theme==T::Acrylic&&frost.alternatePreset==P::Frosted&&frost.blurRadiusDip<24.f&&frost.borderAlpha>.055f,"Frosted is distinct lighter blur and defined rim");
    auto dec=ResolveCapturePolicyDecision(u,cfg,frost,false);
    test(dec.allowHostComposition&&!dec.allowDxgiCapture,"Frosted reuses native acrylic policy");
    cfg.liveBackdrop=false;dec=ResolveCapturePolicyDecision(u,cfg,frost,false);
    test(!dec.allowWindowCapture&&!dec.allowDxgiCapture&&!dec.allowHostComposition,"disabled capture remains disabled");
    cfg.liveBackdrop=true;auto noTrans=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,false,false,.45f,172.f,&u);
    dec=ResolveCapturePolicyDecision(u,cfg,noTrans,false);
    test(noTrans.tintOpacity==1.f&&noTrans.noiseOpacity==0.f&&!dec.allowHostComposition&&!dec.allowWindowCapture&&!dec.allowDxgiCapture,"transparency off becomes opaque without capture");
    u.highContrastActive=true;auto high=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,false,false,.45f,172.f,&u);
    test(high.alternatePreset==P::Original,"high contrast disables alternate styling");u.highContrastActive=false;
    u.hasQuickTheme=true;u.quickTheme=T::Mica;
    auto quick=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.45f,172.f,&u);
    test(quick.theme==T::Mica&&quick.alternatePreset==P::Original,"legacy quick theme remains functional");u.hasQuickTheme=false;
    cfg.appearanceGlass=false;auto off=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.45f,172.f,&u);
    test(off.theme==T::Solid&&off.alternatePreset==P::Original,"Frosted respects Glass off");
    cfg.appearanceGlass=true;cfg.alternatePreset=P::Original;test(ResolveEffectiveTheme(u,cfg)==T::Mica&&cfg.appearanceTint==20,"Original restores saved base and tint");
    // Render actual native material primitives into the test surface, with no desktop capture.
    cfg.liveBackdrop=false;cfg.diagnosticBackdrop=false;u.studioRasterScale=1;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();g_settings=cfg;
    QueryPerformanceFrequency(&u.qpcFreq);
    if(!InitD2DResources(u)||!EnsureRenderSurface(u,cfg))return 3;
    u.spW.Snap(430);u.spH.Snap(172);u.spBotR.Snap(24);u.spAlpha.Snap(1);
    auto geo=ComputeMaterialGeometry(u,cfg);
    const auto rc=D2D1::RectF(0,0,float(u.canvasDipW),float(u.canvasDipH));
    auto body=BuildMaterialPathGeometry(u.d2dFactory.Get(),geo,true);
    auto sample=[&](const MaterialParameters& m,bool host){
        u.rt->BeginDraw();u.rt->SetTransform(D2D1::Matrix3x2F::Identity());u.rt->Clear(D2D1::ColorF(0,0,0,0));
        if(m.theme==T::Solid)RenderSolidSurface(u,body.Get(),m);
        else if(host)RenderHostCompositionGlassSurface(u,geo,m,T::Acrylic,rc);
        else RenderAcrylicSurface(u,cfg,m,nullptr,0,rc);
        if(FAILED(u.rt->EndDraw()))return uint32_t(0);
        GdiFlush();auto* px=static_cast<const uint32_t*>(u.dibBits);
        return px[int(geo.topY+geo.h*.5f)*u.canvasPxW+int(geo.cx)];
    };
    auto solid=ResolveMaterialParameters(T::Solid,cfg,true,false,.45f,172.f,&u);
    auto acrylic=ResolveMaterialParameters(T::Acrylic,cfg,true,false,.45f,172.f,&u);
    auto pSolid=sample(solid,false),pMatte=sample(matte,false),pAcrylic=sample(acrylic,true),pFrost=sample(frost,true);
    test((pSolid>>24)>250&&(pMatte>>24)>250&&pMatte!=pSolid,"native Solid and Matte pixels differ");
    test((pFrost>>24)>60&&(pFrost>>24)<(pAcrylic>>24),"native host Frosted transmits more than legacy Acrylic");
    auto pFallback=sample(frost,false),pOff=sample(noTrans,false);
    test((pFallback>>24)>180&&(pFallback>>24)<250&&(pOff>>24)>=252,"Frosted no-frame fallback retained and transparency off opaque");
    printf("PIXELS legacy-solid=%08x matte=%08x legacy-acrylic=%08x frost=%08x fallback=%08x disabled=%08x\n",pSolid,pMatte,pAcrylic,pFrost,pFallback,pOff);

    cfg.alternatePreset=P::ClearGlass;cfg.appearanceGlass=true;cfg.liveBackdrop=true;
    auto clear=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.45f,172.f,&u);
    test(ParseAlternateMaterialPreset(L"wac_clear_glass")==P::ClearGlass&&clear.theme==T::LiquidGlass&&clear.alternatePreset==P::ClearGlass&&std::abs(clear.glassTint-.15f)<.0001f&&
        std::abs(clear.specularStrength-.70f)<.0001f&&std::abs(clear.refractionStrength-.80f)<.0001f&&std::abs(clear.glassMagnification-1.12f)<.0001f,"Clear Glass has independent Wac-inspired defaults");
    auto clearPolicy=ResolveCapturePolicyDecision(u,cfg,clear,false);
    test(clearPolicy.clearCaptureFreeSurface&&clearPolicy.provider==BackdropProviderKind::None&&!clearPolicy.allowHostComposition&&!clearPolicy.allowDxgiCapture&&!clearPolicy.useWallpaperBackdrop,"Clear default capture-visible no alternate backdrop");
    cfg.liveBackdrop=false;clearPolicy=ResolveCapturePolicyDecision(u,cfg,clear,false);
    test(!clearPolicy.allowHostComposition&&!clearPolicy.allowWindowCapture&&!clearPolicy.allowDxgiCapture,"Clear does not enable disabled capture");
    cfg.liveBackdrop=true;auto clearOff=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,false,false,.45f,172.f,&u);
    clearPolicy=ResolveCapturePolicyDecision(u,cfg,clearOff,false);
    test(clearOff.tintOpacity==1.f&&!clearPolicy.allowHostComposition&&!clearPolicy.allowWindowCapture&&!clearPolicy.allowDxgiCapture,"Clear respects system transparency off");
    const auto sampleGlass=[&](const MaterialParameters& m,bool host,ID2D1Bitmap* src=nullptr){
        u.rt->BeginDraw();u.rt->SetTransform(D2D1::Matrix3x2F::Identity());u.rt->Clear(D2D1::ColorF(0,0,0,0));
        if(host)RenderHostCompositionGlassSurface(u,geo,m,T::LiquidGlass,rc);
        else RenderLiquidGlassSurface(u,cfg,geo,m,src,0x1234,rc);
        if(FAILED(u.rt->EndDraw()))return uint32_t(0);
        GdiFlush();return static_cast<const uint32_t*>(u.dibBits)[int(geo.topY+geo.h*.42f)*u.canvasPxW+int(geo.cx)];
    };
    auto cOff=sampleGlass(clearOff,false);
    MaterialParameters originalGlass=ResolveMaterialParameters(T::LiquidGlass,ModSettings{},true,false,.45f,172.f,&u);
    auto oldGlass=sampleGlass(originalGlass,true),clearHost=sampleGlass(clear,true),clearFallback=sampleGlass(clear,false);
    test((clearHost>>24)<(oldGlass>>24)&& (clearHost>>24)>20,"native clear host transmits more than original Liquid Glass");
    test((clearFallback>>24)>=36&&(clearFallback>>24)<=40&&(cOff>>24)==255,"Clear capture-visible retains selected tint and system-off opaque");
    float bevel=0,disp=0;test(UpdateLiquidOpticalMaps(u,geo,clear,bevel,disp)&&disp>0,"actual clear optical map created");
    auto& mc=u.matCache;const float f=geo.dpiScale/mc.optScaleDiv;
    auto peak=[&](float x0,float y0,float x1,float y1){
      unsigned a=0;for(int yy=std::max(0,int(y0*f));yy<std::min(mc.optHalfH,int(std::ceil(y1*f)));yy++)
       for(int xx=std::max(0,int(x0*f));xx<std::min(mc.optHalfW,int(std::ceil(x1*f)));xx++)
        a=std::max(a,unsigned(mc.specPixels[size_t(yy)*mc.optHalfW+xx]>>24));
      return a;
    };
    auto top=peak(geo.cx-60,geo.topY,geo.cx+60,geo.topY+10);
    auto bot=peak(geo.cx-60,geo.bottom-10,geo.cx+60,geo.bottom);
    auto side=peak(geo.left,geo.topY+geo.h*.38f,geo.left+9,geo.topY+geo.h*.62f);
    printf("OPTICS top=%u bottom=%u side=%u displacement=%.2f\n",top,bot,side,disp);
    test(top>bot&&bot>10&&side<=2,"top is brighter than bottom, straight side has no glare");
    auto geomKey=mc.optGeomKey;cfg.clearGlassSpecular=0;cfg.clearGlassRefraction=0;
    auto noOptics=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.45f,172.f,&u);
    test(UpdateLiquidOpticalMaps(u,geo,noOptics,bevel,disp)&&mc.optGeomKey!=geomKey&&disp==0&&peak(geo.cx-60,geo.topY,geo.cx+60,geo.topY+10)==0,"zero optics controls invalidate maps and remove highlights/refraction");
    cfg.clearGlassSpecular=70;cfg.clearGlassRefraction=80;cfg.clearGlassMagnify=112;
    clear=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.45f,172.f,&u);
    auto oldKey=clear.clearOpticsKey();cfg.clearGlassMagnify=130;
    auto zoom=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.45f,172.f,&u);
    test(zoom.clearOpticsKey()!=oldKey&&zoom.glassMagnification>clear.glassMagnification,"magnify value has distinct optical cache key");
    // Synthetic color stripes only. Explicitly enable advanced real route
    // for the existing sampled material test; never start a real capture.
    cfg.clearGlassRealOptics=true;u.activeBackdropKind=BackdropProviderKind::DesktopDuplication;
    if(u.dc){
        std::vector<uint32_t> px(size_t(u.canvasPxW)*u.canvasPxH);
        for(int yy=0;yy<u.canvasPxH;++yy)for(int xx=0;xx<u.canvasPxW;++xx)px[size_t(yy)*u.canvasPxW+xx]=((xx/16)%2)?0xff3050c0u:0xffc08030u;
        ComPtr<ID2D1Bitmap> texture;
        const auto props=D2D1::BitmapProperties(D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
        if(SUCCEEDED(u.rt->CreateBitmap(D2D1::SizeU(u.canvasPxW,u.canvasPxH),px.data(),u.canvasPxW*4,props,texture.Put()))){
            auto band=[&](){
                const auto* pixels=static_cast<const uint32_t*>(u.dibBits);
                const size_t row=size_t(geo.topY+geo.h*.5f)*u.canvasPxW;
                std::vector<uint32_t> out;
                for(int xx=int(geo.cx)-125;xx<int(geo.cx)+125;++xx)out.push_back(pixels[row+xx]);
                return out;
            };
            (void)sampleGlass(clear,false,texture.Get());auto k1=mc.liquidBaseOpticalKey;bool b1=bool(mc.liquidBaseBmp)&&bool(mc.liquidFinalBmp);
            auto pixels1=band();
            (void)sampleGlass(zoom,false,texture.Get());auto k2=mc.liquidBaseOpticalKey;
            auto pixels2=band();int changed=0;
            for(size_t i=0;i<pixels1.size();++i)changed+=pixels1[i]!=pixels2[i];
            printf("MAGNIFY changed %d/250 actual rendered backdrop pixels\n",changed);
            test(b1&&mc.liquidBaseBmp&&mc.liquidFinalBmp&&k1!=0&&k2!=k1&&changed>40,"sampled-backdrop magnification changes pixels and cache key");
            cfg.clearGlassTint=20;auto tintOnly=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.45f,172.f,&u);
            (void)sampleGlass(tintOnly,false,texture.Get());
            test(mc.liquidBaseOpticalKey==k2,"tint-only change preserves sampled backdrop base cache");
            cfg.clearGlassTint=15;
            // Hold magnification and highlights constant; refraction alone changes near-edge sampled pixels.
            cfg.clearGlassMagnify=100;cfg.clearGlassSpecular=0;cfg.clearGlassRefraction=0;
            auto flat=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.45f,172.f,&u);
            (void)sampleGlass(flat,false,texture.Get());
            auto edgeBand=[&](){
              const auto* pixels=static_cast<const uint32_t*>(u.dibBits);std::vector<uint32_t> out;
              for(int yy=int(geo.topY+geo.h*.3f);yy<int(geo.topY+geo.h*.7f);++yy)
                for(int xx=int(geo.left)+1;xx<int(geo.left)+14;++xx)out.push_back(pixels[yy*u.canvasPxW+xx]);
              return out;
            };
            auto edge1=edgeBand();auto edgeBase=mc.liquidBaseOpticalKey;cfg.clearGlassRefraction=80;
            auto bent=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,true,false,.45f,172.f,&u);
            (void)sampleGlass(bent,false,texture.Get());auto edge2=edgeBand();int edgeDiff=0;
            for(size_t i=0;i<edge1.size();++i)edgeDiff+=edge1[i]!=edge2[i];
            printf("REFRACTION changed %d actual edge pixels\n",edgeDiff);
            test(bool(mc.liquidFinalBmp)&&edgeDiff>10&&mc.liquidBaseOpticalKey==edgeBase,"edge refraction changes pixels without rebaking base");
        }else{printf("SKIP sampled bitmap could not be created\n");}
    }else printf("SKIP sampled-backdrop D2D effects: fixture DCRenderTarget has no device context\n");
    cfg.clearGlassRealOptics=false;u.activeBackdropKind=BackdropProviderKind::None;cfg.alternatePreset=P::Original;cfg.clearGlassMagnify=112;cfg.clearGlassSpecular=70;cfg.clearGlassRefraction=80;
    test(cfg.appearanceTint==20&&ResolveEffectiveTheme(u,cfg)==T::Mica,"Clear controls leave saved original theme and tint unchanged");
    // Settings menu: real hit targets, including the existing reduced motion controls.
    using namespace GearSettings;
    view=std::make_unique<View>();auto& v=*view;v.owner=&u;v.page=3;v.focusIndex=1;
    WNDCLASSW wc{};wc.lpfnWndProc=GearSettings::proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"JunkiMaterialPresetQA";
    if(!RegisterClassW(&wc))return 4;
    HWND h=CreateWindowExW(0,wc.lpszClassName,L"QA",WS_POPUP,0,0,654,584,nullptr,nullptr,wc.hInstance,nullptr);
    if(!h)return 5;
    StudioData::current[L"appearance.glass"]=L"1";StudioData::current[L"appearance.islandStyle"]=L"notch";
    StudioData::current[L"appearance.reducedMotion"]=L"auto";StudioData::current[L"materials.alternatePreset"]=L"original";
    for(float scale:{1.f,1.25f,1.5f})for(auto lang:{UiLang::En,UiLang::Vi}){
        cfg.resolvedLang=lang;g_settings=cfg;v.dpi=scale;
        SetWindowPos(h,nullptr,0,0,v.px(654),v.px(584),SWP_NOZORDER|SWP_NOACTIVATE);
        v.go(3);v.draw();
        auto findTarget=[&](const wchar_t* key,const wchar_t* val){
            return std::find_if(v.targets.begin(),v.targets.end(),[&](const auto& t){return t.key==key&&t.value==val;});
        };
        const auto entry=findTarget(L"detail",L"17");
        const auto reduced=findTarget(L"appearance.reducedMotion",L"auto");
        bool valid=entry!=v.targets.end()&&reduced!=v.targets.end()&&reduced->r.bottom<=v.px(584);
        if(entry!=v.targets.end()){auto target=*entry;v.apply(target);Sleep(350);v.draw();}
        valid&=v.detail==17;
        for(auto key:{L"original",L"wac_matte",L"wac_frosted",L"wac_clear_glass"}){
            auto t=findTarget(L"materials.alternatePreset",key);
            if(t==v.targets.end()){valid=false;continue;}
            const RECT r=t->r;const auto idx=v.find({(r.left+r.right)/2,(r.top+r.bottom)/2});
            valid&=r.left>=0&&r.right<=v.px(654)&&r.top>=0&&r.bottom<=v.px(584)&&idx>=0&&v.targets[idx].key==L"materials.alternatePreset"&&v.targets[idx].value==key;
        }
        if(scale==1.f&&lang==UiLang::En){
            HBITMAP bmp=(HBITMAP)GetCurrentObject(v.frame.dc,OBJ_BITMAP);BITMAP bm{};GetObjectW(bmp,sizeof bm,&bm);GdiFlush();
            BITMAPINFO bi{};bi.bmiHeader={40,bm.bmWidth,-bm.bmHeight,1,32,BI_RGB,0,0,0,0,0};
            std::vector<BYTE> data(4*bm.bmWidth*bm.bmHeight);
            if(GetDIBits(v.frame.dc,bmp,0,bm.bmHeight,data.data(),&bi,DIB_RGB_COLORS)){
                BITMAPFILEHEADER fh{0x4d42,DWORD(54+data.size()),0,0,54};auto f=fopen("material-presets.bmp","wb");
                if(f){fwrite(&fh,14,1,f);fwrite(&bi.bmiHeader,40,1,f);fwrite(data.data(),data.size(),1,f);fclose(f);}
            }
        }
        cfg.alternatePreset=P::ClearGlass;g_settings=cfg;v.draw();
        if(scale==1.f&&lang==UiLang::En){
            HBITMAP bmp=(HBITMAP)GetCurrentObject(v.frame.dc,OBJ_BITMAP);BITMAP bm{};GetObjectW(bmp,sizeof bm,&bm);GdiFlush();
            BITMAPINFO bi{};bi.bmiHeader={40,bm.bmWidth,-bm.bmHeight,1,32,BI_RGB,0,0,0,0,0};
            std::vector<BYTE> data(4*bm.bmWidth*bm.bmHeight);
            if(GetDIBits(v.frame.dc,bmp,0,bm.bmHeight,data.data(),&bi,DIB_RGB_COLORS)){
                BITMAPFILEHEADER fh{0x4d42,DWORD(54+data.size()),0,0,54};auto f=fopen("clear-glass-settings.bmp","wb");
                if(f){fwrite(&fh,14,1,f);fwrite(&bi.bmiHeader,40,1,f);fwrite(data.data(),data.size(),1,f);fclose(f);}
            }
        }
        for(auto key:{L"materials.clearGlassTint",L"materials.clearGlassSpecular",L"materials.clearGlassRefraction",L"materials.clearGlassMagnify"}){
            auto t=std::find_if(v.targets.begin(),v.targets.end(),[&](const auto& target){return target.key==key;});
            valid&=t!=v.targets.end()&&t->r.bottom<=v.px(584)&&t->r.top>=0;
        }
        for(auto key:{L"materials.clearGlassRenderer",L"materials.clearGlassCaptureExcludedOptIn"}){
            auto t=std::find_if(v.targets.begin(),v.targets.end(),[&](const auto& target){return target.key==key;});
            valid&=t!=v.targets.end()&&t->r.bottom<=v.px(584)&&t->r.top>=0;
        }
        // Auto, discrete GPU and CPU must each expose a distinct actionable
        // persisted value with a non-overlapping, visible hit rectangle.
        std::array<RECT,3> rendererRects{};bool rendererHits=true;
        for(int option=0;option<3;++option){
            auto t=findTarget(L"materials.clearGlassRenderer",std::to_wstring(option).c_str());
            if(t==v.targets.end()){rendererHits=false;continue;}
            const RECT rr=t->r;rendererRects[option]=rr;
            const auto hit=v.find({(rr.left+rr.right)/2,(rr.top+rr.bottom)/2});
            rendererHits&=rr.right>rr.left&&rr.bottom>rr.top&&rr.left>=0&&rr.right<=v.px(654)&&rr.top>=0&&rr.bottom<=v.px(584)&&hit>=0&&v.targets[hit].key==L"materials.clearGlassRenderer"&&v.targets[hit].value==std::to_wstring(option);
        }
        for(int i=0;i<3;++i)for(int j=i+1;j<3;++j){RECT overlap{};rendererHits&=!IntersectRect(&overlap,&rendererRects[i],&rendererRects[j]);}
        valid&=rendererHits;
        auto realControl=std::find_if(v.targets.begin(),v.targets.end(),[](const auto& t){return t.key==L"materials.clearGlassCaptureExcludedOptIn";});
        valid&=std::none_of(v.targets.begin(),v.targets.end(),[](const auto& t){return t.key==L"materials.clearGlassStreamCompatibility"||t.key==L"materials.clearGlassRealOptics";});
        valid&=realControl!=v.targets.end()&&realControl->r.bottom<=v.px(584)&&realControl->r.top>=0;
        auto glassControl=std::find_if(v.targets.begin(),v.targets.end(),[](const auto& t){return t.key==L"appearance.glass";});
        valid&=glassControl!=v.targets.end()&&glassControl->r.bottom<=v.px(584);
        cfg.alternatePreset=P::Frosted;g_settings=cfg;v.draw();
        glassControl=std::find_if(v.targets.begin(),v.targets.end(),[](const auto& t){return t.key==L"appearance.glass";});
        valid&=glassControl!=v.targets.end()&&glassControl->r.bottom<=v.px(584);
        cfg.alternatePreset=P::Original;g_settings=cfg;
        v.back();valid&=v.detail==0&&v.page==3;
        printf("%s settings presets and old controls at %d%% %s\n",valid?"PASS":"FAIL",int(scale*100),lang==UiLang::En?"EN":"VI");fail+=!valid;
    }
    DestroyWindow(h);
    return count==48&&fail==0?0:1;
}
