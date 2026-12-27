# 性能测试与复现

测试使用 Windows x64、Intel UHD Graphics、2560 × 1440 分辨率、165 Hz 刷新率和 150% 显示缩放。系统有 32 个逻辑处理器。测试页面的 WebGL 报告 Intel Direct3D 11 渲染后端。

## v1.1.0 回归测试

新版中号黑猫在默认跟随屏幕模式下，固定轨迹测试测得每秒 149.7 次动画回调，间隔的第 95 百分位为 12.1 毫秒，最长为 12.9 毫秒。[原始记录](../test-results/v1.1-bench.log)仅反映这一次运行。

[桌面自测](../test-results/v1.1-test.log)覆盖八款猫咪、三种大小、点击和拖放、30 FPS 绘制上限、状态通知、节能休眠与唤醒，以及陪伴窗口的固定与取消固定。捕获排除接口在本机返回成功，实际效果仍需在所用录屏软件中确认。此轮未重测内存、CPU 或不同游戏的全屏兼容性。

## v1.0.0 本机采样

| 状态 | 进程数 | 采样时长 | 私有内存合计 | 平均 CPU |
| --- | ---: | ---: | ---: | ---: |
| 此项目早期的 .NET 高刷版 | 8 | 20 秒 | 467.3 MiB | 1.809% |
| C++ 轻量版，静止省电 | 8 | 20 秒 | 184.7 MiB | 0.017% |
| C++ 轻量版，暂停并释放动画组件 | 2 | 4 秒 | 4.6 MiB | 约 0% |

对照组是本项目早期的高刷构建。以上数据不代表上游项目的性能。暂停数据来自同一轻量版的调试构建。日常采样使用小号黑猫和红色光点，未严格控制每次采样前的输入和系统负载。活动期间的 CPU 和 GPU 占用可能更高。

内存列取采样结束时各进程的 PrivateMemorySize64 之和，包含主程序、指针保护和所属 WebView2 子进程，不含显存。CPU 列按进程 CPU 累计时间增量除以采样时长和逻辑处理器数量计算。数值不一定与任务管理器中的工作集相同。

## 动画与自测

| 构建 | 平均动画回调次数/秒 | 帧间隔第 95 百分位 | 最长帧间隔 |
| --- | ---: | ---: | ---: |
| 早期高刷版 | 146.0 | 12.1 ms | 12.6 ms |
| 轻量版 | 150.7 | 12.1 ms | 12.4 ms |

测试用中号黑猫沿同一条曲线移动，交替追逐和拖动毛线球。预热 1 秒后统计 6 秒的 requestAnimationFrame 回调间隔。此项没有测量显示器最终呈现的帧数或鼠标输入延迟。单次差异较小，不足以证明轻量版在所有机器上都更快。

退出日常使用的版本，在发布文件所在目录打开 PowerShell，分别运行下面的命令。自测时桌面会出现临时动画，程序不会切换系统指针。日志在 `%LOCALAPPDATA%\CatCursorPlus` 下。

```powershell
(Start-Process .\CatCursorLite.exe -ArgumentList '--self-test' -Wait -PassThru).ExitCode
Get-Content "$env:LOCALAPPDATA\CatCursorPlus\lite-test.log"

(Start-Process .\CatCursorLite.exe -ArgumentList '--benchmark' -Wait -PassThru).ExitCode
Get-Content "$env:LOCALAPPDATA\CatCursorPlus\lite-bench.log"
```

正常情况下退出码为 0，日志以 `ok` 开头。自测检查猫咪花色、大小、点击、拖放、睡眠与唤醒等行为，未覆盖异常终止时的指针恢复或跨显示器拖动。

## 资源采样

保持桌面版运行，等待小猫停止绘制，再从仓库根目录执行 `.\test-results\measure.ps1 -Seconds 20`。暂停后等待至少 3 秒再测一次。脚本会将采样结果显示在控制台。可通过 `-Name` 指定改名后的 EXE 文件名。

[采样记录与脚本](../test-results/) 中的 old-repeat、lite-final 和 lite-pause 对应第一张表，old-bench 和 lite-bench 对应第二张表。公开的 JSON 省略了本机时间戳。
