#define NOMINMAX
#include <windows.h>
#include <winrt/Windows.Foundation.h>
#include <winrt/Windows.Foundation.Collections.h>
#include <winrt/Windows.ApplicationModel.h>
#include <winrt/Windows.UI.Notifications.h>
#include <winrt/Windows.UI.Notifications.Management.h>
#include <string>
namespace n=winrt::Windows::UI::Notifications;
namespace m=n::Management;
using Access=m::UserNotificationListenerAccessStatus;
static HWND window,status;
static m::UserNotificationListener listener{nullptr};
static winrt::event_token token{};
static bool connected=false;
static void label(const wchar_t* s){SetWindowTextW(status,s);}
static HWND island(){
 DWORD shell=0;GetWindowThreadProcessId(GetShellWindow(),&shell);
 if(!shell)return nullptr;
 // Explorer can recreate the overlay without a caption. Never cache its handle.
 for(HWND h=nullptr;(h=FindWindowExW(nullptr,h,L"MacDynamicIslandOverlayClass",nullptr));){
  DWORD pid=0;GetWindowThreadProcessId(h,&pid);
  if(pid==shell)return h;
 }
 return nullptr;
}
static LRESULT policy(){
 HWND h=island();DWORD_PTR result=0;
 return h&&SendMessageTimeoutW(h,WM_APP+79,0,0,SMTO_ABORTIFHUNG|SMTO_BLOCK,500,&result)?result:0;
}
static bool deliver(std::wstring msg){
 HWND h=island();if(!h)return false;
 if(msg.size()>170)msg.resize(170);
 for(auto& c:msg)if(c<32)c=L' ';
 COPYDATASTRUCT packet{0x494C0146,DWORD((msg.size()+1)*sizeof(wchar_t)),msg.data()};
 DWORD_PTR ok=0;
 return SendMessageTimeoutW(h,WM_COPYDATA,WPARAM(window),LPARAM(&packet),SMTO_ABORTIFHUNG|SMTO_BLOCK,800,&ok)&&ok;
}
static void stop(){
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
  int i=0;for(auto t:{L"Connect",L"Test Island",L"Disconnect"}){
   CreateWindowW(L"BUTTON",t,WS_CHILD|WS_VISIBLE|BS_PUSHBUTTON,16+152*i,66,142,36,h,HMENU(INT_PTR(i+1)),nullptr,nullptr);i++;
  }return 0;}
 case WM_COMMAND:
  if(LOWORD(w)==1)connect();
  if(LOWORD(w)==2)label(deliver(L"Dynamic Island · Test 147")?L"Test delivered to Island.":L"Island unavailable or notifications off.");
  if(LOWORD(w)==3){stop();label(L"Disconnected.");}
  return 0;
 case WM_APP+3:
  EnableWindow(GetDlgItem(h,1),TRUE);
  if(w&&listener)subscribe();else label(L"Access unavailable. Check Windows notification access.");
  return 0;
 case WM_APP+2:
  if(connected)try{
   auto mode=policy();if(!mode)return 0;
   if(mode==1){label(deliver(L"New notification")?L"Connected · Private alert delivered.":L"Connected · Delivery failed.");return 0;}
   auto item=listener.GetNotification(UINT(w));if(!item)return 0;
   auto info=item.AppInfo();std::wstring line=info?info.DisplayInfo().DisplayName().c_str():L"Windows";
   auto binding=item.Notification().Visual().GetBinding(n::KnownNotificationBindings::ToastGeneric());
   if(binding)for(auto const& t:binding.GetTextElements()){
    if(line.size()>=170)break;
    line+=L" · ";line+=t.Text().c_str();
   }
   label(deliver(line)?L"Connected · Windows notification delivered.":L"Connected · Delivery failed.");
  }catch(...){label(L"Connected · Notification no longer available.");}
  return 0;
 case WM_CLOSE:stop();DestroyWindow(h);return 0;
 case WM_DESTROY:PostQuitMessage(0);return 0;
 }
 return DefWindowProcW(h,msg,w,l);
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,PWSTR,int){
 winrt::init_apartment(winrt::apartment_type::single_threaded);
 constexpr auto cls=L"JunkiCraftIslandBridge147";
 if(auto other=FindWindowW(cls,nullptr)){ShowWindow(other,SW_RESTORE);SetForegroundWindow(other);return 0;}
 WNDCLASSW wc{};wc.lpfnWndProc=proc;wc.hInstance=instance;wc.lpszClassName=cls;wc.hCursor=LoadCursorW(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_BTNFACE+1);
 if(!RegisterClassW(&wc))return 1;
 window=CreateWindowW(cls,L"Dynamic Island · Notifications",WS_OVERLAPPED|WS_CAPTION|WS_SYSMENU|WS_MINIMIZEBOX,CW_USEDEFAULT,CW_USEDEFAULT,500,160,nullptr,nullptr,instance,nullptr);
 if(!window)return 2;
 ShowWindow(window,SW_SHOW);
 try{if(m::UserNotificationListener::Current().GetAccessStatus()==Access::Allowed)connect();}catch(...){}
 MSG msg{};
 while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}
 stop();winrt::uninit_apartment();return 0;
}
