# Build with TuyaOpen

[Agent Console 7″](../README.zh-CN.md) · [English](build-with-tuyaopen.md) · **简体中文** · [图集第 12 页](console-gallery.pdf#page=12)

用 **TuyaOpen IDE** 在 VS Code 或 Cursor 里开发树莓派应用。从打开工程到查看运行日志，都可以在同一个编辑器里完成。

## 01　打开控制台工程

[安装 IDE 扩展](https://tuyaopen.ai/zh/docs/ide/install)，在 **Library** 确认 SDK 已就绪。克隆[本仓库](https://github.com/adwuard/rpi-event-agentic-demo-7inch)，点击首页右侧的 **Open Project**，选择含有 [tuyaopen.project.ini](../tuyaopen.project.ini) 的仓库根目录。

[![TuyaOpen IDE 首页，左侧是 Library，右侧是 Open Project](tuyaopen/ide-home.png)](tuyaopen/ide-home.png)

## 02　连接树莓派

让电脑和树莓派接入同一局域网，在树莓派上启用 SSH。进入 **Project Details → Board connection**，填写自己的用户名和设备地址，确认 SSH 端口和远程目录。点击 **Save connection**，再点 **Test SSH**。

[![项目详情中的树莓派连接设置、Test SSH 和右上方的编译部署工具栏](tuyaopen/linux-board.png)](tuyaopen/linux-board.png)

*图为官方 Linux 工程示例。本项目使用 Raspberry Pi Zero 2 W，连接信息请以自己的设备为准。*

## 03　部署并查看运行日志

使用上图右上方的 **Firmware Operations** 工具栏。

| 按钮 | 操作结果 |
| --- | --- |
| **Compile** | 在电脑上为树莓派编译 Linux 应用。 |
| **Deploy** | 通过 SSH 将程序传到树莓派的远程目录。 |
| **Run** | 在树莓派上启动应用，在 IDE 终端查看输出。 |

<details>
<summary>首次运行这台 7 英寸控制台前的准备</summary>

- 使用带桌面的 64 位 Raspberry Pi OS，登录桌面。确认项目目标为 Linux / Raspberry Pi。[项目配置](../source/embedded/config/RaspberryPi.config)已选用 1024 × 600 触屏和 ALSA 音频。
- 将 SDK 中的唤醒模型和词表放在树莓派当前用户的模型目录。文件名和位置见[部署脚本](../tools/pi_cross/deploy.sh#L29)。触屏程序需要访问桌面会话和[音频设备](../tools/pi_cross/ces_runtime.sh)。
- 使用云端语音功能时，在 IDE 中完成产品绑定和设备授权。

</details>

## 了解更多

[TuyaOpen IDE](https://tuyaopen.ai/tuyaopen-ide) · [树莓派部署教程](https://tuyaopen.ai/zh/docs/ide/linux-board) · [控制台功能演示](demo.zh-CN.md)

*界面截图来自 [TuyaOpen IDE 官方介绍](https://images.tuyacn.com/fe-static/docs/img/6de343a5-959b-4c2d-bd02-5d482bc1c380.png)和[官方 Linux 开发板教程](https://tuyaopen.ai/zh/docs/ide/linux-board)。*
