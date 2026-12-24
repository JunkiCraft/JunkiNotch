#include "../junkinotch.wh.cpp"
#include <cstdio>
#include <chrono>
#include <numeric>
static LRESULT CALLBACK WacNeutral236FixtureProc(HWND w,UINT m,WPARAM wp,LPARAM lp){if(m==WM_NCHITTEST)return HTTRANSPARENT;return DefWindowProcW(w,m,wp,lp);}
static int WacNeutral236Fixture(){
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
    const auto inst=GetModuleHandleW(nullptr);WNDCLASSW wc{};wc.lpfnWndProc=WacNeutral236FixtureProc;wc.hInstance=inst;wc.lpszClassName=L"JunkiWacNeutral236Synthetic";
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
    // Intentionally do not create synthetic worker until after neutral no-source checks.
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
    auto neutral=[&](const MaterialGeometry& g){
        const auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,g.h,&u);
        return RenderWacClearNeutral(u,c,g,mp);
    };
    auto sourceRender=[&](const MaterialGeometry& g){
        const auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,g.h,&u);
        return RenderWacClearShader(u,c,g,mp,u.backdrop.snapBmp.Get(),u.backdrop.snapGen);
    };
    auto validate=[&](const MaterialGeometry& g,const std::vector<uint32_t>& frame,float tint){
        if(frame.size()!=size_t(w)*h)return false;
        const int expectedAlpha=int(std::lround(tint*255.f));
        unsigned inside=0,badAlpha=0,partial=0,outside=0,premul=0,earLeft=0,earRight=0;
        for(int y=0;y<h;++y)for(int x=0;x<w;++x){
            const auto px=frame[size_t(y)*w+x];const int a=int(px>>24);
            const float dx=(x+.5f)/g.dpiScale,dy=(y+.5f)/g.dpiScale;float nx=0,ny=0;
            const float dist=EvalMaterialSdf(dx,dy,g,true,nx,ny)*g.dpiScale;
            if(dist<-2.f){
                ++inside;badAlpha+=std::abs(a-expectedAlpha)>2;
                earLeft+=dx<g.left&&a>0;earRight+=dx>g.right&&a>0;
            }
            partial+=a>0&&a<expectedAlpha-2;
            outside+=a>0&&dist>1.5f;
            for(int shift:{0,8,16})premul+=int((px>>shift)&255)>a;
        }
        printf("NEUTRAL_PIXELS style=%s alpha=%d inside=%u badAlpha=%u partial=%u farOutside=%u premul=%u ears=%u/%u\n",
            g.isNotch?"classic":"floating",expectedAlpha,inside,badAlpha,partial,outside,premul,earLeft,earRight);
        return inside>100&&badAlpha==0&&partial>10&&outside==0&&premul==0&&
            (!g.isFlushNotch||(earLeft>0&&earRight>0));
    };
    c.clearGlassTint=15;c.clearGlassSpecular=0;c.clearGlassRefraction=80;c.clearGlassMagnify=112;
    std::vector<uint32_t> frames[2];
    for(int style=0;style<2;++style){
        c.islandStyle=style?JunkiNotchStyle::Notch:JunkiNotchStyle::Pill;
        const auto g=geometry(430.4f,179.7f,false);
        const auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,g.h,&u);
        check(!u.backdrop.worker&&!u.backdrop.snapBmp&&!u.backdrop.hasFrame,
              "neutral starts without worker, snapshot or uploaded source");
        check(!sourceRender(g),"source render refuses absent ROI");
        const bool ok=neutral(g);frames[style]=ok?read():std::vector<uint32_t>{};
        check(ok&&validate(g,frames[style],mp.tintOpacity),"actual neutral pass renders selected sheer tint and antialiased silhouette without source");
        c.clearGlassSpecular=70;
        const bool rimOk=neutral(g);const auto rim=rimOk?read():std::vector<uint32_t>{};
        unsigned topMax=0,bottomMax=0,sideMax=0,earMax=0,badPremul=0;
        if(rim.size()==size_t(w)*h){
            for(int y=0;y<h;++y)for(int x=0;x<w;++x){
                const auto px=rim[size_t(y)*w+x];const unsigned a=px>>24;
                const float dx=(x+.5f)/g.dpiScale,dy=(y+.5f)/g.dpiScale;
                for(int shift:{0,8,16})badPremul+=((px>>shift)&255)>a;
                if(std::abs(dx-g.cx)<20.f){
                    if(dy>=g.topY&&dy<g.topY+10.f)topMax=std::max(topMax,a);
                    if(dy>g.bottom-10.f&&dy<=g.bottom)bottomMax=std::max(bottomMax,a);
                }
                if(std::abs(dy-(g.topY+g.h*.5f))<12.f&&dx>=g.left&&dx<g.left+10.f)sideMax=std::max(sideMax,a);
                if(g.isFlushNotch&&(dx<g.left||dx>g.right)&&dy>=g.topY&&dy<g.topY+g.earR)earMax=std::max(earMax,a);
            }
        }
        printf("NEUTRAL_RIM style=%s top=%u bottom=%u side=%u premul=%u\n",style?"classic":"floating",topMax,bottomMax,sideMax,badPremul);
        check(rimOk&&rim!=frames[style]&&bottomMax>sideMax&&(!g.isFlushNotch?(topMax>sideMax&&topMax>=bottomMax):earMax>sideMax)&&badPremul==0,
              "neutral directional rim highlights Floating top/bottom or Classic ears/bottom, not vertical side");
        c.clearGlassSpecular=0;
        c.clearGlassRealOptics=false;check(!neutral(g),"capture-visible mode cannot select exact neutral GPU fallback");c.clearGlassRealOptics=true;
        c.clearGlassRenderer=ClearGlassRenderer::CpuGdi;check(!neutral(g),"CPU mode cannot select exact neutral GPU fallback");c.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;
    }
    // Upload intentionally high-contrast synthetic source. The neutral path must ignore
    // both packet contents and a stale GPU texture, not just render an empty source.
    c.islandStyle=JunkiNotchStyle::Notch;
    u.backdrop.worker=std::make_shared<ClearDxgiWorker>(u.hwnd,u.hMon,17,u.clearGpu.visualHwnd);
    check(adopt(255),"verified synthetic poison packet uploaded to original source pipeline");
    const auto classic=geometry(430.4f,179.7f,false);
    check(sourceRender(classic),"source renderer still accepts a valid synthetic ROI");
    ++u.backdrop.snapGen;
    check(!sourceRender(classic),"source renderer rejects mismatched publication generation");
    check(neutral(classic)&&read()==frames[1],"Classic neutral output ignores stale uploaded texture exactly");
    c.islandStyle=JunkiNotchStyle::Pill;
    const auto pill=geometry(430.4f,179.7f,false);
    check(!sourceRender(pill),"Floating source renderer also rejects stale publication");
    check(neutral(pill)&&read()==frames[0],"Floating neutral output ignores stale uploaded texture exactly");
    --u.backdrop.snapGen;auto worker=u.backdrop.worker;
    worker->mailbox.advanceMask(true);
    check(!sourceRender(pill),"source path rejects stale mask before any readback");
    check(neutral(pill)&&read()==frames[0],"geometry-only neutral remains independent of old mask content");
    check(RefreshClearDxgiWorkerEpoch(u)&&!u.backdrop.hasFrame&&!u.backdrop.snapBmp,
          "mask epoch refresh purges prior unsafe ROI");
    c.islandStyle=JunkiNotchStyle::Notch;
    check(neutral(classic)&&read()==frames[1],"Classic neutral after purge is visually identical to cold start");
    PurgeClearDxgiBackdrop(u);
    check(!u.backdrop.worker&&!sourceRender(classic)&&neutral(classic),"purge leaves only source-free neutral fallback eligible");
    stage.Reset();bb.Reset();d3d.Reset();cleanup();
    printf("WAC_NEUTRAL236_RESULT passes=%d failures=%d\n",passes,failures);
    return failures?1:0;
}
int main(){return WacNeutral236Fixture();}
