# Agent Console 7″

[English](README.md) · **简体中文**  |  [二次开发](docs/build-with-tuyaopen.zh-CN.md) · [静态图集 · PDF](docs/console-gallery.pdf) · [装配手册](hardware/guides/Agent-Console-7-Guide.zh.pdf) · [硬件文件](hardware/README.zh-CN.md) · [软件演示](docs/demo.zh-CN.md)

用 **TuyaOpen 和 Raspberry Pi Zero 2 W** 做一台 7 英寸桌面语音助手。问问小鸭明天会不会下雨，或让它在模拟烤箱上设置定时。回答时，小鸭的嘴型会跟着语音变化。

[![桌面上的 7 英寸小鸭语音助手，底座后方引出一根 USB-C 线](docs/screenshots/console.jpg)](hardware/images/console.png)

## 动手制作

从 [25 页图解手册](hardware/guides/Agent-Console-7-Guide.zh.pdf) 开始。物料清单、打印盘和装配插图使用相同的零件编号。

| 用途 | 简体中文 | English |
| --- | --- | --- |
| 打印、穿线与装配 | [装配手册 · PDF](hardware/guides/Agent-Console-7-Guide.zh.pdf) | [Guide · PDF](hardware/guides/Agent-Console-7-Guide.en.pdf) |
| 零件图片与采购数量 | [图文物料清单 · XLSX](hardware/bom/Agent-Console-7-BOM.zh.xlsx) | [BOM · XLSX](hardware/bom/Agent-Console-7-BOM.en.xlsx) |
| 选盘和 CAD 文件 | [硬件目录](hardware/README.zh-CN.md) | [Hardware index](hardware/README.md) |

1. **打印七件。** 用 Bambu Studio 打开 [0.20 mm 工程](hardware/print/P2S_Stop_020.3mf)，默认**只打第 3–7 盘**。第 1、2 盘是可选试件。需要封闭侧板时，用第 8 盘替换第 6 盘。
2. **准备树莓派。** 把官方带桌面的 Raspberry Pi OS（64 位）写入 32 GB microSD 卡。先插卡，按需装上 [H01 散热片套件](hardware/README.zh-CN.md#选装散热片)，再将主板装到微雪 Zero-DISP-7A 屏幕背面。见手册第 8–10 页。
3. **先穿线，再扣前框。** USB-C 供电线、4 针喇叭延长线和选装风扇的 2 针延长线穿过底座中央。最终只有 USB-C 从后方引出。见第 12–14 页。

![整机爆炸图与供电、喇叭和选装风扇的穿线示意](hardware/images/assembly.zh.png)

[带线整机 · STEP 压缩包](hardware/cad/AC07_Wired_Assembly.step.zip) · [分件 STEP](hardware/cad/) · [打印 STL](hardware/stl/) · [建模脚本](hardware/cad/source/)

## 松林白配色

象牙白前框用四枚卡扣固定屏幕，松绿色竖纹底座让屏幕保持 45° 倾角。底座里装一只 8 Ω、5 W 喇叭，拆下底盖就能取出喇叭和线卡。

![松林白配色的正面、侧面和后方出线视图](hardware/images/profile.zh.png)

## 和小鸭对话

按住红色麦克风说话，松开发送。摸头可以叫醒小鸭，还能给它换装，或在设置里切换成粒子光球。1024 × 600 的 LVGL 界面支持触控、流式字幕和多语言。

| 语音与天气 | 小鸭操作演示 |
| --- | --- |
| ![小鸭听到说话声，麦克风旁显示输入音量](docs/screenshots/voice.jpg) | ![小鸭在设置面板把音量调到 80%](docs/screenshots/volume.jpg) |
| 按住麦克风说话，松开发送。 | “把音量调到 80%。” |
| ![天气页显示逐小时气温和降水量](docs/screenshots/weather.jpg) | ![小鸭将模拟烤箱的温度调到 175°C](docs/screenshots/oven.jpg) |
| “今天下午会下雨吗？” | “把模拟烤箱调到 175 度。” |

[查看原尺寸截图](docs/screenshots/) · [天气界面与数据](docs/weather.md) · [触屏操作、MCP 工具与测试](docs/demo.zh-CN.md)

## Build with TuyaOpen

在 VS Code 或 Cursor 中用 **TuyaOpen IDE** 打开这个工程。扩展会管理 SDK，在电脑上编译，通过 SSH 连接树莓派。改界面、部署和查看日志都能在同一个编辑器内完成。

[![TuyaOpen IDE 首页，使用 Open Project 打开已有工程](docs/tuyaopen/ide-home.png)](docs/build-with-tuyaopen.zh-CN.md)

**从改色开始二次开发。** 在 [ces_theme.c](source/embedded/src/ces_ui/ces_theme.c#L26) 中改一个颜色值，重新编译、部署、运行。打开「AI 烤箱」，看看温度滑块和按钮是否变成薄荷绿。

| 原版 · 暖橙 | 修改后 · 薄荷绿 |
| --- | --- |
| ![暖橙色的温度滑块和开始烹饪按钮](docs/tuyaopen/ember-before.zh.png) | ![修改后的薄荷绿滑块和按钮](docs/tuyaopen/ember-after.zh.png) |

[树莓派二次开发教程](docs/build-with-tuyaopen.zh-CN.md) · [安装 IDE](https://tuyaopen.ai/zh/docs/ide/install) · [了解更多](https://tuyaopen.ai/tuyaopen-ide)

### 使用 SDK 终端构建

[选好树莓派配置](docs/build-with-tuyaopen.zh-CN.md#使用-sdk-终端)后，从仓库根目录运行以下命令。

```sh
cd source/embedded
tos.py build
```

使用 Docker 交叉编译 ARM64 版本时，在仓库根目录运行 `TUYAOPEN_SDK=/path/to/TuyaOpenSDK tools/pi_cross/build.sh`。可查看[编译脚本](tools/pi_cross/build.sh)和[固件源码](source/embedded/)。桌面系统镜像与控制台应用需分别安装。
