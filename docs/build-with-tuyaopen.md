# Build with TuyaOpen

[Agent Console 7″](../README.md) · **English** · [简体中文](build-with-tuyaopen.zh-CN.md) · [Gallery, page 12](console-gallery.pdf#page=12)

Use **TuyaOpen IDE** in VS Code or Cursor to manage the SDK, build the console application and see the Raspberry Pi’s output in the same editor.

## 01 · Open the console project

[Install the extension](https://tuyaopen.ai/docs/ide/install) and check that the SDK is ready in **Library**. Clone [this repository](https://github.com/adwuard/rpi-event-agentic-demo-7inch). On the right of the Home screen, choose **Open Project** and select the folder containing [tuyaopen.project.ini](../tuyaopen.project.ini).

[![TuyaOpen IDE Home, with Library on the left and Open Project on the right](tuyaopen/ide-home.png)](tuyaopen/ide-home.png)

## 02 · Connect the Pi

Connect the Pi and your computer to the same network and enable SSH on the Pi. Under **Project Details → Board connection**, enter your username and device address. Check the SSH port and remote directory. Choose **Save connection**, then **Test SSH**.

[![Raspberry Pi project details with the SSH settings, connection test and deployment toolbar](tuyaopen/linux-board.png)](tuyaopen/linux-board.png)

*The official Linux example shows sample connection details. Use the address and account for your own Raspberry Pi Zero 2 W.*

## 03 · Deploy and view logs

Use the **Firmware Operations** toolbar at the top right of the screenshot.

| Button | What happens |
| --- | --- |
| **Compile** | Your computer builds a Linux application for the Pi. |
| **Deploy** | The IDE transfers the executable to the remote directory over SSH. |
| **Run** | The application starts on the Pi and its output appears in the IDE terminal. |

<details>
<summary>Before the first launch on this 7-inch console</summary>

- Log in to Raspberry Pi OS (64-bit) with Desktop. Confirm the Linux / Raspberry Pi target. The [project profile](../source/embedded/config/RaspberryPi.config) configures the 1024 × 600 touchscreen and ALSA audio.
- Copy the SDK wake-word model and token file to the Pi user's model directory. The [deployment script](../tools/pi_cross/deploy.sh#L29) lists the files and paths. The touchscreen application needs access to the desktop session and [audio devices](../tools/pi_cross/ces_runtime.sh).
- For cloud voice features, bind your product and authorise the device in the IDE.

</details>

## Learn more

[TuyaOpen IDE](https://tuyaopen.ai/tuyaopen-ide) · [Linux board tutorial](https://tuyaopen.ai/docs/ide/linux-board) · [Console features](demo.md)

*Screenshots from the [TuyaOpen IDE overview](https://images.tuyacn.com/fe-static/docs/img/6de343a5-959b-4c2d-bd02-5d482bc1c380.png) and the [official Linux board tutorial](https://tuyaopen.ai/docs/ide/linux-board).*
