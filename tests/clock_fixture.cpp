#include <winsock2.h>
#include <windows.h>
static WORD fixtureHour=22;
static void WINAPI FixtureLocalTime(LPSYSTEMTIME st){*st={2026,12,3,23,fixtureHour,25,0,0};}
static int WINAPI FixtureTime(LPCWSTR,DWORD flags,const SYSTEMTIME* st,LPCWSTR fmt,LPWSTR out,int n){return GetTimeFormatEx(L"en-US",flags,st,fmt,out,n);}
static int WINAPI FixtureDate(LPCWSTR,DWORD flags,const SYSTEMTIME* st,LPCWSTR fmt,LPWSTR out,int n,LPCWSTR cal){return GetDateFormatEx(L"en-US",flags,st,fmt,out,n,cal);}
#define GetLocalTime FixtureLocalTime
#define GetTimeFormatEx FixtureTime
#define GetDateFormatEx FixtureDate
#include "../junkinotch.wh.cpp"
#undef GetLocalTime
#undef GetTimeFormatEx
#undef GetDateFormatEx
#include <cstdio>
int main(){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    auto u=std::make_unique<JunkiNotchUiController>();u->studioSample=true;
    if(!InitD2DResources(*u))return 1;
    ModSettings cfg{};cfg.clockRing=3;cfg.showDateTime=true;cfg.clock24Hour=false;cfg.eyesEnabled=false;HwState hw{};hw.hasBattery=true;
    bool all=true;int cases=0,oldClips=0;
    for(float textScale:{1.f,1.25f})for(float scale:{1.f,1.25f,1.5f})for(WORD hour:{10,22}){
        fixtureHour=hour;RebuildTextFormats(*u,textScale);
        auto* dw=u->dwriteFactory.Get();auto* dateFace=u->tfPanelClockDate.Get();auto* timeFace=u->tfPanelClockTime.Get();auto* suffix=u->tfPanelClockPeriod.Get();
        const wchar_t* period=hour>=12?L"PM":L"AM";const wchar_t* time=hour>=12?L"10:25":L"10:25";const wchar_t* date=L"Wed 23 Dec 2026";
        const float center=160,start=center-58,dwDate=MeasureTextDip(dw,dateFace,date),tw=MeasureTextDip(dw,timeFace,time),pw=MeasureTextDip(dw,suffix,period);
        const auto runs=LayoutPanelClockRuns(center,start,dwDate,tw,pw,true);
        const float oldBoundary=std::min(center+47.f,start+dwDate+7.f);if(center+98.f-(oldBoundary+tw+4.f)<pw)++oldClips;
        const UINT width=UINT(360*scale),height=UINT(180*scale);ComPtr<IWICBitmap> bitmap;ComPtr<ID2D1RenderTarget> target;
        if(FAILED(u->wicFactory->CreateBitmap(width,height,GUID_WICPixelFormat32bppPBGRA,WICBitmapCacheOnLoad,bitmap.Put()))||FAILED(u->d2dFactory->CreateWicBitmapRenderTarget(bitmap.Get(),D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96*scale,96*scale),target.Put())))return 2;
        MaterialResourceCache cache;MaterialPalette pal{};pal.textPrimary=D2D1::ColorF(1,1,1,1);pal.isLight=false;
        if(FAILED(target->CreateSolidColorBrush(pal.textPrimary,cache.brTextPrimary.Put()))||FAILED(target->CreateSolidColorBrush(pal.textPrimary,cache.brScratch.Put())))return 3;
        target->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);UiDrawCtx ctx{*u,cfg,cache,pal,target.Get()};
        target->BeginDraw();target->Clear(D2D1::ColorF(.02f,.02f,.02f));
        DrawPanelClock(ctx,center,24,hw);
        target->DrawTextW(date,UINT32(wcslen(date)),dateFace,{start,24+32-10,start+dwDate+30.f,24+32+10},cache.brTextPrimary.Get(),D2D1_DRAW_TEXT_OPTIONS_CLIP);
        target->DrawTextW(period,2,suffix,{runs.periodX,24+32-9.5f,runs.periodX+pw+30.f,24+32+10.5f},cache.brTextPrimary.Get(),D2D1_DRAW_TEXT_OPTIONS_CLIP);
        DrawCompactMusicClock(ctx,center,100,hw,false);
        const float ctw=MeasureTextDip(dw,u->tfCompactClock.Get(),time),cpw=MeasureTextDip(dw,u->tfCompactPeriod.Get(),period);
        const float compactX=center-.5f*(ctw+cpw+4.f)+ctw+4.f;
        target->DrawTextW(period,2,u->tfCompactPeriod.Get(),{compactX,100+32-8,compactX+cpw+30.f,100+32+12},cache.brTextPrimary.Get(),D2D1_DRAW_TEXT_OPTIONS_CLIP);
        if(FAILED(target->EndDraw()))return 4;
        std::vector<BYTE> px(width*height*4);if(FAILED(bitmap->CopyPixels(nullptr,width*4,UINT(px.size()),px.data())))return 5;
        auto compare=[&](float left,float right,int y){
            const int a=std::max(0,int(std::floor(left*scale))),b=std::min(int(width),int(std::ceil(right*scale))),delta=int(32*scale);
            int n=0,diffs=0;
            for(int j=int((y-10)*scale);j<int((y+11)*scale);++j)for(int i=a;i<b;i++){
                auto q=px[(j*width+i)*4],ref=px[((j+delta)*width+i)*4];n+=ref>100;diffs+=std::abs(int(q)-int(ref))>3;
            }
            return n>10&&diffs==0;
        };
        bool pane=compare(runs.periodX,runs.periodRight,24)&&compare(start,runs.dateRight,24);
        bool compact=compare(compactX,compactX+cpw+3,100);
        bool bounds=runs.periodRight-runs.periodX>=pw+2.9f&&runs.periodRight<=center+144.1f&&runs.dateRight-start>=dwDate+1.f&&runs.timeRight<=runs.periodX;
        bool ok=pane&&compact&&bounds;all&=ok;++cases;std::printf("%s %s text %.0f DPI %.0f panel=%d compact=%d bounds=%d\n",ok?"PASS":"FAIL",hour>=12?"PM":"AM",textScale*100,scale*100,pane,compact,bounds);
        if(hour==22&&textScale==1.25f&&scale==1.5f){BITMAPFILEHEADER fh{0x4d42,DWORD(54+px.size()),0,0,54};BITMAPINFOHEADER bi{40,LONG(width),-LONG(height),1,32,BI_RGB,DWORD(px.size()),0,0,0,0};if(auto f=fopen("clock-ampm-fixture.bmp","wb")){fwrite(&fh,14,1,f);fwrite(&bi,40,1,f);fwrite(px.data(),px.size(),1,f);fclose(f);}}
    }
    std::printf("Baseline fixed boundary too narrow in %d/%d cases.\n",oldClips,cases);
    return all&&cases==12&&oldClips>0?0:6;
}