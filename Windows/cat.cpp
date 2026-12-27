#include "app.h"

static const wchar_t *title=L"猫猫光标 · 轻量版",*klass=L"CatCursorPlus.Lite.Window";
static HWND win,menuOwner;
static HINSTANCE inst;
static HANDLE parentGuard,active;
static wchar_t base[MAX_PATH],logFile[MAX_PATH],exe[MAX_PATH],prefs[MAX_PATH];
static bool captureTest,testing,bench,closing,paused,ready,drawn,orange,dragging,pressed,eco=true,queued;
static int tint=0,size=78,rc=0;
static bool listening,quitKey;
static NOTIFYICONDATAW tray={};
static POINT startPt,prevPt;
static RECT screen;
static UINT taskbar;
static UINT dpi=96;
static IDCompositionDevice *dev;
static IDCompositionTarget *target;
static IDCompositionVisual *root;
static ICoreWebView2Controller *ctl;
static ICoreWebView2CompositionController *comp;
static ICoreWebView2 *web;
static ICoreWebView2_19 *mem;
static ICoreWebView2Environment3 *env;
static const UINT TRAY=WM_APP+10,MOVE=WM_APP+11,TOGGLE=WM_APP+13,SHOWMENU=WM_APP+14,FAIL=WM_APP+15;
static wchar_t err[512];
static void fail(const wchar_t *s,HRESULT hr=0){
 if(closing||err[0])return;
 swprintf(err,512,L"%ls (0x%08X)",s,(unsigned)hr);
 PostMessage(win,FAIL,0,0);
}
#define TRY(x) do {HRESULT result=(x); if(FAILED(result)){fail(L"初始化或渲染失败 " WIDE(#x),result);return;}} while(0)
#define WIDE2(s) L##s
#define WIDE(s) WIDE2(s)
static GUID guid(const wchar_t *id){GUID v={};CLSIDFromString(id,&v);return v;}
template<typename T> static void release(T*&p){if(p)p->Release();p=nullptr;}
static void tip(const wchar_t* s){
 if(testing)return;
 wcsncpy(tray.szTip,s,127);tray.szTip[127]=0;Shell_NotifyIconW(NIM_MODIFY,&tray);
}
static void logText(const wchar_t *s){
 FILE *fp=_wfopen(logFile,L"wb");if(!fp)return;
 char buf[2048];int n=WideCharToMultiByte(CP_UTF8,0,s,-1,buf,sizeof(buf),0,0);
 if(n>0)fwrite(buf,1,n-1,fp);fclose(fp);
}
static void* resource(int id,DWORD &n){
 auto r=FindResourceW(inst,MAKEINTRESOURCEW(id),RT_RCDATA);
 n=SizeofResource(inst,r);return LockResource(LoadResource(inst,r));
}
static wchar_t* textResource(int id){
 DWORD n=0;auto b=(char*)resource(id,n);auto s=(wchar_t*)calloc(n+1,sizeof(wchar_t));
 if(s&&b)MultiByteToWideChar(CP_UTF8,0,b,n,s,n);
 return s;
}
// Hold a read-only handle while checking and loading the exact bundled loader.
static HMODULE loadRuntime(){
 wchar_t path[MAX_PATH];swprintf(path,MAX_PATH,L"%ls\\WebView2Loader-3719-77.dll",base);
 DWORD n=0;auto data=resource(102,n);if(!data||!n)return nullptr;
 HANDLE f=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f!=INVALID_HANDLE_VALUE){DWORD done;WriteFile(f,data,n,&done,nullptr);CloseHandle(f);}
 f=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(f==INVALID_HANDLE_VALUE)return nullptr;
 auto check=malloc(n);DWORD got=0;HMODULE dll=nullptr;
 if(check&&GetFileSize(f,nullptr)==n&&ReadFile(f,check,n,&got,nullptr)&&got==n&&!memcmp(data,check,n))
   dll=LoadLibraryExW(path,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32|LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR);
 free(check);CloseHandle(f);return dll;
}
static bool restore(){
 if(!active||WaitForSingleObject(active,0)!=WAIT_OBJECT_0)return true;
 if(!SystemParametersInfoW(SPI_SETCURSORS,0,nullptr,0))return false;
 ResetEvent(active);return true;
}
static HCURSOR dot(bool hidden,int color){
 int w=GetSystemMetrics(SM_CXCURSOR);if(w<32)w=32;
 BITMAPINFO b={};b.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);b.bmiHeader.biWidth=w;b.bmiHeader.biHeight=-w;
 b.bmiHeader.biPlanes=1;b.bmiHeader.biBitCount=32;
 DWORD* pixels=nullptr;HBITMAP img=CreateDIBSection(nullptr,&b,DIB_RGB_COLORS,(void**)&pixels,nullptr,0);
 if(!img)return nullptr;
 const int stride=((w+15)/16)*2;
 auto bits=(BYTE*)malloc(stride*w);memset(bits,255,stride*w);
 for(int y=0;y<w;y++)for(int x=0;x<w;x++){
    double r=hypot(x-w/2,y-w/2)*32./w;
    int a=hidden||r>=12?0:r<5?255:(int)(17*(12-r));
    bool white=r<=1||(r>=3.5&&r<5);
    int red=white||!color?255:27,green=white?255:color?133:0,blue=white||color?255:0;
    if(!white&&color==3){red=10;green=188;blue=126;}
    if(!white&&color==4){red=156;green=77;blue=254;}
    pixels[y*w+x]=(DWORD(a)<<24)|((red*a/255)<<16)|((green*a/255)<<8)|(blue*a/255);
    if(a)bits[y*stride+x/8]&=~(128>>(x%8));
 }
 HBITMAP mask=CreateBitmap(w,w,1,1,bits);free(bits);
 ICONINFO info={FALSE,DWORD(w/2),DWORD(w/2),mask,img};
 auto cursor=mask?CreateIconIndirect(&info):nullptr;DeleteObject(img);if(mask)DeleteObject(mask);
 return cursor;
}
#include "options.h"
static void apply(){
 if(testing||!drawn)return;
 if(paused||tint==2){if(!restore())fail(L"无法恢复指针");return;}
 if(!parentGuard||WaitForSingleObject(parentGuard,0)!=WAIT_TIMEOUT){fail(L"指针保护进程未启动");return;}
 const DWORD ids[]={32512,32513,32514,32515,32516,32642,32643,32644,32645,32646,32648,32649,32650,32651};
 HCURSOR src=dot(dragging&&ball!=4,tint);if(!src){fail(L"光点生成失败");return;}
 SetEvent(active);
 for(auto id:ids){
    HCURSOR item=CopyCursor(src);
    if(!item||!SetSystemCursor(item,id)){restore();fail(L"设置光点失败");break;}
 }
 DestroyCursor(src);
}
static void names(DWORD pid,wchar_t* a,wchar_t* b){
 swprintf(a,100,L"Local\\CatCursor.Active.%lu",pid);swprintf(b,100,L"%ls.Ready",a);
}
static int guard(DWORD pid){
 wchar_t a[100],b[100];names(pid,a,b);
 HANDLE p=OpenProcess(SYNCHRONIZE,FALSE,pid),sig=OpenEventW(SYNCHRONIZE,FALSE,a),started=OpenEventW(EVENT_MODIFY_STATE,FALSE,b);
 if(!p||!sig||!started)return 1;
 SetEvent(started);
 if(WaitForSingleObject(p,INFINITE)==WAIT_OBJECT_0&&WaitForSingleObject(sig,0)==WAIT_OBJECT_0)
    SystemParametersInfoW(SPI_SETCURSORS,0,nullptr,0);
 return 0;
}
static bool startGuard(){
 wchar_t a[100],b[100],cmd[1024];DWORD pid=GetCurrentProcessId();names(pid,a,b);
 active=CreateEventW(nullptr,TRUE,FALSE,a);HANDLE started=CreateEventW(nullptr,TRUE,FALSE,b);
 if(!active||!started)return false;
 swprintf(cmd,1024,L"\"%ls\" --guard %lu",exe,pid);
 STARTUPINFOW si={sizeof(si)};PROCESS_INFORMATION pi={};
 if(!CreateProcessW(exe,cmd,nullptr,nullptr,FALSE,CREATE_NO_WINDOW,nullptr,nullptr,&si,&pi))return false;
 CloseHandle(pi.hThread);parentGuard=pi.hProcess;
 bool ok=WaitForSingleObject(started,6000)==WAIT_OBJECT_0;CloseHandle(started);return ok;
}

