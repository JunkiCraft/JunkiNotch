#include "../junkinotch.wh.cpp"
#include <cstdio>

namespace NativeLensFixture {
static constexpr COLORREF kStripe[]={RGB(230,25,35),RGB(25,230,35),RGB(35,25,230),RGB(230,230,35)};
static constexpr COLORREF kMarker=RGB(247,40,170);
static constexpr COLORREF kSentinel=RGB(12,155,248);
static constexpr int kBand=12;
static int patternPhase=0;
static NativeClearLens::FnSetSource actualSetSource=nullptr; static unsigned sourceSetCalls=0;
static BOOL WINAPI CountedSetSource(HWND control,RECT source){++sourceSetCalls;return actualSetSource&&actualSetSource(control,source);}

static LRESULT CALLBACK PatternProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_PAINT){
        PAINTSTRUCT p{};HDC dc=BeginPaint(h,&p);RECT c{};GetClientRect(h,&c);
        for(int x=0;x<c.right;x+=kBand){RECT r{x,0,std::min<LONG>(x+kBand,c.right),c.bottom};
            HBRUSH brush=CreateSolidBrush(kStripe[(x/kBand+patternPhase)%4]);FillRect(dc,&r,brush);DeleteObject(brush);}
        EndPaint(h,&p);return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
static LRESULT CALLBACK SentinelProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_PAINT){
        PAINTSTRUCT p{};HDC dc=BeginPaint(h,&p);RECT c{};GetClientRect(h,&c);
        HBRUSH brush=CreateSolidBrush(kSentinel);FillRect(dc,&c,brush);DeleteObject(brush);
        EndPaint(h,&p);return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
static LRESULT CALLBACK OverlayProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_NCHITTEST)return HTTRANSPARENT;
    if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    return DefWindowProcW(h,m,w,l);
}
static LRESULT CALLBACK InputProc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==WM_NCHITTEST)return HTCLIENT;
    if(m==WM_MOUSEACTIVATE)return MA_NOACTIVATE;
    return DefWindowProcW(h,m,w,l);
}
static void Pump(){
    MSG m{};for(int i=0;i<6;++i){
        while(PeekMessageW(&m,nullptr,0,0,PM_REMOVE)){TranslateMessage(&m);DispatchMessageW(&m);}
        DwmFlush();Sleep(12);
    }
}
static bool CloseColor(COLORREF a,COLORREF b){
    return a!=CLR_INVALID&&std::abs(int(GetRValue(a))-int(GetRValue(b)))<28&&
        std::abs(int(GetGValue(a))-int(GetGValue(b)))<28&&
        std::abs(int(GetBValue(a))-int(GetBValue(b)))<28;
}
static bool Within(const RECT& outer,const RECT& rc){
    return rc.left>=outer.left&&rc.top>=outer.top&&rc.right<=outer.right&&rc.bottom<=outer.bottom&&
        rc.right>rc.left&&rc.bottom>rc.top;
}
static bool PointOwned(int x,int y,const RECT& own,const std::vector<HWND>& windows){
    if(x<own.left||x>=own.right||y<own.top||y>=own.bottom)return false;
    POINT p{x,y};const HWND root=GetAncestor(WindowFromPoint(p),GA_ROOT);
    return root&&std::find(windows.begin(),windows.end(),root)!=windows.end();
}
static bool CoverOwned(const RECT& roi,const RECT& own,const std::vector<HWND>& windows){
    if(!Within(own,roi))return false;
    // Refuse native magnification whenever an unrelated visible top-level HWND
    // overlaps the fixture above its opaque owned backdrop. No desktop sampling here.
    const HWND background=windows.empty()?nullptr:windows.front();
    if(!background||!IsWindowVisible(background))return false;
    bool sawBackground=false;
    for(HWND h=GetTopWindow(nullptr);h;h=GetWindow(h,GW_HWNDNEXT)){
        if(h==background){sawBackground=true;break;}
        if(!IsWindowVisible(h)||IsIconic(h)||std::find(windows.begin(),windows.end(),h)!=windows.end())continue;
        RECT window{},intersection{};
        if(GetWindowRect(h,&window)&&IntersectRect(&intersection,&window,&roi))return false;
    }
    return sawBackground;
}
static COLORREF ReadOwnedPixel(int x,int y,const RECT& own,const std::vector<HWND>& windows){
    RECT one{x,y,x+1,y+1};
    if(!CoverOwned(one,own,windows)||!PointOwned(x,y,own,windows))return CLR_INVALID;
    // One pixel at a time, exclusively inside the opaque owned fixture coverage.
    HDC screen=GetDC(nullptr);if(!screen)return CLR_INVALID;
    HDC mem=CreateCompatibleDC(screen);HBITMAP pixel=mem?CreateCompatibleBitmap(screen,1,1):nullptr;
    if(!mem||!pixel){if(pixel)DeleteObject(pixel);if(mem)DeleteDC(mem);ReleaseDC(nullptr,screen);return CLR_INVALID;}
    auto old=SelectObject(mem,pixel);
    const bool ok=BitBlt(mem,0,0,1,1,screen,x,y,SRCCOPY|CAPTUREBLT)!=FALSE;
    const auto value=ok?GetPixel(mem,0,0):CLR_INVALID;
    SelectObject(mem,old);DeleteObject(pixel);DeleteDC(mem);ReleaseDC(nullptr,screen);
    return value;
}
static bool DrawForeground(HWND h,const RECT& canvas,int markerX,int markerY){
    const int w=canvas.right-canvas.left,ht=canvas.bottom-canvas.top;
    HDC dc=GetDC(nullptr);if(!dc)return false;HDC mem=CreateCompatibleDC(dc);
    BITMAPINFO bmi{};bmi.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);bmi.bmiHeader.biWidth=w;
    bmi.bmiHeader.biHeight=-ht;bmi.bmiHeader.biPlanes=1;bmi.bmiHeader.biBitCount=32;bmi.bmiHeader.biCompression=BI_RGB;
    void* raw=nullptr;HBITMAP bm=mem?CreateDIBSection(dc,&bmi,DIB_RGB_COLORS,&raw,nullptr,0):nullptr;
    if(!bm||!raw){if(bm)DeleteObject(bm);if(mem)DeleteDC(mem);ReleaseDC(nullptr,dc);return false;}
    auto old=SelectObject(mem,bm);auto* bits=static_cast<uint32_t*>(raw);
    SecureZeroMemory(bits,size_t(w)*ht*4);
    for(int iy=0;iy<ht;++iy)for(int ix=0;ix<w;++ix)
        if(std::abs(canvas.left+ix-markerX)<=3&&std::abs(canvas.top+iy-markerY)<=3)
            bits[size_t(iy)*w+ix]=0xFF000000u|(uint32_t(GetRValue(kMarker))<<16)|(uint32_t(GetGValue(kMarker))<<8)|GetBValue(kMarker);
    POINT dest{canvas.left,canvas.top},src{};SIZE size{w,ht};BLENDFUNCTION blend{AC_SRC_OVER,0,255,AC_SRC_ALPHA};
    const bool ok=UpdateLayeredWindow(h,dc,&dest,&size,mem,&src,0,&blend,ULW_ALPHA)!=FALSE;
    SelectObject(mem,old);DeleteObject(bm);DeleteDC(mem);ReleaseDC(nullptr,dc);return ok;
}
static bool ExactAffinity(HWND h,DWORD wanted){
    DWORD actual=~DWORD(0);return h&&GetWindowDisplayAffinity(h,&actual)&&actual==wanted;
}
}

