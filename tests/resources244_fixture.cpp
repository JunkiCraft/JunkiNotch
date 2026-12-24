#include "../junkinotch.wh.cpp"
#include <cstdio>
static int Resources244Fixture(){
    int fail=0,pass=0;auto check=[&](bool b,const char* name){std::printf("%s %s\n",b?"PASS":"FAIL",name);fail+=!b;pass+=b;return b;};
    using C=ResourceCompactStyle;using E=ResourceExpandedStyle;
    ModSettings cfg;check(cfg.sysMonCompactStyle==C::Rings&&cfg.sysMonExpandedStyle==E::TriRings&&cfg.sysMonShowCpu&&cfg.sysMonShowGpu&&cfg.sysMonShowRam,"Resources default styles and three metrics match Wac defaults");
    check(ParseResourceCompactStyle(-1)==C::Rings&&ParseResourceCompactStyle(6)==C::Rings&&ParseResourceExpandedStyle(-1)==E::TriRings&&ParseResourceExpandedStyle(4)==E::TriRings,"unknown style values normalize to defaults");
    const auto oldLoading=StudioData::loading;auto oldDiff=StudioData::diff;auto oldBase=StudioData::base;auto oldCurrent=StudioData::current;
    StudioData::loading=true;StudioData::diff.clear();StudioData::base.clear();StudioData::current.clear();
    for(int i=0;i<6;++i){StudioData::diff[L"systemMonitor.compactStyle"]={L"0",std::to_wstring(i)};check(int(ParseResourceCompactStyle(SettingsStore::ReadIntMig(nullptr,L"systemMonitor.compactStyle",nullptr,0)))==i,"compact persisted mode");
    }
    for(int i=0;i<4;++i){StudioData::diff[L"systemMonitor.expandedStyle"]={L"0",std::to_wstring(i)};check(int(ParseResourceExpandedStyle(SettingsStore::ReadIntMig(nullptr,L"systemMonitor.expandedStyle",nullptr,0)))==i,"expanded persisted mode including legacy");}
    StudioData::diff[L"systemMonitor.showGpu"]={L"1",L"0"};check(!SettingsStore::ReadBoolMig(nullptr,L"systemMonitor.showGpu",nullptr,true),"existing explicit GPU false preserved");
    StudioData::loading=oldLoading;StudioData::diff=std::move(oldDiff);StudioData::base=std::move(oldBase);StudioData::current=std::move(oldCurrent);
    check(FlowParseToken(L"sysmon")==ActivityId::SystemMonitor&&std::wstring(ActivityTitle(ActivityId::SystemMonitor,UiLang::En))==L"Resources","old activity ID and route preserved with new label");
    check(ResourcePercent(-1)==L"—"&&ResourcePercent(0)==L"0%"&&ResourcePercent(100)==L"100%"&&ResourceCapacity(-1,4)==L"—","unknown metrics distinct from actual zero");
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    u.studioSample=true;u.studioRasterScale=1;u.mode=JunkiNotchVisualMode::Compact;u.compactPrimary=ActivityId::SystemMonitor;
    cfg.liveBackdrop=false;cfg.diagnosticBackdrop=false;cfg.theme=JunkiNotchTheme::Solid;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();QueryPerformanceFrequency(&u.qpcFreq);g_settings=cfg;
    if(!check(InitD2DResources(u)&&EnsureRenderSurface(u,cfg),"native synthetic GDI surface and resource typography"))return 1;
    u.cpuSampleValid=u.ramSampleValid=true;u.cpuPercent=43;u.gpuPercent=76;u.ramPercent=65;
    u.resourceCpuPeak=80;u.resourceGpuPeak=92;u.resourceRamPeak=71;u.ramUsedGb=10.4f;u.ramTotalGb=16.f;u.resourceVramUsedGb=2.4f;u.resourceVramTotalGb=4.f;
    u.resourceGpuName=L"NVIDIA GeForce GTX 1650";u.resourceLogicalCores=12;u.resourceCoreBarCount=10;u.resourceHistoryCount=16;
    for(int i=0;i<10;++i)u.resourceCoreLoads[i]=.1f+.08f*i;
    for(int i=0;i<16;++i){u.resourceCpuHistory[i]=.2f+.04f*(i%7);u.resourceGpuHistory[i]=.3f+.04f*(i%11);u.resourceRamHistory[i]=.61f+.005f*i;}
    const auto compactRect=ResourceRect(20,20,220,28),expandedRect=ResourceRect(20,65,374,125);
    auto raster=[&](bool expanded,bool dark){
        u.rt->BeginDraw();u.rt->SetTransform(D2D1::Matrix3x2F::Identity());u.rt->Clear(D2D1::ColorF(0,0,0,0));
        MaterialPalette pal{};pal.textPrimary=dark?D2D1::ColorF(1,1,1,1):D2D1::ColorF(.05f,.06f,.08f,1);pal.textSecondary=dark?D2D1::ColorF(.9f,.9f,.9f,.68f):D2D1::ColorF(.1f,.1f,.1f,.7f);
        if(expanded)DrawResourceExpanded(u,cfg,expandedRect,pal);else DrawResourceCompact(u,cfg,compactRect,pal.textPrimary);
        if(FAILED(u.rt->EndDraw()))return uint64_t(0);GdiFlush();if(!u.dibBits)return uint64_t(0);
        const auto* pixels=static_cast<const uint32_t*>(u.dibBits);const auto rc=expanded?expandedRect:compactRect;
        uint64_t hash=14695981039346656037ULL;size_t visible=0;
        for(int y=int(rc.top);y<int(rc.bottom);++y)for(int x=int(rc.left);x<int(rc.right);++x){auto q=pixels[size_t(y)*u.canvasPxW+x];hash=(hash^q)*1099511628211ULL;visible+=(q>>24)>0;}
        return visible>30?hash:0;
    };
    std::set<uint64_t> hashes;MediaState media;float w=0,h=0,r=0,a=0;
    for(int i=0;i<6;++i){cfg.sysMonCompactStyle=static_cast<C>(i);ComputeTargetGeometry(u,cfg,media,w,h,r,a);
        check(w>=ResourceCompactWidth(cfg)+25.f&&w<340.f&&h>=24.f,"compact style fits actual target geometry");
        const auto dark=raster(false,true),light=raster(false,false);
        check(dark&&light&&dark!=light,"compact native dark/light resource rendering");hashes.insert(dark);}
    check(hashes.size()==6,"all six compact modes draw distinct output");
    hashes.clear();u.mode=JunkiNotchVisualMode::Expanded;u.expandedActivity=ActivityId::SystemMonitor;
    for(int i=0;i<3;++i){cfg.sysMonExpandedStyle=static_cast<E>(i);ComputeTargetGeometry(u,cfg,media,w,h,r,a);
        check(w>=350.f&&h>=160.f,"expanded resource target reserves room for cards");
        const auto dark=raster(true,true),light=raster(true,false);check(dark&&light&&dark!=light,"expanded native dark/light resource rendering");hashes.insert(dark);}
    check(hashes.size()==3,"all three expanded Wac modes draw distinct output");
    cfg.sysMonShowCpu=cfg.sysMonShowGpu=cfg.sysMonShowRam=false;cfg.sysMonCompactStyle=C::Rings;
    check(ResourceCompactWidth(cfg)==0&&raster(false,true)!=0,"all compact metrics off keeps Resources navigation reachable");
    cfg.sysMonShowCpu=cfg.sysMonShowGpu=cfg.sysMonShowRam=true;
    cfg.sysMonExpandedStyle=E::TriRings;u.cpuSampleValid=false;u.gpuPercent=-1;u.resourceGpuHistory.fill(-1);
    check(raster(true,true)!=0,"unavailable GPU/CPU do not prevent RAM or cards from rendering");
    // Actual Settings view hit targets at all supported DPI and locales.
    using namespace GearSettings;
    view=std::make_unique<View>();auto& v=*view;v.owner=&u;v.page=5;v.focusIndex=1;
    WNDCLASSW wc{};wc.lpfnWndProc=GearSettings::proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"JunkiResource244QA";
    if(!RegisterClassW(&wc))return 1;
    HWND hwnd=CreateWindowExW(0,wc.lpszClassName,L"Resources QA",WS_POPUP,0,0,654,584,nullptr,nullptr,wc.hInstance,nullptr);
    if(!hwnd)return 1;
    for(float scale:{1.f,1.25f,1.5f})for(auto lang:{UiLang::En,UiLang::Vi}){
        v.dpi=scale;cfg.resolvedLang=lang;cfg.sysMonExpandedStyle=E::TriRings;g_settings=cfg;
        SetWindowPos(hwnd,nullptr,0,0,v.px(654),v.px(584),SWP_NOZORDER|SWP_NOACTIVATE);
        v.go(5);v.draw();
        auto find=[&](const wchar_t* key,const std::wstring& value){return std::find_if(v.targets.begin(),v.targets.end(),[&](const auto& t){return t.key==key&&t.value==value;});};
        auto entry=find(L"detail",L"18");bool valid=entry!=v.targets.end();
        if(valid){auto t=*entry;v.apply(t);Sleep(350);v.draw();}
        valid&=v.detail==18;
        for(auto key:{L"systemMonitor.compactStyle",L"systemMonitor.expandedStyle"}){
            const int n=std::wstring_view(key)==L"systemMonitor.compactStyle"?6:4;
            for(int i=0;i<n;++i){auto t=find(key,std::to_wstring(i));if(t==v.targets.end()){valid=false;continue;}
                const RECT rr=t->r;const auto hit=v.find({(rr.left+rr.right)/2,(rr.top+rr.bottom)/2});
                valid&=rr.left>=0&&rr.top>=0&&rr.right<=v.px(654)&&rr.bottom<=v.px(584)&&hit>=0&&v.targets[hit].key==key&&v.targets[hit].value==std::to_wstring(i);
            }
        }
        for(auto key:{L"systemMonitor.enabled",L"systemMonitor.showCpu",L"systemMonitor.showGpu",L"systemMonitor.showRam"}){
            auto t=std::find_if(v.targets.begin(),v.targets.end(),[&](const auto& t){return t.key==key;});valid&=t!=v.targets.end()&&t->r.bottom<=v.px(584);
        }
        cfg.sysMonExpandedStyle=E::Legacy;g_settings=cfg;v.draw();
        for(auto key:{L"systemMonitor.showNetwork",L"systemMonitor.showDisk"}){auto t=std::find_if(v.targets.begin(),v.targets.end(),[&](const auto& t){return t.key==key;});valid&=t!=v.targets.end()&&t->r.bottom<=v.px(584);}
        v.back();valid&=v.page==5&&v.detail==0;check(valid,"actual Resources Settings entry, six compact + four expanded options and legacy switches");
    }
    DestroyWindow(hwnd);DestroyRenderSurface(u);CloseResourceTelemetry(u);
    std::printf("RESOURCES244_RESULT passes=%d failures=%d\n",pass,fail);return fail?1:0;
}
int main(){return Resources244Fixture();}
