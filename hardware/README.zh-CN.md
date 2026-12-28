# Agent Console 7″ · 硬件

[项目首页](../README.zh-CN.md) · [English](README.md) · **简体中文** · [静态图集 · PDF](../docs/console-gallery.pdf) · [树莓派二次开发](../docs/build-with-tuyaopen.zh-CN.md)

**HW 1.2** 使用微雪 Zero-DISP-7A 和 Raspberry Pi Zero 2 W。屏幕由四枚带限位的弹性卡扣固定。45° 竖纹底座内，两根压条通过硅胶垫固定一只喇叭。铝散热片和 5 V 风扇可分别选装，也可同时使用。

![松林白配色的正面、侧面及出线视图](images/profile.zh.png)

**HW 1.2 安装方向**　面对屏幕时，接口与挡板在右侧。将玻璃朝下、屏幕上沿朝远处放在软布上，此时 USB-C 在左下，树莓派在右侧。

![正视与背面接线方向](images/orientation.zh.png)

**从 HW 1.1 升级**　只需重打 P02 后盖。旧前框和屏幕在自身平面内旋转 180°，挡板随屏幕转到另一侧，底座保持原方向。新后盖的四个底座螺柱位于中窗两侧偏下，B04 窄垫在下，B05 宽垫在上。

[后盖单盘 · 0.20 mm](print/AC07_P2S_020_P02_Only.3mf) · [后盖单盘 · 0.24 mm](print/AC07_P2S_024_P02_Only.3mf)

## 选择文件

| 用途 | 文件 | 使用方法 |
| --- | --- | --- |
| 看图装配 | [中文 PDF](guides/Agent-Console-7-Guide.zh.pdf) · [English PDF](guides/Agent-Console-7-Guide.en.pdf) | 从第 2 页目录可跳到第 4 页的六款配色、第 5 页的打印分盘和第 23 页的拆机说明。 |
| 采购备料 | [中文 XLSX](bom/Agent-Console-7-BOM.zh.xlsx) · [English XLSX](bom/Agent-Console-7-BOM.en.xlsx) | 在 **E5** 选择 P04A 或 P04B，再设置台数、散热片、风扇和脚垫。喇叭已包含原配线。 |
| Bambu Studio 打印 | [P2S 0.20 mm](print/P2S_Stop_020.3mf) · [P2S 0.24 mm](print/P2S_Stop_024.3mf) | 选择一个工程，保留原有摆放方向。 |
| 其他切片软件 | [分件 STL](stl/) · [可选试件](print/samples/) | 按毫米导入，P06 需要两根。 |
| 查看或修改结构 | [带线整机 · ZIP](cad/AC07_Wired_Assembly.step.zip) · [分件 STEP](cad/) · [卡扣限位剖面](cad/Stop_Section.step) | 先解压整机文件，再导入 CAD。 |

## 选五盘，打七件

打开 **0.20 mm** 工程，先选第 **1、2、3、5** 盘，再选**一款侧挡板**。默认使用 P04A。P2S 使用 PETG、0.4 mm 喷嘴、4 道墙、15% 填充，预计用料 **336 g，耗时 14 小时 06 分**。更换打印机或耗材时请重新切片。

| 盘号 | 编号 | 零件 | 数量 | 配色 |
| --- | --- | --- | ---: | --- |
| 1 | P01 | [屏幕前框](stl/01_SnapFrame.stl) | 1 | 象牙白 |
| 2 | P02 | [带限位的后盖](stl/02_SnapRear_Stop.stl) | 1 | 象牙白 |
| 3 | P03 | [竖纹底座](stl/03_RibBase.stl) | 1 | 松绿 |
| 4 | P04A | [出线挡板](stl/04_CableGuide.stl) · [STEP](cad/04_CableGuide.step) | 选用时 1 件 | 炭黑 |
| 6 | P04B | [实心挡板](stl/04B_FlushPanel.stl) · [STEP](cad/04B_FlushPanel.step) | 选用时 1 件 | 炭黑 |
| 5 | P05 | [底盖及喇叭托架](stl/05_BottomLid.stl) | 1 | 松绿 |
| 5 | P06 | [喇叭压条](stl/06_SpeakerClamp.stl) | 2 | 松绿 |

