#include "../junkinotch.wh.cpp"
#include <cstdio>
#include <thread>
#include <type_traits>

int main() {
    SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    winrt::init_apartment(winrt::apartment_type::single_threaded);
    int failures=0;
    auto check=[&](bool ok,const char* label) {
        printf("%s %s\n",ok?"PASS":"FAIL",label);
        failures+=!ok;
    };

    auto makePacket=[](uint64_t epoch,bool masked,long x,uint8_t value) {
        ClearDxgiPacket packet;
        packet.roi={x,0,x+2,2};
        packet.maskEpoch=epoch;
        packet.masked=masked;
        packet.pixels.assign(2*2*4,value);
        return packet;
    };

    // Mailbox only: the pixels below are artificial byte markers.
    // No window creation, Desktop Duplication, GPU mapping, or real capture.
    ClearDxgiMailbox mb;
    ClearDxgiPacket result;
    check(!mb.take(result),"initial mailbox has no ROI");
    mb.publish(makePacket(1,false,1,0x11));
    check(mb.take(result)&&result.maskEpoch==1&&!result.masked&&
         result.roi.left==1&&result.pixels.size()==16&&result.pixels[0]==0x11,
         "published synthetic ROI is transferred intact");
    check(!mb.take(result),"mailbox consumes packet once");

    mb.publish(makePacket(1,false,2,0x22));
    mb.publish(makePacket(1,false,3,0x33));
    check(mb.take(result)&&result.roi.left==3&&result.pixels.size()==16&&result.pixels[0]==0x33,
         "newest ROI wins rather than FIFO backlog");
    check(!mb.take(result),"replaced ROI cannot be recovered");

    mb.publish(makePacket(1,false,4,0x44));
    check(mb.advanceMask(true)==2&&mb.masked()&&mb.maskEpoch()==2,"mask epoch advances");
    check(!mb.take(result),"mask transition purges old pending ROI immediately");
    check(!mb.publish(makePacket(1,false,4,0x44)),"publish rejects stale pre-mask epoch");
    mb.publish(makePacket(2,true,5,0x00));
    check(mb.take(result)&&result.maskEpoch==2&&result.masked&&
          result.roi.left==5&&result.pixels.size()==16&&result.pixels[0]==0,
          "new masked epoch supersedes older unmasked ROI");
    mb.publish(makePacket(1,false,4,0x44));
    check(!mb.take(result),"stale pre-mask epoch cannot republish after consumption");

    check(mb.advanceMask(false)==3&&!mb.masked(),"unmask advances epoch");
    check(!mb.take(result),"unmask transition cannot adopt stale ROI");
    mb.publish(makePacket(3,false,6,0x66));
    check(mb.take(result)&&result.maskEpoch==3&&!result.masked&&result.pixels.size()==16&&result.pixels[0]==0x66,
         "new unmasked epoch requires a fresh ROI");
    mb.publish(makePacket(2,true,5,0x00));
    check(!mb.take(result),"prior masked epoch cannot republish after unmask");

    ClearDxgiMailbox rapid;
    rapid.publish(makePacket(1,false,1,0xAA));
    check(rapid.advanceMask(true)==2&&rapid.advanceMask(false)==3&&
          rapid.maskEpoch()==3&&!rapid.masked(),
          "false-to-true-to-false retains both mask epoch transitions");
    check(!rapid.take(result),"rapid mask round trip discards pending original ROI");
    check(!rapid.publish(makePacket(1,false,1,0xAA)),
          "same mask bit cannot make original epoch valid after round trip");
    check(rapid.publish(makePacket(3,false,2,0xBB))&&rapid.take(result)&&
          result.maskEpoch==3&&result.pixels.size()==16&&result.pixels[0]==0xBB,
          "round trip requires a fresh current-epoch ROI");
    ClearDxgiMailbox nextGeneration(17);
    auto wrongGen=makePacket(1,false,7,0x77);
    check(!nextGeneration.publish(std::move(wrongGen))&&!nextGeneration.take(result),
          "worker rejects a packet from old generation");
    auto rightGen=makePacket(1,false,8,0x88);rightGen.generation=17;
    check(nextGeneration.publish(std::move(rightGen)),"current generation packet is accepted");
    nextGeneration.stop();
    check(!nextGeneration.take(result),"stop discards pending ROI");
    auto lateGen=makePacket(1,false,9,0x99);lateGen.generation=17;
    check(!nextGeneration.publish(std::move(lateGen))&&!nextGeneration.take(result),
          "worker cannot publish after stop");
    // Exercise real producer/consumer thread ownership using only synthetic data.
    ClearDxgiMailbox concurrent;
    std::atomic<bool> producerDone{false};
    std::thread producer([&]{
        for (long i=1;i<=1000;++i)
            concurrent.publish(makePacket(1,false,i,static_cast<uint8_t>(i&0xff)));
        producerDone.store(true,std::memory_order_release);
    });
    long last=0;
    bool ordered=true;
    ClearDxgiPacket item;
    do {
        if(concurrent.take(item)){
            ordered &= item.roi.left>last && item.pixels.size()==16 &&
                       item.pixels[0]==static_cast<uint8_t>(item.roi.left&0xff);
            last=item.roi.left;
        } else {
            std::this_thread::yield();
        }
    }while(!producerDone.load(std::memory_order_acquire));
    producer.join();
    if(concurrent.take(item)){
        ordered &= item.roi.left>last && item.pixels.size()==16 &&
                   item.pixels[0]==static_cast<uint8_t>(item.roi.left&0xff);
        last=item.roi.left;
    }
    check(ordered&&last==1000,"concurrent publisher and adopter preserve order and final ROI");

    auto adoptable=makePacket(3,false,1,0xAB);
    adoptable.generation=17;adoptable.canvasW=16;adoptable.canvasH=8;
    adoptable.originX=20;adoptable.originY=30;
    check(ClearDxgiPacketMatches(adoptable,17,3,20,30,16,8),
          "adopter accepts only matching packet generation, epoch and geometry");
    check(!ClearDxgiPacketMatches(adoptable,18,3,20,30,16,8),
          "adopter rejects stopped worker generation");
    check(!ClearDxgiPacketMatches(adoptable,17,4,20,30,16,8),
          "adopter rejects stale mask epoch");
    check(!ClearDxgiPacketMatches(adoptable,17,3,21,30,16,8),
          "adopter rejects moved canvas");
    check(!ClearDxgiPacketMatches(adoptable,17,3,20,30,17,8),
          "adopter rejects resized canvas");
    adoptable.roi.right=17;
    check(!ClearDxgiPacketMatches(adoptable,17,3,20,30,16,8),
          "adopter rejects ROI beyond canvas");
    adoptable.roi.right=3;adoptable.pixels.pop_back();
    check(!ClearDxgiPacketMatches(adoptable,17,3,20,30,16,8),
          "adopter rejects truncated ROI payload");
    auto owner=std::make_unique<JunkiNotchUiController>();
    auto& u=*owner;
    // Real UI adopter observes a worker mask round trip with no fresh packet.
    // A fake worker has no native window/thread/event and never executes capture.
    u.backdrop.worker=std::make_shared<ClearDxgiWorker>(nullptr,nullptr,41);
    u.backdrop.workerEpoch=1;u.backdrop.maskStateKnown=true;u.backdrop.lastProtectedMaskedOut=false;
    u.backdrop.hasFrame=true;u.backdrop.validCanvasPxRc={0,0,2,2};
    u.backdrop.rawSnapPixels.assign(16,0xab);u.backdrop.snapPixels.assign(16,0xcd);
    u.matCache.liquidBaseGen=77;u.matCache.optGeomKey=88;
    auto oldGen=u.backdrop.snapGen;
    u.backdrop.worker->mailbox.advanceMask(true);
    u.backdrop.worker->mailbox.advanceMask(false);
    check(AdoptClearDxgiPacket(u)&&u.backdrop.workerEpoch==3&&!u.backdrop.hasFrame&&
          IsRectEmpty(&u.backdrop.validCanvasPxRc)&&u.backdrop.snapGen!=oldGen&&
          u.backdrop.rawSnapPixels[0]==0&&u.backdrop.snapPixels[0]==0&&
          u.matCache.liquidBaseGen==0&&u.matCache.optGeomKey==0,
          "actual adopter invalidates old UI pixels after rapid mask round trip");
    auto retired=u.backdrop.worker;
    auto pending=makePacket(3,false,1,0xEF);pending.generation=41;
    retired->mailbox.publish(std::move(pending));
    ReleaseDxgiCapture(u.backdrop);
    auto postStop=makePacket(3,false,1,0xDD);postStop.generation=41;
    check(!u.backdrop.worker&&!u.backdrop.hasFrame&&u.backdrop.workerEpoch==0&&
          !retired->mailbox.take(result)&&!retired->mailbox.publish(std::move(postStop)),
          "actual release retires worker and invalidates pending pixels");

    u.mode=JunkiNotchVisualMode::Expanded;
    u.expandedActivity=ActivityId::Media;
    u.systemTransparencyEnabled=true;
    ModSettings c;
    c.appearanceGlass=true;
    c.theme=JunkiNotchTheme::LiquidGlass;
    c.alternatePreset=AlternateMaterialPreset::ClearGlass;
    c.clearGlassRealOptics=true;
    c.themeAppearance=ThemeAppearance::Dark;
    c.liveBackdrop=true;
    auto policy=[&](bool diag=false){
        const auto mp=ResolveMaterialParameters(ResolveEffectiveTheme(u,c),c,
            u.systemTransparencyEnabled&&!u.highContrastActive,false,.45f,172.f,&u);
        return ResolveCapturePolicyDecision(u,c,mp,diag);
    };
    auto stopped=[](const CapturePolicyDecision& dec){
        return !dec.allowDxgiCapture&&dec.desiredAffinity==WDA_NONE&&
               dec.provider!=BackdropProviderKind::DesktopDuplication;
    };
    check(policy().allowDxgiCapture,"explicit Clear opt-in allows worker policy");
    u.workstationLocked=true;
    check(stopped(policy()),"lock denies capture policy");
    u.workstationLocked=false;
    u.hiddenByFullscreen=true;
    check(stopped(policy()),"fullscreen suppresses capture policy");
    u.hiddenByFullscreen=false;
    u.screenshotHiding=true;
    check(stopped(policy()),"screenshot suppresses capture policy");
    u.screenshotHiding=false;
    u.highContrastActive=true;
    check(stopped(policy()),"high contrast suppresses capture policy");
    u.highContrastActive=false;
    check(stopped(policy(true)),"diagnostic backdrop suppresses capture policy");
    c.liveBackdrop=false;
    check(stopped(policy()),"live backdrop disabled suppresses capture policy");
    c.liveBackdrop=true;
    c.clearGlassRealOptics=false;
    check(stopped(policy()),"explicit opt-out suppresses capture policy");
    c.clearGlassRealOptics=true;
    u.clearDxgiRetryAt=GetTickCount64()+60000;
    check(stopped(policy()),"retry deadline suppresses capture policy");

    // Synthetic offscreen bitmap: never invoke Desktop Duplication or create a capture thread.
    // A fake handle is just an identity token for guard comparison, never passed to Windows.
    u.studioSample=true;u.studioRasterScale=1;
    if(InitD2DResources(u)&&EnsureRenderSurface(u,c)){
        auto& bp=u.backdrop;
        const auto w=u.canvasPxW,h=u.canvasPxH;
        const auto props=D2D1::BitmapProperties(
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,D2D1_ALPHA_MODE_PREMULTIPLIED));
        const std::vector<uint32_t> synthetic(static_cast<size_t>(w)*h,0xFF224466u);
        const bool bitmapReady=SUCCEEDED(u.rt->CreateBitmap(D2D1::SizeU(w,h),synthetic.data(),w*4,props,bp.snapBmp.Put()));
        check(bitmapReady,"synthetic offscreen backdrop bitmap created");
        if(bitmapReady){
            u.hMon=reinterpret_cast<HMONITOR>(static_cast<uintptr_t>(1));
            bp.worker=std::make_shared<ClearDxgiWorker>(nullptr,u.hMon,42);
            bp.boundMon=u.hMon;bp.workerEpoch=bp.worker->mailbox.maskEpoch();
            u.lastWinX=20;u.lastWinY=10;
            bp.workerSnapX=u.lastWinX;bp.workerSnapY=u.lastWinY;
            bp.stageW=w;bp.stageH=h;bp.outRect={0,0,1920,1080};
            bp.validCanvasPxRc={0,0,w,h};bp.hasFrame=true;
            MaterialGeometry geo;
            geo.cx=0.5f*w;geo.left=geo.cx-95;geo.right=geo.cx+95;
            geo.topY=0;geo.bottom=geo.h=100;geo.w=190;geo.dpiScale=1;
            u.spW.t=190;u.spH.t=100;
            check(ClearDxgiFrameCovers(u,geo),"coverage accepts synthetic matching origin, monitor and epoch");
            ++u.lastWinX;
            check(!ClearDxgiFrameCovers(u,geo),"coverage rejects stale X origin");
            --u.lastWinX;++u.lastWinY;
            check(!ClearDxgiFrameCovers(u,geo),"coverage rejects stale Y origin");
            --u.lastWinY;
            const auto originalMon=u.hMon;
            u.hMon=reinterpret_cast<HMONITOR>(static_cast<uintptr_t>(2));
            check(!ClearDxgiFrameCovers(u,geo),"coverage rejects changed monitor identity");
            u.hMon=originalMon;
            ++u.canvasPxW;
            check(!ClearDxgiFrameCovers(u,geo),"coverage rejects resized canvas");
            --u.canvasPxW;
            bp.worker->mailbox.advanceMask(true);bp.worker->mailbox.advanceMask(false);
            check(!ClearDxgiFrameCovers(u,geo),"coverage rejects stale epoch even with same final mask bit");
            ReleaseDxgiCapture(bp);
            check(!ClearDxgiFrameCovers(u,geo),"coverage rejects released worker");
            u.hMon=nullptr;
        }
    }else{
        check(false,"synthetic offscreen rendering target initialized");
    }
    return failures?1:0;
}
