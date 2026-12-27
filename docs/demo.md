# Touch and voice demo

[Project home](../README.md) · **English** · [简体中文](demo.zh-CN.md) · [Image gallery · PDF](console-gallery.pdf) · [Build with TuyaOpen](build-with-tuyaopen.md)

The demo runs on a 1024 × 600 Raspberry Pi touchscreen. The LVGL interface supports several languages, themes, live audio levels and streaming captions. These screenshots show the LVGL interface with simulated input. To build the firmware with the TuyaOpen SDK, run `cd source/embedded && tos.py build` from the repository root.

## Navigation and voice

Each tab in the top bar has a 128 × 60 touch target. Open the gear menu and choose **Settings → Theme** to switch between warm orange, ivory and deep sea. The selection is stored locally. Tap an empty part of the panel or the background to close it.

Hold the red microphone in the bottom-right corner to talk. The microphone stays in place as new level bars appear alongside it and scroll left. Release to finish recording and collapse the bars. Wake and hands-free modes still support tap to wake. A reply on another page appears in a translucent caption. Tap it to dismiss.

| Voice input | Assistant reply |
| --- | --- |
| ![Holding the microphone](oven/mic-listening.png) | ![Floating reply caption](oven/reply.jpg) |

### Choose the assistant

The duck appears on first launch. Go to **Settings → Assistant** to switch between the duck and the particle orb. Both use the same voice conversation, captions and action pointer. The device remembers the assistant, outfit and level.

| Assistant | Settings |
| --- | --- |
| ![Duck with transparent captions](pet/duck.png) | ![Assistant selector](pet/setting.png) |

- Stroke the duck’s head for hearts and let go to see it jump. Tap empty space on either side to make it walk there. After about 11 seconds of quiet it dozes off. Touch its head or start speaking to wake it.
- Petting and feeding cookies earn at most one heart per second. Every five hearts advance one level. Level two unlocks a double jump. Level ten is the highest.
- Tap a portrait on the right to try a hoodie, lobster or panda suit. The duck covers its face, peeks and jumps to show the new outfit. If you change your mind during the transition, the latest selection wins. **Reduce Motion** skips the transition.
- Status text sits next to Wi-Fi. The main scene shows subtitles over a clear background, while other pages use a translucent panel.

[Character artwork and prompts](../tools/pet/prompts.md)

### Speech animation

![The duck speaking in a hoodie, a lobster suit and a panda suit](pet/speech.png)

All three outfits respond to the same simulated speech input.

- `ces_speech.c` computes RMS energy every 10 ms from the 16 kHz mono reply stream, rejects isolated peaks and background noise, and aligns samples with expected playback. The ring buffer stores time and energy only. Stopping or interrupting playback clears pending samples.
- Every 20 ms the home screen picks one of 32 beak openings, from a slight movement to a full opening on stressed syllables. The beak closes smoothly in pauses. Only the beak needs redrawing when the rest of the pose is unchanged. Reduce Motion limits its movement.
- Pre-rendered 2.5D sprites move with their shadows. The build reads `source/embedded/src/ces_ui/pet_art/` directly. After replacing the artwork, run `node tools/pet/pack.mjs` with `sharp` installed. Run `node tools/pet/bill.mjs` for just the beak atlas.

### Emotions and scene reactions

![The duck jumping, stamping, wiping away tears and laughing](pet/moods.png)

[Expressions, props and prompts](../tools/pet/reactions.md)

Tap the current outfit again to cycle through 12 surprises, including bubbles, a magnifying glass and a star. The duck yawns before falling asleep. A tap or a new conversation interrupts a performance.

| Previous page | When you return to the assistant |
| --- | --- |
| Weather | The duck opens an umbrella in rain, sleet, snow or a storm. Otherwise it plays with a pinwheel. |
| AI Oven | It mixes batter, serves cookies and sneaks a bite. |
| AI To-do | It thinks, takes notes and holds up a check mark. |

These visual reactions leave tasks and oven settings unchanged. Reduce Motion skips return animations and uses still expressions.

The local demo simulates SDK emotion callbacks and speech levels. On the device the TuyaOpen SDK forwards model tags and emotion events to `ui_disp_emotion`. During a reply, small accents appear while speech controls the beak. After the reply the last emotion plays. Repeats merge, unknown tags are ignored and neutral events during idle time trigger no additional motion.

`ces_pet_motion.c` defines 20 emotion sequences and eight scene reactions. Each of three outfits has 36 frames, plus three shared transition frames. An offset table indexes independently compressed frames. A resting pose and four least-recently-used slots take about 0.97 MiB of decoded cache. A shared 384 KiB read-only beak atlas allows mouth changes without decoding the full character.

### Watch the agent use the controls

