# Build with TuyaOpen

[Agent Console 7″](../README.zh-CN.md) · [English](build-with-tuyaopen.md) · **简体中文** · [静态图集](console-gallery.pdf#page=12)

**从改色开始二次开发。** 在树莓派 Zero 2 W 的控制台项目里改一个颜色值，就能让模拟烤箱的温度滑块和「开始烹饪」按钮同时变色。界面布局、触控逻辑和其他主题都可以沿用。

| 原版 · 暖橙 | 修改后 · 薄荷绿 |
| --- | --- |
| ![暖橙主题下的温度滑块和开始烹饪按钮](tuyaopen/ember-before.zh.png) | ![改色后，同一界面的滑块和按钮变为薄荷绿](tuyaopen/ember-after.zh.png) |

这两张截图来自项目的 1024 × 600 LVGL 测试界面。仓库保留原版暖橙配色。

## 打开现有工程

[TuyaOpen IDE](https://tuyaopen.ai/tuyaopen-ide) 把 SDK 管理、开发板目录、示例库和 SDK 终端集成在 VS Code 或 Cursor 里。改完代码就能在电脑上编译，通过局域网部署到树莓派，并在编辑器里看运行日志。

1. 安装 Git 和 [TuyaOpen IDE 扩展](https://tuyaopen.ai/zh/docs/ide/install)。打开 TuyaOpen，等待 SDK 初始化完成，在 **Library** 查看状态。
2. 克隆[本仓库](https://github.com/adwuard/rpi-event-agentic-demo-7inch)。在 **Home → Open Project** 选择包含 [tuyaopen.project.ini](../tuyaopen.project.ini) 的仓库根目录。
3. 在 **Project Details** 确认目标为 **Linux / Raspberry Pi**。本机的 [RaspberryPi.config](../source/embedded/config/RaspberryPi.config) 已配置 1024 × 600 的 SDL2 触屏和 ALSA 音频。[官方 Linux 教程](https://tuyaopen.ai/zh/docs/ide/linux-board) 用 Pi 4B 或 5 示范部署流程，本项目使用 Zero 2 W。

[![TuyaOpen IDE 首页的 Open Project 和 Library 入口](tuyaopen/ide-home.png)](https://tuyaopen.ai/tuyaopen-ide)

## 改一个颜色值

打开 [ces_theme.c](../source/embedded/src/ces_ui/ces_theme.c#L26)，找到 `CES_THEME_EMBER`。只改这组颜色第二行的第一个值，它对应 [CES_COLOR_ACCENT](../source/embedded/src/ces_ui/ces_theme.h#L25)。

```diff
-        0xFF652C, 0xFF9962, 0x210A00, 0xFF994F, 0xE62F2A, 0xAD211E
+        0x46E2CB, 0xFF9962, 0x210A00, 0xFF994F, 0xE62F2A, 0xAD211E
```

[烤箱控件](../source/embedded/src/ces_ui/ces_oven_ui.c#L387)和暖橙主题里的其他强调控件共用这个颜色。想恢复原样，只要把暖橙主题这一处改回 `0xFF652C`。深海主题原有的薄荷绿保持不变。

**也可以把这段话交给编辑器里的 AI 编程助手。**

> 在 ces_theme.c 里，只把 CES_THEME_EMBER 的 CES_COLOR_ACCENT 改为 0x46E2CB。请展示代码差异，指出哪些控件会跟着变色。保持其他主题和麦克风颜色不变。

## 在树莓派上运行

1. **连接开发板。** 启动带桌面的 64 位 Raspberry Pi OS，登录桌面并启用 SSH。电脑和树莓派连入同一局域网。在 **Project Details → Board connection** 填写树莓派地址、用户名、SSH 端口和远程目录，保存后点击 **Test SSH**。
2. **编译。** 点击 **Build** 或 **Compile**，由电脑交叉编译出 Linux 可执行文件。首次打开仓库时，如果还没选过开发板配置，可使用下方的 SDK 终端命令。
3. **准备运行资源。** 首次运行前，确认树莓派当前用户的 `~/tuyaopen_models/` 下有 `mdtc_chunk_300ms.mnn` 和 `tokens.txt`。文件来自 SDK 的 `platform/LINUX/tuyaos_adapter/src/driver/tkl_audio/models/`。即使按键说话也需要这两个文件，复制方法见[项目部署脚本](../tools/pi_cross/deploy.sh#L29)。
4. **部署并运行。** 点击 **Deploy** 传送程序，再点 **Run** 通过 SSH 启动并查看输出。触屏应用需要访问已登录的桌面和 ALSA 音频设备。如果只有日志、屏幕没有画面，对照脚本检查桌面会话和[音频配置](../tools/pi_cross/ces_runtime.sh)。复用脚本前先核对自己的用户、路径和显示环境。
5. **看效果。** 选择「设置 → 主题 → 暖橙」，打开「AI 烤箱」，检查温度滑块和「开始烹饪」按钮是否变为薄荷绿。之后每次修改都重新编译、部署并运行。

[![官方树莓派工程示例中的 Deploy、Run 和 Test SSH 入口](tuyaopen/linux-board.png)](https://tuyaopen.ai/zh/docs/ide/linux-board)

*截图来自 [TuyaOpen IDE 官方介绍](https://images.tuyacn.com/fe-static/docs/img/6de343a5-959b-4c2d-bd02-5d482bc1c380.png)和[官方 Linux 开发板教程](https://tuyaopen.ai/zh/docs/ide/linux-board)。连接信息请填写自己设备的实际值。*

### 使用 SDK 终端

运行 **TuyaOpen: Open SDK Terminal**，从仓库根目录开始。首次配置时选择一次 RaspberryPi，之后在 `source/embedded` 下执行 `tos.py build` 即可。

```sh
cd source/embedded
tos.py config choice -c RaspberryPi
tos.py build
```

使用 Docker 交叉编译 ARM64 版本可参考 [tools/pi_cross/build.sh](../tools/pi_cross/build.sh)。桌面系统、控制台程序与云端语音服务需要分别准备。使用云端语音时，在 IDE 中完成自己产品的绑定和设备授权，凭据留在本地。

## 了解更多

[安装 IDE](https://tuyaopen.ai/zh/docs/ide/install) · [Linux 开发板部署](https://tuyaopen.ai/zh/docs/ide/linux-board) · [TuyaOpen SDK](https://github.com/tuya/TuyaOpen) · [本地界面测试](demo.zh-CN.md#烤箱回归测试)

下一步可以[改界面文案](../source/embedded/src/ces_ui/ces_i18n.c)、[给小鸭加动作](../source/embedded/src/ces_ui/ces_pet_motion.c)，或[查看 MCP 工具](../source/embedded/src/ces_ui/ces_mcp.c)。