// WebView2 composition may leave a separate layered surface directly above
// Explorer. The host's WS_EX_TRANSPARENT does not propagate to that HWND.
static UINT32 browserPid;
static HWND backing;
static bool ownedByBrowser(HWND h){
 DWORD pid=0;
 return h&&browserPid&&GetWindowThreadProcessId(h,&pid)&&pid==browserPid;
}
static BOOL CALLBACK protectSurface(HWND h,LPARAM){
 if(!ownedByBrowser(h))return TRUE;
 wchar_t name[64]={};
 if(!GetClassNameW(h,name,64)||wcscmp(name,L"Chrome_WidgetWin_1"))return TRUE;
 LONG style=GetWindowLongW(h,GWL_EXSTYLE);
 const LONG surface=WS_EX_NOACTIVATE|WS_EX_LAYERED|WS_EX_TOOLWINDOW;
 if((style&surface)!=surface)return TRUE;
 if(!(style&WS_EX_TRANSPARENT)){
   SetWindowLongW(h,GWL_EXSTYLE,style|WS_EX_TRANSPARENT);
   if(!(GetWindowLongW(h,GWL_EXSTYLE)&WS_EX_TRANSPARENT))return FALSE;
 }
 backing=h;
 return TRUE;
}
static bool protectDesktop(){
 if(!browserPid||paused||closing)return true;
 if(ownedByBrowser(backing)&&(GetWindowLongW(backing,GWL_EXSTYLE)&WS_EX_TRANSPARENT))return true;
 backing=nullptr;
 if(EnumWindows(protectSurface,0))return true;
 fail(L"无法启用桌面鼠标穿透");return false;
}
static void layout(bool force=false){
 POINT pt;GetCursorPos(&pt);MONITORINFO mi={sizeof(mi)};
 if(!GetMonitorInfoW(MonitorFromPoint(pt,MONITOR_DEFAULTTONEAREST),&mi))return;
 if(!force&&EqualRect(&screen,&mi.rcMonitor))return;
 screen=mi.rcMonitor;
 int w=screen.right-screen.left,h=screen.bottom-screen.top;
 SetWindowPos(win,HWND_TOPMOST,screen.left,screen.top,w,h,SWP_NOACTIVATE|(paused?SWP_HIDEWINDOW:SWP_SHOWWINDOW));
 dpi=GetDpiForWindow(win);if(!dpi)dpi=96;
 if(ctl){ctl->put_Bounds({0,0,w,h});ctl->NotifyParentWindowPositionChanged();}
 protectDesktop();
}
static void send(POINT p,const wchar_t *action=L"",int dx=0,int dy=0){
 if(!web||paused||!ready||closing)return;
 if(!PtInRect(&screen,p))layout();
 prevPt=p;
 wchar_t msg[256];
 swprintf(msg,256,L"[%.3f,%.3f,\"%ls\",%.2f,\"%ls\",%d,%d,%ls,%d,%d,%ls]",
    (p.x-screen.left)*96./dpi,(p.y-screen.top)*96./dpi,coats[breed],size/100.,action,dx,dy,eco?L"true":L"false",limits[fps],ball,widget?L"true":L"false");
 web->PostWebMessageAsJson(msg);
}
static void drop(POINT p){
 pressed=false;KillTimer(win,2);
 if(dragging){dragging=false;apply();send(p,L"drop");}
}
static void move(){
 if(paused||!ready||testing)return;
 POINT p;GetCursorPos(&p);
 if(widgetDrag){if(pressed)drop(p);return;}
 if(pressed){
   if(!(GetAsyncKeyState(VK_LBUTTON)&0x8000))drop(p);
   else if(ball!=4&&!dragging&&hypot(p.x-startPt.x,p.y-startPt.y)>=3){
      dragging=true;apply();send(p,L"drag");
   }
 }
 if(p.x!=prevPt.x||p.y!=prevPt.y)send(p);
}
// Subscribe to a copy of mouse input. Never intercept the desktop's clicks.
static void listen(bool enable){
 if(testing||enable==listening)return;
 RAWINPUTDEVICE d={1,2,enable?DWORD(RIDEV_INPUTSINK):DWORD(RIDEV_REMOVE),enable?win:nullptr};
 if(RegisterRawInputDevices(&d,1,sizeof(d)))listening=enable;
 else if(enable)fail(L"无法接收鼠标事件");
}
static void input(WPARAM m,int delta){
 if(paused||!ready||widgetDrag)return;
 POINT p;GetCursorPos(&p);
 switch(m){
 case WM_LBUTTONDOWN: pressed=true;startPt=p;SetTimer(win,2,55,nullptr);send(p,L"left");break;
 case WM_LBUTTONUP:drop(p);break;
 case WM_RBUTTONDOWN:send(p,L"right");break;
 case WM_MBUTTONDOWN:send(p,L"both");break;
 case WM_MOUSEWHEEL:send(p,L"scroll",0,-delta);break;
 case WM_MOUSEHWHEEL:send(p,L"scroll",delta);break;
 }
}
static void rawMouse(LPARAM l){
 if(!listening||paused||!ready||closing||widgetDrag||menuOpen)return;
 RAWINPUT data={};UINT n=sizeof(data);
 if(GetRawInputData((HRAWINPUT)l,RID_INPUT,&data,&n,sizeof(RAWINPUTHEADER))==UINT(-1)||data.header.dwType!=RIM_TYPEMOUSE)return;
 const RAWMOUSE &m=data.data.mouse;
 if(!queued&&(m.lLastX||m.lLastY||m.usFlags&MOUSE_MOVE_ABSOLUTE))queued=PostMessage(win,MOVE,0,0);
 auto f=m.usButtonFlags;
 if(f&RI_MOUSE_LEFT_BUTTON_DOWN)input(WM_LBUTTONDOWN,0);
 if(f&RI_MOUSE_LEFT_BUTTON_UP)input(WM_LBUTTONUP,0);
 if(f&RI_MOUSE_RIGHT_BUTTON_DOWN)input(WM_RBUTTONDOWN,0);
 if(f&RI_MOUSE_MIDDLE_BUTTON_DOWN)input(WM_MBUTTONDOWN,0);
 if(f&RI_MOUSE_WHEEL)input(WM_MOUSEWHEEL,(short)m.usButtonData);
 if(f&RI_MOUSE_HWHEEL)input(WM_MOUSEHWHEEL,(short)m.usButtonData);
}
static void releaseRenderer(){
 KillTimer(win,6);browserPid=0;backing=nullptr;
 ready=drawn=false;
 if(ctl)ctl->Close();
 release(mem);release(web);release(ctl);release(comp);release(env);
 if(dev)dev->Commit();
}
static void status(const wchar_t *s){
 if(closing||!web)return;
 POINT p;GetCursorPos(&p);
 if(!wcscmp(s,L"ready")){
   ready=true;
   if(!testing&&manualPause){PostMessage(win,WM_TIMER,5,0);return;}
   if(testing){web->PostWebMessageAsString(bench?L"bench":L"test");return;}
   if(!paused){
     listen(true);
     send(p);
   }
 }else if(!wcscmp(s,L"drawn")){
   bool first=!drawn;drawn=true;
   RECT rect={};GetWindowRect(win,&rect);
   POINT center={(rect.right+rect.left)/2,(rect.top+rect.bottom)/2};
   const LONG pass=WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_NOACTIVATE;
   if(!protectDesktop())return;
   HWND a=WindowFromPoint(center),b=WindowFromPoint(p);
   if((GetWindowLongW(win,GWL_EXSTYLE)&pass)!=pass||!(GetWindowLongW(win,GWL_STYLE)&WS_DISABLED)
       ||a==win||b==win||ownedByBrowser(a)||ownedByBrowser(b)){
     ShowWindow(win,SW_HIDE);fail(L"鼠标穿透检测失败");return;
   }
   if(first&&!paused){apply();tip(L"猫猫光标 · 轻量高刷");}
 }else if(!wcscmp(s,L"resize")){
   if(ready&&!paused&&!testing)send(p,dragging?L"drag":L"");
 }else if(!wcsncmp(s,L"mood ",5)){
   const wchar_t*k=s+5;
   wcscpy(mood,!wcscmp(k,L"sleep")?L"睡着了":!wcscmp(k,L"play")?L"追光中":!wcscmp(k,L"yarn")?L"玩毛线球":!wcscmp(k,L"sit")?L"休息中":L"陪伴中");refreshBadge();
 }else if(!wcsncmp(s,L"ok ",3)&&testing){
   if(!bench){wchar_t report[240];swprintf(report,240,L"%ls | native widget pin resources OK | capture API %ls",s,captureTest?L"OK":L"unavailable");logText(report);}
   else logText(s);
   PostMessage(win,WM_CLOSE,0,0);
 }else if(!wcsncmp(s,L"fps ",4)){
   if(!paused&&!testing){wchar_t msg[120];swprintf(msg,120,L"猫猫光标 · 轻量版 · %ls",s);tip(msg);}
 }else if(!wcscmp(s,L"nap")||!wcscmp(s,L"wake")){
   bool rest=*s==L'n';
   if(mem)mem->put_MemoryUsageTargetLevel(rest?COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_LOW:COREWEBVIEW2_MEMORY_USAGE_TARGET_LEVEL_NORMAL);
   if(!paused)tip(rest?L"猫猫光标 · 休眠中，移动鼠标即可唤醒":L"猫猫光标 · 轻量高刷");
 }else fail(s);
}
template<class T> struct Listener:T{
 GUID id;
 Listener(const wchar_t *s):id(guid(s)){}
 HRESULT STDMETHODCALLTYPE QueryInterface(REFIID iid,void**p) override{
   if(iid!=guid(L"{00000000-0000-0000-C000-000000000046}")&&iid!=id){*p=nullptr;return E_NOINTERFACE;}
   *p=static_cast<T*>(this);AddRef();return S_OK;
 }
 // Static listeners live as long as this STA.
 ULONG STDMETHODCALLTYPE AddRef() override{return 2;}
 ULONG STDMETHODCALLTYPE Release() override{return 1;}
};
struct Message:Listener<ICoreWebView2WebMessageReceivedEventHandler>{
 Message():Listener(L"{57213f19-00e6-49fa-8e07-898ea01ecbd2}"){}
 HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2* sender,ICoreWebView2WebMessageReceivedEventArgs *a) override{
   LPWSTR s=nullptr;
   if(sender==web&&SUCCEEDED(a->TryGetWebMessageAsString(&s))){status(s);CoTaskMemFree(s);}
   return S_OK;
 }
};
struct Failed:Listener<ICoreWebView2ProcessFailedEventHandler>{
 Failed():Listener(L"{79e0aea4-990b-42d9-aa1d-0fcc2e5bc7f1}"){}
 HRESULT STDMETHODCALLTYPE Invoke(ICoreWebView2*sender,ICoreWebView2ProcessFailedEventArgs*) override{
   if(sender==web&&!paused)fail(L"动画进程已关闭");return S_OK;
 }
};
static void setup(ICoreWebView2CompositionController *c){
 comp=c;c->AddRef();
 TRY(c->QueryInterface(guid(L"{4d00c0d1-9434-4eb6-8078-8697a560334f}"),(void**)&ctl));
 ICoreWebView2Controller2* color=nullptr;
 TRY(ctl->QueryInterface(guid(L"{c979903e-d4ca-4228-92eb-47ee3fa96eab}"),(void**)&color));
 HRESULT r=color->put_DefaultBackgroundColor({0,0,0,0});color->Release();TRY(r);
 ICoreWebView2Controller4 *v4=nullptr;
 if(SUCCEEDED(ctl->QueryInterface(guid(L"{97d418d5-a426-4e49-a151-e1a10f327d9e}"),(void**)&v4))){
   v4->put_AllowExternalDrop(FALSE);v4->Release();
 }
 TRY(c->put_RootVisualTarget(root));
 TRY(ctl->get_CoreWebView2(&web));
 TRY(web->get_BrowserProcessId(&browserPid));
 ICoreWebView2Settings *settings=nullptr;
 TRY(web->get_Settings(&settings));settings->put_AreDevToolsEnabled(FALSE);settings->put_AreDefaultContextMenusEnabled(FALSE);settings->Release();
 web->QueryInterface(guid(L"{6921f954-79b0-437f-a997-c85811897c68}"),(void**)&mem);
 EventRegistrationToken token={};
 static Message message;static Failed failed;
 TRY(web->add_WebMessageReceived(&message,&token));TRY(web->add_ProcessFailed(&failed,&token));
 layout(true);TRY(ctl->put_IsVisible(TRUE));TRY(dev->Commit());
 if(!protectDesktop())return;
 SetTimer(win,6,2000,nullptr);
 auto html=textResource(103);
 if(!html){fail(L"动画资源不可用");return;}
 r=web->NavigateToString(html);free(html);TRY(r);
}
struct Created:Listener<ICoreWebView2CreateCoreWebView2CompositionControllerCompletedHandler>{
 Created():Listener(L"{02fab84b-1428-4fb7-ad45-1b2e64736184}"){}
 HRESULT STDMETHODCALLTYPE Invoke(HRESULT hr,ICoreWebView2CompositionController*c) override{
  if(closing)return S_OK;
  if(!c||FAILED(hr))fail(L"无法创建透明画面",hr);else setup(c);
  return S_OK;
 }
};
struct EnvReady:Listener<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>{
 EnvReady():Listener(L"{4e8a3389-c9d8-4bd2-b6b5-124fee6cc14d}"){}
 HRESULT STDMETHODCALLTYPE Invoke(HRESULT hr,ICoreWebView2Environment*e) override{
  if(closing)return S_OK;
  if(!e||FAILED(hr)){fail(L"请检查 WebView2 运行时",hr);return S_OK;}
  static Created created;
  hr=e->QueryInterface(guid(L"{80a22ae3-be7c-4ce2-afe1-5a50056cdeeb}"),(void**)&env);
  if(SUCCEEDED(hr))hr=env->CreateCoreWebView2CompositionController(win,&created);
  if(FAILED(hr))fail(L"无法创建合成控制器",hr);
  return S_OK;
 }
};
static void begin(){
 static auto loader=loadRuntime();
 if(!loader){fail(L"无法读取 WebView2 组件");return;}
 auto create=(decltype(&CreateCoreWebView2EnvironmentWithOptions))GetProcAddress(loader,"CreateCoreWebView2EnvironmentWithOptions");
 if(!create){fail(L"WebView2 不可用");return;}
 static EnvReady listener;
 wchar_t profile[MAX_PATH];swprintf(profile,MAX_PATH,L"%ls\\%ls",base,testing?L"TestWebView2":L"WebView2");
 tip(L"猫猫光标 · 正在唤醒");
 TRY(create(nullptr,profile,nullptr,&listener));
}