Try “Set the oven to 100 degrees, add five minutes and start.” The duck flies to the oven tab, opens it with a red toy hammer, drags the slider to 100 °C and taps **+5 min** and **Start**.

![Duck pointer flying, winding up, tapping, dragging and bouncing back](oven/duck-poses.png)

Each swing and rebound takes about a second. A button changes colour on impact, with a ring of sparks at the target. The pointer continues from its last position, waits three seconds after the final action and fades away.

| Set the temperature to 100 °C | Add five minutes and start |
| --- | --- |
| ![Duck moving the oven slider to 100 degrees](oven/temperature.png) | ![The timer starts counting down from 20 minutes and reads 19:59](oven/countdown.png) |

Recipes, camera, tasks, weather and settings share this pointer. When adjusting volume through MCP, the pointer opens Settings if needed, drags the slider and restores the previous panel state. Manual touch takes over immediately. Completed commands stay applied and run only once. Reduce Motion skips pointer animation.

Timing lives in `ces_cursor.c`. Expressions and hammer motion live in `ces_duck.c`. The build uses pixels from `cursor_art/`. To repack new artwork, run `node tools/pack_cursor.mjs` with `sharp` installed.

## Weather and lists

Open **Weather** from the top bar or tap **Weather Agent** on the screensaver. Browse hourly temperatures, the next seven days or the previous seven days. Tap the city to change location mode. Asking about rain tomorrow opens the forecast. A cloud agent can request the same data through `weather.get` and speak the result.

[Weather sources, location and MCP](weather.en.md)

| Try asking | What happens |
| --- | --- |
| “Show me the recipes.” | The gallery opens with the current recipe, temperature and timer preserved. |
| “What’s on my to-do list?” | The task list opens without adding, deleting or checking off tasks. |

These requests work across pages. An open Settings panel, an edit in progress or the city picker takes priority. The oven controls stay visible during a run if you ask to view tasks.

## AI Oven

Tap **AI Oven** for the controls or **Agent** to return to the conversation. From the home screen you can ask for the oven or jump straight to the recipes. The simulation runs locally and leaves the bound cloud product and data points unchanged.

| Recipe gallery, page one | Recipe gallery, page two |
| --- | --- |
| ![First eight presets](oven/gallery.jpg) | ![Next eight presets](oven/gallery2.jpg) |

| Camera preview | Oven running |
| --- | --- |
| ![Camera preview](oven/camera.jpg) | ![Oven running](oven/cooking.jpg) |

Swipe or use the arrows to browse 16 presets. Select one, adjust the temperature and set hours, minutes and seconds. Tap **Start** to begin. During a run you can add 30 seconds, 5 minutes or 15 minutes. Changing temperature preserves the countdown. Extra time applies only to the current run, capped at 12 hours remaining. Setting a new duration replaces the time left. Clearing the timer or reaching zero stops the run. A restart restores only the settings.

| Timer editor | Long countdown |
| --- | --- |
| ![Time wheels](oven/timer-editor.png) | ![Time remaining](oven/long-countdown.png) |

### Voice and MCP

| Example request | `oven.control` arguments |
| --- | --- |
| Set the oven to 180 degrees for 25 minutes. | `{"action":"set","temperature":180,"minutes":25}` |
| Start at 180 degrees for two hours, 30 minutes and five seconds. | `{"action":"start","temperature":180,"hours":2,"minutes":30,"seconds":5}` |
| Set the temperature to 200 degrees. | `{"action":"set","temperature":200}` |
| Add five minutes. | `{"action":"add","minutes":5}` |
| How much time is left? | `{"action":"status"}` |
| Stop the oven. | `{"action":"stop"}` |

`set` changes only supplied fields. Setting a duration mid-run replaces the countdown. `start` validates and stores the temperature and duration together before starting. Repeating the same request preserves progress. Use integers and omit unchanged fields. Supply total minutes, total seconds or separate hours, minutes and seconds. In a combined duration, minutes and seconds are each below 60.

`stop` retains the settings. `clear` stops and clears the timer. The tool returns `ok`, `status`, `remaining_seconds` and `elapsed_seconds` immediately. Timing runs locally. Restarting the device leaves the simulation stopped.

After a complete Chinese transcript, the device can recognise explicit oven temperature, timer, start and stop commands containing “烤箱”. The word is optional on the oven page. Matching settings from the same transcript are reused for ten seconds. Adding time, running a named recipe and changing tasks use MCP. Navigation also understands requests to see recipes, list tasks or return to the assistant. On the weather page, try following up with “那明天呢？” (“What about tomorrow?”).

### Camera simulation

Tap the oven camera to alternate between pizza and cookies. Both clips support replay. Reduce Motion shows the final frame. The demo uses local video and requires no camera access.

