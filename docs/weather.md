# 天气与语音

[项目首页](../README.zh-CN.md) · [触屏与语音演示](demo.zh-CN.md) · **简体中文** · [English](weather.en.md) · [静态图集 · PDF](console-gallery.pdf)

| 屏保上的天气入口 | 杭州雨天的逐小时气温 |
| --- | --- |
| ![点屏保上的 Weather Agent 进入天气页](weather/Screensaver.png) | ![杭州正在下雨，当前气温 8 度](weather/rain.png) |

| 逐小时 | 未来 7 天 | 过去 7 天 |
| --- | --- | --- |
| ![深圳逐小时预报](weather/Hourly.png) | ![杭州雨天周预报](weather/Forecast.png) | ![拉斯维加斯历史气温](weather/History.png) |

这些是查询时的天气数据在本机 LVGL 中的渲染。温度以摄氏度显示，曲线上的数字对应各时间点，日趋势上方是高温，下方是低温。点右侧刷新图标可以重新查询，旁边显示当地时间的最近一次预报同步时间。开启「减少动效」后主图保持静止。

## 语音问答

设备识别到天气问题时会提前切页。云端 Agent 调用 `weather.get` 也能打开对应页面，获取同一份天气数据并通过现有语音通道回答。该工具不启动独立的语音播放器。

说「打开天气」可直接进入天气页。识别到天气请求后，设备会在 10 秒内忽略误发的 `ui.show_settings`，收到下一句语音时立即解除保护。若设置工具先于天气文本到达，设备会取消排队的齿轮点击或收起由 Agent 打开的设置面板。手动打开的面板和按键录制会保留。

| 可试问 | period | 返回内容 |
| --- | --- | --- |
| 现在几度，出门要带伞吗？ | `hourly`，默认 | 本小时和接下来 6 个小时的气温、天况 |
| 明天会下雨吗？ | `forecast` | 从当地明天起的 7 天高低温和代表性天况 |
| 昨天最低几度？ | `history` | 截至当地昨天的 7 天高低温、站号和距离 |

- 三种查询都包含城市、时间和当前小时的温度、湿度、风速、海平面气压及一小时预报降水量。当天剩余时段的高低温和降雨提示位于 `remaining_today`。
- Agent 应先确认返回的城市符合用户问题。按用户的语言简短播报，引用实际返回值。若 `stale` 为真，说明缓存时间 `last_sync`。若 `ok` 或 `series_available` 为假，说明仍在加载或数据缺失，避免推测。
- 编辑待办、设置、选城市或烤箱运行中保留当前操作。工具用 `page_opened` 表示是否成功打开页面，仍能返回天气。首次请求最多等 5 秒，后台请求会继续。
- 需使用能调用设备 MCP 工具并支持语音回复的 Agent。可在联调时核对工具名、城市、对应日期及播报数值。单看切页不能判断云端是否调用了工具。

## 定位与数据

联网时设备在后台预取，约每 15 分钟检查一次，并在整点附近刷新。预报请求遵循服务端过期时间及条件请求规则。也可点城市从 11 个预设中校正，手动选择在本次运行期间生效。重启后默认自动定位。无需配置 API Key。

- [GeoJS](https://www.geojs.io/docs/v1/endpoints/geo/) 依据请求的公网出口 IP 返回近似城市和时区。VPN、热点或展馆统一出口可能导致偏差。程序不会发送 Wi-Fi 名称、密码或设备标识。它向预报服务发送保留两位小数的坐标。天气工具的返回值不含 IP 和坐标。
- [MET Norway Locationforecast](https://api.met.no/doc/locationforecast/HowTO) 提供当前小时的模型预报和趋势。按当地日历分组并取预报时点的极值，日图标优先反映降水。温度取整，精度受模型时间间隔影响。数据遵循 [MET Norway 使用条款](https://api.met.no/doc/TermsOfService) 和 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。
- 历史数据来自 [Meteostat 及其数据提供方](https://meteostat.net/docs/data/timeseries/daily)，包括 NOAA、DWD 和 Environment Canada。附近气象站的日数据可能含模型补值。设备在 60 公里内选取可用站点，缺测保留空缺。站点目录仅保留编号及坐标并压缩。展示数据经日期筛选和取整，遵循 [Meteostat 许可说明](https://dev.meteostat.net/license) 和 [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/)。
- 城市和预报缓存位于运行用户的 `~/.cache/ces-agent/weather/`。未保存公网 IP。断网时会标明缓存。无法确定位置时可手动选城市。

## 构建和验证

Python 脚本、气象站目录和字体随 ARM64 程序打包。目标系统需有 `/usr/bin/python3` 3.9 或更高版本、系统时区库及 HTTPS 根证书。网络查询和历史数据处理在后台进行，屏保或其他页面显示时天气主图停止绘制。

从项目根目录运行 `python3 -B tests/weather/test_forecast.py` 可离线验证时间边界、历史过滤、定位和缓存。重新生成站点目录时，把 [Meteostat 轻量目录](https://bulk.meteostat.net/v2/stations/lite.json.gz) 保存为 `lite.json.gz`，运行 `python3 tools/pack_weather_stations.py lite.json.gz`。正常编译无需下载目录。
