#include "../junkinotch.wh.cpp"
#include <cstdio>
int main(){
    unsigned failures=0;
    const auto check=[&](bool ok,const char* name){printf("%s %s\n",ok?"PASS":"FAIL",name);failures+=!ok;};
    constexpr float base=172.f;
    // Original moving-bottom test provably opens at y149, closes at y149
    // after +30 DIP, and would repeat. Stable anchor must not reverse.
    check(InStableMediaDockHoverBand(0,149,base,base,false),"23 DIP enters stable dock");
    bool open=true,stable=true;
    for(int i=0;i<=30;++i){open=InStableMediaDockHoverBand(0,149,base,base+i,open);stable&=open;}
    check(stable,"dock height growth cannot revoke stationary hover");
    check(!InStableMediaDockHoverBand(0,119,base,202,true),"moving above stable anchor leaves");
    check(InStableMediaDockHoverBand(0,201,base,202,true),"visible expanded dock remains interactive");
    check(!InStableMediaDockHoverBand(0,203,base,202,true),"outside visual height rejected");
    check(!InStableMediaDockHoverBand(50,149,base,base,false),"closed horizontal activation width unchanged");
    check(InStableMediaDockHoverBand(120,149,base,202,true),"open horizontal hysteresis unchanged");
    check(!InStableMediaDockHoverBand(143,149,base,202,true),"outside horizontal guard rejected");
    check(!InStableMediaDockHoverBand(0,149,base,159,true),"collapsed body cannot activate dock");
    return failures?1:0;
}