- **P04A 出线挡板**可从屏幕右侧引出网线、USB 等外设线。先接好外设，再把线身放进开口槽。无需侧出线时，选 **P04B 实心挡板**，凸面朝外封住开口。
- 两款挡板的 **E05 USB-C 主供电线**都穿过后盖和底座中窗，从底座后槽引出。见手册第 13–15 页。

## 装配前准备

1. **系统卡 · 第 10 页。** 先备份 32 GB microSD 卡。在 [Raspberry Pi Imager](https://www.raspberrypi.com/software/) 中选择 Zero 2 W 和[官方带桌面的 Raspberry Pi OS（64 位）](https://www.raspberrypi.com/software/operating-systems/)。写入并校验后安全弹出。在断电状态下先插卡，再对接屏板。选用未焊 GPIO 排针的树莓派。
2. **供电 · 第 3 页。** 选用 **5 V / 3 A** 单口 USB-C 电源适配器（E04）和额定电流至少 3 A 的双头 USB-C 供电线（E05）。将 E05 接入[微雪屏板的电源口](https://www.waveshare.net/wiki/Zero-DISP-7A)，由屏板给树莓派供电。
3. **紧固件 · 第 6 页。** 统一选用 **M3 × 0.35 细牙全牙内六角圆柱头螺钉**，螺纹延伸至头下，螺杆不留光轴段。长度从头部下方量起。10 mm 共六颗，底座四颗、喇叭压条两颗。底盖用一颗 6 mm 螺钉。选装风扇另备四颗 16 mm 螺钉。
4. **硅胶垫 · 第 24 页。** 单独用 A4 纸按 100% 打印这一页。用直尺确认 100 mm 刻度后再裁切。按第 20 页贴好十片喇叭减震垫，避开两个振膜。

## 选装散热片

在图文物料表 **C4** 选择「安装」，每台计入 **H01 一套**。铜柱、螺丝、螺母、导热硅脂或导热垫均随套件提供，无需另购。**G5** 单独控制风扇。增减两项均无需改动打印件。

![散热片套件爆炸图、装好后的主板、导热垫位置和主板背面螺母](images/cooling.zh.png)

**先插 microSD 卡，再装散热片，最后对接屏板**。详见[手册第 11 页](guides/Agent-Console-7-Guide.zh.pdf#page=11)。铜柱位于元件面，螺母装在板底，散热片从上方锁紧。导热材料按随件说明使用。图中示意两片导热垫分别贴合处理器和金属屏蔽罩。若随附硅脂，仅用于紧密贴合的表面，不能用来填补悬空距离。

**对接前留意板底。** 按现有模型，树莓派板底到屏幕金属背板有 1.80 mm 空间。本图假设螺母和螺柱端部的最大突出量为 1.50 mm，剩余 0.30 mm。请以原配件装好后最突出的部位为准。若会顶到屏背，省略整套 H01，不要强压主板。

| 文件 | 用途 |
| --- | --- |
| [散热片 STEP](cad/H01_Zero_Heatsink.step) | 外形 63.60 × 28 × 3 mm，四孔 Ø2.70，孔距 58 × 23 mm |
| [H01 完整套件 STEP](cad/H01_Kit.step) | 采用 HW 1.2 整机坐标，与右侧接口版主板对齐 |
| [树莓派与散热片 · STEP 压缩包](cad/Zero2W_H01_Assembly.step.zip) | 单独查看主板、导热层和随附紧固件 |
| [带线整机 · STEP 压缩包](cad/AC07_Wired_Assembly.step.zip) | 同时展示散热片和风扇。隐藏 H01 各零件即可查看原布局。 |

散热片尺寸取自[所选套件](https://item.taobao.com/item.htm?id=1068210855067)的配图。[微雪 Zero-HEATSINK](https://www.waveshare.com/product/zero-heatsink.htm) 仅作同类安装参考。鳍片细节、铜柱高度、螺母轮廓和导热层厚度为示意值。尚未使用实物验证装配及温降。

## 穿线和合壳

![整机分解及三路线束穿过中窗的路径](images/assembly.zh.png)

先断电。扣合屏幕前框前，让线束穿过后盖和底座斜面中窗。详见第 7–9 页和第 14–21 页。

| 线束 | 屏幕侧，从背面看 | 底座侧 |
| --- | --- | --- |
| E05 · USB-C | 小插头从下向上穿至屏板电源口。 | 用两根扎带将线身固定在线卡上。只有这根线从底座后槽引出。 |
| [A03 · 4 针，间距 2.0 mm，150 mm](cad/A03_4P_P200_Extension.step) | 从背面看，直通延长线接下沿两座中靠左的宽座，四芯全部保留。 | 与 A01 [原配插头对接](cad/A03_4P_P200_Mated.step)。每台只装一只 8 Ω、5 W 喇叭，SKU 14539。 |
| [F02 · 2 针，XH2.54，150 mm](cad/F02_2P_XH254_Extension.step) | 选装。先核对实板 USB **Type-A** 的 VBUS、GND 和可用电流。只剪 F02 靠屏板一端的插头，按第 8–9 页断电焊接，逐点绝缘。 | [5 V 3010 风扇（F01）](cad/F02_2P_XH254_Mated.step)自带红黑双线和两针插头。保留原线，核对极性后接到 F02。沿内壁固定线束，避开扇叶。 |

[沉板 USB-A 焊接特写与 3D 模型 · ZIP](cad/AC07-USB-A-5V.zip) 含三份 STEP、双语离线预览和接线图。图中选用靠网口的母座，尾脚按四个板孔补建。详见[手册第 9 页](guides/Agent-Console-7-Guide.zh.pdf#page=9)。断开全部电源和外设，用无源转接板逐脚测通，确认 1 脚 VBUS 和 4 脚 GND 后再焊。2、3 脚和金属外壳均不接。焊脚被遮挡时跳过风扇。此口的剩余供电能力尚未实测。

A01 原配线只保留同一声道的正负两根。另一对退针或逐根绝缘，禁止并联声道或将喇叭负端接地。无法确认风扇供电能力或焊脚时，省略风扇，跳过第 8、9、17 页。

按压边框使四枚卡扣就位，避免按压玻璃。封底时先插入后侧卡舌，再用手动工具拧紧前部短螺丝，确保螺丝头收进沉孔内。

## 编辑 CAD

[整机线束](cad/AC07_Harness.step)采用装配坐标。接插件和主板几何用于查看空间，树莓派对接处的模型存在局部重叠。批量制作前请用实物确认。页面插图为设计效果，尚未通过实体试装和通电验证。

[建模源码](cad/source/)已用 Python 3.13 和 `cadquery-ocp-novtk==8.0.1.1.0` 运行。进入虚拟环境后，从仓库根目录执行以下命令。

```sh
cd hardware/cad/source
python -m pip install cadquery-ocp-novtk==8.0.1.1.0
python rebuild.py
python harness_s1.py
python route.py
python heatsink.py
```

脚本输出到 `Rebuilt/`，可生成 P01、P02、P03、P05、试件、H01 套件、接插件公母端、延长线和内部走线。两款 P04、P06 和完整装配请直接使用提供的 STEP 文件。在 `hardware/` 下运行 `shasum -a 256 -c SHA256SUMS` 可校验下载文件。

**模型参考** · [微雪屏幕](https://www.waveshare.com/wiki/Zero-DISP-7A) · [Hasanain Shuja 的 Raspberry Pi Zero 2 W 模型](https://grabcad.com/library/raspberry-pi-zero-2-w-1) · [主板模型来源](https://github.com/AeybelV/Raspberry-Pi-Zero-2-W-Enclosure) · [喇叭参考](https://grabcad.com/library/mini-speaker-5w-8ohm-100mmx45mm-1)
