#include "../junkinotch.wh.cpp"
#include <cstdio>
#include <chrono>
#include <numeric>
static LRESULT CALLBACK WacHoverRoiFixtureProc(HWND w,UINT m,WPARAM wp,LPARAM lp){if(m==WM_NCHITTEST)return HTTRANSPARENT;return DefWindowProcW(w,m,wp,lp);}
static int WacHoverRoiFixture(){
    int failures=0,passes=0;
    auto check=[&](bool b,const char* s){printf("%s %s\n",b?"PASS":"FAIL",s);failures+=!b;passes+=b;return b;};
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    ModSettings c;c.theme=JunkiNotchTheme::LiquidGlass;c.themeAppearance=ThemeAppearance::Dark;c.alternatePreset=AlternateMaterialPreset::ClearGlass;
    c.appearanceGlass=true;c.liveBackdrop=true;c.clearGlassRealOptics=true;c.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;
    c.islandStyle=JunkiNotchStyle::Pill;c.islandOpacity=100;c.companionEnabled=false;c.clearGlassMagnify=100;
    c.clearGlassTint=0;c.clearGlassSpecular=0;c.clearGlassRefraction=0;c.lyricsCompactEnabled=false;c.islandScale=100;
    u.systemTransparencyEnabled=true;u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;
    u.studioSample=true;u.studioRasterScale=1;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();QueryPerformanceFrequency(&u.qpcFreq);
    if(!check(InitD2DResources(u)&&EnsureRenderSurface(u,c),"Wac fixture base surface initialized"))return 1;
    const auto inst=GetModuleHandleW(nullptr);WNDCLASSW wc{};wc.lpfnWndProc=WacHoverRoiFixtureProc;wc.hInstance=inst;wc.lpszClassName=L"JunkiWacHoverRoiSynthetic";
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
    const auto expanded=geometry(430.f,180.f,false);
    auto roi=RequiredClearDxgiRegion(u,expanded,false,42.f);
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
    auto raster=[&](const MaterialGeometry& g,bool useShader){
        const auto material=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,g.h,&u);
        const bool prepass=useShader&&RenderWacClearShader(u,c,g,material,u.backdrop.snapBmp.Get(),u.backdrop.snapGen);
        if(useShader&&!prepass)return false;
        u.rt->BeginDraw();u.rt->SetTransform(D2D1::Matrix3x2F::Scale(g.dpiScale,g.dpiScale));
        if(!prepass)u.rt->Clear(D2D1::ColorF(0,0,0,0));
        auto* geo=GetCachedBodyGeometry(u,g);
        D2D1_LAYER_PARAMETERS lp=D2D1::LayerParameters(D2D1::InfiniteRect(),geo,D2D1_ANTIALIAS_MODE_PER_PRIMITIVE,
                     D2D1::Matrix3x2F::Identity(),1.f,nullptr,D2D1_LAYER_OPTIONS_NONE);
        if(!geo||!u.matCache.clipLayer){u.rt->EndDraw();return false;}
        u.rt->PushLayer(&lp,u.matCache.clipLayer.Get());
        if(!prepass)RenderLiquidGlassSurface(u,c,g,material,u.backdrop.snapBmp.Get(),u.backdrop.snapGen,
            D2D1::RectF(0,0,float(u.canvasDipW),float(u.canvasDipH)));
        u.matCache.brScratch->SetColor(D2D1::ColorF(1.f,0.f,0.f,1.f));
        u.rt->FillRectangle(D2D1::RectF(g.cx-4,g.topY+g.h*.5f-4,g.cx+4,g.topY+g.h*.5f+4),u.matCache.brScratch.Get());
        u.rt->PopLayer();
        return SUCCEEDED(u.rt->EndDraw())&&(!useShader?(u.matCache.liquidFinalBmp&&u.matCache.liquidFinalSrcGen==u.backdrop.snapGen):true);
    };
    auto read=[&](){
        d3d->CopyResource(stage.Get(),bb.Get());D3D11_MAPPED_SUBRESOURCE m{};
        if(FAILED(d3d->Map(stage.Get(),0,D3D11_MAP_READ,0,&m)))return std::vector<uint32_t>{};
        std::vector<uint32_t> p(size_t(w)*h);for(int y=0;y<h;++y)std::memcpy(p.data()+size_t(y)*w,static_cast<uint8_t*>(m.pData)+size_t(y)*m.RowPitch,w*4);
        d3d->Unmap(stage.Get(),0);return p;
    };
    auto verify=[&](const MaterialGeometry& g,const std::vector<uint32_t>& frame,int variant){
        if(frame.size()!=size_t(w)*h)return false;
        const float sc=g.dpiScale;int cx=int(g.cx*sc),cy=int((g.topY+g.h*.5f)*sc);
        bool overlay=frame[size_t(cy)*w+cx]==0xffff0000u;
        const int x=int((g.cx+20)*sc);
        const uint32_t px=frame[size_t(cy)*w+x],expected=pattern(x,cy,variant);
        bool exact=true;for(int shift:{0,8,16,24})exact&=std::abs(int((px>>shift)&255)-int((expected>>shift)&255))<=1;
        unsigned partial=0,bad=0,outside=0;
        for(int y=0;y<h;++y)for(int xx=0;xx<w;++xx){
            uint32_t color=frame[size_t(y)*w+xx];unsigned alpha=color>>24;partial+=alpha>0&&alpha<255;
            for(auto shift:{0,8,16})bad+=((color>>shift)&255)>alpha;
            if(xx<(g.left*sc-2)||xx>(g.right*sc+2)||y<(g.topY*sc-2)||y>(g.bottom*sc+2))outside+=alpha>0;
        }
        printf("WAC_PIXELS geom=%.1fx%.1f AA=%u badPremul=%u outside=%u center=%08X expected=%08X overlay=%d\n",
            g.w,g.h,partial,bad,outside,px,expected,int(overlay));
        return overlay&&exact&&partial>20&&bad==0&&outside==0;
    };
    if(!check(adopt(0),"actual packet adopter uploads verified synthetic ROI to both renderers")){cleanup();return 1;}
    auto compact=geometry(193.35f,36.75f,true);
    check(raster(compact,true)&&verify(compact,read(),0),"production Wac pass renders compact pill with exact source and clipped D2D foreground");
    HANDLE qa=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(WacShaderQaRecord),L"Local\\JunkiNotch_WacShaderQA_v1");
    auto* qaRecord=qa?static_cast<WacShaderQaRecord*>(MapViewOfFile(qa,FILE_MAP_READ|FILE_MAP_WRITE,0,0,sizeof(WacShaderQaRecord))):nullptr;
    if(qaRecord){
        ZeroMemory(qaRecord,sizeof(*qaRecord));u.clearGpu.wacQaNextTick=0;
        const HRESULT pres=PresentClearGpu(u);
        if(SUCCEEDED(pres))NoteWacShaderPresented(u,true);
        check(SUCCEEDED(pres)&&qaRecord->version==1&&qaRecord->shaderFrames==1&&qaRecord->path==1&&qaRecord->lastTick>0&&!(qaRecord->sequence&1),
              "successful synthetic Wac Present recorded via numeric-only QA probe");
        UnmapViewOfFile(qaRecord);
    }else check(false,"numeric QA mapping created");
    if(qa)CloseHandle(qa);
    auto expanded2=geometry(430.f,180.f,false);
    check(raster(expanded2,true)&&verify(expanded2,read(),0),"same expanded body plus 42 DIP safe ROI must keep exact Wac pass");
    auto material=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,expanded2.h,&u);
    auto canRender=[&](const MaterialGeometry& g){return RenderWacClearShader(u,c,g,material,u.backdrop.snapBmp.Get(),u.backdrop.snapGen);};
    c.clearGlassRealOptics=false;check(!canRender(expanded2),"capture-visible default prevents shader sampling");c.clearGlassRealOptics=true;
    c.clearGlassRenderer=ClearGlassRenderer::CpuGdi;check(!canRender(expanded2),"CPU guard prevents shader sampling");c.clearGlassRenderer=ClearGlassRenderer::DiscreteGpu;
    auto ears=expanded2;ears.isNotch=true;ears.isFlushNotch=true;ears.earR=10;c.islandStyle=JunkiNotchStyle::Notch;check(canRender(ears),"Classic concave flush ears select separate shader path");c.islandStyle=JunkiNotchStyle::Pill;
    material.materialOpacity=.8f;check(!canRender(expanded2),"non-default overall opacity remains legacy path");material.materialOpacity=1.f;
    ++u.backdrop.snapGen;check(!canRender(expanded2),"publication mismatch rejects old shader texture");--u.backdrop.snapGen;
    auto worker=u.backdrop.worker;worker->mailbox.advanceMask(true);
    check(!canRender(expanded2)&&RefreshClearDxgiWorkerEpoch(u)&&!u.backdrop.hasFrame,"new mask epoch invalidates source immediately");
    check(adopt(1)&&raster(expanded2,true)&&verify(expanded2,read(),1),"new sanitized synthetic epoch recovers shader and foreground");
    // Same geometry and Wac source pixels, alternating valid halo depths.
    // The shader's own bounded UV clamp must keep the path and pixels stable.
    c.clearGlassTint=15;c.clearGlassSpecular=70;c.clearGlassRefraction=80;c.clearGlassMagnify=112;
    const RECT halo=RequiredClearDxgiRegion(u,expanded2,false,48.f),body=RequiredWacBodyRegion(u,expanded2);
    roi=halo;
    bool sameSource=adopt(0)&&raster(expanded2,true);
    auto reference=read();unsigned maxDiff=0,shaderCount=0;
    for(int i=0;i<12&&sameSource;++i){
        roi=(i&1)?body:halo;
        sameSource=adopt(0)&&raster(expanded2,true);
        if(!sameSource)break;
        ++shaderCount;auto actual=read();
        if(actual.size()!=reference.size()||actual.empty()){sameSource=false;break;}
        for(size_t j=0;j<actual.size();++j)for(int shift:{0,8,16,24})
            maxDiff=std::max(maxDiff,unsigned(std::abs(int((actual[j]>>shift)&255)-int((reference[j]>>shift)&255))));
    }
    printf("WAC_HOVER_ROI stableShaderFrames=%u maxChannelDelta=%u halo=%ldx%ld body=%ldx%ld\n",shaderCount,maxDiff,
         halo.right-halo.left,halo.bottom-halo.top,body.right-body.left,body.bottom-body.top);
    check(sameSource&&shaderCount==12&&maxDiff<=2,"alternating full halo/body-only verified packets stay on same shader with stable pixels");
    auto gap=body;gap.right-=20;roi=gap;
    auto gapMaterial=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,true,false,.45f,expanded2.h,&u);
    check(adopt(0)&&!RenderWacClearShader(u,c,expanded2,gapMaterial,u.backdrop.snapBmp.Get(),u.backdrop.snapGen)&&
         u.clearGpu.wacLastReject==WacShaderReject::BodyGap,"partial current body rejected (no sampling missing protected pixels)");
    roi=halo;check(adopt(0)&&raster(expanded2,true),"fresh complete ROI restores exact shader");
    // Real request policy: expand without recropping/shrinking under hover;
    // collapse only after 300ms settled compact; reset on origin/epoch/generation.
    WacRoiEnvelope envelope;
    RECT narrow{100,0,500,220},wide{20,0,580,250},compactR{150,0,450,80};
    const auto e1=envelope.choose(narrow,9,4,0,0,604,364,false,100);
    const auto e2=envelope.choose(wide,9,4,0,0,604,364,false,120);
    const auto e3=envelope.choose(narrow,9,4,0,0,604,364,false,140);
    const auto e4=envelope.choose(compactR,9,4,0,0,604,364,true,160);
    const auto e5=envelope.choose(compactR,9,4,0,0,604,364,true,459);
    const auto e6=envelope.choose(compactR,9,4,0,0,604,364,true,460);
    check(EqualRect(&e1,&narrow)&&EqualRect(&e2,&wide)&&EqualRect(&e3,&wide),"expanded request envelope grows but never shrinks on hover reversal");
    check(EqualRect(&e4,&wide)&&EqualRect(&e5,&wide)&&EqualRect(&e6,&compactR),"stable compact releases enlarged ROI after 300ms");
    envelope.choose(wide,9,4,0,0,604,364,false,500);
    auto epochNew=envelope.choose(narrow,9,5,0,0,604,364,false,510);
    envelope.choose(wide,9,5,0,0,604,364,false,520);
    auto genNew=envelope.choose(narrow,10,5,0,0,604,364,false,530);
    envelope.choose(wide,10,5,0,0,604,364,false,540);
    auto originNew=envelope.choose(narrow,10,5,1,0,604,364,false,550);
    check(EqualRect(&epochNew,&narrow)&&EqualRect(&genNew,&narrow)&&EqualRect(&originNew,&narrow),"mask epoch, worker generation and origin independently reset retained request");
    const RECT bounded=RequiredClearDxgiRegion(u,expanded2,true,42.f,12.f);
    check(bounded.left>=0&&bounded.top>=0&&bounded.right<=w&&bounded.bottom<=h,"guarded target capture stays within synthetic canvas and monitor");
    // Confirm numeric rejection counters report only successful presentations.
    HANDLE qa2=CreateFileMappingW(INVALID_HANDLE_VALUE,nullptr,PAGE_READWRITE,0,sizeof(WacShaderQaRecordV2),L"Local\\JunkiNotch_WacShaderQA_v2");
    auto* r2=qa2?static_cast<WacShaderQaRecordV2*>(MapViewOfFile(qa2,FILE_MAP_READ|FILE_MAP_WRITE,0,0,sizeof(WacShaderQaRecordV2))):nullptr;
    if(r2){
        ZeroMemory(r2,sizeof(*r2));u.clearGpu.wacQaNextTick=0;
        const auto pr=PresentClearGpu(u);if(SUCCEEDED(pr))NoteWacShaderPresented(u,true);
        check(SUCCEEDED(pr)&&r2->v1.version==2&&r2->v1.path==1&&r2->v1.shaderFrames>=2&&r2->maskTransitions>=1&&!(r2->v1.sequence&1),
              "optional QA v2 reports successful shader path and numeric mask transitions");
        UnmapViewOfFile(r2);
    }else check(false,"create numeric v2 mapping");
    if(qa2)CloseHandle(qa2);
    // Restore normal full target ROI if optional standalone benchmark is enabled.
    roi=RequiredClearDxgiRegion(u,expanded2,true,48.f);

    // Benchmark only opt-in; measure material+same D2D foreground and actual GPU completion.
    // No desktop capture, no compositor timing claim. Fresh source publication each frame;
    // packet adoption is outside the timed interval and identical in both branches.
    wchar_t run[8]{};
    if(GetEnvironmentVariableW(L"JUNKI_WAC_HOVER_SHADER_BENCH",run,8)>0&&run[0]==L'1'){
        c.clearGlassTint=15;c.clearGlassSpecular=70;c.clearGlassRefraction=80;c.clearGlassMagnify=112;
        using Clock=std::chrono::steady_clock;
        D3D11_QUERY_DESC qd{D3D11_QUERY_EVENT,0};ComPtr<ID3D11Query> query;
        bool good=SUCCEEDED(u.clearGpu.device->CreateQuery(&qd,query.Put()));
        auto complete=[&](){
            d3d->End(query.Get());d3d->Flush();const auto until=Clock::now()+std::chrono::seconds(3);BOOL done=FALSE;
            for(;;){HRESULT status=d3d->GetData(query.Get(),&done,sizeof(done),D3D11_ASYNC_GETDATA_DONOTFLUSH);if(status==S_OK&&done)return true;if(FAILED(status)||Clock::now()>until)return false;Sleep(0);}
        };
        constexpr int frames=24;
        for(int r=0;r<5&&good;++r)for(int side=0;side<2&&good;++side){
            const bool shader=(r+side)%2;std::vector<double> times;
            for(int i=-3;i<frames&&good;++i){
                const float f=float(std::max(i,0))/float(frames-1),e=f*f*(3-2*f);
                const auto g=geometry(190+240*e,32+148*e,i==0);
                good=adopt(i&1);if(!good)break;
                const auto begin=Clock::now();
                good=raster(g,shader)&&complete();
                const auto end=Clock::now();
                if(i>=0&&good)times.push_back(std::chrono::duration<double,std::milli>(end-begin).count());
            }
            if(times.size()!=frames){good=false;break;}
            std::sort(times.begin(),times.end());
            printf("WAC_BENCH round=%d mode=%s frameCount=%zu failures=0 medianMs=%.3f p95Ms=%.3f min=%.3f max=%.3f\n",
                r+1,shader?"wac":"d2d",times.size(),times[times.size()/2],times[size_t(std::ceil(.95*times.size()))-1],times.front(),times.back());fflush(stdout);
        }
        check(good,"5 alternating paired material+foreground GPU completion runs");
    }
    PurgeClearDxgiBackdrop(u);check(!u.backdrop.worker&&!u.backdrop.snapBmp&&!u.backdrop.hasFrame&&!canRender(expanded2),"purge destroys synthetic ROI and rejects render");
    stage.Reset();bb.Reset();d3d.Reset();cleanup();
    printf("WAC_INTEGRATED_RESULT passes=%d failures=%d\n",passes,failures);
    return failures?1:0;
}
int main(){return WacHoverRoiFixture();}