static void toggle(){
 if(testing||(!paused&&!ready))return;
 if(!paused){
   paused=true;pressed=dragging=queued=false;KillTimer(win,2);
   listen(false);
   if(!restore()){fail(L"恢复系统指针失败");return;}
   if(web)web->PostWebMessageAsString(L"stop");
   if(ctl)ctl->put_IsVisible(FALSE);
   ShowWindow(win,SW_HIDE);
   SetTimer(win,3,3000,nullptr);tip(L"猫猫光标 · 已暂停");
 }else{
   paused=false;KillTimer(win,3);
   if(!web){begin();return;}
   layout(true);ctl->put_IsVisible(TRUE);drawn=false;
   listen(true);
   POINT p;GetCursorPos(&p);send(p);
 }
}
static void settings(bool save){
 if(save){
   FILE *f=_wfopen(prefs,L"wb");if(!f)return;
   fputs(breed==1?"orange\r\n":"black\r\n",f);fputs(size==55?"55\r\n":size==78?"78\r\n":"116\r\n",f);fputs(tint==0?"red\r\n":tint==1?"blue\r\n":"system\r\n",f);fputs(eco?"1\r\n":"0\r\n",f);fclose(f);
 }else{
   FILE *f=_wfopen(prefs,L"rb");if(!f)return;
   char a[20]={},b[20]={};int s=78,e=1;
   char line[24];if(fgets(a,20,f)&&fgets(line,24,f)&&fgets(b,20,f)){s=atoi(line);if(fgets(line,24,f))e=atoi(line);a[strcspn(a,"\r\n")]=0;b[strcspn(b,"\r\n")]=0;
     orange=!strcmp(a,"orange");tint=!strcmp(b,"blue")?1:!strcmp(b,"system")?2:0;
     if(s==55||s==78||s==116)size=s;eco=e!=0;
   }
   fclose(f);
 }
}
#include "menu.h"
static LRESULT CALLBACK proc(HWND h,UINT m,WPARAM w,LPARAM l){
 if(m==taskbar&&taskbar!=0&&!testing){Shell_NotifyIconW(NIM_ADD,&tray);refreshBadge(true);return 0;}
 switch(m){
 case WM_NCHITTEST:return HTTRANSPARENT;
 case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
 case WM_ERASEBKGND:return 1;
 case WM_DISPLAYCHANGE:if(ctl&&!paused)layout(true);refreshBadge(true);return 0;
 case WM_DPICHANGED:dpi=HIWORD(w);return 0;
 case TRAY:
   if(l==WM_RBUTTONUP)PostMessage(h,SHOWMENU,0,0);
   if(l==WM_LBUTTONDBLCLK)PostMessage(h,TOGGLE,0,0);
   return 0;
 case SHOWMENU:popup();return 0;
 case TOGGLE:manualPause=!manualPause;syncPause();return 0;
 case WM_INPUT:rawMouse(l);return DefWindowProcW(h,m,w,l);
 case WM_HOTKEY:if(w==1&&quitKey)PostMessage(h,WM_CLOSE,0,0);return 0;
 case MOVE:queued=false;move();return 0;
 case WM_TIMER:
   if(w==2)move();
   if(w==3){KillTimer(win,3);if(paused)releaseRenderer();}
   if(w==5)syncPause();
   if(w==6)protectDesktop();
   if(w==4)fail(L"自测超时");
   return 0;
 case FAIL:
   restore();rc=1;ShowWindow(win,SW_HIDE);releaseRenderer();
   if(testing)logText(err);else MessageBoxW(nullptr,err,title,MB_ICONERROR|MB_TOPMOST);
   PostMessage(h,WM_CLOSE,0,0);return 0;
 case WM_QUERYENDSESSION:return TRUE;
 case WM_ENDSESSION:if(!w)return 0; [[fallthrough]];
 case WM_CLOSE:
   if(!closing){
     closing=true;
     listen(false);
     if(quitKey)UnregisterHotKey(h,1);
     if(menuOwner)DestroyWindow(menuOwner);
     restore();
     if(!testing)Shell_NotifyIconW(NIM_DELETE,&tray);
     if(badge)DestroyWindow(badge);
     if(badgeFont)DeleteObject(badgeFont);
     if(extraIcon)DestroyIcon(extraIcon);
     releaseRenderer();release(root);release(target);release(dev);
     DestroyWindow(h);
   }
   return 0;
 case WM_DESTROY:PostQuitMessage(rc);return 0;
 }
 return DefWindowProcW(h,m,w,l);
}
static void init(){
 if(!startGuard()){fail(L"指针保护进程未启动");return;}
   WNDCLASSW bw={};bw.lpfnWndProc=widgetProc;bw.hInstance=inst;bw.hCursor=LoadCursorW(nullptr,IDC_ARROW);bw.lpszClassName=L"CatCursorLite.Companion";RegisterClassW(&bw);
   badge=CreateWindowExW(WS_EX_TOOLWINDOW|WS_EX_LAYERED|WS_EX_NOACTIVATE,bw.lpszClassName,L"陪伴组件",WS_POPUP,0,0,1,1,nullptr,nullptr,inst,nullptr);
   if(badge)SetLayeredWindowAttributes(badge,RGB(1,2,3),255,LWA_COLORKEY);

 if(!testing){
   menuOwner=CreateWindowExW(WS_EX_TOOLWINDOW,L"STATIC",L"",WS_POPUP,0,0,1,1,nullptr,nullptr,inst,nullptr);
   if(!menuOwner){fail(L"无法创建托盘菜单");return;}
   quitKey=RegisterHotKey(win,1,MOD_CONTROL|MOD_ALT|MOD_SHIFT|MOD_NOREPEAT,'Q')!=0;
   settings(false);breed=orange?1:0;
   swprintf(ini,MAX_PATH,L"%ls\\companion.ini",base);storeOptions(false);
   tray.cbSize=sizeof(tray);tray.hWnd=win;tray.uID=1;tray.uFlags=NIF_ICON|NIF_MESSAGE|NIF_TIP;
   tray.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101));tray.uCallbackMessage=TRAY;
   wcscpy(tray.szTip,title);Shell_NotifyIconW(NIM_ADD,&tray);
   refreshIcon();refreshBadge(true);
   if(muteFull)SetTimer(win,5,650,nullptr);
   taskbar=RegisterWindowMessageW(L"TaskbarCreated");
 }else{
   SetTimer(win,4,44000,nullptr);
   if(!badge||!FindResourceW(inst,MAKEINTRESOURCEW(105),RT_DIALOG)){fail(L"widget/dialog");return;}
   if(!bench){
     tray.hIcon=LoadIconW(inst,MAKEINTRESOURCEW(101));
     widget=true;breed=2;pin=true;refreshBadge(true);
     if(!(GetWindowLongW(badge,GWL_EXSTYLE)&WS_EX_TRANSPARENT)){fail(L"pin");return;}
     pin=false;refreshBadge(true);widget=false;refreshBadge();breed=0;
     if(GetWindowLongW(badge,GWL_EXSTYLE)&WS_EX_TRANSPARENT){fail(L"drag");return;}
   }
   for(int i=0;i<5;i++){
     HCURSOR cursor=dot(i==2,i);if(!cursor){fail(L"光点创建失败");return;}DestroyCursor(cursor);
   }
 }
 if(!SetLayeredWindowAttributes(win,0,255,LWA_ALPHA)){fail(L"透明窗口不可用");return;}
 if(excludeCapture)privacy();
 if(testing&&!bench){
   BOOL a=SetWindowDisplayAffinity(win,0x11),b=SetWindowDisplayAffinity(badge,0x11);
   SetWindowDisplayAffinity(win,0);SetWindowDisplayAffinity(badge,0);
   captureTest=a&&b;
 }
 TRY(DCompositionCreateDevice2(nullptr,guid(L"{C37EA93A-E7AA-450D-B16F-9746CB0407F3}"),(void**)&dev));
 TRY(dev->CreateTargetForHwnd(win,TRUE,&target));
 TRY(dev->CreateVisual(&root));TRY(target->SetRoot(root));
 begin();
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR args,int){
 inst=instance;
 if(!wcsncmp(args,L"--guard ",8))return guard(wcstoul(args+8,nullptr,10));
 if(!wcscmp(args,L"--restore"))return SystemParametersInfoW(SPI_SETCURSORS,0,nullptr,0)?0:1;
 if(!wcscmp(args,L"--quit")){
   HWND app=FindWindowW(klass,title);return !app||PostMessage(app,WM_CLOSE,0,0)?0:1;
 }
 bench=!wcscmp(args,L"--benchmark");testing=bench||!wcscmp(args,L"--self-test");
 HANDLE mutex=CreateMutexW(nullptr,FALSE,testing?L"Local\\CatCursor.Test":L"Local\\CatCursor.Windows");
 if(!mutex||GetLastError()==ERROR_ALREADY_EXISTS){
   HWND app=FindWindowW(klass,title);
   if(!testing&&app){PostMessage(app,SHOWMENU,0,0);return 0;}
   return 2;
 }
 GetModuleFileNameW(nullptr,exe,MAX_PATH);
 if(FAILED(SHGetFolderPathW(nullptr,CSIDL_LOCAL_APPDATA,nullptr,SHGFP_TYPE_CURRENT,base))||wcslen(base)>195)return 1;
 wcscat(base,L"\\CatCursorPlus");CreateDirectoryW(base,nullptr);
 swprintf(logFile,MAX_PATH,L"%ls\\%ls",base,bench?L"lite-bench.log":L"lite-test.log");
 swprintf(prefs,MAX_PATH,L"%ls\\preferences.txt",base);
 if(FAILED(CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED)))return 1;
 WNDCLASSW wc={};wc.hInstance=inst;wc.lpfnWndProc=proc;wc.lpszClassName=klass;RegisterClassW(&wc);
 win=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_NOREDIRECTIONBITMAP|WS_EX_LAYERED|WS_EX_TRANSPARENT|WS_EX_TOOLWINDOW,
   klass,title,WS_POPUP|WS_DISABLED,0,0,1,1,nullptr,nullptr,inst,nullptr);
 if(!win)return 1;
 init();
 MSG msg={};
 while(!closing){
    DWORD n=parentGuard?1:0;
    DWORD res=MsgWaitForMultipleObjects(n,&parentGuard,FALSE,INFINITE,QS_ALLINPUT);
    if(res==WAIT_FAILED||(n&&res==WAIT_OBJECT_0)){
       if(parentGuard)CloseHandle(parentGuard);parentGuard=nullptr;
       restore();fail(L"指针保护进程已退出");
    }
    while(!closing&&PeekMessageW(&msg,nullptr,0,0,PM_REMOVE)){
       if(msg.message==WM_QUIT){SendMessage(win,WM_CLOSE,0,0);break;}
       TranslateMessage(&msg);DispatchMessageW(&msg);
    }
 }
 restore();CoUninitialize();CloseHandle(mutex);return rc;
}

extern "C" void __cxa_pure_virtual(){ExitProcess(9);}
#ifdef CAT_DIRECT
extern "C" void WINAPI StartCat(){
 int n=0;auto a=CommandLineToArgvW(GetCommandLineW(),&n);
 wchar_t args[80]={};
 if(n>1&&wcslen(a[1])<32)wcscpy(args,a[1]);
 if(n==3&&wcslen(a[2])<32){wcscat(args,L" ");wcscat(args,a[2]);}
 if(a)LocalFree(a);
 ExitProcess(wWinMain(GetModuleHandleW(nullptr),nullptr,args,SW_NORMAL));
}
#endif

