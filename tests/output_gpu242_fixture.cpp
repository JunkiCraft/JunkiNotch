#include "../junkinotch.wh.cpp"
#include <cstdio>
static int OutputGpu242Fixture(){
    int failures=0,passes=0;
    auto check=[&](bool b,const char* s){printf("%s %s\n",b?"PASS":"FAIL",s);failures+=!b;passes+=b;return b;};
    // Select the adapter by monitor ownership, not its vendor or memory class.
    // No DuplicateOutput, AcquireNextFrame, user screenshot, or HWND capture.
    const HMONITOR monitor=MonitorFromPoint({0,0},MONITOR_DEFAULTTOPRIMARY);
    std::wstring adapterName;auto adapter=SelectClearOutputAdapter(monitor,adapterName);
    if(!check(monitor&&adapter&&!adapterName.empty(),"diagnostic adapter selector finds target output owner"))return 1;
    DXGI_ADAPTER_DESC1 ad{};bool owns=false;
    for(UINT i=0;;++i){ComPtr<IDXGIOutput> out;const HRESULT hr=adapter->EnumOutputs(i,out.Put());if(hr==DXGI_ERROR_NOT_FOUND)break;if(FAILED(hr)||!out)break;
        DXGI_OUTPUT_DESC desc{};if(SUCCEEDED(out->GetDesc(&desc)))owns |= desc.AttachedToDesktop&&desc.Monitor==monitor&&desc.Rotation==DXGI_MODE_ROTATION_IDENTITY;}
    check(SUCCEEDED(adapter->GetDesc1(&ad))&&owns&&!(ad.Flags&DXGI_ADAPTER_FLAG_SOFTWARE),"selected hardware adapter owns exact attached unrotated monitor");
    printf("OUTPUT_GPU actual=%ls vendor=0x%04x luid=%08lx:%08lx\n",adapterName.c_str(),ad.VendorId,static_cast<unsigned long>(ad.AdapterLuid.HighPart),static_cast<unsigned long>(ad.AdapterLuid.LowPart));
    std::wstring missingName;check(!SelectClearOutputAdapter(nullptr,missingName)&&missingName.empty(),"missing monitor does not silently select another GPU");
    ComPtr<ID3D11Device> dev;ComPtr<ID3D11DeviceContext> ctx;D3D_FEATURE_LEVEL fl{};
    if(!check(SUCCEEDED(D3D11CreateDevice(adapter.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,dev.Put(),&fl,ctx.Put()))&&dev&&ctx,"D3D11 resources created on selected output adapter"))return 1;
    ComPtr<IDXGIDevice> dxdev;ComPtr<IDXGIAdapter> actual;DXGI_ADAPTER_DESC actualDesc{};
    check(SUCCEEDED(dev->QueryInterface(__uuidof(IDXGIDevice),dxdev.PutVoid()))&&SUCCEEDED(dxdev->GetAdapter(actual.Put()))&&SUCCEEDED(actual->GetDesc(&actualDesc))&&actualDesc.AdapterLuid.HighPart==ad.AdapterLuid.HighPart&&actualDesc.AdapterLuid.LowPart==ad.AdapterLuid.LowPart,"actual renderer device LUID matches selected monitor owner");
    junki_wac::ShaderRenderer shader;
    if(!check(SUCCEEDED(shader.init(dev.Get()))&&shader.supportsClassic()&&shader.supportsRecovery(),"output GPU initializes actual exact/Classic/neutral/recovery shaders"))return 1;
    constexpr int w=620,h=360,sourceW=840,sourceH=460;
    const RECT roi{36,12,580,310},required{85,32,525,220};
    const D3D11_BOX src{120,80,0,664,378,1};
    const int rw=roi.right-roi.left,rh=roi.bottom-roi.top;
    D3D11_TEXTURE2D_DESC td{};td.Width=w;td.Height=h;td.MipLevels=1;td.ArraySize=1;td.Format=DXGI_FORMAT_B8G8R8A8_UNORM;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;td.BindFlags=D3D11_BIND_RENDER_TARGET;
    ComPtr<ID3D11Texture2D> rt,readback;ComPtr<ID3D11RenderTargetView> rtv;
    if(!check(SUCCEEDED(dev->CreateTexture2D(&td,nullptr,rt.Put()))&&SUCCEEDED(dev->CreateRenderTargetView(rt.Get(),nullptr,rtv.Put())),"owned offscreen render target created"))return 1;
    td.Usage=D3D11_USAGE_STAGING;td.BindFlags=0;td.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
    if(!check(SUCCEEDED(dev->CreateTexture2D(&td,nullptr,readback.Put())),"synthetic-only render target readable"))return 1;
    auto read=[&](){std::vector<uint32_t> frame;ctx->CopyResource(readback.Get(),rt.Get());D3D11_MAPPED_SUBRESOURCE map{};if(FAILED(ctx->Map(readback.Get(),0,D3D11_MAP_READ,0,&map)))return frame;
        frame.resize(size_t(w)*h);for(int y=0;y<h;++y)std::memcpy(frame.data()+size_t(y)*w,static_cast<uint8_t*>(map.pData)+size_t(y)*map.RowPitch,w*4);ctx->Unmap(readback.Get(),0);return frame;};
    // Deliberately identifiable fabricated RGB and a black rectangle inside ROI.
    // Alpha may differ from CPU upload (OS DDA alpha unspecified); shader samples RGB only.
    auto pattern=[](int x,int y,int variant){if(x>=235&&x<285&&y>=105&&y<135)return 0u;return uint32_t((x*3+y*5+variant*31)&255)<<16|uint32_t((x+y*7+variant*53)&255)<<8|uint32_t(((x/12+y/12+variant)&1)?220:32);};
    auto makeSource=[&](ID3D11Device* device,int variant,int poison,DXGI_FORMAT format=DXGI_FORMAT_B8G8R8A8_UNORM){
        std::vector<uint32_t> full(size_t(sourceW)*sourceH,poison?0xff00ff00u:0xffff00ffu);
        for(int yy=0;yy<rh;++yy)for(int x=0;x<rw;++x)full[size_t(src.top+yy)*sourceW+src.left+x]=pattern(roi.left+x,roi.top+yy,variant)|(((x+yy)&1)?0xff000000u:0u);
        D3D11_TEXTURE2D_DESC d{};d.Width=sourceW;d.Height=sourceH;d.MipLevels=1;d.ArraySize=1;d.Format=format;d.SampleDesc.Count=1;d.Usage=D3D11_USAGE_DEFAULT;
        D3D11_SUBRESOURCE_DATA init{};init.pSysMem=full.data();init.SysMemPitch=sourceW*4;
        ComPtr<ID3D11Texture2D> texture;if(FAILED(device->CreateTexture2D(&d,&init,texture.Put())))texture.Reset();return texture;
    };
    auto makeCpu=[&](int variant){std::vector<uint32_t> data(size_t(rw)*rh);for(int yy=0;yy<rh;++yy)for(int x=0;x<rw;++x)data[size_t(yy)*rw+x]=0xff000000u|pattern(roi.left+x,roi.top+yy,variant);return data;};
    auto maxDiff=[](const std::vector<uint32_t>& a,const std::vector<uint32_t>& b){if(a.empty()||a.size()!=b.size())return 999u;unsigned diff=0;for(size_t i=0;i<a.size();++i)for(int shift:{0,8,16,24})diff=std::max(diff,unsigned(std::abs(int((a[i]>>shift)&255)-int((b[i]>>shift)&255))));return diff;};
    junki_wac::PacketKey key{41,2,-90,-30,w,h,100};
    auto source=makeSource(dev.Get(),0,0),outsidePoison=makeSource(dev.Get(),0,1),replacement=makeSource(dev.Get(),1,1);
    auto cpu=makeCpu(0),cpuReplacement=makeCpu(1);
    if(!check(source&&outsidePoison&&replacement,"same-device fully owned synthetic images created"))return 1;
    auto uploadCpu=[&](const junki_wac::PacketKey& k,const std::vector<uint32_t>& v){return shader.upload(k,roi,reinterpret_cast<const uint8_t*>(v.data()),v.size()*4);};
    for(bool classic:{false,true}){
        const junki_wac::RoundedPillPx pill{100.5f,36.75f,400.25f,172.25f,24.f,1.f,classic?10.f:0.f};
        for(auto style:{junki_wac::GlassStyle{true,0.f,0.f,0.f,1.f},junki_wac::GlassStyle{true,.15f,.7f,.8f,1.12f}}){
            ++key.publication;
            auto render=[&](const junki_wac::PacketKey& k,const RECT* r=nullptr){return shader.render(rtv.Get(),k,r?*r:required,pill,style);};
            check(SUCCEEDED(uploadCpu(key,cpu))&&render(key),"CPU-packed synthetic reference uses exact Wac shader");const auto reference=read();
            check(SUCCEEDED(shader.uploadGpu(key,roi,source.Get(),src))&&render(key),"same-device GPU direct cropped source uses exact Wac shader");const auto direct=read();
            printf("OUTPUT_GPU_COMPARE shape=%s refraction=%.1f pixels=%zu maxDelta=%u\n",classic?"classic":"floating",style.refraction,direct.size(),maxDiff(reference,direct));
            check(reference.size()==size_t(w)*h&&direct==reference,"direct crop is pixel-for-pixel identical to packed CPU upload");
            check(SUCCEEDED(shader.uploadGpu(key,roi,outsidePoison.Get(),src))&&render(key)&&read()==reference,"changing all pixels outside validated crop cannot alter shader output");
            if(style.refraction==0.f){
                const auto black=direct[size_t(120)*w+260];check((black&0x00ffffffu)==0u&&(black>>24)==255u,"synthetic black sentinel stays black through direct GPU path");
                auto privateProbe=makeSource(dev.Get(),0,0);
                const bool copied=privateProbe&&SUCCEEDED(shader.uploadGpu(key,roi,privateProbe.Get(),src));
                std::vector<uint32_t> overwrite(size_t(rw)*rh,0xff1122ffu);
                if(copied)ctx->UpdateSubresource(privateProbe.Get(),0,&src,overwrite.data(),rw*4,0);
                check(copied&&render(key)&&read()==reference,"published GPU crop is private; later mutation of desktop source cannot change it");
            }
            auto invalid=key;++invalid.maskEpoch;check(!render(invalid),"different mask epoch rejects uploaded GPU pixels");
            invalid=key;++invalid.originX;check(!render(invalid),"different canvas origin rejects uploaded GPU pixels");
            invalid=key;++invalid.generation;check(!render(invalid),"different worker generation rejects uploaded GPU pixels");
            invalid=key;++invalid.publication;check(!render(invalid),"different publication serial rejects uploaded GPU pixels");
            RECT gap=required;gap.left=roi.left-1;check(!render(key,&gap),"body requiring unavailable ROI is rejected");
            const auto previous=key;++key.maskEpoch;++key.publication;
            check(SUCCEEDED(shader.uploadGpu(key,roi,replacement.Get(),src))&&render(key),"new synthetic epoch can publish fresh visible pixels");const auto fresh=read();
            check(maxDiff(fresh,direct)>20&&!render(previous),"fresh epoch replaces contrasting old source and rejects previous key");
            check(SUCCEEDED(uploadCpu(key,cpuReplacement))&&render(key)&&read()==fresh,"new epoch direct crop equals independent CPU reference too");
            D3D11_BOX bad=src;--bad.right;
            check(FAILED(shader.uploadGpu(key,roi,source.Get(),bad))&&!render(key),"mismatched crop width invalidates prior GPU publication");
            check(SUCCEEDED(shader.uploadGpu(key,roi,source.Get(),src))&&render(key),"valid GPU upload recovers after rejected box");
            bad=src;bad.right=sourceW+1;bad.left=bad.right-rw;
            check(FAILED(shader.uploadGpu(key,roi,source.Get(),bad))&&!render(key),"source box outside texture bounds rejects and cannot reuse old image");
            check(SUCCEEDED(shader.uploadGpu(key,roi,source.Get(),src))&&render(key),"valid source restored before explicit purge");
            shader.invalidate();check(!render(key),"invalidated GPU source cannot be sampled");
        }
    }
    // Real cross-device COM object, no shared handles or cross-adapter readback.
    ComPtr<ID3D11Device> foreign;ComPtr<ID3D11DeviceContext> foreignCtx;
    const bool other=SUCCEEDED(D3D11CreateDevice(adapter.Get(),D3D_DRIVER_TYPE_UNKNOWN,nullptr,D3D11_CREATE_DEVICE_BGRA_SUPPORT,nullptr,0,D3D11_SDK_VERSION,foreign.Put(),&fl,foreignCtx.Put()))&&foreign;
    if(check(other,"independent D3D11 device on same adapter created for identity guard")){
        auto foreignTexture=makeSource(foreign.Get(),0,0);auto wrongFormat=makeSource(dev.Get(),0,0,DXGI_FORMAT_R8G8B8A8_UNORM);
        check(foreignTexture&&FAILED(shader.uploadGpu(key,roi,foreignTexture.Get(),src)),"different D3D11 device pointer rejected despite same adapter LUID");
        check(wrongFormat&&FAILED(shader.uploadGpu(key,roi,wrongFormat.Get(),src)),"wrong pixel format rejects GPU texture rather than reinterpretation");
    }
    check(FAILED(shader.uploadGpu(key,roi,nullptr,src)),"missing GPU source is rejected");
    printf("OUTPUT_GPU242_RESULT passes=%d failures=%d\n",passes,failures);
    return failures?1:0;
}
int main(){return OutputGpu242Fixture();}
