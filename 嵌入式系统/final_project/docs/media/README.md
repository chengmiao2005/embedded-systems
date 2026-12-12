# Automatic card dealer demonstrations

For a quick introduction, watch the [62-second system overview](dealer-demo.mp4). It shows how to adjust the return trim and how the controller runs a three-player deal. The [current Word report](../report/progress-report.docx) explains the corresponding firmware and bench tests. Appendix G has the same recording guide.

## Four individual tests

The four short MP4s are silent and play at the recorded speed. Times below are approximate and start at the beginning of each clip.

| Recording | Where to look | What to check |
| --- | --- | --- |
| [Lower turntable](turntable-jog.mp4) · 2.4 s | Compare the outlet at 0, 1 and 2 s. | The hopper turns to the side and comes back near its starting heading. The video shows the lower drive moving the hopper. |
| [Upper feed rollers](feed-roller-jog.mp4) · 4.4 s | Watch the tread on the two black wheels while the hopper stays at the same heading. | This is the separate upper-motor test. A short Confirm press commands a 300 ms pulse in firmware. The hopper is empty. |
| [Menu and buttons](menu-and-buttons.mp4) · 13.5 s | Watch the player count at 11 s and 12 s. | Three cards per player stays selected. Increasing the player count from three to four and then five changes the total from 9 to 12 and 15. |
| [Pause, resume and finish](pause-resume.mp4) · 25.2 s | At 10 s the display shows 2 completed and 7 remaining. After the third cycle it shows PAUSED at about 12–19 s. | A second short Confirm press resumes the run. The display shows 4 at 20 s, 9 at 24 s and DONE at 25 s. This was an empty-hopper test. |

## Photographs

[Four external buttons](../photos/four-buttons.jpg) · [Custom setup with three players and three cards each](../photos/custom-settings.jpg) · [Progress display at two completed and seven remaining](../photos/run-progress.jpg)

## Interpreting the results

The controller counts completed motor cycles. The empty-hopper video establishes the pause and resume sequence. It cannot establish how many cards reached each player. In separate loaded trials the rollers sometimes missed a card or released multiple cards. Raising one end of the stack did not eliminate either error. Comparing slower feed-roller speeds with the current full-drive setting requires counting zero, one and multiple cards at the outlet for each pulse.
