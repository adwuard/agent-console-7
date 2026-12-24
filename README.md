# CES_Agent_Demo

树莓派 1024 × 600 触屏语音 Agent 演示，支持多语言、主题切换、实时音量和流式字幕。

Embedded firmware scaffolded from `TuyaOpenSDK/tools/app_template/base` into `source/embedded/`. Build with `cd source/embedded && tos.py build`.

## 导航和语音

顶部菜单用竖向点线分隔，每一项的触控区为 128 × 60 像素。点右上角齿轮，在“设置 → 主题”中选择与屏保同色的暖橙、象牙白或深海，选择保存在本机。轻点设置面板的空白处或面板外的背景即可退出。

按住右下角的红色麦克风按钮说话。按下后按钮固定在右下角，音量条向左展开。新的音量柱从麦克风旁出现，随声音强弱变化并向左滚动。松开结束收音后，音量条收回。唤醒与自由对话模式仍使用点按唤醒。AI 在其他页面回复时会出现半透明字幕，点一下可收起。以下为 LVGL 本地渲染，使用模拟音量和文字输入。

![麦克风展开、音量柱向左滚动和收起](docs/oven/mic-energy.gif)

| 语音输入 | AI 回复 |
| --- | --- |
| ![按住麦克风](docs/oven/mic-listening.png) | ![回复字幕](docs/oven/reply.jpg) |

### 主助手形象

首次进入默认显示小鸭。点右上角齿轮，在「设置 → 主助手形象」选择「小鸭」或「光球」。光球保留原来的粒子和声波。两种形象共用原有语音问答、字幕和 Agent 操作指针。形象、衣服和等级保存在本机。

| 主助手 | 设置 |
| --- | --- |
| ![小鸭和透明字幕](docs/pet/duck.png) | ![主助手形象切换](docs/pet/setting.png) |

- 摸头会冒爱心，松手时小鸭跳起来。点左右空地让它走过去。约 11 秒没有互动或语音时，小鸭会打盹，摸头或开始语音对话可以唤醒它。
- 摸头和喂饼干可以收集爱心，每秒最多一颗。每五颗升一级，二级解锁连跳，最高十级。
- 点右边的头像换上卫衣、龙虾装或熊猫装。换装时小鸭露出黄色绒毛，伴随马赛克捂脸、偷看，再跳起来展示新衣。捂脸时再次选衣服，会直接换成最后选的那套。开启「减弱动效」可跳过换装过渡。
- 「准备就绪」等状态显示在 Wi-Fi 图标旁。主助手的字幕背景透明，文字在场景下方。其他页面的浮动回复保留半透明底色。

[观看 39 秒本地 LVGL 演示](docs/pet/companion.mp4) · [换装动图](docs/pet/dress.gif) · [角色原图与生成提示词](tools/pet/prompts.md)

#### 小鸭说话

![三套造型跟随同一段回复能量张嘴和收嘴](docs/pet/speech.gif)

[查看 50 帧/秒的嘴型演示](docs/pet/speech.mp4)。演示以 1024 × 600 录制，使用模拟触摸和能量输入，无音轨。

- `ces_speech.c` 从送往扬声器的 16 kHz 单声道回复里每 10 毫秒计算一次均方根能量，过滤孤立尖峰和底噪，按预计播放时间对齐。环形缓冲只保存时间和能量。停播或中断会清除待播的口型。
- 小鸭在主界面说话时每 20 毫秒采样一次，按能量选择 32 档开口幅度。轻声微张，重音张大，停顿时平滑闭嘴。嘴型独立于头和衣服，只有嘴型改变时只刷新嘴部。开启「减弱动效」会缩小开口幅度。
- 角色采用预渲染的 2.5D 素材，移动和跳跃时同步调整脚下阴影。编译直接使用 `source/embedded/src/ces_ui/pet_art/`。更换角色原图后，在装有 `sharp` 的开发机上运行 `node tools/pet/pack.mjs` 重新打包。单独生成嘴型只需运行 `node tools/pet/bill.mjs`。

#### 小鸭的情绪和场景彩蛋

![眨眼欢跳、抱臂跺脚、低头擦泪、捧腹大笑](docs/pet/moods.gif)

