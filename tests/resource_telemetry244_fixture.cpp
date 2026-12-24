#include "../junkinotch.wh.cpp"
#include <cstdio>
int main(){int pass=0,fail=0;auto check=[&](bool b,const char* text){printf("%s %s\n",b?"PASS":"FAIL",text);pass+=b;fail+=!b;};
    ResourceGpuInstance k{};LUID id{0x1234,0x12345678};
    check(ParseResourceGpuInstance(L"pid_1_luid_0x12345678_0x00001234_phys_0_eng_7_engtype_copy",true,k)&&ResourceLuidMatches(k,id)&&k.engine==7,"WDDM engine instance extracts correct high/low LUID and engine");
    check(!ParseResourceGpuInstance(L"pid_1_luid_0x123456789_0x00001234_phys_0_eng_7_engtype_copy",true,k),"overflowing LUID is rejected");
    const std::vector<ResourceCounterValue> values={{L"pid_1_luid_0x12345678_0x00001234_phys_0_eng_0_engtype_3d",30},{L"pid_2_luid_0x12345678_0x00001234_phys_0_eng_0_engtype_3d",40},{L"pid_3_luid_0x12345678_0x00001234_phys_0_eng_1_engtype_copy",60},{L"pid_9_luid_0x12345678_0x00001235_phys_0_eng_0_engtype_3d",99},{L"invalid",100}};
    check(ResourceGpuUtilization(id,values)==70.f,"sum same adapter engine across processes, max across engines, ignore unrelated adapter");
    check(ResourceGpuUtilization(LUID{1,0},values)<0,"missing adapter samples unavailable, not false zero");
    auto busy=values;busy[0].value=99;check(ResourceGpuUtilization(id,busy)==100.f,"engine utilization bounded at 100 percent");
    const std::vector<ResourceCounterValue> mem={{L"luid_0x12345678_0x00001234_phys_0",100},{L"luid_0x12345678_0x00001234_phys_0#1",101},{L"luid_0x12345678_0x00001234_phys_1",200},{L"luid_0x12345678_0x00001235_phys_0",999}};
    const auto used=ResourceDedicatedUsage(id,mem);check(used&&*used==301,"dedicated usage sums actual selected adapter physical nodes and deduplicates instance");
    check(!ResourceDedicatedUsage(LUID{1,0},mem),"dedicated usage unavailable distinguished from actual zero");
    std::array<float,10> bars{};std::vector<float> loads={0.f,1.f,.2f,.3f,.4f,.5f,.6f,.7f,.8f,.9f,1.f,-1.f};
    check(BucketResourceCoreLoads(loads,bars)==10&&std::fabs(bars[0]-.5f)<.001f&&bars[9]<0,"12 logical core samples use Wac ten buckets and missing sample remains unavailable");
    auto owner=std::make_unique<JunkiNotchUiController>();auto& ui=*owner;ModSettings cfg;check(ResourceTelemetryPollDue(ui,cfg,1),"initial resource sample eager");ui.lastSysStatPollMs=1000;check(!ResourceTelemetryPollDue(ui,cfg,1249)&&ResourceTelemetryPollDue(ui,cfg,1250),"baseline cadence 250ms");ui.resourcePollPrimed=true;check(!ResourceTelemetryPollDue(ui,cfg,1999)&&ResourceTelemetryPollDue(ui,cfg,2000),"steady cadence 1000ms");
    ui.cpuSampleValid=ui.ramSampleValid=true;ui.ramPercent=50;for(int i=0;i<20;++i){ui.cpuPercent=i;ui.gpuPercent=-1;PushResourceHistory(ui);}check(ui.resourceHistoryCount==16&&std::fabs(ui.resourceCpuHistory[0]-.04f)<.001f&&std::fabs(ui.resourceCpuHistory[15]-.19f)<.001f&&ui.resourceGpuHistory[15]<0,"16-sample history shifts and missing GPU never silently becomes zero");
    CloseResourceTelemetry(ui);check(!ui.resourceTelemetry.query&&ui.gpuPercent==-1&&!ui.cpuSampleValid,"close invalidates current samples without fabricating usage");
    printf("RESOURCE_BACKEND_RESULT passes=%d failures=%d\n",pass,fail);return fail?1:0;
}
