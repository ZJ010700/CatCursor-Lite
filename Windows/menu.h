

static void syncPause(){
 if(!ready&&!paused)return;
 bool next=muteFull&&fullscreen();
 if(menuOpen&&muteFull)next=muted;
 bool changed=muted!=next;muted=next;
 if(paused!=(manualPause||muted)){toggle();changed=true;}
 if(changed)refreshBadge();
}
static void popup(){
 if(testing||closing||menuOpen)return;
 menuOpen=true;
 HMENU m=CreatePopupMenu(),current=m;
 auto add=[&](int id,const wchar_t *label,bool checked=false){AppendMenuW(current,id?(checked?MF_CHECKED:MF_STRING):MF_SEPARATOR,id,label);};
 auto sub=[&](const wchar_t *s){current=CreatePopupMenu();AppendMenuW(m,MF_POPUP,(UINT_PTR)current,s);};
 for(int i=0;i<8;i++)add(50+i,labels[i],breed==i);
 add(0,L"");
 add(3,L"小",size==55);add(4,L"中",size==78);add(5,L"大",size==116);add(0,L"");
 sub(L"指针样式");add(20,L"红色光点",tint==0);add(21,L"蓝色光点",tint==1);add(23,L"翡翠光点",tint==3);add(24,L"紫色光点",tint==4);add(22,L"保留系统指针",tint==2);
 sub(L"拖动毛线球");const wchar_t *balls[]={L"蜂蜜黄",L"珊瑚红",L"晴空蓝",L"薄荷绿",L"关闭毛线球"};
 for(int i=0;i<5;i++)add(30+i,balls[i],i==ball);
 sub(L"帧率上限");add(40,L"跟随屏幕",!fps);
 for(int i=1;i<8;i++){wchar_t item[24];swprintf(item,24,L"%d FPS",limits[i]);add(40+i,item,i==fps);}
 current=m;add(0,L"");
 add(60,L"任务栏陪伴组件",widget);
 add(61,L"固定组件在任务栏",pin);
 add(62,L"简化任务栏文字",brief);
 add(63,L"自定义签名…");add(64,L"选择字体…");add(65,L"文字颜色…");
 sub(L"字体间隔调整");for(int i=-1;i<=6;i++){wchar_t s[20];swprintf(s,20,L"%+d px",i);add(i+71,s,gap==i);}
 current=m;add(0,L"");add(9,L"静止 15 秒后省电",eco);add(80,L"全屏 / 游戏自动静默",muteFull);
 add(81,L"截图 / 录屏时隐藏",excludeCapture);
 add(82,L"开机自启动",startup());
 sub(L"托盘图标设置");add(83,L"默认猫咪",iconMode==0);add(84,L"跟随光点颜色",iconMode==1);add(85,L"自定义 ICO 文件…",iconMode==2);
 current=m;add(11,L"使用说明与许可");add(0,L"");
 add(10,manualPause?L"恢复猫猫光标":L"暂停并恢复系统指针");add(12,L"退出");
 POINT pt;GetCursorPos(&pt);SetForegroundWindow(menuOwner);
 int cmd=TrackPopupMenu(m,TPM_RIGHTBUTTON|TPM_RETURNCMD|TPM_NONOTIFY,pt.x,pt.y,0,menuOwner,nullptr);
 PostMessage(menuOwner,WM_NULL,0,0);DestroyMenu(m);
 menuOpen=false;
 if(cmd<=0||closing)return;
 if(cmd==12){PostMessage(win,WM_CLOSE,0,0);return;}
 if(cmd==10){manualPause=!manualPause;syncPause();return;}
 if(cmd==11){
   if(MessageBoxW(nullptr,L"移动鼠标逗猫，单击挥爪，按住左键拖动玩毛线球。选字时可保留系统指针。\n\n陪伴组件可以拖动，右键调出菜单。固定后可点击下方的任务栏。截图隐藏仅适用于支持系统捕获排除的工具，可能仍录到系统指针。\n\n双击托盘图标暂停或继续。暂停 3 秒后释放动画组件。\n\n特别感谢原作者 SpaceX-Vision 开源 CatCursor · MIT\n是否查看许可文件？",title,MB_YESNO|MB_TOPMOST)==IDYES){
      wchar_t file[MAX_PATH];swprintf(file,MAX_PATH,L"%ls\\Credits.txt",base);
      DWORD n=0;void *data=resource(104,n);FILE*f=_wfopen(file,L"wb");
      if(f){fwrite(data,1,n,f);fclose(f);ShellExecuteW(nullptr,L"open",file,nullptr,nullptr,SW_NORMAL);}
   }
   return;
 }
 int old=tint;
 if(cmd>=50&&cmd<=57)breed=cmd-50;
 else if(cmd>=3&&cmd<=5)size=cmd==3?55:cmd==4?78:116;
 else if(cmd>=20&&cmd<=24)tint=cmd-20;
 else if(cmd>=30&&cmd<=34)ball=cmd-30;
 else if(cmd>=40&&cmd<=47)fps=cmd-40;
 else if(cmd==9)eco=!eco;
 else if(cmd==60)widget=!widget;
 else if(cmd==61){pin=!pin;widget=true;}
 else if(cmd==62)brief=!brief;
 else if(cmd==63){if(DialogBoxParamW(inst,MAKEINTRESOURCEW(105),nullptr,editProc,0)!=IDOK)return;}
 else if(cmd==64){if(!chooseFont())return;}
 else if(cmd==65){if(!chooseInk())return;}
 else if(cmd>=70&&cmd<=77)gap=cmd-71;
 else if(cmd==80){
    muteFull=!muteFull;
    if(muteFull)SetTimer(win,5,650,nullptr);else KillTimer(win,5);
    syncPause();
 }
 else if(cmd==81){excludeCapture=!excludeCapture;privacy();}
 else if(cmd==82){toggleStartup();return;}
 else if(cmd==83||cmd==84)iconMode=cmd-83;
 else if(cmd==85)chooseIcon();
 if(cmd>=62&&cmd<=77)widget=true;
 settings(true);storeOptions(true);
 if(cmd==83||cmd==84||(iconMode==1&&old!=tint))refreshIcon();
 refreshBadge(true);
 if(!paused){if(old!=tint)apply();GetCursorPos(&pt);send(pt);}
}