int main(){
    NativeLensFixture::patternPhase=0;NativeLensFixture::actualSetSource=nullptr;NativeLensFixture::sourceSetCalls=0;
    using namespace NativeLensFixture;
    int failures=0;auto check=[&](bool b,const char* label){printf("%s %s\n",b?"PASS":"FAIL",label);failures+=!b;};
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    ModSettings cfg;cfg.theme=JunkiNotchTheme::LiquidGlass;cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;
    cfg.themeAppearance=ThemeAppearance::Dark;cfg.appearanceGlass=true;cfg.liveBackdrop=true;cfg.islandStyle=JunkiNotchStyle::Pill;
    u.systemTransparencyEnabled=true;u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::Media;
    cfg.clearGlassRealOptics=false;cfg.clearGlassMagnify=150;
    auto policy=[&](){
        const auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,cfg),cfg,
            u.systemTransparencyEnabled&&!u.highContrastActive,false,.45f,120.f,&u);
        return ResolveCapturePolicyDecision(u,cfg,mp,false);
    };
    auto noExternalCapture=[](const CapturePolicyDecision& dec){
        return !dec.allowDxgiCapture&&!dec.allowWindowCapture&&dec.desiredAffinity==WDA_NONE;
    };
    check(noExternalCapture(policy()),"capture-visible Clear never requests desktop duplication, WGC or WDA exclusion");
    cfg.clearGlassRealOptics=true;
    check(policy().allowDxgiCapture&&policy().desiredAffinity==WDA_EXCLUDEFROMCAPTURE,
          "advanced explicit opt-in retains independent excluded mode");
    cfg.clearGlassRealOptics=false;
    check(policy().allowNativeClearLens&&policy().clearCaptureFreeSurface,
          "default live Clear selects native magnification route");
    cfg.liveBackdrop=false;
    check(noExternalCapture(policy())&&!policy().allowNativeClearLens,
          "live backdrop off disables native magnification");
    cfg.liveBackdrop=true;cfg.clearGlassRealOptics=true;
    check(!policy().allowNativeClearLens,"advanced excluded mode never enables native lens");
    cfg.clearGlassRealOptics=false;u.workstationLocked=true;
    check(!policy().allowNativeClearLens,"lock disables native lens policy");
    u.workstationLocked=false;u.hiddenByFullscreen=true;
    check(!policy().allowNativeClearLens,"fullscreen suppression disables native lens policy");
    u.hiddenByFullscreen=false;u.screenshotHiding=true;
    check(!policy().allowNativeClearLens,"screenshot suppression disables native lens policy");
    u.screenshotHiding=false;
    MaterialGeometry planGeometry;planGeometry.isNotch=false;planGeometry.isFlushNotch=false;
    planGeometry.cx=160;planGeometry.left=80;planGeometry.right=240;planGeometry.topY=50;
    planGeometry.bottom=150;planGeometry.w=160;planGeometry.h=100;planGeometry.botR=25;planGeometry.dpiScale=1;
    NativeClearLensPlan purePlan{};
    const RECT syntheticMonitor{0,0,480,320};
    check(MakeNativeClearLensPlan(planGeometry,80,60,syntheticMonitor,1.5f,purePlan)&&
          Within(syntheticMonitor,purePlan.destination)&&Within(purePlan.destination,purePlan.source)&&
          purePlan.source.right-purePlan.source.left<purePlan.destination.right-purePlan.destination.left,
          "pure lens plan strictly centers smaller source within owned pill and monitor");
    planGeometry.isNotch=true;
    check(!MakeNativeClearLensPlan(planGeometry,80,60,syntheticMonitor,1.5f,purePlan),"native lens does not claim unsupported notch contour");
    planGeometry.isNotch=false;
    check(!MakeNativeClearLensPlan(planGeometry,80,60,syntheticMonitor,1.f,purePlan),"identity zoom does not create native lens");
    check(!MakeNativeClearLensPlan(planGeometry,300,60,syntheticMonitor,1.5f,purePlan),"native lens rejects out-of-monitor destination");

    const auto inst=GetModuleHandleW(nullptr);
    WNDCLASSW wc{};wc.hInstance=inst;wc.lpfnWndProc=PatternProc;wc.lpszClassName=L"JunkiNativeLensFixtureBg";
    if(!RegisterClassW(&wc))return 2;
    wc.lpfnWndProc=OverlayProc;wc.lpszClassName=L"JunkiNativeLensFixtureOverlay";
    if(!RegisterClassW(&wc))return 3;
    wc.lpfnWndProc=InputProc;wc.lpszClassName=L"JunkiNativeLensFixtureInput";
    if(!RegisterClassW(&wc))return 7;
    wc.lpfnWndProc=SentinelProc;wc.lpszClassName=L"JunkiNativeLensFixtureSentinel";
    if(!RegisterClassW(&wc))return 4;
    RECT work{};SystemParametersInfoW(SPI_GETWORKAREA,0,&work,0);
    const int x=work.left+(work.right-work.left-480)/2,y=work.top+(work.bottom-work.top-320)/2;
    const RECT owned{x,y,x+480,y+320},canvas{x+80,y+60,x+400,y+260};
    HWND bg=CreateWindowExW(WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
        L"JunkiNativeLensFixtureBg",L"",WS_POPUP,x,y,480,320,nullptr,nullptr,inst,nullptr);
    u.hwnd=CreateWindowExW(WS_EX_TOPMOST|WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
        L"JunkiNativeLensFixtureOverlay",L"",WS_POPUP,canvas.left,canvas.top,320,200,nullptr,nullptr,inst,nullptr);
    u.inputHwnd=CreateWindowExW(WS_EX_TOPMOST|WS_EX_NOREDIRECTIONBITMAP|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
        L"JunkiNativeLensFixtureInput",L"",WS_POPUP,canvas.left,canvas.top,320,200,nullptr,nullptr,inst,nullptr);
    HWND sentinel=CreateWindowExW(WS_EX_TOPMOST|WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,
        L"JunkiNativeLensFixtureSentinel",L"",WS_POPUP,x+195,y+135,18,18,nullptr,nullptr,inst,nullptr);
    if(!bg||!u.hwnd||!u.inputHwnd||!sentinel){
        if(bg)DestroyWindow(bg);if(u.hwnd)DestroyWindow(u.hwnd);if(u.inputHwnd)DestroyWindow(u.inputHwnd);if(sentinel)DestroyWindow(sentinel);
        puts("FAIL synthetic HWND setup");return 5;
    }
    ShowWindow(bg,SW_SHOWNOACTIVATE);UpdateWindow(bg);Pump();
    std::vector<HWND> ownWindows{bg,u.hwnd,u.inputHwnd,sentinel};
    bool covered=CoverOwned(owned,owned,ownWindows);
    for(int px=x+6;px<x+66&&covered;px+=kBand)
        covered=CloseColor(ReadOwnedPixel(px,y+20,owned,ownWindows),kStripe[((px-x)/kBand)%4]);
    check(covered,"opaque owned striped fixture is verified before any native magnification");
    if(!covered){DestroyWindow(sentinel);DestroyWindow(u.inputHwnd);DestroyWindow(u.hwnd);DestroyWindow(bg);return 6;}
    u.canvasPxW=u.canvasDipW=320;u.canvasPxH=u.canvasDipH=200;u.dpiScale=1;
    u.lastWinX=canvas.left;u.lastWinY=canvas.top;u.hMon=MonitorFromWindow(bg,MONITOR_DEFAULTTONEAREST);
    MONITORINFO mi{};mi.cbSize=sizeof(mi);GetMonitorInfoW(u.hMon,&mi);u.monRect=owned; // test source containment to opaque owned ROI only; actual monitor identity remains valid
    const int markerX=x+258,markerY=y+151;
    check(DrawForeground(u.hwnd,canvas,markerX,markerY),"owned transparent foreground marker presented");
    ShowWindow(u.hwnd,SW_SHOWNOACTIVATE);Pump();
    u.studioSample=false;u.clearCpuSurface=true;u.clearCaptureAffinityVerified=true;u.inputFrame=1;u.inputVisible=true;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();
    check(SetWindowDisplayAffinity(bg,WDA_NONE)&&SetWindowDisplayAffinity(u.hwnd,WDA_NONE)&&
          SetWindowDisplayAffinity(u.inputHwnd,WDA_NONE)&&ExactAffinity(bg,WDA_NONE)&&ExactAffinity(u.hwnd,WDA_NONE)&&ExactAffinity(u.inputHwnd,WDA_NONE),
          "all owned visible-route fixture windows use exact WDA_NONE");
    // Input above foreground, exact production ordering; no source pixels from input.
    auto setInputShape=[&](const MaterialGeometry& g){
        HRGN r=CreateRoundRectRgn(int(g.left),int(g.topY),int(g.right)+1,int(g.bottom)+1,50,50);
        if(!r)return false;
        if(!SetWindowRgn(u.inputHwnd,r,FALSE)){DeleteObject(r);return false;}
        return SetWindowPos(u.hwnd,HWND_TOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW)&&
            SetWindowPos(u.inputHwnd,HWND_TOPMOST,0,0,0,0,SWP_NOACTIVATE|SWP_NOMOVE|SWP_NOSIZE|SWP_SHOWWINDOW);
    };
    auto geometry=[&](int w,int h){
        MaterialGeometry g=planGeometry;g.cx=160;g.w=float(w);g.h=float(h);g.left=g.cx-g.w*.5f;g.right=g.cx+g.w*.5f;
        g.topY=40.f;g.bottom=g.topY+g.h;g.botR=25.f;
        return g;
    };
    auto safeSync=[&](const MaterialGeometry& g,bool refresh=false){
        NativeClearLensPlan plan{};
        if(!MakeStableNativeClearLensPlan(g,u.lastWinX,u.lastWinY,u.canvasPxW,u.canvasPxH,u.monRect,float(cfg.compactHeight),cfg.clearGlassMagnify*.01f,plan))return false;
        ownWindows={bg,u.hwnd,u.inputHwnd,sentinel};if(u.nativeClearLens.host)ownWindows.push_back(u.nativeClearLens.host);
        // Validate both source and visible rectangle before exposing native control.
        if(!CoverOwned(plan.source,owned,ownWindows)||!CoverOwned(NativeClearLensSurface(plan),owned,ownWindows)||!CoverOwned(plan.destination,owned,ownWindows))return false;
        const bool ready=SyncNativeClearLens(u,cfg,g,policy(),refresh);
        ownWindows={bg,u.hwnd,u.inputHwnd,sentinel};if(u.nativeClearLens.host)ownWindows.push_back(u.nativeClearLens.host);
        if(ready){Pump();if(!CoverOwned(u.nativeClearLens.plan.source,owned,ownWindows)||
            !CoverOwned(NativeClearLensSurface(u.nativeClearLens.plan),owned,ownWindows)||!CoverOwned(u.nativeClearLens.plan.destination,owned,ownWindows))return false;}
        return ready;
    };
    auto g=geometry(160,100);
    check(setInputShape(g),"owned exact input sibling placed above foreground");Pump();
    const bool started=safeSync(g);
    printf("NATIVE_START ready=%d failed=%d error=%lu host=%p control=%p\n",int(started),int(u.nativeClearLens.failed),static_cast<unsigned long>(u.nativeClearLens.error),
          static_cast<void*>(u.nativeClearLens.host),static_cast<void*>(u.nativeClearLens.control));
    check(started&&u.nativeClearLens.visible&&u.nativeClearLens.host&&u.nativeClearLens.control,
          "actual production native magnifier starts on owned synthetic destination");
    if(started){
        check(NativeLensVerifyFilter(u.nativeClearLens)&&NativeLensSafety(u,u.nativeClearLens)&&NativeLensOrdered(u,u.nativeClearLens),
              "actual filter list, WDA_NONE and z-order verified");
        check(ExactAffinity(u.nativeClearLens.host,WDA_NONE)&&ExactAffinity(u.hwnd,WDA_NONE)&&ExactAffinity(u.inputHwnd,WDA_NONE),
              "foreground, input and native lens all remain capturable");
        const HWND firstHost=u.nativeClearLens.host,firstControl=u.nativeClearLens.control;
        const auto firstSource=u.nativeClearLens.plan.source,firstSurface=NativeClearLensSurface(u.nativeClearLens.plan);
        actualSetSource=u.nativeClearLens.setSource;sourceSetCalls=0;u.nativeClearLens.setSource=CountedSetSource;
        unsigned total=0,matches=0;bool corners=true,marker=true,filtered=true,sameHost=true,clickInput=true;
        auto samplePlan=[&](){
            const auto& plan=u.nativeClearLens.plan;const auto& d=plan.destination;const auto& src=plan.source;const auto surface=NativeClearLensSurface(plan);const float z=plan.zoom;
            if(!CoverOwned(src,owned,ownWindows)||!CoverOwned(d,owned,ownWindows))return false;
            // Sample stripe centers where interpolation cannot cross stripe boundaries.
            const int sampleY=d.top+(d.bottom-d.top)/2+17;
            unsigned count=0,correct=0;
            for(int sx=src.left+8;sx<src.right-8;++sx){
                if((sx-x)%kBand!=kBand/2)continue;
                const int dx=surface.left+int(std::lround((sx-src.left)*z));
                if(dx<d.left+6||dx>=d.right-6)continue;
                const auto color=ReadOwnedPixel(dx,sampleY,owned,ownWindows);
                ++count;correct+=CloseColor(color,kStripe[((sx-x)/kBand+patternPhase)%4]);
            }
            total+=count;matches+=correct;
            corners&=CloseColor(ReadOwnedPixel(d.left+1,d.top+1,owned,ownWindows),kStripe[((d.left+1-x)/kBand+patternPhase)%4]);
            marker&=CloseColor(ReadOwnedPixel(markerX,markerY,owned,ownWindows),kMarker);
            // Foreground's marker is excluded from the lens but is visibly drawn on top.
            // Its zoomed mapping must show ordinary stripe instead, not the marker.
            const int mx=surface.left+int(std::lround((markerX-src.left)*z)),my=surface.top+int(std::lround((markerY-src.top)*z));
            if(mx<d.left+2||mx>=d.right-2||my<d.top+2||my>=d.bottom-2||(std::abs(mx-markerX)<=3&&std::abs(my-markerY)<=3))
                return false;
            const COLORREF mapped=ReadOwnedPixel(mx,my,owned,ownWindows);
            filtered&=CloseColor(mapped,kStripe[((markerX-x)/kBand+patternPhase)%4])&&!CloseColor(mapped,kMarker);
            const POINT center{(d.left+d.right)/2,(d.top+d.bottom)/2};
            const auto hit=WindowFromPoint(center);clickInput&=hit==u.inputHwnd;
            sameHost&=u.nativeClearLens.host==firstHost&&u.nativeClearLens.control==firstControl&&
            EqualRect(&src,&firstSource)&&EqualRect(&surface,&firstSurface)&&NativeLensVerifyFilter(u.nativeClearLens)&&NativeLensOrdered(u,u.nativeClearLens);
            return count>0&&correct==count;
        };
        bool allFrames=samplePlan();
        for(int delta:{8,16,24,32,24,16,8,0}){
            g=geometry(160+delta,100+delta);
            allFrames&=setInputShape(g)&&safeSync(g)&&samplePlan();
            if(!allFrames)break;
        }
        // Three distinct aspect ratios should retain one fixed source and native child.
        for(const auto dims:{std::array<int,2>{240,84},std::array<int,2>{126,144},std::array<int,2>{160,100}}){
            g=geometry(dims[0],dims[1]);
            allFrames&=setInputShape(g)&&safeSync(g)&&samplePlan();if(!allFrames)break;
        }
        check(sourceSetCalls==0,"all ordinary stable poses skip actual MagSetWindowSource");
        // Real live content must refresh even without reissuing the source rectangle.
        if(allFrames){
            patternPhase=1;InvalidateRect(bg,nullptr,TRUE);UpdateWindow(bg);Pump();
            check(safeSync(g,true)&&samplePlan()&&sourceSetCalls==0,
                  "dynamic owned stripe content refreshes by invalidation with fixed source");
            patternPhase=0;InvalidateRect(bg,nullptr,TRUE);UpdateWindow(bg);Pump();
            check(safeSync(g,true)&&samplePlan()&&sourceSetCalls==0,
                  "second dynamic refresh restores expected stripe phase with no source setter");
        }        printf("NATIVE_MOVING stripes=%u/%u corners=%d marker=%d filtered=%d sameHost=%d input=%d\n",matches,total,int(corners),int(marker),int(filtered),int(sameHost),int(clickInput));
        check(allFrames&&total>=32&&matches==total,"actual native lens maps owned synthetic stripes across expand and close");
        check(corners,"rounded native lens leaves outer corner unmagnified");
        check(marker&&filtered,"visible owned foreground stays out of its own magnifier image");
        check(sameHost,"expansion and three aspect ratios retain fixed host, child, source and exact filter");
        check(clickInput,"native lens does not steal exact input sibling hit test");

        // Sentinels are our own generated solid-color windows, never a protected user app.
        // Positive control WDA_NONE must be magnified; WDA_EXCLUDEFROMCAPTURE / MONITOR must not.
        if(allFrames&&u.nativeClearLens.host){
            const auto plan=u.nativeClearLens.plan;const auto src=plan.source,d=plan.destination,surface=NativeClearLensSurface(plan);
            const int sx=src.left+int(std::ceil((d.left+30-surface.left)/plan.zoom)),sy=src.top+int(std::ceil((d.top+25-surface.top)/plan.zoom));
            const RECT sentinelRc{sx,sy,sx+18,sy+18};
            check(Within(src,sentinelRc),"synthetic sentinel fits wholly within tested source ROI");
            bool sentinelOkay=Within(src,sentinelRc);
            for(DWORD wanted:{DWORD(WDA_NONE),DWORD(WDA_EXCLUDEFROMCAPTURE),DWORD(WDA_MONITOR)}){
                if(!sentinelOkay)break;
                sentinelOkay=SetWindowDisplayAffinity(sentinel,wanted)&&ExactAffinity(sentinel,wanted)&&
                    SetWindowPos(sentinel,u.nativeClearLens.host,sx,sy,18,18,SWP_NOACTIVATE|SWP_SHOWWINDOW);
                UpdateWindow(sentinel);Pump();
                sentinelOkay&=GetWindow(u.nativeClearLens.host,GW_HWNDNEXT)==sentinel&&safeSync(g,true)&&NativeLensVerifyFilter(u.nativeClearLens);
                unsigned hits=0;
                if(sentinelOkay)for(int yy:{4,9,14})for(int xx:{4,9,14}){
                    const int dx=surface.left+int(std::lround((sx+xx-src.left)*plan.zoom));
                    const int dy=surface.top+int(std::lround((sy+yy-src.top)*plan.zoom));
                    const auto c=ReadOwnedPixel(dx,dy,owned,ownWindows);
                    if(c==CLR_INVALID){sentinelOkay=false;break;}
                    hits+=CloseColor(c,kSentinel);
                }
                const bool expected=sentinelOkay&&(wanted==WDA_NONE?hits==9:hits==0);
                printf("NATIVE_SENTINEL wda=%02lX visible=%u/9\n",static_cast<unsigned long>(wanted),hits);
                check(expected,wanted==WDA_NONE?"unprotected owned sentinel is magnified (positive control)":"protected owned sentinel never leaks through native lens");
                ShowWindow(sentinel,SW_HIDE);Pump();
                sentinelOkay&=expected;
            }
            SetWindowDisplayAffinity(sentinel,WDA_NONE);            check(sourceSetCalls==0,"protected sentinel refreshes never rewrite stable source rectangle");
            const auto previousSource=u.nativeClearLens.plan.source;cfg.clearGlassMagnify=125;
            const bool zoomReady=safeSync(g,true);
            check(zoomReady&&!EqualRect(&previousSource,&u.nativeClearLens.plan.source)&&
                  NativeLensVerifyFilter(u.nativeClearLens)&&NativeLensSafety(u,u.nativeClearLens),
                  "explicit zoom change reconfigures native source with verified filter");
            cfg.clearGlassMagnify=150;safeSync(g,true);
        }
    }

    if(started){
        auto lifecycle=[&](const char* label,auto disable,auto restore){
            DestroyNativeClearLens(u);
            if(!setInputShape(g)||!safeSync(g)){check(false,"native lens restart for lifecycle case");return;}
            const HWND old=u.nativeClearLens.host;disable();
            const bool result=SyncNativeClearLens(u,cfg,g,policy());
            check(!result&&!u.nativeClearLens.host&&!u.nativeClearLens.control&&!u.nativeClearLens.visible&&
                  (!old||!IsWindow(old)),label);
            restore();
        };
        lifecycle("normal theme leave destroys native lens", [&]{cfg.alternatePreset=AlternateMaterialPreset::Original;},[&]{cfg.alternatePreset=AlternateMaterialPreset::ClearGlass;});
        lifecycle("live backdrop off destroys native lens",[&]{cfg.liveBackdrop=false;},[&]{cfg.liveBackdrop=true;});
        lifecycle("advanced real optics destroys native lens",[&]{cfg.clearGlassRealOptics=true;},[&]{cfg.clearGlassRealOptics=false;});
        lifecycle("lock destroys native lens",[&]{u.workstationLocked=true;},[&]{u.workstationLocked=false;});
        lifecycle("fullscreen suppression destroys native lens",[&]{u.hiddenByFullscreen=true;},[&]{u.hiddenByFullscreen=false;});
        lifecycle("screenshot suppression destroys native lens",[&]{u.screenshotHiding=true;},[&]{u.screenshotHiding=false;});
        const auto oldMonitor=u.hMon;
        lifecycle("monitor identity change destroys old lens",[&]{u.hMon=nullptr;},[&]{u.hMon=oldMonitor;});
        DestroyNativeClearLens(u);
        if(setInputShape(g)&&safeSync(g)){
            const HWND old=u.nativeClearLens.host;
            const bool changed=SetWindowDisplayAffinity(u.hwnd,WDA_MONITOR)&&ExactAffinity(u.hwnd,WDA_MONITOR);
            const bool result=SyncNativeClearLens(u,cfg,g,policy());
            check(changed&&!result&&!u.nativeClearLens.host&&!u.nativeClearLens.control&&u.nativeClearLens.failed&&
                  !u.nativeClearLens.visible&&(!old||!IsWindow(old)),"lost exact WDA_NONE fails closed and destroys native lens");
            check(!SyncNativeClearLens(u,cfg,g,policy())&&!u.nativeClearLens.host,"failed native lens does not retry while failure is latched");
            SetWindowDisplayAffinity(u.hwnd,WDA_NONE);
        }else check(false,"native lens restart for affinity failure");
    }

    DestroyNativeClearLens(u);
    check(!u.nativeClearLens.host&&!u.nativeClearLens.control&&!u.nativeClearLens.initialized&&!u.nativeClearLens.classAcquired&&
          g_nativeLensRuntime.users==0&&g_nativeLensRuntime.classUsers==0,
          "native lens cleanup releases window-scoped Magnification resources");
    // Two logical controllers acquire only the shared runtime/class leases, never
    // create a magnifier control, set its source, or sample a desktop pixel.
    NativeClearLens firstLease{},secondLease{};
    const bool firstMag=AcquireNativeMagRuntime(firstLease),firstClass=firstMag&&AcquireNativeLensClass(firstLease);
    const bool secondMag=AcquireNativeMagRuntime(secondLease),secondClass=secondMag&&AcquireNativeLensClass(secondLease);
    check(firstClass&&secondClass&&g_nativeLensRuntime.users==2&&g_nativeLensRuntime.classUsers==2,
          "two native controllers share runtime and registered window-class leases");
    ReleaseNativeLensClass(firstLease);ReleaseNativeMagRuntime(firstLease);
    WNDCLASSW leaseClass{};
    check(secondLease.initialized&&secondLease.classAcquired&&g_nativeLensRuntime.users==1&&g_nativeLensRuntime.classUsers==1&&
          GetClassInfoW(inst,kNativeClearLensClass,&leaseClass)&&leaseClass.lpfnWndProc==NativeClearLensWndProc,
          "first lease release leaves remaining controller runtime and class intact");
    ReleaseNativeLensClass(secondLease);ReleaseNativeMagRuntime(secondLease);
    leaseClass={};
    check(!firstLease.initialized&&!firstLease.classAcquired&&!secondLease.initialized&&!secondLease.classAcquired&&
          g_nativeLensRuntime.users==0&&g_nativeLensRuntime.classUsers==0&&!GetClassInfoW(inst,kNativeClearLensClass,&leaseClass),
          "last lease releases shared runtime and unregisters owned class");
    DestroyWindow(sentinel);DestroyWindow(u.inputHwnd);DestroyWindow(u.hwnd);DestroyWindow(bg);
    u.hwnd=nullptr;u.inputHwnd=nullptr;
    UnregisterClassW(L"JunkiNativeLensFixtureSentinel",inst);UnregisterClassW(L"JunkiNativeLensFixtureOverlay",inst);
    UnregisterClassW(L"JunkiNativeLensFixtureInput",inst);UnregisterClassW(L"JunkiNativeLensFixtureBg",inst);
    return failures?1:0;
}
