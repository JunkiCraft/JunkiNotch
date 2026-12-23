#include "../junkinotch.wh.cpp"
#include <cstdio>
int main(){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    auto ui=std::make_unique<JunkiNotchUiController>();ui->studioSample=true;ModSettings cfg{};
    ComPtr<ID2D1Factory> d2d;ComPtr<IWICImagingFactory> wic;ComPtr<IWICBitmap> bitmap;ComPtr<ID2D1RenderTarget> target;
    if(FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,d2d.Put()))||FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(wic.Put()))))return 1;
    constexpr UINT w=300,h=180;
    if(FAILED(wic->CreateBitmap(w,h,GUID_WICPixelFormat32bppPBGRA,WICBitmapCacheOnLoad,bitmap.Put()))||
       FAILED(d2d->CreateWicBitmapRenderTarget(bitmap.Get(),D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96),target.Put())))return 2;
    auto& mc=ui->matCache;MaterialPalette p{};p.textPrimary=D2D1::ColorF(1.f,1.f,1.f,1.f);p.isLight=false;
    if(FAILED(target->CreateSolidColorBrush(p.textPrimary,mc.brScratch.Put()))||FAILED(target->CreateSolidColorBrush(p.textPrimary,mc.brTextPrimary.Put()))||FAILED(target->CreateSolidColorBrush(D2D1::ColorF(.25f,.25f,.25f),mc.brSliderTrack.Put())))return 3;
    UiDrawCtx ctx{*ui,cfg,mc,p,target.Get()};HwState hw{};hw.volume=.5f;hw.audioReady=true;
    target->BeginDraw();target->Clear(D2D1::ColorF(.04f,.04f,.04f));
    DrawMusicRail(ctx,20,280,20,.5f,0,0,mc.brTextPrimary.Get());
    DrawMusicRail(ctx,20,280,60,.5f,1,0,mc.brTextPrimary.Get());
    DrawMusicRail(ctx,20,280,100,.5f,1,1,mc.brTextPrimary.Get());
    ui->musicVolumeRail.value=.5f;DrawMusicVolumeRail(ctx,hw,20,280,140);
    MediaState media{};media.identity=3;
    for(uint64_t i=1;i<=4;++i){MediaSessionSummary item{};item.identity=i;item.title=L"Track";item.paused=true;media.sessions.push_back(item);}
    DrawMusicSourceDots(ctx,media,150,165);
    media.identity=4;DrawMusicSourceDots(ctx,media,150,175);
    if(FAILED(target->EndDraw()))return 4;
    std::vector<BYTE> pixels(w*h*4);if(FAILED(bitmap->CopyPixels(nullptr,w*4,UINT(pixels.size()),pixels.data())))return 5;
    int count[3]{};for(int n=0;n<3;n++)for(int y=20+40*n-10;y<20+40*n+10;y++)if(pixels[(y*w+50)*4]>200)count[n]++;
    const auto& hits=ui->pendingHits;auto it=std::find_if(hits.begin(),hits.end(),[](const auto& hit){return hit.id==HitId::VolumeSlider;});
    bool hit=it!=hits.end()&&it->rect.left==150.f&&it->rect.right==280.f;
    std::printf("%s rendered rail thickness %d, %d, %d DIP\n",count[0]==4&&count[1]==6&&count[2]==10?"PASS":"FAIL",count[0],count[1],count[2]);
    std::printf("%s volume hit follows visible animated width\n",hit?"PASS":"FAIL");
    BITMAPFILEHEADER fh{0x4d42,DWORD(54+pixels.size()),0,0,54};BITMAPINFOHEADER bi{40,LONG(w),-LONG(h),1,32,BI_RGB,DWORD(pixels.size()),0,0,0,0};
    auto file=fopen("rail-motion-fixture.bmp","wb");if(file){fwrite(&fh,14,1,file);fwrite(&bi,40,1,file);fwrite(pixels.data(),pixels.size(),1,file);fclose(file);}
    const auto pixel=[&](int x,int y){return int(pixels[(y*w+x)*4]);};
    const int dim=pixel(141,165),active=pixel(153,165);
    const auto nearThird=[&](int val){return std::abs((val-10)*3-(active-10))<=8;};
    const bool one=active>220&&dim>65&&dim<105&&nearThird(dim)&&pixel(147,165)==dim&&pixel(159,165)==dim;
    const bool changed=pixel(159,175)>220&&pixel(153,175)==dim&&pixel(141,175)==dim&&pixel(147,175)==dim;
    std::printf("%s one selected media-source dot; active=%d inactive=%d\n",one?"PASS":"FAIL",active,dim);
    std::printf("%s only newly selected dot illuminates\n",changed?"PASS":"FAIL");
    return count[0]==4&&count[1]==6&&count[2]==10&&hit&&one&&changed?0:6;
}