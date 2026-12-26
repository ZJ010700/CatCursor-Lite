<div align="center">

# 猫猫光标 · CatCursor Lite

一只追着鼠标跑的 Windows 桌面小猫。单击时挥爪，拖动时推毛线球，等你忙完了，它可能已经睡着了。

**[下载 Windows x64 版](https://github.com/ZJ010700/CatCursor-Lite/releases/latest/download/CatCursorLite.exe)**　·　[下载离线试玩页](https://github.com/ZJ010700/CatCursor-Lite/releases/latest/download/CatCursorLite-Preview.html)　·　[版本与校验文件](https://github.com/ZJ010700/CatCursor-Lite/releases/latest)

![离线试玩录屏，黑猫追逐红点，橘猫推毛线球](docs/demo.gif)

</div>

> **特别感谢原作者 [SpaceX-Vision](https://github.com/SpaceX-Vision) 开源 [CatCursor](https://github.com/SpaceX-Vision/CatCursor)。** 从追着光点小跑、伸爪拍打，到推毛线球和趴下睡觉，这些让小猫活起来的细节都来自原作。喜欢这只小猫的话，也欢迎去[原仓库点一颗 Star](https://github.com/SpaceX-Vision/CatCursor)。

CatCursor Lite 是基于原作独立维护的 Windows 轻量版。它沿用原作动画，用原生 C++ 重写托盘程序，通过 DirectComposition 合成透明画面。支持高刷新率屏幕，空闲时可以停止绘制。

## 开始使用

1. 下载并双击 **CatCursorLite.exe**。无需安装 .NET，运行环境为 Windows 10 2004 或更新版本的 x64 系统及 [Microsoft Edge WebView2 运行时](https://developer.microsoft.com/microsoft-edge/webview2/)。
2. 移动鼠标，默认的小黑猫会跟着红点跑。**光点中心就是实际点击位置**，不用等小猫追上来再点击。
3. 右键任务栏通知区域的猫咪图标，选择黑猫或橘猫、小中大三档尺寸、红色或蓝色光点。找不到图标时，展开隐藏图标，或再次打开程序调出菜单。

想先试试效果，可以下载上方 HTML 文件，用浏览器打开。试玩只在网页里生效。桌面版会临时替换常用的系统指针，选择「保留系统指针」可让小猫陪着原来的箭头和文本光标。

| 操作 | 效果 |
| --- | --- |
| 移动鼠标 | 小猫跟着跑，停下来后会坐下、趴下和入睡 |
| 单击左键、右键或中键 | 小猫用不同的爪子拍打 |
| 按住左键拖动 | 光点隐藏，小猫推毛线球。松手后毛线球滚动淡出 |
| 双击托盘猫咪图标 | 暂停或继续，暂停时立即恢复系统指针 |
| 右键托盘图标，选择「退出」 | 关闭程序并恢复系统指针 |

桌面上的点击和拖动仍由下方应用接收。仅想和小猫玩时，建议打开离线试玩页，以免拖动文件或点到其他窗口。

## 省电与内存

- **默认开启「静止 15 秒后省电」**。小猫入睡后先降低绘制频率，静止约 15 秒后停在睡姿。移动、点击或滚动鼠标即可唤醒。关闭这个选项可以保留持续的睡眠动画。
- **暂停 3 秒后释放动画组件**。恢复时需要重新加载，期间可照常使用系统指针。
- Windows 与 WebView2 自行选择显卡，程序不会强制启用独显。

在一台 2560 × 1440、165 Hz、150% 缩放的电脑上，轻量版静止采样期间整组进程的私有内存约为 **185 MiB**。固定轨迹测试的动画回调约为 **151 次/秒**。这些是单机测量值，实际显示帧率和资源占用会随负载变化。详见[测试方法与结果](docs/performance.md)。

## 常见问题

**为什么有两个同名进程？** 主进程负责交互，另一个进程在主程序异常终止时恢复系统指针。WebView2 还会创建单独的渲染和 GPU 进程。

**指针没有恢复怎么办？** 先从托盘退出。如果两个进程都已意外结束，在程序所在目录打开 PowerShell，运行以下命令重新加载当前指针方案。

```powershell
.\CatCursorLite.exe --restore
```

也可以按 Win + R，输入 `main.cpl`，在「指针」选项卡重新应用原方案。部分游戏、独占全屏应用或自绘指针的窗口可能仍显示自己的指针。

**设置和数据放在哪里？** 配置、WebView2 数据及加载组件保存在 `%LOCALAPPDATA%\CatCursorPlus`。程序在本机处理鼠标事件，不保存或上传鼠标轨迹。移除时先退出程序，再删除 EXE。清理应用数据目录前请确认不再需要其中的设置，旧版也使用该目录。

**如何核对下载文件？** 发布的 EXE 未进行代码签名。可运行 `Get-FileHash .\CatCursorLite.exe -Algorithm SHA256`，与同一版本发布页中的 `SHA256SUMS.txt` 对照。

## 从源码构建

在 Windows x64 上使用 PowerShell 7 和 Zig 0.14.1。从仓库根目录运行以下命令。

```powershell
.\Windows\build.ps1
.\Windows\preview.ps1
```

桌面程序输出到 `dist\CatCursorLite.exe`，离线试玩页输出到 `dist\离线试玩.html`。根目录的 `preview.html` 是构建模板。

首次构建会下载并校验 Microsoft.Web.WebView2 1.0.3719.77。已有 SDK 时，可用 `-Include` 传入其 `build\native\include` 的绝对路径。Zig 未加入 PATH 时，可用 `-Zig` 指定 zig.exe 的绝对路径。程序首次运行会将随附的 WebView2Loader.dll 写入应用数据目录，加载前逐字节核对内容。

## 来源与许可

沿用 [CatCursor 1.1.0 的动画资源和交互设计](https://github.com/SpaceX-Vision/CatCursor/tree/0596250094582a65ceca5d44b72557069d4f35a8)，感谢原作者和贡献者。此版本重写了 Windows 宿主和指针恢复进程，加入蓝色光点、保留系统指针、空闲省电及离线试玩功能。

项目采用 [MIT 许可](LICENSE)。随附的 Microsoft WebView2 加载组件适用其[许可条款](WebView2-LICENSE.txt)和[第三方声明](WebView2-NOTICE.txt)。
