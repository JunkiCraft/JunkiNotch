#include "../junkinotch.wh.cpp"
#include <cstdio>
#include <chrono>
#include <numeric>
static LRESULT CALLBACK OpticsRecovery240FixtureProc(HWND w,UINT m,WPARAM wp,LPARAM lp){if(m==WM_NCHITTEST)return HTTRANSPARENT;return DefWindowProcW(w,m,wp,lp);}
static int OpticsRecovery240Fixture(){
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
    const auto inst=GetModuleHandleW(nullptr);WNDCLASSW wc{};wc.lpfnWndProc=OpticsRecovery240FixtureProc;wc.hInstance=inst;wc.lpszClassName=L"JunkiOpticsRecovery240Synthetic";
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

    auto maxDiff=[](const std::vector<uint32_t>& a,const std::vector<uint32_t>& b){
        if(a.size()!=b.size()||a.empty())return 999u;
        unsigned maximum=0;for(size_t i=0;i<a.size();++i)for(int shift:{0,8,16,24})maximum=std::max(maximum,unsigned(std::abs(int((a[i]>>shift)&255)-int((b[i]>>shift)&255))));
        return maximum;
    };
    auto compareMix=[&](const std::vector<uint32_t>& neutralFrame,const std::vector<uint32_t>& exactFrame,const std::vector<uint32_t>& mixed,float t){
        if(mixed.size()!=size_t(w)*h||mixed.size()!=neutralFrame.size()||mixed.size()!=exactFrame.size())return false;
        unsigned maxDelta=0,premul=0,count=0;
        for(size_t i=0;i<mixed.size();++i){
            const int a=int(mixed[i]>>24);
            for(int shift:{0,8,16,24}){
                const int actual=int((mixed[i]>>shift)&255);
                const int expected=int(std::lround((1.f-t)*float((neutralFrame[i]>>shift)&255)+t*float((exactFrame[i]>>shift)&255)));
                maxDelta=std::max(maxDelta,unsigned(std::abs(actual-expected)));
                premul+=shift!=24&&actual>a;
            }
            count+=neutralFrame[i]!=exactFrame[i];
        }
        printf("OPTICS_RECOVERY_MIX weight=%.2f pixelsChanged=%u maxChannelDelta=%u premulErrors=%u\n",t,count,maxDelta,premul);
        return count>100&&maxDelta<=2&&premul==0;
    };
    c.clearGlassTint=15;c.clearGlassSpecular=70;c.clearGlassRefraction=80;c.clearGlassMagnify=112;
    check(u.clearGpu.wacShader->supportsRecovery(),"production GPU supports separate neutral/fresh premultiplied blend path");
    u.backdrop.worker=std::make_shared<ClearDxgiWorker>(u.hwnd,u.hMon,37,u.clearGpu.visualHwnd);
    auto worker=u.backdrop.worker;
    auto keyNow=[&](){return junki_wac::PacketKey{worker->generation,u.backdrop.workerEpoch,u.lastWinX,u.lastWinY,w,h,u.backdrop.snapGen};};
    auto exactGpu=[&](const MaterialGeometry& g,const junki_wac::PacketKey& key,const RECT& required,float mix){
        const auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,g.h,&u);
        const junki_wac::RoundedPillPx p{g.left*g.dpiScale,g.topY*g.dpiScale,g.w*g.dpiScale,g.h*g.dpiScale,g.botR*g.dpiScale,g.dpiScale,g.isFlushNotch&&g.earR>.5f?g.earR*g.dpiScale:0.f};
        const junki_wac::GlassStyle style{!mp.isLight,mp.tintOpacity,mp.specularStrength,mp.refractionStrength,mp.glassMagnification};
        return u.clearGpu.wacShader->render(u.clearGpu.wacRtv.Get(),key,required,p,style,mix);
    };
    for(int styleIndex=0;styleIndex<2;++styleIndex){
        c.islandStyle=styleIndex?JunkiNotchStyle::Notch:JunkiNotchStyle::Pill;
        const auto g=geometry(430.4f,179.7f,false);
        const RECT req=RequiredWacBodyRegion(u,g);
        check(adopt(123+styleIndex),"synthetic old high-contrast source published inside verified ROI");
        const auto oldKey=keyNow();
        check(exactGpu(g,oldKey,req,1.f),"old epoch exact rendering valid before mask transition");
        const auto oldFrame=read();
        if(styleIndex==0){
            const auto coldMp=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,g.h,&u);float coldMix=-1.f;
            check(RenderWacClearShader(u,c,g,coldMp,u.backdrop.snapBmp.Get(),u.backdrop.snapGen,&coldMix)&&coldMix==1.f&&read()==oldFrame&&!u.clearGpu.wacOpticsRecovery.moving(),"cold start uses full fresh exact render before any prior presentation");
        }
        u.clearGpu.wacShaderFramesPresented=1; // Synthetic prior successful exact presentation state.
        check(neutral(g),"pure source-free neutral reference renders");
        const auto neutralFrame=read();
        check(maxDiff(oldFrame,neutralFrame)>20,"poison source visibly differs from neutral reference");
        const bool mask=!worker->mailbox.masked();worker->mailbox.advanceMask(mask);
        check(!sourceRender(g),"production wrapper refuses old epoch immediately, before adopting new pixels");
        check(RefreshClearDxgiWorkerEpoch(u)&&!u.backdrop.hasFrame&&!u.backdrop.snapBmp,"mask epoch purges old CPU/GPU-backed snapshot before recovery");
        check(!exactGpu(g,oldKey,req,0.f)&&!exactGpu(g,oldKey,req,.5f)&&!exactGpu(g,oldKey,req,1.f),"invalid old key fails every blend weight, no retained texture access");
        check(neutral(g)&&read()==neutralFrame,"during mask gap only unchanged source-free geometry is available");
        check(adopt(7+styleIndex),"fresh sanitized synthetic ROI accepted in new epoch");
        const auto freshKey=keyNow();
        const auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,g.h,&u);
        float presented=-1.f;
        check(RenderWacClearShader(u,c,g,mp,u.backdrop.snapBmp.Get(),u.backdrop.snapGen,&presented)&&presented==0.f&&read()==neutralFrame&&u.clearGpu.wacOpticsRecovery.moving(),
              "production wrapper starts fresh hold after prior exact epoch and requests continued frames");
        const auto holdStarted=u.clearGpu.wacOpticsRecovery.readySince;
        check(!exactGpu(g,oldKey,req,.5f),"fresh upload cannot resurrect prior epoch key");
        check(exactGpu(g,freshKey,req,1.f),"fresh exact path renders reference independently of old poison source");
        const auto freshFrame=read();
        check(maxDiff(freshFrame,oldFrame)>20,"fresh source visibly distinct from old poison reference");
        check(exactGpu(g,freshKey,req,0.f)&&read()==neutralFrame,"recovery zero weight exactly equals neutral endpoint even with fresh texture bound");
        for(float t:{.1f,.25f,.5f,.75f,.9f}){
            const bool ok=exactGpu(g,freshKey,req,t);const auto mixFrame=ok?read():std::vector<uint32_t>{};
            check(ok&&compareMix(neutralFrame,freshFrame,mixFrame,t),"actual GPU blend equals premultiplied neutral/fresh mix, no old source contribution");
        }
        check(exactGpu(g,freshKey,req,1.f)&&read()==freshFrame,"recovery full weight returns bit-exact original Wac source path");
        auto invalid=freshKey;++invalid.publication;
        check(!exactGpu(g,invalid,req,.5f),"mismatched publication cannot be blended");
        RECT missing=req;missing.left=-1;
        check(!exactGpu(g,freshKey,missing,.5f),"out-of-ROI blend request rejects rather than sampling outside validated bounds");
        check(adopt(7+styleIndex)&&u.backdrop.snapGen!=freshKey.publication&&u.clearGpu.wacOpticsRecovery.readySince==holdStarted&&u.clearGpu.wacOpticsRecovery.moving(),
              "new publication in same epoch does not restart recovery timeline");
        const auto latestFreshKey=keyNow();
        // Repeated epoch flips during recovery must immediately purge again.
        worker->mailbox.advanceMask(!mask);worker->mailbox.advanceMask(mask);
        check(!sourceRender(g)&&RefreshClearDxgiWorkerEpoch(u)&&!u.backdrop.hasFrame&&!exactGpu(g,latestFreshKey,req,.25f)&&!u.clearGpu.wacOpticsRecovery.moving(),"rapid mask round trip rejects previous fresh key even if final mask bit unchanged");
    }
    // Recovery's time-state is pixel-free and independent of packet publication serial.
    WacOpticsRecoveryState recovery;
    auto approxMix=[](float a,float b){return std::fabs(a-b)<.001f;};
    check(approxMix(recovery.freshMix(1000),1.f)&&!recovery.moving(),"ordinary stable shader is exact and needs no recovery frames");
    recovery.gap();
    check(!recovery.moving(),"waiting for fresh packet does not continuously drive idle frame timer");
    check(approxMix(recovery.freshMix(1100),0.f),"first verified fresh frame starts neutral hold");
    check(approxMix(recovery.freshMix(1169),0.f)&&approxMix(recovery.freshMix(1170),0.f),"70ms stable hold never samples previous epoch");
    check(recovery.moving()&&approxMix(recovery.freshMix(1220),.5f),"fresh-only smoothstep midpoint at hold plus 50ms; phase timer must continue");
    bool monotone=true;float prior=.5f;
    for(ULONGLONG now=1221;now<1270;++now){const float v=recovery.freshMix(now);monotone &= v>=prior&&v<=1.f;prior=v;}
    check(monotone&&approxMix(recovery.freshMix(1270),1.f)&&recovery.moving(),"100ms ramp settles exact but schedules until successful exact Present");
    recovery.presentedExact();check(!recovery.moving(),"confirmed exact presentation stops recovery frame scheduling");
    recovery.gap();check(approxMix(recovery.freshMix(2000),0.f)&&recovery.moving(),"second gap restarts fresh verification timeline");
    const float partial=recovery.freshMix(2120);
    recovery.gap();check(partial>0.f&&partial<1.f&&approxMix(recovery.freshMix(2121),0.f),"new epoch during ramp instantly resets old exposure and begins new neutral hold");
    check(approxMix(recovery.freshMix(2291),1.f)&&recovery.moving(),"new epoch reaches exact output independently of prior elapsed time");
    recovery.presentedExact();check(!recovery.moving(),"new epoch requires successful presentation before settling");
    recovery.gap();recovery.reset();check(approxMix(recovery.freshMix(2400),1.f)&&!recovery.moving(),"policy exit reset clears pending recovery instead of retaining source state");
    PurgeClearDxgiBackdrop(u);check(!u.backdrop.worker&&!u.backdrop.snapBmp&&!u.backdrop.hasFrame,"cleanup retains no synthetic source or worker");
    stage.Reset();bb.Reset();d3d.Reset();cleanup();
    printf("OPTICS_RECOVERY240_RESULT passes=%d failures=%d\n",passes,failures);
    return failures?1:0;
}
int main(){return OpticsRecovery240Fixture();}
