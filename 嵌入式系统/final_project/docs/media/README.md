# Automatic card dealer demonstrations

**[Play the complete demonstration · 2 min 47 s](https://chengmiao2005.github.io/embedded-systems/)** · [中文播放页](https://chengmiao2005.github.io/embedded-systems/?lang=zh) · [Download the MP4](https://chengmiao2005.github.io/embedded-systems/dealer-demo.mp4)

The player opens muted. Use the chapter list to jump to a test, or select 中文 to show Chinese subtitles. The first two motor tests include a slower replay. The short recordings below preserve the original timing.

## Jump to a chapter

| Start | Demonstration | What to watch |
| --- | --- | --- |
| [00:00](https://chengmiao2005.github.io/embedded-systems/?t=0) | Automatic card dealer | The lower motor turns the hopper. The upper motor drives the two rollers. |
| [00:06](https://chengmiao2005.github.io/embedded-systems/?t=6) | Testing the upper rollers | An SW1 tap runs the upper motor for 300 ms. The hopper stays still. |
| [00:14](https://chengmiao2005.github.io/embedded-systems/?t=14) | Moving the lower turntable | The entire hopper turns. Watch its heading change in the slow replay. |
| [00:22](https://chengmiao2005.github.io/embedded-systems/?t=22) | Adjusting the return to centre | Hold Confirm to open the trim menu. The recorded adjustment reaches +10 ms. |
| [00:37](https://chengmiao2005.github.io/embedded-systems/?t=37) | Calibrating the two hoppers | Separate alignment trials gave +16 ms on the original hopper and +26 ms on the rebuild. The replay shows the two settings. |
| [00:46](https://chengmiao2005.github.io/embedded-systems/?t=46) | Setting up a custom deal | The total changes as the operator edits the player count. |
| [01:00](https://chengmiao2005.github.io/embedded-systems/?t=60) | How many cards fit in one deck? | With eight players the menu allows six cards per person, using 48 of 52. |
| [01:07](https://chengmiao2005.github.io/embedded-systems/?t=67) | Moving before feeding | A left-to-right sweep uses 200 ms of drive, 180 ms of braking and 120 ms to settle before feeding. |
| [01:16](https://chengmiao2005.github.io/embedded-systems/?t=76) | Pausing and resuming a deal | The empty hopper runs nine cycles. The LCD shows 4 of 9 both before and after the pause. |
| [01:42](https://chengmiao2005.github.io/embedded-systems/?t=102) | Repeat, stop and realign | Confirm on DONE repeats a normal deal. A long Back press cancels a run and prompts manual alignment. |
| [01:50](https://chengmiao2005.github.io/embedded-systems/?t=110) | Three-card position check | The test finishes on the right after one cycle each at centre, left and right. |
| [01:59](https://chengmiao2005.github.io/embedded-systems/?t=119) | Dou Dizhu | The first 51 cycles cover 17 rounds. Step 52 keeps the hopper at +45° for three reserve cycles. |
| [02:14](https://chengmiao2005.github.io/embedded-systems/?t=134) | Texas Hold’em | Six players take 12 private cards. Three burns and five community cards bring the count to 20. |
| [02:30](https://chengmiao2005.github.io/embedded-systems/?t=150) | V4.0 turntable speed control | In the V4.0 host trace, the largest command change drops from 40 to 5 timer ticks. Physical accuracy is unmeasured. |
| [02:37](https://chengmiao2005.github.io/embedded-systems/?t=157) | Testing with a loaded hopper | The rollers sometimes missed a card or moved several at once. A lower feed speed is a proposed test. |

**How to read the evidence.** The bench clips show the V3.9 prototype. The firmware replays run the V3.9 dealing code and LCD drawing routines on a computer with simulated buttons and motor outputs. The counters track completed feed cycles. Checking how many cards actually reached each player requires counting the piles. The later [V4.0 command trace](../turntable-pwm.md) covers the lower motor in Texas Hold’em.

## Original recordings

| Play | Length | Detail |
| --- | --- | --- |
| [Upper feed rollers](https://chengmiao2005.github.io/embedded-systems/?clip=feed-roller-jog) | 4.4 s | Watch the black tread move while the hopper stays still. |
| [Lower turntable](https://chengmiao2005.github.io/embedded-systems/?clip=turntable-jog) | 2.4 s | Compare the outlet at 0, 1 and 2 seconds. |
| [Menu and buttons](https://chengmiao2005.github.io/embedded-systems/?clip=menu-and-buttons) | 13.5 s | At roughly 10 s and 11 s the total changes to 12 and then 15. |
| [Pause, resume and finish](https://chengmiao2005.github.io/embedded-systems/?clip=pause-resume) | 25.2 s | Look at 11.4 s, 12.6 s, 19.6 s and 24.0 s for 4 of 9, PAUSED, 4 of 9 and 9 of 9. |
| [Earlier bench video](https://chengmiao2005.github.io/embedded-systems/?clip=earlier-bench) | 1 min 2 s | The original return-trim and three-player recording referenced in the earlier report. |

[Word report](../report/progress-report.docx) · [Four external buttons](../photos/four-buttons.jpg) · [Custom setup](../photos/custom-settings.jpg) · [Progress screen](../photos/run-progress.jpg)