Ask “What’s in the oven?” to open the preview. An agent with image support can call `device.camera_shot` for the last frame as a JPEG. When the transcript and tool call arrive separately, they share the same preview for 30 seconds so the answer matches the image. Viewing preserves the timer, temperature and run state.

To start the simulation, ask the agent to use the matching recipe. It can select `pizza` or `cookies` through `oven.run_recipe` after identifying the food. Ask for clarification if the image is ambiguous. The clip ID alone never starts a run.

| MCP tool | Behaviour |
| --- | --- |
| `device.camera_shot` | No arguments. Returns MCP `image/jpeg` content or false when the UI is busy. |
| `oven.list_recipes` | Returns names, temperatures in °C, durations in seconds and descriptions. |
| `ui.open_recipes` · `ui.close_recipes` · `ui.open_agent` · `ui.show_settings` | Opens recipes, returns to controls, opens the assistant or shows settings. |
| `oven.run_recipe` | Accepts an ID, a name in any of the four UI languages or a common alias as `recipe`. Ambiguous matches are rejected. Use only on explicit requests to start. |
| `oven.set_temperature` | Takes `temperature` from 50 to 250 °C. |
| `oven.set_timer` · `oven.add_time` | Sets or adds `seconds`. Setting the timer to zero stops the run and clears it. |
| `oven.set_minutes` | Accepts `minutes` from 1 to 720. |
| `oven.start` · `oven.stop` · `oven.get_state` | Starts, stops or queries the simulation. `seconds` is the configured duration. `remaining_seconds` is time left. |

Seven preset IDs and parameter sets come from the [reference project](https://github.com/adwuard/tuya-agent-smart-oven-demo/tree/7d299edfdfafaa19f6a6041738526f34770e568f). Cookies and eight second-page dishes complete the gallery. All settings are for demonstration. Artwork and previews ship with the application. Generate RGB565 pages with `node tools/pack_recipes.mjs <two-column-four-row-atlas.png> [page]`. Normal builds use the packed frames. To replace the previews, place two local MP4 files named `pizza` and `cookies` in `docs/oven/video/` and run `node tools/pack_camera.mjs`. Each source runs for 3.25 seconds at 24 fps. Playback decodes at 12 fps.

### Regression tests

Run these from the repository root. The UI suite uses local SDK LVGL and real fonts without a connected device. It covers edge taps, theme persistence and write failures, microphone sampling, bar direction, captions, camera requests and frame reuse, gallery paging and timer changes.

```sh
sh tests/oven/run.sh
cmake -S tests/oven -B /tmp/ces-oven-ui -DSDK_ROOT="$PWD/../../TuyaOpenSDK"
cmake --build /tmp/ces-oven-ui -j 8
ctest --test-dir /tmp/ces-oven-ui --output-on-failure
```

Use `ctest --test-dir /tmp/ces-oven-ui -R agent_cursor --output-on-failure` for chained actions, slider synchronisation, timeouts and manual takeover. For UI glyph changes, run `tools/fonts/gen_fonts.sh --ui-only` with HarfBuzz, Node.js, Python 3 and a local SDK. Set `SDK_ROOT` as needed. Common Chinese and Japanese glyphs use SDK Noto Sans SC Medium, with a full CJK fallback.

## Project layout

| Location | Purpose |
| --- | --- |
| [hardware/](../hardware/) | Assembly guides, BOM, prints and CAD |
| [source/embedded/](../source/embedded/) | Firmware scaffolded from `TuyaOpenSDK/tools/app_template/base`. Run SDK `tos.py` here. |
| [source/miniapp/](../source/miniapp/README.md) | Mobile panel and Tuya Panel App SDK notes |
| [tools/pi_cross/](../tools/pi_cross/) | ARM64 build scripts for Raspberry Pi |
| `.tuyaopen/` | Local IDE project description, lifecycle and architecture |
| `.vscode/settings.json` | CMake source and build directories |
| `.agents/skills/`, `AGENTS.md`, `CLAUDE.md` | Skills and project instructions |
| `tuyaopen.project.ini` | Project identity and product binding |
| `.gitignore` | Local exclusions |

## Tuya product snapshot

The IDE’s Project Details view refreshes `.tuyaopen/platform/product-<pid>.json`. Leave this file under IDE control. Find the bound product ID in `tuyaopen.project.ini` under `[product]` → `pid`. In `dpSchema.dps[]`, entries explicitly marked `selected === false` are available alternatives. All other entries are active.

If the snapshot is absent or `fetchError` is populated, refresh Project Details before relying on product data. See `AGENTS.md` for snapshot and data point conventions. If installed, the Tuya IoT Platform skill provides additional detail in `.agents/skills/tuyaopen-cloud/ops/product.md` and `ops/manage-dp.md`.
