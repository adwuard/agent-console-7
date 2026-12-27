# Build with TuyaOpen

[Agent Console 7″](../README.md) · **English** · [简体中文](build-with-tuyaopen.zh-CN.md) · [Image gallery](console-gallery.pdf#page=12)

**Make a visible change on a Raspberry Pi Zero 2 W.** Change one colour in the Ember theme, then check the slider and button on the simulated oven. The existing project handles screen layout, touch input and the other themes.

| Original · Ember | Your first edit · Mint |
| --- | --- |
| ![Original orange temperature slider and Start cooking button](tuyaopen/ember-before.en.png) | ![The same LVGL controls after the mint edit](tuyaopen/ember-after.en.png) |

Both captures come from the project’s 1024 × 600 LVGL test screen. The repository keeps the original orange theme.

## Open the existing project

[TuyaOpen IDE](https://tuyaopen.ai/tuyaopen-ide) brings SDK setup, board selection, examples and an SDK terminal into VS Code or Cursor. You can edit code, build on your computer and view the Pi’s output without leaving the editor.

1. Install Git and the [TuyaOpen IDE extension](https://tuyaopen.ai/docs/ide/install). Open TuyaOpen, let the SDK initialise and check its status in **Library**.
2. Clone [this repository](https://github.com/adwuard/rpi-event-agentic-demo-7inch). In **Home → Open Project**, select the folder containing [tuyaopen.project.ini](../tuyaopen.project.ini).
3. In **Project Details**, check **Linux / Raspberry Pi**. This console uses [RaspberryPi.config](../source/embedded/config/RaspberryPi.config) for a 1024 × 600 SDL2 touchscreen and ALSA audio. The [official Linux walkthrough](https://tuyaopen.ai/docs/ide/linux-board) uses a Pi 4B or 5 for its example.

[![TuyaOpen IDE Home showing Open Project and Library](tuyaopen/ide-home.png)](https://tuyaopen.ai/tuyaopen-ide)

## Change one colour

Open [ces_theme.c](../source/embedded/src/ces_ui/ces_theme.c#L26). In the `CES_THEME_EMBER` row, replace only the first value on the second line. Its position corresponds to [CES_COLOR_ACCENT](../source/embedded/src/ces_ui/ces_theme.h#L25).

```diff
-        0xFF652C, 0xFF9962, 0x210A00, 0xFF994F, 0xE62F2A, 0xAD211E
+        0x46E2CB, 0xFF9962, 0x210A00, 0xFF994F, 0xE62F2A, 0xAD211E
```

The [oven controls](../source/embedded/src/ces_ui/ces_oven_ui.c#L387) share this colour with other Ember controls. To undo the exercise, restore `0xFF652C` in the Ember row. Leave the existing mint value in Ocean alone.

**Try it with a coding assistant** in your editor.

> In ces_theme.c, change only CES_THEME_EMBER’s CES_COLOR_ACCENT to 0x46E2CB. Show the diff and the controls that use it. Leave the other themes and microphone colours unchanged.

## Build and run on the Pi

1. **Connect.** Start Raspberry Pi OS (64-bit) with Desktop, log in to the desktop and enable SSH. From the same network, open **Project Details → Board connection**. Enter your Pi’s address, account, SSH port and remote folder. Save and use **Test SSH**.
2. **Build.** Choose **Build** or **Compile**. The computer cross-compiles a Linux executable. For a fresh checkout, if the board profile has not been selected, use the SDK terminal commands below.
3. **Prepare the console.** Before the first launch, make sure the Pi account has `mdtc_chunk_300ms.mnn` and `tokens.txt` in `~/tuyaopen_models/`. They come from the SDK’s `platform/LINUX/tuyaos_adapter/src/driver/tkl_audio/models/` folder. The [deployment script](../tools/pi_cross/deploy.sh#L29) shows how this project copies them, even for push-to-talk.
4. **Deploy → Run.** Deploy copies the executable. Run starts it over SSH and shows its output. For the touchscreen, the process needs access to the logged-in desktop and ALSA devices. If you only see logs, compare the display session and [audio setup](../tools/pi_cross/ces_runtime.sh) with the script. Check the account, paths and display settings before reusing the script on your Pi.
5. **Check your change.** Select **Settings → Theme → Ember** and open **AI Oven**. The temperature slider and **Start cooking** button should be mint. Rebuild and redeploy after each change.

[![Official Raspberry Pi project example showing Deploy, Run and Test SSH](tuyaopen/linux-board.png)](https://tuyaopen.ai/docs/ide/linux-board)

*Screenshots from [TuyaOpen IDE](https://images.tuyacn.com/fe-static/docs/img/6de343a5-959b-4c2d-bd02-5d482bc1c380.png) and the [Linux board tutorial](https://tuyaopen.ai/docs/ide/linux-board). Use your own connection details.*

### SDK terminal

Open **TuyaOpen: Open SDK Terminal** and start at the repository root. Select the profile once on an unconfigured checkout. On later builds, run only `tos.py build` from `source/embedded`.

```sh
cd source/embedded
tos.py config choice -c RaspberryPi
tos.py build
```

For an ARM64 Docker build, see [tools/pi_cross/build.sh](../tools/pi_cross/build.sh). The desktop OS, console program and cloud voice setup are separate. Configure your own product and device authorisation in the IDE for connected voice features. Keep credentials out of Git.

## Learn more

[Install the IDE](https://tuyaopen.ai/docs/ide/install) · [Linux board setup](https://tuyaopen.ai/docs/ide/linux-board) · [TuyaOpen SDK](https://github.com/tuya/TuyaOpen) · [Run the local UI tests](demo.md#regression-tests)

Try [changing the interface text](../source/embedded/src/ces_ui/ces_i18n.c), [adding a duck reaction](../source/embedded/src/ces_ui/ces_pet_motion.c) or [exploring the MCP tools](../source/embedded/src/ces_ui/ces_mcp.c).
