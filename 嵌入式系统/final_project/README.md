# Automatic playing-card dealer

**[Watch the full demonstration · 2 min 47 s](https://chengmiao2005.github.io/embedded-systems/)** · [中文播放页](https://chengmiao2005.github.io/embedded-systems/?lang=zh) · [Chapter guide and original clips](docs/media/README.md)

A TI TM4C123GH6PM controls two DC motors. One turns the card magazine toward a player. The other drives the two rollers resting on the top card. Four buttons and an ST7735 display let the operator choose a game, pause a deal and watch its progress.

## V4.0 · Turntable PWM

The previous controller rounded the duty command to whole percentages. That left only 16 levels between 65% cruise and 50% at the end of the move. The new driver accepts timer counts and reads a half-cosine table once per millisecond. For a 45° command, both versions drive the motor for 548 ms. In the final 220 ms, the largest change between commands falls from **40 to 5 timer counts**.

[中文说明及复测方法](docs/turntable-pwm.md) · [1 ms samples](docs/turntable-pwm.csv) · [Run the comparison](../tests/run_tests.py) · [Original V3.9 source](https://github.com/chengmiao2005/embedded-systems/tree/archive/card-dealer-v3.9-before-pwm)

![Commanded duty before and after the turntable change](docs/turntable-pwm.svg)

Both configurations compiled for the board. Host tests simulate GPIO and PWM calls. The graph shows commanded duty only. The board recordings below predate V4.0, and stopping accuracy has yet to be measured with the new profile.

## Prototype and recordings

<a href="https://chengmiao2005.github.io/embedded-systems/"><img src="docs/prototype.jpg" alt="Play the demonstration of the rebuilt magazine, LaunchPad, buttons and TFT display" width="680"></a>

**Bench recordings and report** · [Word report, revised 12 December 2026](docs/report/progress-report.docx) · [Recordings and bench photographs](docs/media/README.md)

**Earlier final report** · [PDF](docs/report/final-report.pdf) · [LaTeX source](docs/report/final-report-latex.zip) · [Original bench video · 1 min 2 s](https://chengmiao2005.github.io/embedded-systems/?clip=earlier-bench)

Section 5.1 follows the motor command for a return to centre and the counter that keeps all three reserve cards at one station. Appendices C–F trace motor timing, player order, pause and resume, and the on-screen count. Line references in the report refer to the earlier firmware.

**Earlier progress report** · [PDF](docs/report/progress-report.pdf) · [LaTeX source](docs/report/latex-source.zip)

[Wiring and troubleshooting in Chinese](docs/接线与排查.md)

## What the prototype does

| Menu option | Dealing sequence |
| --- | --- |
| Dou Dizhu | Deal 17 rounds to three players, one card per player per round. Turn to the bottom-card position at +45° and run three feed cycles there. |
| Texas Hold’em | Deal two hole cards to each player. The turntable has separate burn-card and community-card positions for the flop, turn and river. |
| Custom | Set 2–8 players and the cards per player in the menu, within the 52-card deck limit and a cap of 10 per player. The default is 3 players × 3 cards. |
| Three-card test | Deal one card at each of the center, left and right positions. The magazine finishes on the right for inspection. |

**What the counter measures.** A card may fail to leave the deck, or two cards may move together. Inter-card friction remains a problem after raising one end of the stack. The current upper roller runs at full drive for 300 ms per feed. Testing a lower roller speed is planned. For a three-by-three deal, count the three piles as well as reading the display.

| Deck and side guides | Top-card contact | Lower turntable support |
| --- | --- | --- |
| ![Loaded deck in the rebuilt magazine](docs/photos/loaded.jpg) | ![Rubber rollers resting on the top playing card](docs/photos/wheel.jpg) | ![Motor and support beneath the card magazine](docs/photos/under.jpg) |

## Run a three-player deal

<img src="docs/photos/menu.jpg" alt="Photograph of the four game options on the working TFT" width="216">

1. Before powering up, aim the card outlet along the base centerline. The controller takes this position as zero. With the outlet facing you, left is +90° and right is −90°.
2. Set the compensation for the rebuilt magazine. From the main menu, hold **Confirm (SW1/PF4)** for about one second. Use **Up** to change the default **+2 ms** to **+26 ms** in twelve 2 ms steps. Short-press Confirm to apply. A reset restores +2 ms.
3. Select **自定义 (Custom)**, set three players and three cards per player, then choose **开始发牌 (Start)**. Each round runs center → left → right. The left-to-right sweep passes through the center without feeding there.
4. While the first few cards are being dealt, tap and release **Confirm**. The controller finishes the current action and pauses at a safe boundary. When the screen shows **已暂停**, tap the same button again to continue. Holding **Back (SW2/PF0)** for about one second terminates the deal. Follow the prompt to realign the magazine afterward.

## Motion timing and verification

In the custom, Dou Dizhu and three-card modes, the lower motor uses a timed pulse for each move. A center-to-left move uses **100 ms** and a left-to-right sweep uses **200 ms**. The motor brakes for **180 ms** after a move and the controller waits another **120 ms** before feeding. Texas Hold’em uses a separate PWM speed profile.

During repeated deals the outlet sometimes stopped to the right of its center mark. The return from the right side required another **16 ms** with the original magazine and **26 ms** after the rebuild. For the rebuilt magazine, this makes the right-to-center drive **126 ms**. Both values were calibrated against the physical centerline. The position estimate has no angle feedback.

The pause fix was tested on a computer using the firmware’s key, timing, dealing and display code. A 65 ms press during the first feed was missed by the earlier build. With the repair, the counter stopped after the first cycle and resumed from the same count on the next short press. A nine-cycle run displayed three completed and six remaining. Tests also covered a three-card bottom deal and long-press termination. In the [empty-hopper recording](https://chengmiao2005.github.io/embedded-systems/?clip=pause-resume&t=10), the screen reads **4 of 9** just before the pause and again when the operator taps Confirm to resume. It reaches nine at 24 s and then shows DONE. A loaded trial with pile counts is still needed to measure delivery reliability.

## Build V4.0 or load V3.9

**Build from source for V4.0.** Set `CAROUSEL_SMOOTH_DECEL` to `0` in `config.h` to compare the linear ramp. The downloadable binaries below are the unchanged **V3.9** fallback.

| File | Use |
| --- | --- |
| [card-dealer-v3.9.out](firmware/card-dealer-v3.9.out) | CCS executable for the TM4C123GH6PM. |
| [card-dealer-v3.9.bin](firmware/card-dealer-v3.9.bin) | Raw MCU flash image, starting at address `0x00000000`. |

With the board connected through its **DEBUG** USB port, open the supplied [target configuration](targetConfigs/Tiva%20TM4C123GH6PM.ccxml) in CCS 12. Launch the configuration and connect to the Cortex-M4. Under **Run → Load → Load Program**, select the downloaded `.out`, then click **Resume**. Both files contain the same flash payload. The raw image has SHA-256 `30405412f02e9e56eee37b2d1c3f490a04d5497731fd1f0467cf9a2ae5866497`.

To build the source, import the `final_project` folder as a CCS project and select **TI ARM Compiler 20.2.7.LTS**. The [PowerShell build script](tools/build.ps1) also accepts the local compiler directory through `-CompilerRoot` and produces `BuildCheck/CardDealer_CCS.out`. [TI library notices](THIRD_PARTY_NOTICES.txt)

| Firmware source | Responsibility |
| --- | --- |
| [config.h](config.h) and [motor.c](motor.c) | Pin assignments, timings, motor direction and braking. |
| [carousel.c](carousel.c) | Turntable moves and return-to-center compensation. |
| [dealer.c](dealer.c) | Deal plans, pause boundaries and completed-feed counts. |
| [bsp_keys.c](bsp_keys.c) and [bsp_sys.c](bsp_sys.c) | Button debouncing and sampling during blocking motor actions. |
| [ui.c](ui.c) and [st7735.c](st7735.c) | Game selection, paused and running screens, display output. |