[观看 40 秒动作演示](docs/pet/reactions.mp4) · [三套衣服的表情、道具原图和生成提示词](tools/pet/reactions.md)

再点一次正在穿的衣服，可以轮流看吹泡泡、拿放大镜、捧星星等 12 个彩蛋。靠近打盹时间，小鸭会打哈欠。点它或开启新一轮问答可以打断表演。

| 回到主助手前浏览的页面 | 小鸭的动作 |
| --- | --- |
| 天气 | 遇到雨、雨夹雪、雪或雷暴会撑伞，其他情况玩风车 |
| AI 烤箱 | 搅拌面糊，端出饼干，偷吃一口 |
| AI 待办 | 思考、记笔记，举起画了勾的小本子 |

这些动作只用来回应场景，不会修改待办或控制烤箱。「减弱动效」会跳过返回页面时的表演，模型情绪以静止表情显示。

本地演示使用模拟的 SDK 情感回调和语音音量。设备端由 TuyaOpen SDK 把模型标签和情感技能事件转交 `ui_disp_emotion`。说话时保持音量驱动的嘴型，先显示相应的点缀，回答结束再播放最后一种情绪的动作。重复标签会合并，未知标签和待机时的中性通知不会触发额外动作。

`ces_pet_motion.c` 定义了 20 组情感动作和 8 组场景动作。三套衣服各 36 帧，另有 3 帧共用换装过渡。每帧单独压缩，按偏移表直接定位。运行时保留一个静止姿势，其余动作共用 4 个按最近使用顺序替换的槽位，解码缓存约 0.97 MiB。三套造型共用 384 KiB 的只读嘴型图集，切换嘴型无需解码整身图。

### Agent 操作指针

试说「把烤箱调到 100 度，加 5 分钟，然后开始」。小黄鸭会飞到烤箱标签，举起红色玩具锤敲开页面。它用锤头按住温度滑块，拖到 100 度，再依次敲下「+5 分钟」和「开始烹饪」。

![小鸭飞行、蓄力、敲击、拖动、回弹和眨眼](docs/oven/duck-poses.png)

从举锤到回弹约 1 秒。锤头落下时按钮变色，落点闪出一圈小火花。连续操作从上一步的落点继续，最后停留 3 秒，再缩小淡出。

[观看 12 秒本地 LVGL 演示](docs/oven/agent-cursor.mp4)（模拟指令输入，1024 × 600）

食谱、摄像头、待办、天气和设置沿用同一指针。MCP 调音量时，如果设置面板原本关闭，指针会打开面板、拖动音量滑块再关上。手动触屏会立即接管，已生效的命令不会撤销或重复执行。开启「减少动效」可跳过指针动画。

动效时长在 `ces_cursor.c` 中设置，表情和挥锤轨迹由 `ces_duck.c` 控制。编译直接使用 `cursor_art/` 里的像素数据。修改造型后，在装有 `sharp` 的开发机上运行 `node tools/pack_cursor.mjs` 重新生成素材。

## 天气

点顶部「天气」或屏保的 Weather Agent，查看逐小时气温、未来 7 天预报和过去 7 天的高低温。点城市切换自动定位和手动选择。问「明天会下雨吗」时，设备会打开预报页。云端 Agent 可调用 `weather.get` 获取页面使用的数据并播报。

[查看雨天动效](docs/weather/Weather.mp4) · [天气数据、定位和 MCP 说明](docs/weather.md)

### 用语音打开清单

| 试着说 | 页面动作 |
| --- | --- |
| 帮我看看食谱 | 进入烤箱的食谱图库，保留温度、定时和当前食谱 |
| 看有什么备忘录、看看待办、看一下 TODO | 打开同一个待办清单，不增删或勾选任务 |

这些查看请求可以跨页使用。打开设置、手动编辑或选择城市时，先保留当前界面。烤箱运行时，查看待办不会把烤箱控制页切走。

## AI 烤箱

点顶部 **AI Oven** 进入烤箱，点 **Agent**（中文界面的“主助手”）返回对话。主页识别到“切换到烤箱”时会打开控制页，识别到“打开食谱”会直接进入图库。烤箱使用本地模拟状态，保留当前产品和云端 DP。

