#include "../junkinotch.wh.cpp"
#include <cstdio>
#include <chrono>
#include <numeric>
static LRESULT CALLBACK ClassicWac235FixtureProc(HWND w,UINT m,WPARAM wp,LPARAM lp){if(m==WM_NCHITTEST)return HTTRANSPARENT;return DefWindowProcW(w,m,wp,lp);}
static int ClassicWac235Fixture(){
    int failures=0,passes=0;
    auto check=[&](bool b,const char* s){printf("%s %s\n",b?"PASS":"FAIL",s);failures+=!b;passes+=b;return b;};
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    ModSettings c;c.theme=JunkiNotchTheme::LiquidGlass;c.themeAppearance=ThemeAppearance::Dark;c.alternatePreset=AlternateMaterialPreset::ClearGlass;
    c.topOffset=0;c.appearanceGlass=true;c.liveBackdrop=true;c.clearGlassRealOptics=true;c.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;
    c.islandStyle=JunkiNotchStyle::Notch;c.islandOpacity=100;c.companionEnabled=false;c.clearGlassMagnify=100;
    c.clearGlassTint=0;c.clearGlassSpecular=0;c.clearGlassRefraction=0;c.lyricsCompactEnabled=false;c.islandScale=100;
    u.systemTransparencyEnabled=true;u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;
    u.studioSample=true;u.studioRasterScale=1;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();QueryPerformanceFrequency(&u.qpcFreq);
    if(!check(InitD2DResources(u)&&EnsureRenderSurface(u,c),"Wac fixture base surface initialized"))return 1;
    const auto inst=GetModuleHandleW(nullptr);WNDCLASSW wc{};wc.lpfnWndProc=ClassicWac235FixtureProc;wc.hInstance=inst;wc.lpszClassName=L"JunkiClassicWac235Synthetic";
    if(!check(RegisterClassW(&wc)!=0,"owned synthetic fixture window class"))return 1;
    u.lastWinX=-30000;u.lastWinY=-30000;
    u.hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,
        u.lastWinX,u.lastWinY,u.canvasPxW,u.canvasPxH,nullptr,nullptr,inst,nullptr);
    u.inputHwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,
        u.lastWinX,u.lastWinY,u.canvasPxW,u.canvasPxH,nullptr,nullptr,inst,nullptr);
    auto cleanup=[&]{DestroyRenderSurface(u);if(u.hwnd){SetWindowDisplayAffinity(u.hwnd,WDA_NONE);DestroyWindow(u.hwnd);}if(u.inputHwnd)DestroyWindow(u.inputHwnd);
        u.hwnd=nullptr;u.inputHwnd=nullptr;UnregisterClassW(wc.lpszClassName,inst);};
    if(!check(u.hwnd&&u.inputHwnd&&BlankClearGpuCoordinator(u),"offscreen fixture coordinator blanked")){cleanup();return 1;}
    ShowWindow(u.hwnd,SW_SHOWNOACTIVATE);
    u.appliedDisplayAffinity=WDA_EXCLUDEFROMCAPTURE;u.displayAffinityExcluded=true;
    if(!check(SetWindowDisplayAffinity(u.hwnd,WDA_EXCLUDEFROMCAPTURE)&&VerifyDxgiExclusion(u.hwnd),"offscreen coordinator excluded")){cleanup();return 1;}
    u.studioSample=false;u.surfaceDirty=true;
    const bool switched=EnsureRenderSurface(u,c)&&u.clearGpu.active;
    if(!check(switched&&u.clearGpu.wacShader&&u.clearGpu.wacRtv&&VerifyClearDxgiExclusion(u),"production dGPU allocator creates exact Wac pipeline and both HWND affinity")){cleanup();return 1;}
    const int w=u.canvasPxW,h=u.canvasPxH;
    // No screen imagery; subsequent test data are synthetic only.
    printf("WAC_INTEGRATION size=%dx%d\n",w,h);
    // Synthetic mailbox, no worker thread or Desktop Duplication session.
    u.lastWinX=-30000;u.lastWinY=-30000;u.hMon=MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);
    u.activeBackdropKind=BackdropProviderKind::DesktopDuplication;
    u.backdrop.boundMon=u.hMon;u.backdrop.stageW=w;u.backdrop.stageH=h;
    u.backdrop.outRect={u.lastWinX,u.lastWinY,u.lastWinX+w,u.lastWinY+h};
    u.backdrop.worker=std::make_shared<ClearDxgiWorker>(u.hwnd,u.hMon,17,u.clearGpu.visualHwnd);
    ShowWindow(u.hwnd,SW_SHOWNOACTIVATE);
    ComPtr<ID3D11Texture2D> bb;ComPtr<ID3D11Texture2D> stage;ComPtr<ID3D11DeviceContext> d3d;
    if(!check(SUCCEEDED(u.clearGpu.swap->GetBuffer(0,__uuidof(ID3D11Texture2D),bb.PutVoid())),"composition backbuffer available")){cleanup();return 1;}
    D3D11_TEXTURE2D_DESC td{};bb->GetDesc(&td);td.Usage=D3D11_USAGE_STAGING;td.BindFlags=0;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;td.MiscFlags=0;
    u.clearGpu.device->GetImmediateContext(d3d.Put());
    if(!check(d3d&&SUCCEEDED(u.clearGpu.device->CreateTexture2D(&td,nullptr,stage.Put())),"synthetic swap readback created")){cleanup();return 1;}
    auto pattern=[](int x,int y,int variant){return 0xff000000u|uint32_t((x*3+y*2+variant*31)&255)<<16|uint32_t((x+y*5+variant*53)&255)<<8|uint32_t(((x/12+y/12+variant)&1)?220:32);};
    auto geometry=[&](float width,float height,bool compact){
        u.mode=compact?JunkiNotchVisualMode::Compact:JunkiNotchVisualMode::Expanded;
        u.spW.Snap(width);u.spH.Snap(height);u.spBotR.Snap(24.f);u.spAlpha.Snap(1.f);
        return ComputeMaterialGeometry(u,c);
    };
    const auto expanded=geometry(430.4f,179.7f,false);
    const auto roi=RequiredClearDxgiRegion(u,expanded,true,48.f);
    if(!check(roi.right>roi.left&&roi.bottom>roi.top,"production target requires bounded ROI")){cleanup();return 1;}
    auto adopt=[&](int variant){
        auto& worker=*u.backdrop.worker;ClearDxgiPacket p;
        p.generation=worker.generation;p.maskEpoch=worker.mailbox.maskEpoch();p.masked=worker.mailbox.masked();
        p.originX=u.lastWinX;p.originY=u.lastWinY;p.canvasW=w;p.canvasH=h;p.roi=roi;p.luma=.45f;
        const int width=p.roi.right-p.roi.left,height=p.roi.bottom-p.roi.top;
        p.pixels.resize(size_t(width)*height*4);
        for(int y=0;y<height;++y)for(int x=0;x<width;++x){const auto px=pattern(x+p.roi.left,y+p.roi.top,variant);std::memcpy(p.pixels.data()+(size_t(y)*width+x)*4,&px,4);}
        return worker.mailbox.publish(std::move(p))&&AdoptClearDxgiPacket(u)&&u.backdrop.hasFrame&&u.backdrop.snapBmp;
    };
    auto read=[&](){
        d3d->CopyResource(stage.Get(),bb.Get());D3D11_MAPPED_SUBRESOURCE m{};
        if(FAILED(d3d->Map(stage.Get(),0,D3D11_MAP_READ,0,&m)))return std::vector<uint32_t>{};
        std::vector<uint32_t> p(size_t(w)*h);for(int y=0;y<h;++y)std::memcpy(p.data()+size_t(y)*w,static_cast<uint8_t*>(m.pData)+size_t(y)*m.RowPitch,w*4);
        d3d->Unmap(stage.Get(),0);return p;
    };
    auto shader=[&](const MaterialGeometry& g){
        const auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,g.h,&u);
        return RenderWacClearShader(u,c,g,mp,u.backdrop.snapBmp.Get(),u.backdrop.snapGen);
    };
    auto d2dMask=[&](const MaterialGeometry& g){
        auto* shape=GetCachedBodyGeometry(u,g);if(!shape||!u.matCache.brScratch)return std::vector<uint32_t>{};
        u.rt->BeginDraw();u.rt->SetTransform(D2D1::Matrix3x2F::Scale(g.dpiScale,g.dpiScale));
        u.rt->Clear(D2D1::ColorF(0,0,0,0));u.matCache.brScratch->SetColor(D2D1::ColorF(1.f,1.f,1.f,1.f));
        u.rt->FillGeometry(shape,u.matCache.brScratch.Get());
        if(FAILED(u.rt->EndDraw()))return std::vector<uint32_t>{};
        return read();
    };
    check(u.clearGpu.wacShader->supportsClassic(),"separate Classic pixel shader initialized on production dGPU pipeline");
    check(expanded.isFlushNotch&&expanded.earR>.5f,"actual Classic shape includes concave shoulders");
    check(adopt(0),"production mailbox adopts owned synthetic Classic ROI");
    auto checkShape=[&](const MaterialGeometry& g,int variant){
        if(!shader(g))return false;
        const auto frame=read(),mask=d2dMask(g);
        if(frame.size()!=size_t(w)*h||mask.size()!=frame.size())return false;
        unsigned opaqueOutside=0,farOutside=0,missingCore=0,badPremul=0,partial=0,earLeft=0,earRight=0,badSource=0;
        unsigned edgeN=0;double alphaError=0;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            const auto idx=size_t(y)*w+x;const auto rgba=frame[idx];const unsigned a=rgba>>24,b=mask[idx]>>24;
            const float dipX=(x+.5f)/g.dpiScale,dipY=(y+.5f)/g.dpiScale;float nx=0,ny=0;
            const float dist=EvalMaterialSdf(dipX,dipY,g,true,nx,ny)*g.dpiScale;
            partial+=a>0&&a<255;
            for(int shift:{0,8,16})badPremul+=((rgba>>shift)&255)>a;
            opaqueOutside+=a>=250&&b==0;
            farOutside+=a>0&&dist>1.5f;
            if(b>=250&&dist<-1.5f){
                missingCore+=a<250;
                auto expected=pattern(x,y,variant);bool sourceExact=true;
                for(int shift:{0,8,16,24})sourceExact&=std::abs(int((rgba>>shift)&255)-int((expected>>shift)&255))<=2;
                badSource+=!sourceExact;
                earLeft+=dipX<g.left;earRight+=dipX>g.right;
            }
            if((a>0&&a<255)||(b>0&&b<255)){++edgeN;alphaError+=std::abs(int(a)-int(b));}
        }
        printf("CLASSIC_PIXELS %.2fx%.2f ears=%u/%u partial=%u coreMissing=%u sourceMismatch=%u outsideOpaque=%u farOutside=%u premul=%u edgeMeanError=%.2f\n",
               g.w,g.h,earLeft,earRight,partial,missingCore,badSource,opaqueOutside,farOutside,badPremul,edgeN?alphaError/edgeN:0.);
        return g.isFlushNotch&&earLeft>0&&earRight>0&&partial>20&&missingCore==0&&badSource==0&&opaqueOutside==0&&farOutside==0&&badPremul==0&&edgeN>0&&alphaError/edgeN<75.;
    };
    check(checkShape(expanded,0),"production Classic shader covers concave ears and antialiased body vs D2D geometry");
    auto compact=geometry(193.35f,36.75f,true);
    check(checkShape(compact,0),"compact Classic shader preserves left/right shoulder coverage and clean alpha");
    auto expanded2=geometry(430.4f,179.7f,false);
    check(shader(expanded2),"neutral Classic source render");
    const auto neutral=read();
    c.clearGlassRefraction=80;c.clearGlassTint=0;c.clearGlassSpecular=0;c.clearGlassMagnify=100;
    check(shader(expanded2),"Classic refraction uses same verified synthetic source");
    const auto refracted=read();unsigned changed=0,changedEar=0,centerChanges=0;
    if(neutral.size()==size_t(w)*h&&refracted.size()==neutral.size()){
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            const size_t idx=size_t(y)*w+x;
            if((neutral[idx]>>24)<250||(refracted[idx]>>24)<250)continue;
            const float dx=(x+.5f)/expanded2.dpiScale,dy=(y+.5f)/expanded2.dpiScale;
            const bool changedRgb=(neutral[idx]&0xffffff)!=(refracted[idx]&0xffffff);
            changed+=changedRgb;changedEar+=changedRgb&&(dx<expanded2.left||dx>expanded2.right);
            if(std::abs(dx-expanded2.cx)<4&&std::abs(dy-expanded2.topY-expanded2.h*.5f)<4)centerChanges+=changedRgb;
        }
    }
    printf("CLASSIC_REFRACT changed=%u ears=%u center=%u\n",changed,changedEar,centerChanges);
    check(changed>100&&changedEar>0&&centerChanges==0,"Classic optical refraction bends source at body and ear rims, not neutral center");
    c.clearGlassRefraction=0;
    const RECT fullValid=u.backdrop.validCanvasPxRc;
    u.backdrop.validCanvasPxRc.left=int(std::ceil(expanded2.left*expanded2.dpiScale));
    check(!shader(expanded2),"Classic body coverage rejects ROI missing left shoulder");
    u.backdrop.validCanvasPxRc=fullValid;u.backdrop.validCanvasPxRc.right=int(std::floor(expanded2.right*expanded2.dpiScale));
    check(!shader(expanded2),"Classic body coverage rejects ROI missing right shoulder");
    u.backdrop.validCanvasPxRc=fullValid;
    ++u.backdrop.snapGen;check(!shader(expanded2),"Classic source generation mismatch rejects old texture");--u.backdrop.snapGen;
    auto worker=u.backdrop.worker;worker->mailbox.advanceMask(true);
    check(!shader(expanded2)&&RefreshClearDxgiWorkerEpoch(u)&&!u.backdrop.hasFrame,"Classic rejects old mask epoch and clears prior ROI");
    check(adopt(1)&&checkShape(expanded2,1),"Classic resumes only with new verified synthetic epoch");
    c.clearGlassRealOptics=false;check(!shader(expanded2),"capture-visible mode cannot silently use Classic readback");c.clearGlassRealOptics=true;
    c.islandStyle=JunkiNotchStyle::Pill;auto pill=geometry(193.35f,36.75f,true);
    check(!pill.isNotch&&pill.earR==0&&shader(pill),"Floating unchanged: existing production Wac shader still renders");
    const auto floating=read();const int cx=int(pill.cx*pill.dpiScale),cy=int((pill.topY+pill.h*.5f)*pill.dpiScale);
    check(floating.size()==size_t(w)*h&&floating[size_t(cy)*w+cx]==pattern(cx,cy,1),"Floating unchanged: exact neutral center source after Classic toggle");
    PurgeClearDxgiBackdrop(u);check(!shader(pill)&&!u.backdrop.worker&&!u.backdrop.hasFrame,"purge rejects both Classic/Floating old packets");
    // Classic exact mode shares Wac's coherent springs, while the original
    // Floating and all non-exact Classic/legacy themes keep their routes.
    auto motionOwner=std::make_unique<JunkiNotchUiController>();auto& motion=*motionOwner;
    ModSettings mc;mc.islandStyle=JunkiNotchStyle::Notch;mc.appearanceGlass=true;mc.alternatePreset=AlternateMaterialPreset::ClearGlass;
    mc.clearGlassRealOptics=true;mc.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;mc.liveBackdrop=true;mc.motionStyle=0;
    motion.mode=JunkiNotchVisualMode::Expanded;motion.spW.Snap(150);motion.spH.Snap(30);motion.spBotR.Snap(15);motion.spAlpha.Snap(0);
    motion.spW.t=396;motion.spH.t=172;motion.spBotR.t=28;motion.spAlpha.t=1;
    auto ew=motion.spW,eh=motion.spH,er=motion.spBotR,ea=motion.spAlpha;
    AdvanceWacPillShapeChannel(ew,1.f/144,0);AdvanceWacPillShapeChannel(eh,1.f/144,0);AdvanceWacPillShapeChannel(er,1.f/144,0);AdvanceWacContentMorph(ea,1.f/144,0);
    check(UsesWacClearShapeMotion(motion,mc)&&!UsesWacPillShapeMotion(motion,mc),"Classic exact mode uses coherent Wac shape without modifying original Pill predicate");
    AdvanceJunkiNotchShape(motion,mc,1.f/144,true,true);
    check(std::abs(ew.x-motion.spW.x)<.0001f&&std::abs(eh.x-motion.spH.x)<.0001f&&std::abs(er.x-motion.spBotR.x)<.0001f,"Classic dispatcher advances width height and radius with Wac springs");
    check(WantsWacContentMorph(motion,mc)&&std::abs(ea.x-motion.spAlpha.x)<.0001f,"Classic exact mode uses source content morph");
    mc.clearGlassRealOptics=false;check(!UsesWacClearShapeMotion(motion,mc)&&!WantsWacContentMorph(motion,mc),"capture-visible Classic preserves old motion");
    mc.clearGlassRealOptics=true;mc.alternatePreset=AlternateMaterialPreset::Original;check(!UsesWacClearShapeMotion(motion,mc)&&!WantsWacContentMorph(motion,mc),"legacy Classic themes remain unchanged");
    stage.Reset();bb.Reset();d3d.Reset();cleanup();
    printf("CLASSIC_WAC235_RESULT passes=%d failures=%d\n",passes,failures);
    return failures?1:0;
}
int main(){return ClassicWac235Fixture();}
