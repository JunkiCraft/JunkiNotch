#include "../junkinotch.wh.cpp"
#include <cstdio>
int main(){
    CoInitializeEx(nullptr,COINIT_MULTITHREADED);
    auto ui=std::make_unique<JunkiNotchUiController>();ui->studioSample=true;ModSettings cfg{};
    ComPtr<ID2D1Factory> d2d;ComPtr<IWICImagingFactory> wic;ComPtr<IWICBitmap> bitmap;ComPtr<ID2D1RenderTarget> target;
    if(FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED,d2d.Put()))||FAILED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(wic.Put()))))return 1;
    constexpr UINT w=300,h=530;
    if(FAILED(wic->CreateBitmap(w,h,GUID_WICPixelFormat32bppPBGRA,WICBitmapCacheOnLoad,bitmap.Put()))||
       FAILED(d2d->CreateWicBitmapRenderTarget(bitmap.Get(),D2D1::RenderTargetProperties(D2D1_RENDER_TARGET_TYPE_SOFTWARE,D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED),96,96),target.Put())))return 2;
    ui->d2dFactory=d2d;auto& mc=ui->matCache;MaterialPalette p{};p.textPrimary=D2D1::ColorF(1.f,1.f,1.f,1.f);p.isLight=false;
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
    // Actual volume capsule pixels: idle 4 DIP, hovered 6, held 6.
    ui->musicVolumeRail.value=1.f;ui->musicVolumeHover.value=0.f;ui->musicVolumeVisual.step(.8f,.016f,true);
    DrawMusicVolumeRail(ctx,hw,20,120,200);
    ui->musicVolumeHover.value=1.f;DrawMusicVolumeRail(ctx,hw,20,120,230);
    ui->activeDragId=HitId::VolumeSlider;ui->musicDragHit={HitId::VolumeSlider,0,{20,249,120,271},true};
    ui->paintSlider=HitId::VolumeSlider;ui->sliderDepth.Snap(1.f);
    DrawMusicVolumeRail(ctx,hw,20,120,260);
    ui->activeDragId=HitId::None;ui->musicDragHit={};
    // Create the same speaker body geometry as the UI and paint zero, low, high and mute.
    ComPtr<ID2D1GeometrySink> sink;
    if(FAILED(d2d->CreatePathGeometry(mc.geoSpeaker.Put()))||FAILED(mc.geoSpeaker->Open(sink.Put())))return 4;
    const D2D1_POINT_2F points[]={{-.45f,-.22f},{-.20f,-.22f},{.08f,-.46f},{.08f,.46f},{-.20f,.22f},{-.45f,.22f}};
    sink->BeginFigure(points[0],D2D1_FIGURE_BEGIN_FILLED);
    for(int i=1;i<6;++i)sink->AddLine(points[i]);
    sink->EndFigure(D2D1_FIGURE_END_CLOSED);if(FAILED(sink->Close()))return 4;
    for(int i=0;i<4;++i){
        hw.muted=i==3;hw.volume=i==0?0.f:i==1?.25f:.8f;
        ui->musicVolumeVisual.step(hw.muted?0.f:hw.volume,.016f,true);
        const float x=155.f+i*40.f;
        DrawMusicVolumeIcon(ctx,{x-12,228,x+12,252},hw,false);
    }
    // Ordinary seek uses a 222 DIP rail and a stable hover/drag profile.
    DrawMusicRail(ctx,38,260,310,.8f,0,0,mc.brTextPrimary.Get(),2.f,true);
    DrawMusicRail(ctx,38,260,340,.8f,1,0,mc.brTextPrimary.Get(),2.f,true);
    DrawMusicRail(ctx,38,260,370,.8f,1,1,mc.brTextPrimary.Get(),2.f,true);
    // Same next glyph in a stable, hover and pressed pose; hit rectangle must not grow.
    for(int row=0;row<3;++row){
        const float y=410.f+40.f*row;
        ui->hoveredId=row?HitId::MediaNext:HitId::None;
        ui->pressedId=row==2?HitId::MediaNext:HitId::None;
        for(int f=0;f<40;++f)ui->musicControlMotion.step(ui->hoveredId,ui->pressedId,true,false,.016f);
        DrawMusicControl(ctx,{80,y-14,108,y+14},HitId::MediaNext,IconGlyph::Next,true,19.2f);
    }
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
    int volumeCount[3]{};
    for(int n=0;n<3;++n)for(int y=200+30*n-9;y<200+30*n+9;++y)if(pixel(35,y)>200)++volumeCount[n];
    const bool stableVolume=volumeCount[0]==4&&volumeCount[1]==6&&volumeCount[2]==6;
    std::printf("%s volume rail thickness stays stable: %d, %d, %d DIP\n",stableVolume?"PASS":"FAIL",volumeCount[0],volumeCount[1],volumeCount[2]);
    int waves[4]{};
    for(int n=0;n<4;++n){const int x=155+n*40;for(int y=229;y<252;++y)for(int xx=x+3;xx<x+11;++xx)if(pixel(xx,y)>100)++waves[n];}
    const bool speakerVariants=waves[0]==0&&waves[1]>0&&waves[2]>waves[1]&&waves[3]>0;
    std::printf("%s rendered speaker has zero/one/two waves and mute stroke (%d,%d,%d,%d)\n",speakerVariants?"PASS":"FAIL",waves[0],waves[1],waves[2],waves[3]);
    int seekCount[3]{};
    for(int n=0;n<3;++n)for(int y=310+30*n-9;y<310+30*n+9;++y)if(pixel(50,y)>200)++seekCount[n];
    const bool stableSeek=seekCount[0]==4&&seekCount[1]==6&&seekCount[2]==6;
    const bool fixedEnds=pixel(37,310)<15&&pixel(37,340)<15&&pixel(37,370)<15&&
                         pixel(260,310)<15&&pixel(260,340)<15&&pixel(260,370)<15;
    std::printf("%s rendered compact seek rail: %d/%d/%d DIP, fixed 222 DIP endpoints\n",
        stableSeek&&fixedEnds?"PASS":"FAIL",seekCount[0],seekCount[1],seekCount[2]);
    int bright[3]{};
    for(int row=0;row<3;++row)for(int y=395+40*row;y<425+40*row;++y)
        for(int x=79;x<110;++x)if(pixel(x,y)>180)++bright[row];
    const bool icons=bright[1]>bright[0]&&bright[2]<bright[0]&&pixel(85,442)<15;
    std::printf("%s icon-only hover grows and press compresses (%d/%d/%d); no chip\n",
        icons?"PASS":"FAIL",bright[0],bright[1],bright[2]);
    bool fixedIconHits=true;int iconHits=0;
    for(const auto& item:hits)if(item.id==HitId::MediaNext){
        fixedIconHits&=item.rect.left==80.f&&item.rect.right==108.f;
        ++iconHits;
    }
    fixedIconHits&=iconHits==3;
    std::printf("%s icon hit bounds unchanged across all poses\n",fixedIconHits?"PASS":"FAIL");
    return fixedIconHits&&icons&&count[0]==4&&count[1]==6&&count[2]==10&&hit&&one&&changed&&stableVolume&&speakerVariants&&stableSeek&&fixedEnds?0:6;
}