#include "../junkinotch.wh.cpp"
#include <cassert>
#include <cstdio>
int main(){
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    auto owner=std::make_unique<JunkiNotchUiController>();
    auto& u=*owner;u.studioSample=true;u.studioRasterScale=1;
    g_rtState=u.runtimeState=std::make_shared<ModRuntimeState>();
    g_settings=ModSettings{};
    using namespace GearSettings;
    view=std::make_unique<View>();auto& v=*view;v.owner=&u;v.page=4;v.focusIndex=1;
    WNDCLASSW wc{};wc.lpfnWndProc=GearSettings::proc;wc.hInstance=GetModuleHandleW(nullptr);wc.lpszClassName=L"JunkiLyricsSourceQA";
    assert(RegisterClassW(&wc));
    HWND h=CreateWindowExW(0,wc.lpszClassName,L"QA",WS_POPUP,0,0,654,584,nullptr,nullptr,wc.hInstance,nullptr);assert(h);
    const std::array keys{L"lyrics.onlineAuto",L"lyrics.betterLyrics",L"lyrics.unison",L"lyrics.lrcRed",L"lyrics.qq",L"lyrics.lrclib",L"lyrics.kugou",L"lyrics.megalobiz"};
    for(auto k:keys)StudioData::current[k]=L"1";
    StudioData::current[L"general.language"]=L"en";
    StudioData::current[L"island.scale"]=L"100";
    StudioData::current[L"appearance.idleBehavior"]=L"notch";
    StudioData::current[L"appearance.islandStyle"]=L"notch";
    StudioData::current[L"appearance.reducedMotion"]=L"auto";
    StudioData::current[L"media.enabled"]=L"1";
    StudioData::current[L"media.artwork"]=L"1";
    StudioData::current[L"lyrics.compactEnabled"]=L"1";
    StudioData::current[L"lyrics.karaokeHighlight"]=L"1";
    StudioData::current[L"lyrics.offsetMs"]=L"0";
    StudioData::current[L"appearance.glass"]=L"1";
    StudioData::current[L"media.hoverOpen"]=L"1";
    StudioData::current[L"eyes.enabled"]=L"1";
    StudioData::current[L"timer.showDateTime"]=L"1";
    int failures=0;
    for(float scale:{1.f,1.25f,1.5f}){
        v.dpi=scale;SetWindowPos(h,nullptr,0,0,v.px(654),v.px(584),SWP_NOZORDER|SWP_NOACTIVATE);
        for(auto lang:{UiLang::En,UiLang::Vi}){
            g_settings.resolvedLang=lang;StudioData::current[L"general.language"]=lang==UiLang::Vi?L"vi":L"en";v.go(4);v.draw();
            auto i=std::find_if(v.targets.begin(),v.targets.end(),[](const auto& x){return x.key==L"detail"&&x.value==L"16";});
            if(i==v.targets.end()){++failures;continue;}const auto target=*i;v.apply(target);Sleep(350);v.draw();
            bool ok=v.detail==16;
            for(const auto* key:keys){
                auto row=std::find_if(v.targets.begin(),v.targets.end(),[&](const auto& target){return target.key==key;});
                if(row==v.targets.end()){ok=false;continue;}
                const RECT r=row->r;
                const auto index=v.find({(r.left+r.right)/2,(r.top+r.bottom)/2});
                ok&=r.left>=0&&r.right<=v.px(654)&&r.top>=0&&r.bottom<=v.px(584)&&index>=0&&v.targets[index].key==key;
            }
            if(scale==1.f&&lang==UiLang::Vi){
                HBITMAP bmp=(HBITMAP)GetCurrentObject(v.frame.dc,OBJ_BITMAP);BITMAP bm{};GetObjectW(bmp,sizeof bm,&bm);GdiFlush();
                BITMAPINFO bi{};bi.bmiHeader={40,bm.bmWidth,-bm.bmHeight,1,32,BI_RGB,0,0,0,0,0};
                std::vector<BYTE> buf(4*bm.bmWidth*bm.bmHeight);
                if(GetDIBits(v.frame.dc,bmp,0,bm.bmHeight,buf.data(),&bi,DIB_RGB_COLORS)){
                    BITMAPFILEHEADER fh{0x4d42,DWORD(54+buf.size()),0,0,54};
                    auto f=fopen("lyrics-source-fixture.bmp","wb");
                    if(f){fwrite(&fh,14,1,f);fwrite(&bi.bmiHeader,40,1,f);fwrite(buf.data(),buf.size(),1,f);fclose(f);}
                }
            }
            v.back();ok&=v.page==4&&v.detail==0;
            v.go(2);v.draw();
            bool clean=true;int nav=0,drag=0;for(const auto& target:v.targets){
                if(target.key==L"nav"&&target.r.left<v.px(192))++nav;
                if(target.key==L"nav"&&target.value==L"10")clean=false;
                if(target.key==L"drag")++drag;
            }
            clean&=nav==15&&drag==8;
            v.go(5);v.draw();int cards=0;for(const auto& target:v.targets)if(target.key==L"pickWidget"){++cards;clean&=target.value!=L"1";}
            clean&=cards==8;
            v.go(0);v.draw();
            const auto has=[&](std::wstring key,std::wstring value=L""){
                return std::any_of(v.targets.begin(),v.targets.end(),[&](const auto& t){return t.key==key&&(value.empty()||t.value==value);});
            };
            const bool general=has(L"general.language",L"en")&&has(L"general.language",L"vi")&&has(L"detail",L"1");
            printf("%s language and shortcuts in General %d%% %s\n",general?"PASS":"FAIL",int(scale*100),lang==UiLang::Vi?"VI":"EN");failures+=!general;
            v.go(3);v.draw();
            const bool accessibility=has(L"appearance.reducedMotion",L"auto")&&has(L"appearance.reducedMotion",L"on")&&has(L"appearance.reducedMotion",L"off");
            printf("%s motion accessibility settings %d%% %s\n",accessibility?"PASS":"FAIL",int(scale*100),lang==UiLang::Vi?"VI":"EN");failures+=!accessibility;
            // All navigable pages are rendered without touching the user's settings.
            bool layout=true;int maxBottom=0;
            for(int page:View::navIds){
                v.go(page);v.draw();
                int endPrev=0;int seen=0;
                for(const auto& target:v.targets){
                    const RECT r=target.r;
                    if(target.key==L"nav"&&r.left<v.px(192)){
                        layout&=r.top>=endPrev;endPrev=r.bottom;++seen;
                    }
                    layout&=r.left>=0&&r.top>=0&&r.right<=v.px(654)&&r.bottom<=v.px(584);
                    maxBottom=std::max(maxBottom,int(r.bottom));
                    if(!layout&&r.bottom>v.px(584))printf("  clipped page=%d bottom=%ld key=%ls\n",page,r.bottom,target.key.c_str());
                }
                layout&=seen==15;
            }
            printf("%s all 15 main pages and grouped sidebar fit %d%% %s (bottom=%d)\n",
                layout?"PASS":"FAIL",int(scale*100),lang==UiLang::Vi?"VI":"EN",maxBottom);failures+=!layout;
            if(scale==1.f&&lang==UiLang::En){
                const std::pair<int,const char*> pages[]={{0,"settings-general.bmp"},{3,"settings-appearance.bmp"},{4,"settings-music.bmp"}};
                for(const auto& [page,file]:pages){
                    v.go(page);Sleep(600);v.draw();
                    HBITMAP bmp=(HBITMAP)GetCurrentObject(v.frame.dc,OBJ_BITMAP);BITMAP bm{};GetObjectW(bmp,sizeof bm,&bm);GdiFlush();
                    BITMAPINFO bi{};bi.bmiHeader={40,bm.bmWidth,-bm.bmHeight,1,32,BI_RGB,0,0,0,0,0};
                    std::vector<BYTE> buf(4*bm.bmWidth*bm.bmHeight);
                    if(GetDIBits(v.frame.dc,bmp,0,bm.bmHeight,buf.data(),&bi,DIB_RGB_COLORS)){
                        BITMAPFILEHEADER fh{0x4d42,DWORD(54+buf.size()),0,0,54};
                        auto f=fopen(file,"wb");if(f){fwrite(&fh,14,1,f);fwrite(&bi.bmiHeader,40,1,f);fwrite(buf.data(),buf.size(),1,f);fclose(f);}
                    }
                }
            }
            v.go(5);v.draw();
            auto weather=std::find_if(v.targets.begin(),v.targets.end(),[](const auto& t){return t.key==L"detail"&&t.value==L"15";});
            bool weatherOk=weather!=v.targets.end();
            if(weatherOk){
                auto t=*weather;v.apply(t);v.draw();
                auto location=std::find_if(v.targets.begin(),v.targets.end(),[](const auto& t){return t.key==L"detail"&&t.value==L"5";});
                weatherOk=v.detail==15&&location!=v.targets.end();
                if(weatherOk){t=*location;v.apply(t);v.draw();weatherOk=v.detail==5&&v.input!=nullptr;v.back();weatherOk&=v.detail==15&&v.input==nullptr;}
                v.back();weatherOk&=v.page==5&&v.detail==0;
            }
            printf("%s weather location navigation and back %d%% %s\n",weatherOk?"PASS":"FAIL",int(scale*100),lang==UiLang::Vi?"VI":"EN");failures+=!weatherOk;
            v.go(5);
            v.go(10);clean&=v.page==5;v.go(9);clean&=v.adjacent(1)==11;v.go(11);clean&=v.adjacent(-1)==9;
            printf("%s retired page and widget removed %d%% %s\n",clean?"PASS":"FAIL",int(scale*100),lang==UiLang::Vi?"VI":"EN");failures+=!clean;

            printf("%s Lyrics Source layout %d%% %s\n",ok?"PASS":"FAIL",int(scale*100),lang==UiLang::Vi?"VI":"EN");failures+=!ok;
        }
    }
    DestroyWindow(h);view.reset();return failures?1:0;
}
