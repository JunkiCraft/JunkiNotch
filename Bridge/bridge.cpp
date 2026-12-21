#define NOMINMAX
#include <windows.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.UI.Notifications.h>
#include <winrt/Windows.UI.Notifications.Management.h>
#include <string>
#include <winrt/Windows.Graphics.Imaging.h>
#include <winrt/Windows.Storage.Streams.h>
#include <winrt/Windows.Storage.h>
#include <algorithm>
static unsigned epoch=0;
#include <deque>
// Serialize icon decoding in the STA. Never retain a toast object in the queue.
static std::deque<UINT> pending;
static bool busy=false;
static void drain();

namespace n=winrt::Windows::UI::Notifications;
namespace m=n::Management;
using Access=m::UserNotificationListenerAccessStatus;
static HWND window,status;
static m::UserNotificationListener listener{nullptr};
static winrt::event_token token{};
static bool connected=false;
static void label(const wchar_t* s){SetWindowTextW(status,s);}
struct AppPacket148 {
 wchar_t title[171],body[171];
 unsigned char logo[48*48*4];
};
#ifdef JUNKINOTCH_CATALOG
// Catalog builds run in a dedicated Windhawk tool process.
static HWND junkiNotchWindow(){
 for(HWND h=nullptr;(h=FindWindowExW(nullptr,h,L"JunkiNotchOverlayClass",nullptr));){
  DWORD pid=0;
  GetWindowThreadProcessId(h,&pid);
  HANDLE p=OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION,FALSE,pid);
  if(!p)continue;
  wchar_t path[32768]{};
  DWORD len=ARRAYSIZE(path);
  bool ok=QueryFullProcessImageNameW(p,0,path,&len)&&len>=13&&!_wcsicmp(path+len-13,L"\\windhawk.exe");
  CloseHandle(p);
  if(ok)return h;
 }
 return nullptr;
}
#else
static HWND junkiNotchWindow(){
 DWORD shell=0;GetWindowThreadProcessId(GetShellWindow(),&shell);
 if(!shell)return nullptr;
 // Explorer can recreate the overlay without a caption. Never cache its handle.
 for(HWND h=nullptr;(h=FindWindowExW(nullptr,h,L"JunkiNotchOverlayClass",nullptr));){
  DWORD pid=0;GetWindowThreadProcessId(h,&pid);
  if(pid==shell)return h;
 }
 return nullptr;
}
#endif
static LRESULT policy(){
 HWND h=junkiNotchWindow();DWORD_PTR result=0;
 return h&&SendMessageTimeoutW(h,WM_APP+79,0,0,SMTO_ABORTIFHUNG|SMTO_BLOCK,500,&result)?result:0;
}
#ifdef JUNKINOTCH_CATALOG
static bool sendPacket(AppPacket148& data){
 HWND target=junkiNotchWindow();
 DWORD pid=0;
 if(!target||!GetWindowThreadProcessId(target,&pid)||!pid)return false;
 std::wstring name=L"\\\\.\\pipe\\JunkiNotch.Notifications."+std::to_wstring(pid);
 HANDLE pipe=CreateFileW(name.c_str(),GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,
     SECURITY_SQOS_PRESENT|SECURITY_IDENTIFICATION|FILE_FLAG_OVERLAPPED,nullptr);
 if(pipe==INVALID_HANDLE_VALUE)return false;
 ULONG server=0;
 DWORD bytes=0;
 OVERLAPPED ov{};
 ov.hEvent=CreateEventW(nullptr,TRUE,FALSE,nullptr);
 bool ok=false;
 if(ov.hEvent&&GetNamedPipeServerProcessId(pipe,&server)&&server==pid){
  ok=WriteFile(pipe,&data,sizeof(data),&bytes,&ov)!=FALSE;
  if(!ok&&GetLastError()==ERROR_IO_PENDING){
   if(WaitForSingleObject(ov.hEvent,800)!=WAIT_OBJECT_0)CancelIoEx(pipe,&ov);
   ok=GetOverlappedResult(pipe,&ov,&bytes,TRUE)!=FALSE;
  }
 }
 BYTE ack=0;
 if(ok&&bytes==sizeof(data)){
  ResetEvent(ov.hEvent);
  ok=ReadFile(pipe,&ack,1,&bytes,&ov)!=FALSE;
  if(!ok&&GetLastError()==ERROR_IO_PENDING){
   if(WaitForSingleObject(ov.hEvent,800)!=WAIT_OBJECT_0)CancelIoEx(pipe,&ov);
   ok=GetOverlappedResult(pipe,&ov,&bytes,TRUE)!=FALSE;
  }
 }
 if(ov.hEvent)CloseHandle(ov.hEvent);
 CloseHandle(pipe);
 return ok&&bytes==1&&ack==1;
}
static bool deliver(std::wstring msg){
 if(!policy())return false;
 AppPacket148 data{};
 wcsncpy_s(data.title,msg.c_str(),_TRUNCATE);
 return sendPacket(data);
}
#else
static bool deliver(std::wstring msg){
 HWND h=junkiNotchWindow();if(!h)return false;
 if(msg.size()>170)msg.resize(170);
 for(auto& c:msg)if(c<32)c=L' ';
 COPYDATASTRUCT packet{0x494C0146,DWORD((msg.size()+1)*sizeof(wchar_t)),msg.data()};
 DWORD_PTR ok=0;
 return SendMessageTimeoutW(h,WM_COPYDATA,WPARAM(window),LPARAM(&packet),SMTO_ABORTIFHUNG|SMTO_BLOCK,800,&ok)&&ok;
}
#endif
struct NextToast {
 unsigned session;
 ~NextToast(){
  if(session!=epoch||!connected)return;
  // Resume on the STA after this coroutine unwinds. Only the overlay groups banners.
  if(!PostMessageW(window,WM_APP+4,session,0)){busy=false;pending.clear();}
 }
};
struct AppPacket168 { AppPacket148 event; wchar_t app[171]; };
static winrt::fire_and_forget forwardToast(n::UserNotification item,unsigned session){
 NextToast next{session};
 try{
  AppPacket168 envelope{};auto& data=envelope.event;
  auto info=item.AppInfo();
  std::wstring title,body;
  auto binding=item.Notification().Visual().GetBinding(n::KnownNotificationBindings::ToastGeneric());
  if(binding)for(auto const& t:binding.GetTextElements()){
   std::wstring text=t.Text().c_str();
   if(text.empty())continue;
   if(title.empty())title=text;
   else{if(!body.empty())body+=L" · ";body+=text;if(body.size()>=170)break;}
  }
  std::wstring app=L"Windows";
  try{if(info)app=info.DisplayInfo().DisplayName().c_str();}catch(...){}
  if(title.empty())title=app;
  else if(body.empty()){body=title;title=app;}
  auto copy=[](wchar_t* out,std::wstring& in){
   if(in.size()>170)in.resize(170);
   if(!in.empty()&&IS_HIGH_SURROGATE(in.back()))in.pop_back();
   for(auto& ch:in)if(ch<32)ch=L' ';
   std::copy(in.begin(),in.end(),out);
  };
  copy(data.title,title);copy(data.body,body);copy(envelope.app,app);
  namespace g=winrt::Windows::Graphics::Imaging;
  try{
   if(info){
    auto src=info.DisplayInfo().GetLogo({48,48});
    auto stream=co_await src.OpenReadAsync();
    auto decoder=co_await g::BitmapDecoder::CreateAsync(stream);
    if(decoder.PixelWidth()<=2048&&decoder.PixelHeight()<=2048){
     g::BitmapTransform scale;scale.ScaledWidth(48);scale.ScaledHeight(48);
     auto provider=co_await decoder.GetPixelDataAsync(g::BitmapPixelFormat::Bgra8,g::BitmapAlphaMode::Premultiplied,scale,g::ExifOrientationMode::IgnoreExifOrientation,g::ColorManagementMode::DoNotColorManage);
     auto bytes=provider.DetachPixelData();
     if(bytes.size()==sizeof(data.logo))memcpy(data.logo,bytes.data(),sizeof(data.logo));
    }
   }
  }catch(...){}
  if(!connected||session!=epoch)co_return;
  auto mode=policy();if(!mode)co_return;
  if(mode==1){deliver(L"New notification");co_return;}
#ifdef JUNKINOTCH_CATALOG
  bool sent=sendPacket(data);
#else
  COPYDATASTRUCT packet{0x494C0148,sizeof(data),&data};
  if(mode==3)packet={0x494C0168,sizeof(envelope),&envelope};
  DWORD_PTR ok=0;HWND target=junkiNotchWindow();
  bool sent=target&&SendMessageTimeoutW(target,WM_COPYDATA,WPARAM(window),LPARAM(&packet),SMTO_ABORTIFHUNG|SMTO_BLOCK,800,&ok)&&ok;
#endif
  label(sent?L"Connected · Windows notification delivered.":L"Connected · Delivery failed.");
 }catch(...){if(session==epoch)label(L"Connected · Notification no longer available.");}
}
static void drain(){
 while(connected&&!busy&&!pending.empty()){
  auto id=pending.front();pending.pop_front();
  if(policy()<2){pending.clear();return;}
  try{
   auto item=listener.GetNotification(id);if(!item)continue;
   busy=true;forwardToast(item,epoch);
  }catch(...){busy=false;label(L"Connected · Notification no longer available.");}
 }
}
static void stop(){
 ++epoch;busy=false;pending.clear();
 if(connected){try{listener.NotificationChanged(token);}catch(...){}connected=false;}
 listener=nullptr;
}
static void subscribe(){
 try{
 if(listener.GetAccessStatus()!=Access::Allowed){label(L"Permission denied. Check Windows notification access.");return;}
 token=listener.NotificationChanged([](auto const&,n::UserNotificationChangedEventArgs const& args) noexcept{
   try{if(args.ChangeKind()==n::UserNotificationChangedKind::Added)PostMessageW(window,WM_APP+2,args.UserNotificationId(),0);}catch(...){}
 });
 connected=true;label(L"Connected. Minimize to keep listening. Close to stop.");
 }catch(...){label(L"Subscription failed. No notifications are being read.");}
}
static winrt::fire_and_forget connect(){
 if(connected){label(L"Already connected.");co_return;}
 EnableWindow(GetDlgItem(window,1),FALSE);
 try{
 listener=m::UserNotificationListener::Current();
 if(listener.GetAccessStatus()!=Access::Allowed){
  label(L"Waiting for Windows permission…");
  auto access=co_await listener.RequestAccessAsync();
  PostMessageW(window,WM_APP+3,access==Access::Allowed,0);
 }else PostMessageW(window,WM_APP+3,1,0);
 }catch(...){PostMessageW(window,WM_APP+3,0,0);}
}
static LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM l){
 switch(msg){
 case WM_CREATE:{
  status=CreateWindowW(L"STATIC",L"Only new notifications. Nothing saved by this app.",WS_CHILD|WS_VISIBLE,16,15,450,44,h,nullptr,nullptr,nullptr);
  int i=0;for(auto t:{L"Connect",L"Test JunkiNotch",L"Disconnect"}){
   CreateWindowW(L"BUTTON",t,WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,16+152*i,66,142,36,h,HMENU(INT_PTR(i+1)),nullptr,nullptr);i++;
  }return 0;}
 case WM_COMMAND:
  if(LOWORD(w)==1)connect();
  if(LOWORD(w)==2)label(deliver(L"JunkiNotch · Test 166")?L"Test delivered to JunkiNotch.":L"JunkiNotch unavailable or notifications off.");
  if(LOWORD(w)==3){stop();label(L"Disconnected.");}
  return 0;
 case WM_APP+3:
  EnableWindow(GetDlgItem(h,1),TRUE);
  if(w&&listener)subscribe();else label(L"Access unavailable. Check Windows notification access.");
  return 0;
 case WM_APP+4:
  if(w==epoch&&connected){busy=false;drain();}
  return 0;
 case WM_APP+2:
  if(connected)try{
   auto mode=policy();if(!mode)return 0;
   if(mode==1){label(deliver(L"New notification")?L"Connected · Private alert delivered.":L"Connected · Delivery failed.");return 0;}
   if(pending.size()>=16)pending.pop_front();
   pending.push_back(UINT(w));drain();
  }catch(...){label(L"Connected · Notification no longer available.");}
  return 0;
 case WM_CLOSE:stop();DestroyWindow(h);return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,msg,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
 winrt::init_apartment(winrt::apartment_type::single_threaded);
 constexpr auto cls=L"JunkiNotchBridge166";
 if(auto other=FindWindowW(cls,nullptr)){ShowWindow(other,SW_RESTORE);SetForegroundWindow(other);return 0;}
 WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.lpszClassName=cls;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
 if(!RegisterClassW(&wc))return 1;
 window=CreateWindowW(cls,L"JunkiNotch · Notifications",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,500,160,nullptr,nullptr,instance,nullptr);
 if(!window)return 2;
 ShowWindow(window,SW_SHOW);
 try{if(m::UserNotificationListener::Current().GetAccessStatus()==Access::Allowed)connect();}catch(...){}
 MSG msg{};
 while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 stop();winrt::uninit_apartment();return 0;
}
