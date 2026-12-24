#include "../junkinotch.wh.cpp"
#include <cstdio>
static LRESULT CALLBACK GpuRecoveryFixtureWndProc(HWND hwnd,UINT msg,WPARAM wp,LPARAM lp){return DefWindowProcW(hwnd,msg,wp,lp);}
int main(){
    int failures=0;auto check=[&](bool ok,const char* message){std::printf("%s %s\n",ok?"PASS":"FAIL",message);failures+=!ok;};
    ClearGpuRecoveryState state{};
    state.failure(ClearGpuFailureStage::Initialize,DXGI_ERROR_DEVICE_RESET,100);
    check(!state.retryAt&&!state.claim(5000,true),"failed initial GPU setup never automatically retries before an actual GPU present");
    state.presented(1000);state.failure(ClearGpuFailureStage::Present,DXGI_ERROR_DEVICE_RESET,2000);
    check(state.retryAt==5000&&!state.claim(4999,true),"previous healthy GPU gets a bounded first cooldown");
    check(!state.claim(5000,false)&&state.retryAt==5000,"unsafe pose or policy does not consume retry budget");
    check(state.claim(5000,true)&&state.attempts==1&&!state.claim(5001,true),"first retry claimed once");
    state.failure(ClearGpuFailureStage::GrowClip,E_FAIL,5100);
    check(state.retryAt==15100&&!state.claim(15099,true),"second transient failure uses longer cooldown");
    check(state.claim(15100,true)&&state.attempts==2,"second retry allowed once");
    state.failure(ClearGpuFailureStage::EndDraw,D2DERR_RECREATE_TARGET,15200);
    check(!state.retryAt&&!state.claim(90000,true),"retry budget exhausted after two attempts");
    state.presented(20000);state.presented(49999);
    check(state.attempts==2,"one short healthy interval never replenishes budget");
    state.presented(50000);check(state.attempts==0,"thirty seconds healthy restores retry budget");
    state.failure(ClearGpuFailureStage::Affinity,E_ACCESSDENIED,60000);
    check(!state.retryAt&&!state.claim(99999,true),"affinity loss hard-latches without automatic permission retry");
    state.failure(ClearGpuFailureStage::Present,DXGI_ERROR_ACCESS_DENIED,60001);
    check(!state.retryAt,"DXGI access denied remains hard failure");
    state.failure(ClearGpuFailureStage::Initialize,DXGI_ERROR_NOT_FOUND,60002);
    check(!state.retryAt,"missing discrete adapter does not loop retry");
    state.failure(ClearGpuFailureStage::Present,DXGI_ERROR_INVALID_CALL,60003);
    check(!state.retryAt,"invalid call does not retrigger automatically");
    state.failure(ClearGpuFailureStage::Initialize,E_FAIL,60004);
    check(!state.retryAt,"generic initialization failure cannot loop retry");
    auto owner=std::make_unique<JunkiNotchUiController>();auto& u=*owner;
    u.mode=JunkiNotchVisualMode::Compact;u.spW.Snap(150);u.spH.Snap(30);u.spBotR.Snap(15);u.spAlpha.Snap(0);
    check(ClearGpuRecoveryPoseEligible(u),"settled compact pose permits retry");
    u.spW.t=396;check(!ClearGpuRecoveryPoseEligible(u),"opening geometry defers GPU switch");u.spW.Snap(150);
    u.spBotR.v=1;check(!ClearGpuRecoveryPoseEligible(u),"moving radius defers GPU switch");u.spBotR.Snap(15);
    u.spAlpha.t=1;check(!ClearGpuRecoveryPoseEligible(u),"content morph defers GPU switch");u.spAlpha.Snap(0);
    u.activeDragId=HitId::MediaSeekBar;check(!ClearGpuRecoveryPoseEligible(u),"media drag defers GPU switch");u.activeDragId=HitId::None;
    u.flow.transitioning=true;check(!ClearGpuRecoveryPoseEligible(u),"page flow defers GPU switch");u.flow.transitioning=false;
    const auto inst=GetModuleHandleW(nullptr);WNDCLASSW wc{};wc.lpfnWndProc=GpuRecoveryFixtureWndProc;wc.hInstance=inst;wc.lpszClassName=L"JunkiGpuRecoveryFixture";
    check(RegisterClassW(&wc)!=0,"owned offscreen fixture class registered");
    u.canvasPxW=500;u.canvasPxH=250;u.hwnd=CreateWindowExW(WS_EX_LAYERED|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,-30000,-30000,500,250,nullptr,nullptr,inst,nullptr);
    u.clearGpu.visualHwnd=CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP|WS_EX_TOOLWINDOW|WS_EX_NOACTIVATE,wc.lpszClassName,L"",WS_POPUP,-30000,-30000,500,250,nullptr,nullptr,inst,nullptr);
    u.clearGpu.active=true;u.clearGpuRecovery.presented(1000);
    const bool windows=u.hwnd&&u.clearGpu.visualHwnd&&SetWindowDisplayAffinity(u.hwnd,WDA_EXCLUDEFROMCAPTURE)&&SetWindowDisplayAffinity(u.clearGpu.visualHwnd,WDA_EXCLUDEFROMCAPTURE)&&VerifyClearDxgiExclusion(u);
    check(windows,"both owned synthetic HWNDs have exact exclusion");
    if(windows){
        MaterialGeometry g{};g.dpiScale=1;g.cx=250;g.left=175;g.right=325;g.topY=10;g.bottom=40;u.lastGeom=g;
        const RECT region{50,0,450,200};u.clearGpu.visualClip=region;u.clearGpu.clipValid=true;u.clearGpu.clipExpanded=true;
        HRGN clip=CreateRectRgnIndirect(&region);check(clip&&SetWindowRgn(u.clearGpu.visualHwnd,clip,FALSE),"actual existing rectangular envelope configured");
        check(CanDeferClearClipShrink(u),"verified existing envelope safely permits best-effort shrink defer");
        check(DeferOrFailClearClipShrink(u,E_FAIL)&&!u.clearGpuFailed&&u.clearGpu.clipSettleDeferrals==1&&u.clearGpu.clipExpanded,"first shrink failure retains verified larger region");
        check(DeferOrFailClearClipShrink(u,E_FAIL)&&!u.clearGpuFailed&&u.clearGpu.clipSettleDeferrals==2,"second shrink failure is bounded");
        check(!DeferOrFailClearClipShrink(u,E_FAIL)&&u.clearGpuFailed&&u.clearGpuRecovery.retryAt>0,"third shrink failure schedules controlled fallback recovery");
        u.clearGpuFailed=false;u.clearGpu.clipSettleDeferrals=0;u.clearGpuRecovery={};u.clearGpuRecovery.presented(1000);
        const RECT wrong{100,0,400,100};HRGN wrongClip=CreateRectRgnIndirect(&wrong);check(wrongClip&&SetWindowRgn(u.clearGpu.visualHwnd,wrongClip,FALSE)&&!CanDeferClearClipShrink(u),"region readback mismatch disallows defer");
        clip=CreateRectRgnIndirect(&region);SetWindowRgn(u.clearGpu.visualHwnd,clip,FALSE);
        check(SetWindowDisplayAffinity(u.clearGpu.visualHwnd,WDA_NONE)&&!CanDeferClearClipShrink(u),"exclusion loss disallows defer even for correct region");
    }
    u.clearGpu.active=false;if(u.clearGpu.visualHwnd)DestroyWindow(u.clearGpu.visualHwnd);if(u.hwnd)DestroyWindow(u.hwnd);u.clearGpu.visualHwnd=nullptr;u.hwnd=nullptr;UnregisterClassW(wc.lpszClassName,inst);
    return failures?1:0;
}