| 食谱第一页 | 食谱第二页 |
| --- | --- |
| ![食谱第一页](docs/oven/gallery.jpg) | ![食谱第二页](docs/oven/gallery2.jpg) |
| ![摄像头预览](docs/oven/camera.jpg) | ![烤箱运行页](docs/oven/cooking.jpg) |

点图片浏览 16 个预设，左右滑动或点底部箭头翻页。选中后可以调温、设置时、分、秒，点“开始烹饪”才运行。运行中可直接加 30 秒、5 分钟或 15 分钟，调温不会重置倒计时。加时只影响当次运行，剩余时间上限为 12 小时。重新设置定时会替换剩余时间。清除定时或倒计时归零都会停止。重启只恢复设置。

| 设置时、分、秒 | 长时间倒计时 |
| --- | --- |
| ![设备端定时滚轮](docs/oven/timer-editor.png) | ![设备端运行状态](docs/oven/long-countdown.png) |

### 语音和 MCP 控制

| 可以这样说 | 对应的 `oven.control` 参数 |
| --- | --- |
| 烤箱温度设为 180 度，定时 25 分钟 | `{"action":"set","temperature":180,"minutes":25}` |
| 烤箱温度 180 度，定时两小时三十分五秒，然后开始 | `{"action":"start","temperature":180,"hours":2,"minutes":30,"seconds":5}` |
| 把温度调到 200 度 | `{"action":"set","temperature":200}` |
| 再加 5 分钟 | `{"action":"add","minutes":5}` |
| 烤箱还剩多久 | `{"action":"status"}` |
| 停止烤箱 | `{"action":"stop"}` |

`set` 只更新指定字段，运行中设置时长会替换本次倒计时。`start` 先校验并一起保存温度、时长，再启动。相同的启动请求不会重置运行进度。传整数，省略不变的字段。可传总分钟数、总秒数或分开的时分秒。组合时分、秒各小于 60。`stop` 保留设置，`clear` 停止并清空定时。返回 `ok`、`status`、`remaining_seconds` 和 `elapsed_seconds`。长任务在设备本地计时，工具立即返回。重启不会自动继续加热。

设备收到完整中文转写后，可直接识别包含“烤箱”的明确调温、定时、开始和停止口令。在烤箱页可省略“烤箱”。同一句转写随后收到的匹配设置会在 10 秒内复用。加时、启动指定食谱、修改待办仍交给 MCP。浏览时可说“看看菜谱”“我还有啥要做”“返回主助手”。天气页可追问“那明天呢”。

### 模拟摄像头和 Agent

触屏点“烤箱摄像头”可在本地轮流预览[披萨入炉](docs/oven/video/pizza.mp4)与[曲奇入炉](docs/oven/video/cookies.mp4)，支持重播。打开“减少动效”后直接显示末帧。演示不访问真实摄像头。

试说 **“帮我看烤箱里面有什么”**。应用收到识别文字后会打开模拟预览。支持图片的 Agent 调用 `device.camera_shot` 可获取同一段视频的末帧 JPEG。两个事件先后到达时，当前预览在 30 秒内复用，避免画面和回答错位。仅查看时保持现有温度、定时和运行状态。

需要开始模拟烹饪时，可以再说“帮我用对应的食谱开始烤”。Agent 根据图片通过 `oven.run_recipe` 选择 `pizza` 或 `cookies`。识别不清时应先确认。设备不会根据视频编号自行启动。

| MCP 工具 | 行为 |
| --- | --- |
| `device.camera_shot` | 无参数，返回 MCP 的 `image/jpeg` 图片内容。界面忙时返回 false |
| `oven.list_recipes` | 返回预设名称、摄氏温度、秒数和描述 |
| `ui.open_recipes` · `ui.close_recipes` · `ui.open_agent` · `ui.show_settings` | 打开食谱、返回控制页、返回主助手、打开设备设置 |
| `oven.run_recipe` | `recipe` 支持预设 ID、四种界面语言的菜名和常用别名，匹配不唯一时拒绝启动。仅在用户明确要求开始时调用 |
| `oven.set_temperature` | 参数 `temperature` 取 50 到 250 摄氏度 |
| `oven.set_timer` · `oven.add_time` | 以 `seconds` 设置定时或加时，设置为 0 会停止并清除定时 |
| `oven.set_minutes` | 兼容分钟参数 `minutes`，范围 1 到 720 |
| `oven.start` · `oven.stop` · `oven.get_state` | 启动、停止、查询。区分配置时长 `seconds` 和运行剩余时间 `remaining_seconds` |

