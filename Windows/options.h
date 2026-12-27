static bool manualPause=false,menuOpen=false;
#include <commdlg.h>
#include <windowsx.h>
static const wchar_t *labels[]={L"黑猫",L"橘猫",L"三花猫",L"布偶猫",L"狸花猫",L"暹罗猫",L"阿比西尼亚猫",L"小蓝咪"};
static const wchar_t *coats[]={L"black",L"orange",L"calico",L"ragdoll",L"tabby",L"siamese",L"abyssinian",L"blue"};
static const int limits[]={0,30,60,90,120,144,165,240};
static int breed=0,ball=0,fps=0,iconMode=0,gap=0,fontPx=14,fontWeight=500;
static bool widget=false,pin=false,brief=false,muteFull=false,excludeCapture=false,muted=false,widgetDrag=false;
static wchar_t caption[65],face[32]=L"Microsoft YaHei UI",ini[MAX_PATH],mood[24]=L"陪伴中",customIcon[MAX_PATH];
static COLORREF ink=RGB(252,232,183);
static HWND badge;
static HFONT badgeFont;
static HICON extraIcon;
static POINT delta;
static int widgetX=INT_MIN,widgetY=INT_MIN;
static int clampi(int i,int a,int b){return i<a?a:i>b?b:i;}
static void storeOptions(bool save){
 if(save&&GetFileAttributesW(ini)==INVALID_FILE_ATTRIBUTES){
   FILE*f=_wfopen(ini,L"wb");if(f){fputs("\xff\xfe",f);fclose(f);}
 }
 auto number=[&](const wchar_t*k,int d,int lo,int hi)->int{
   if(save){wchar_t v[32];swprintf(v,32,L"%d",d);WritePrivateProfileStringW(L"cat",k,v,ini);return d;}
   return clampi((int)GetPrivateProfileIntW(L"cat",k,d,ini),lo,hi);
 };
 auto str=[&](const wchar_t*k,wchar_t*v,int n,const wchar_t *def){
   if(save)WritePrivateProfileStringW(L"cat",k,v,ini);
   else GetPrivateProfileStringW(L"cat",k,def,v,n,ini);
 };
 breed=number(L"breed",breed,0,7);tint=number(L"pointer",tint,0,4);
 ball=number(L"yarn",ball,0,4);fps=number(L"fps",fps,0,7);
 widget=number(L"widget",widget,0,1);pin=number(L"pin",pin,0,1);brief=number(L"brief",brief,0,1);
 gap=number(L"gap",gap,-1,6);ink=number(L"ink",ink,0,0xffffff);fontPx=number(L"font",fontPx,10,28);
 fontWeight=number(L"weight",fontWeight,100,900);iconMode=number(L"icon",iconMode,0,2);
 muteFull=number(L"fullscreen",muteFull,0,1);excludeCapture=number(L"capture",excludeCapture,0,1);
 widgetX=number(L"x",widgetX,INT_MIN,INT_MAX);widgetY=number(L"y",widgetY,INT_MIN,INT_MAX);
 str(L"caption",caption,65,L"");str(L"face",face,32,L"Microsoft YaHei UI");str(L"file",customIcon,MAX_PATH,L"");
}
static const wchar_t *runKey=L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
static bool startup(){
 wchar_t val[520]={};DWORD n=sizeof(val);
 return RegGetValueW(HKEY_CURRENT_USER,runKey,L"CatCursorLite",RRF_RT_REG_SZ,nullptr,val,&n)==ERROR_SUCCESS && wcsstr(val,exe);
}
static void toggleStartup(){
 wchar_t v[520];swprintf(v,520,L"\"%ls\"",exe);
 LONG e=startup()?RegDeleteKeyValueW(HKEY_CURRENT_USER,runKey,L"CatCursorLite"):
     RegSetKeyValueW(HKEY_CURRENT_USER,runKey,L"CatCursorLite",REG_SZ,v,(DWORD)(wcslen(v)+1)*2);
 if(e!=ERROR_SUCCESS)MessageBoxW(nullptr,L"未能更改当前用户的登录启动项。",title,MB_OK|MB_ICONWARNING);
}
static INT_PTR CALLBACK editProc(HWND h,UINT m,WPARAM w,LPARAM){
 if(m==WM_INITDIALOG){
   SetWindowTextW(h,L"自定义签名");SetDlgItemTextW(h,301,L"最多 64 个字符，留空显示猫咪名称");
   SetDlgItemTextW(h,IDOK,L"保存");SetDlgItemTextW(h,IDCANCEL,L"取消");
   SendDlgItemMessageW(h,302,EM_SETLIMITTEXT,64,0);SetDlgItemTextW(h,302,caption);
   SendDlgItemMessageW(h,302,EM_SETSEL,0,-1);return TRUE;
 }
 if(m==WM_COMMAND&&(LOWORD(w)==IDOK||LOWORD(w)==IDCANCEL)){
   if(LOWORD(w)==IDOK)GetDlgItemTextW(h,302,caption,65);
   EndDialog(h,LOWORD(w));return TRUE;
 }
 return FALSE;
}
static bool chooseFont(){
 LOGFONTW lf={};lf.lfHeight=-MulDiv(fontPx,dpi,96);lf.lfWeight=fontWeight;wcscpy(lf.lfFaceName,face);
 CHOOSEFONTW cf={};cf.lStructSize=sizeof(cf);cf.lpLogFont=&lf;cf.Flags=CF_SCREENFONTS|CF_INITTOLOGFONTSTRUCT|CF_NOVERTFONTS|CF_LIMITSIZE;
 cf.nSizeMin=8;cf.nSizeMax=21;
 if(!ChooseFontW(&cf))return false;
 wcscpy(face,lf.lfFaceName);fontPx=clampi(MulDiv(cf.iPointSize,96,720),10,28);fontWeight=lf.lfWeight;
 return true;
}
static bool chooseInk(){
 static COLORREF custom[16]={};
 CHOOSECOLORW cc={};cc.lStructSize=sizeof(cc);cc.rgbResult=ink;cc.lpCustColors=custom;cc.Flags=CC_FULLOPEN|CC_RGBINIT;
 if(!ChooseColorW(&cc))return false;
 ink=cc.rgbResult;return true;
}
static void refreshIcon(){
 if(testing)return;
 HICON next=nullptr;
 if(iconMode==1)next=dot(false,tint==2?0:tint);
 if(iconMode==2)next=(HICON)LoadImageW(nullptr,customIcon,IMAGE_ICON,32,32,LR_LOADFROMFILE);
 if(!next)iconMode=0;
 tray.hIcon=next?next:LoadIconW(inst,MAKEINTRESOURCEW(101));Shell_NotifyIconW(NIM_MODIFY,&tray);
 if(extraIcon)DestroyIcon(extraIcon);extraIcon=next;
}
static void chooseIcon(){
 wchar_t path[MAX_PATH]={};OPENFILENAMEW of={};of.lStructSize=sizeof(of);of.lpstrFile=path;of.nMaxFile=MAX_PATH;
 of.lpstrFilter=L"Windows 图标 (*.ico)\0*.ico\0";of.Flags=OFN_FILEMUSTEXIST|OFN_NOCHANGEDIR;
 if(GetOpenFileNameW(&of)){wcscpy(customIcon,path);iconMode=2;refreshIcon();if(iconMode!=2)MessageBoxW(nullptr,L"无法载入此 ICO，已恢复默认图标。",title,MB_OK);}
}
static void badgeText(wchar_t *text){
 if(brief)swprintf(text,128,L"%ls",*caption?caption:labels[breed]);
 else swprintf(text,128,L"%ls   ·   %ls",*caption?caption:labels[breed],paused?L"已暂停":mood);
}
static void refreshBadge(bool remake=false){
 if(!badge)return;
 if(!widget||muted||closing){ShowWindow(badge,SW_HIDE);return;}
 MONITORINFO mi={sizeof(mi)};GetMonitorInfoW(MonitorFromWindow(badge,MONITOR_DEFAULTTOPRIMARY),&mi);
 HWND bar=FindWindowW(L"Shell_TrayWnd",nullptr);RECT edge={};
 bool onBar=pin&&bar&&GetWindowRect(bar,&edge)&&edge.right-edge.left>edge.bottom-edge.top&&edge.bottom-edge.top>=22;
 if(onBar)GetMonitorInfoW(MonitorFromWindow(bar,MONITOR_DEFAULTTOPRIMARY),&mi);
 RECT r=mi.rcWork;
 int d=GetDpiForWindow(badge);if(!d)d=96;
 if(remake||!badgeFont){
    if(badgeFont)DeleteObject(badgeFont);
    badgeFont=CreateFontW(-MulDiv(fontPx,d,96),0,0,0,fontWeight,0,0,0,DEFAULT_CHARSET,0,0,ANTIALIASED_QUALITY,0,face);
 }
 wchar_t s[128];badgeText(s);
 HDC dc=GetDC(badge);auto old=SelectObject(dc,badgeFont);SetTextCharacterExtra(dc,gap);
 SIZE sz={};GetTextExtentPoint32W(dc,s,(int)wcslen(s),&sz);SelectObject(dc,old);ReleaseDC(badge,dc);
 int h=sz.cy+MulDiv(12,d,96);if(onBar&&h>edge.bottom-edge.top)h=edge.bottom-edge.top;
 int width=clampi(sz.cx+h+22,80,MulDiv(370,d,96));
 int x=widgetX==INT_MIN?r.right-width-24:widgetX;
 int y=widgetY==INT_MIN?r.bottom-h-12:widgetY;
 if(pin){x=widgetX==INT_MIN?r.left+MulDiv(86,d,96):widgetX;y=onBar?(edge.top+edge.bottom-h)/2:r.bottom-h-3;}
 x=clampi(x,r.left,r.right-width);if(!onBar)y=clampi(y,r.top,r.bottom-h);
 LONG style=GetWindowLongW(badge,GWL_EXSTYLE);
 SetWindowLongW(badge,GWL_EXSTYLE,pin?(style|WS_EX_TRANSPARENT):(style&~WS_EX_TRANSPARENT));
 SetWindowPos(badge,HWND_TOPMOST,x,y,width,h,SWP_NOACTIVATE|SWP_SHOWWINDOW);
 InvalidateRect(badge,nullptr,FALSE);
}
static LRESULT CALLBACK widgetProc(HWND h,UINT msg,WPARAM w,LPARAM l){
 switch(msg){
 case WM_ERASEBKGND:return 1;
 case WM_MOUSEACTIVATE:return MA_NOACTIVATE;
 case WM_NCHITTEST:return pin?HTTRANSPARENT:HTCLIENT;
 case WM_RBUTTONUP:PostMessageW(win,SHOWMENU,0,0);return 0;
 case WM_LBUTTONDOWN:if(!pin){widgetDrag=true;delta={GET_X_LPARAM(l),GET_Y_LPARAM(l)};SetCapture(h);}return 0;
 case WM_MOUSEMOVE:if(widgetDrag){
   POINT p;GetCursorPos(&p);widgetX=p.x-delta.x;widgetY=p.y-delta.y;
   SetWindowPos(h,nullptr,widgetX,widgetY,0,0,SWP_NOSIZE|SWP_NOACTIVATE|SWP_NOZORDER);
 }return 0;
 case WM_LBUTTONUP:if(widgetDrag){widgetDrag=false;ReleaseCapture();refreshBadge(true);storeOptions(true);}return 0;
 case WM_CAPTURECHANGED:widgetDrag=false;return 0;
 case WM_PAINT:{
   PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
   int ht=r.bottom;COLORREF key=RGB(1,2,3);
   auto brush=CreateSolidBrush(key);FillRect(dc,&r,brush);DeleteObject(brush);
   int brightness=GetRValue(ink)*3+GetGValue(ink)*6+GetBValue(ink);
   COLORREF bg=brightness>1360?RGB(43,45,51):RGB(250,246,237);
   brush=CreateSolidBrush(bg);auto old=SelectObject(dc,brush);auto pen=SelectObject(dc,GetStockObject(NULL_PEN));
   RoundRect(dc,0,0,r.right,r.bottom,ht,ht);SelectObject(dc,old);SelectObject(dc,pen);DeleteObject(brush);
   DrawIconEx(dc,7,4,tray.hIcon,ht-8,ht-8,0,nullptr,DI_NORMAL);
   wchar_t s[128];badgeText(s);r.left=ht+6;r.right-=9;
   old=SelectObject(dc,badgeFont);SetBkMode(dc,TRANSPARENT);SetTextCharacterExtra(dc,gap);SetTextColor(dc,ink);
   DrawTextW(dc,s,-1,&r,DT_SINGLELINE|DT_VCENTER|DT_END_ELLIPSIS|DT_NOPREFIX);
   SelectObject(dc,old);EndPaint(h,&ps);return 0;
 }
 }
 return DefWindowProcW(h,msg,w,l);
}
static void privacy(){
 DWORD mode=excludeCapture?0x11:0;
 bool ok=SetWindowDisplayAffinity(win,mode);
 if(badge&&!SetWindowDisplayAffinity(badge,mode))ok=false;
 if(!ok&&mode){
   excludeCapture=false;SetWindowDisplayAffinity(win,0);if(badge)SetWindowDisplayAffinity(badge,0);
   MessageBoxW(nullptr,L"系统不支持对当前窗口排除捕获，此选项已关闭。",title,MB_ICONINFORMATION);
 }
}
static bool fullscreen(){
 HWND fg=GetForegroundWindow();
 if(!fg||fg==win||fg==badge||fg==GetShellWindow()||fg==GetDesktopWindow()||IsIconic(fg))return false;
 wchar_t cls[64];GetClassNameW(fg,cls,64);
 if(!wcscmp(cls,L"WorkerW")||!wcscmp(cls,L"Progman")||!wcscmp(cls,L"Shell_TrayWnd"))return false;
 MONITORINFO mi={sizeof(mi)};RECT r;
 if(!GetMonitorInfoW(MonitorFromWindow(fg,MONITOR_DEFAULTTONEAREST),&mi)||!GetWindowRect(fg,&r))return false;
 if(GetWindowLongW(fg,GWL_STYLE)&WS_CAPTION)return false;
 return r.left<=mi.rcMonitor.left&&r.top<=mi.rcMonitor.top&&r.right>=mi.rcMonitor.right&&r.bottom>=mi.rcMonitor.bottom;
}
