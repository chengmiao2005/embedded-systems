# Embedded Systems on the TI TM4C123

Cheng Miao’s Embedded Systems coursework on the Tiva C LaunchPad includes an automatic playing-card dealer and four Code Composer Studio labs.

## Automatic card dealer

**[Watch the full demonstration · 2 min 47 s](https://chengmiao2005.github.io/embedded-systems/)** · [中文播放页](https://chengmiao2005.github.io/embedded-systems/?lang=zh) · [Chapter guide and original clips](嵌入式系统/final_project/docs/media/README.md)

A geared motor turns the card magazine toward a player. Once the magazine has stopped, a second motor drives the upper rollers to feed a card. The prototype can dispense cards, but a feed cycle may release the wrong number. The firmware counts completed motor cycles, so the physical count is checked at each receiving position.

**Firmware V4.0** · [PWM comparison and test data](嵌入式系统/final_project/docs/turntable-pwm.md) · [Host tests](嵌入式系统/tests/) · [V3.9 backup](https://github.com/chengmiao2005/embedded-systems/tree/archive/card-dealer-v3.9-before-pwm)

The Texas Hold’em turntable now ramps down using a half-cosine lookup table. In the last 220 ms of a simulated 45° move, the largest step between duty commands fell from 1 to 0.125 percentage points. The 548 ms drive time stayed the same. The revised profile still needs testing on the prototype.

<a href="https://chengmiao2005.github.io/embedded-systems/"><img src="嵌入式系统/final_project/docs/prototype.jpg" alt="Rebuilt card magazine and feed rollers connected to the TM4C123 LaunchPad, four buttons and TFT display" width="660"></a>

**Prototype report and recordings before V4.0** · [Word report, revised 12 December 2026](嵌入式系统/final_project/docs/report/progress-report.docx) · [Recordings and bench photographs](嵌入式系统/final_project/docs/media/README.md)

**Earlier final report** · [PDF](嵌入式系统/final_project/docs/report/final-report.pdf) · [LaTeX source](嵌入式系统/final_project/docs/report/final-report-latex.zip) · [Original bench video · 1 min 2 s](https://chengmiao2005.github.io/embedded-systems/?clip=earlier-bench)

**Earlier progress report** · [PDF](嵌入式系统/final_project/docs/report/progress-report.pdf) · [LaTeX source](嵌入式系统/final_project/docs/report/latex-source.zip)

[Project and controls](嵌入式系统/final_project/) · [V3.9 CCS firmware](嵌入式系统/final_project/firmware/card-dealer-v3.9.out) · [接线与调试](嵌入式系统/final_project/docs/接线与排查.md)

The menu supports Dou Dizhu, Texas Hold’em, custom deals and a three-card test. The confirm key can request a pause during a motor action. A second press resumes the same deal. In the empty-hopper recording the controller pauses after the third feed cycle and reaches nine after resuming. The loaded mechanism still misses cards or pulls several together in repeated loaded trials. No single-card success rate has been established.

## Course labs

| CCS project | What it does |
| --- | --- |
| [Lab 1 · LEDs and buttons](嵌入式系统/Lab1_LED_Button/) | Reads the switches and drives the board LEDs. |
| [Lab 2 · TFT display](嵌入式系统/Lab2_ST7735/) | Draws to an ST7735 display over SPI. |
| [Lab 3 · Clock](嵌入式系统/Lab3_Clock/) | Displays a clock on the TFT. |
| [Lab 4 · Wi-Fi clock](嵌入式系统/Lab4_Clock_WiFi/) | Uses an ESP-01S to request Beijing time (UTC+8) via NTP and reports status over UART. |

In Lab 4, press **SW1 (PF4)** to request a time update. Connect the UART0 terminal through the debug USB port at **115200 baud, 8 data bits, no parity and 1 stop bit**. Board-level testing covered time synchronization and serial output. The ESP can reconnect to a previously configured hotspot. New network credentials belong in the local setup. [Lab 4 wiring and operating notes](嵌入式系统/Lab4_Clock_WiFi/docs/)

## Build from source

1. From **Project → Import CCS Projects** in CCS 12, select the directory containing the project you want to build.
2. Select the course project itself. Its `driverlib` folder is already included as a dependency.
3. Select **TI ARM Compiler 20.2.7.LTS** and build the Debug configuration. On the EK-TM4C123GXL, use the USB port marked **DEBUG** to load the program.

The projects include the required TivaWare headers and CCS library. The Texas Instruments source and binary components retain their original copyright and license terms. [Third-party notices for the card dealer](嵌入式系统/final_project/THIRD_PARTY_NOTICES.txt)