预设沿用[参考项目](https://github.com/adwuard/tuya-agent-smart-oven-demo/tree/7d299edfdfafaa19f6a6041738526f34770e568f)的 7 个 ID 和参数，新增曲奇以及第二页的 8 个菜品。温度和时长是演示参数。图片与预览随程序打包。使用 `node tools/pack_recipes.mjs <两列四行的正方形图集.png> [页码]` 生成对应页面的 RGB565 文件。更换视频后运行 `node tools/pack_camera.mjs`，源片为 24 fps、3.25 秒，设备按 12 fps 解码。

### 烤箱回归测试

在项目根目录运行。第二组使用本地 SDK 的 LVGL 和实际字库，无需连接设备。它覆盖菜单边缘点击、主题切换及写入失败、麦克风能量采样、音量柱方向和回复字幕、摄像头意图和末帧复用、食谱翻页和定时操作。单独运行 `ctest --test-dir /tmp/ces-oven-ui -R agent_cursor --output-on-failure` 可检查连续操作、滑块同步、超时隐藏和手动接管。

修改界面字形时可运行 `tools/fonts/gen_fonts.sh --ui-only`。需要 HarfBuzz、Node.js、Python 3 和本机 TuyaOpenSDK（可指定 `SDK_ROOT`）。常用中日文字形使用 SDK 的 Noto Sans SC Medium，未包含的字形继续使用完整 CJK 字库。

```sh
sh tests/oven/run.sh
cmake -S tests/oven -B /tmp/ces-oven-ui -DSDK_ROOT="$PWD/../../TuyaOpenSDK"
cmake --build /tmp/ces-oven-ui -j 8
ctest --test-dir /tmp/ces-oven-ui --output-on-failure
```

## Layout

```
CES_Agent_Demo/
├── .tuyaopen/              # IDE + AI metadata (read by AI agents)
│   ├── project.json        # canonical project descriptor
│   ├── status.json         # lifecycle / build / flash state
│   └── architecture.json   # per-surface architecture
├── source/
│   ├── embedded/           # firmware (`tos.py build` runs here)
│   └── miniapp/            # mini-app / panel (Panel SDK scaffolds here)
├── .vscode/
│   └── settings.json       # CMake source + build directory
├── .agents/skills/         # AI agent skill catalogue
├── .gitignore
├── AGENTS.md               # AI agent instructions
├── CLAUDE.md               # references AGENTS.md
├── tuyaopen.project.ini    # legacy human-readable mirror
└── README.md
```

## Surfaces

- **Embedded firmware** — `source/embedded/`. Build & flash via `tos.py` once the TuyaOpen SDK is installed.
- **Mini app (panel)** — `source/miniapp/`. Scaffold the panel project there with the Tuya Panel App SDK; see `source/miniapp/README.md`.

## 涂鸦平台产品快照

TuyaOpen IDE 会将当前项目绑定的涂鸦平台产品数据缓存到：

```
.tuyaopen/platform/product-<pid>.json
```

此文件由 IDE「项目详情」页面自动写入和刷新，**请勿手动编辑**。

**当前绑定的产品**：查看 `tuyaopen.project.ini` → `[product]` → `pid`。

**功能点（DP）**：以快照中 `dpSchema.dps[]` 里未显式标记 `selected === false` 的条目为准；
显式未选中的条目属于平台备选项，不在当前产品上激活。

若快照文件缺失或 `fetchError` 字段非空，请在 IDE 项目详情页面触发一次刷新，
不要凭空编造产品或功能点数据。

### 给 AI 助手的说明

如需了解快照格式、字段解析规则及 DP 变更方式，请参阅项目根目录 `AGENTS.md`（英文）。
若已安装「Tuya IoT Platform」技能，可在
`.agents/skills/tuyaopen-cloud/ops/product.md` 与 `ops/manage-dp.md`
查阅详细字段说明（可选，不安装不影响日常开发）。
