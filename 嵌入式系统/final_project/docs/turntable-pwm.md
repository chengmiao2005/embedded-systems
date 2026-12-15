# 转盘 PWM 减速对比 · V4.0

**45° 换位时，电机驱动时间仍是 548 ms。最后 220 ms 内，占空比指令的最大单步变化从 1 个百分点降到 0.125 个百分点。** 这些数据来自主机运行固件时记录的指令。角度、转速、电流和出牌成功率需要另外实测。

[逐毫秒数据](turntable-pwm.csv) · [转盘控制](../carousel.c) · [电机驱动](../motor.c) · [自动测试](../../tests/run_tests.py) · [V3.9 备份](https://github.com/chengmiao2005/embedded-systems/tree/archive/card-dealer-v3.9-before-pwm)

![45° 换位驱动时序与最后 220 ms 的两条 PWM 指令曲线](turntable-pwm.svg)

## 为什么改这一段

德州扑克模式的转盘由一台直流减速电机驱动。全幅起步后，控制器用 20 kHz PWM 巡航，临近目标时把占空比从 65% 减到 50%。原来的接口只接收整数百分比，减速区间虽然有 220 次更新，却只能下发 16 个不同的值。

这次保留原有的起步、驱动方向、制动时刻和送牌时序，单独调整减速段。斗地主、自定义和三张测试仍按时间点动，送牌轮仍用 GPIO 驱动。在这三种模式下试车，看不到本次减速改动。

## 同一次行程，两套指令

从标定中位发出 +45° 指令。主机每 1 ms 记录一次输出，全幅起步占前 100 ms，随后以 65% 巡航 228 ms，最后减速 220 ms。548 ms 只计驱动，不含制动和等待。

| 减速段指标 | 原线性指令 | 新半余弦指令 |
| --- | ---: | ---: |
| 不同占空比数 | 16 | 204 |
| 相邻两次指令的最大差值 | 40 个计数 | 5 个计数 |
| 折算为占空比 | 1.000 个百分点 | 0.125 个百分点 |
| 首末指令 | 65% → 50% | 65% → 50% |
| 减速段平均占空比 | 57.477% | 57.500% |

计时器每周期 4,000 个计数，时钟为 80 MHz。每个计数对应 0.025 个百分点。表中最大差值只比较第 328 至 547 ms 内的相邻采样，不含全幅起步切换到巡航时的 35 个百分点跳变。平均占空比接近只能说明两组指令的时间积分接近，不能推出机械位移相同。

## 程序实现

- [`Carousel_MoveTo`](../carousel.c) 按剩余驱动时间查一张 65 点 Q15 半余弦表，在相邻点之间做整数插值。整段 220 个样本对应的理想计数为 `2300 + 300 × cos(π × k / 219)`，其中 `k` 从 0 到 219。短行程会缩短减速段。
- [`Motor_RunTicks`](../motor.c) 用正负号选择方向，绝对值表示 PWM 脉宽。零指令撤掉驱动，全幅仍使用静态 GPIO。保留百分比接口，供原有调用使用。
- 指令更新周期为 1 ms，PWM 载波周期为 50 µs。这里在一次换位内改变直流电机的占空比，没有三相正弦参考、空间矢量调制或编码器反馈。

## 在电脑上复现

在仓库的 `嵌入式系统` 目录执行以下命令。需要 Python 3 和一个可用的 C99 编译器，测试文件放在 CCS 工程之外。

```sh
python tests/run_tests.py --cc gcc --csv comparison.csv
```

也可将 `gcc` 改为 `clang`、`zig` 或编译器的完整路径。脚本自动构建两种配置。使用 Zig 时脚本会补上 `cc` 参数。对照 [CSV](turntable-pwm.csv) 的最后 220 行，分别对两列计数求相邻差的绝对值，再除以 40，即可复核表中步长。

| 检查 | 覆盖范围 |
| --- | --- |
| [调速与停止](../../tests/turntable.c) | 每套配置正、反向各 1° 到 180° 的 360 次换位，另测越界、停止、回中补偿和毫秒计数回绕 |
| [按键与暂停](../../tests/harness.c) | 每套配置 11 个场景，包括短按、长按终止、去抖和暂停后继续 |
| [发牌顺序](../../tests/continuity.c) | 4 种模式的站位序列摘要、送牌次数和模拟时长均与 V3.9 基线一致 |
| 数值精度 | 逐点检查 2 至 220 个样本的半余弦减速段，与浮点参考的最大偏差小于 0.60 个计数 |

本次用 TI ARM Compiler 20.2.7.LTS 编译并链接了两种配置。主机测试用替身函数记录 TivaWare 调用并模拟时间，不能检测真实中断延迟、引脚波形或机械惯性。

## 上板复测与回退

先取出牌，按[接线与排查](接线与排查.md)核对接线和中位。在同一电源、相同装牌量和同一中位标记下，对两版分别重复德州扑克模式的相同换位。先核对下盘 PB6/PB7 上的信号，再记录停止角相对目标的偏差、是否卡滞及复位情况。可以使用[空白记录表](turntable-bench.csv)。不要用菜单计数代替实际落牌数。

- 只对比减速曲线时，在 [config.h](../config.h) 中把 `CAROUSEL_SMOOTH_DECEL` 设为 `0` 后重新构建。默认值为 `1`。
- 完整回退时使用 [V3.9 分支](https://github.com/chengmiao2005/embedded-systems/tree/archive/card-dealer-v3.9-before-pwm) 或原版 [CCS 固件](../firmware/card-dealer-v3.9.out)。现有实机录像摄于此次修改之前。

---

**English summary.** The Texas Hold’em turntable drive now uses a 65-point fixed-point table and timer-count resolution. In the last 220 ms of a simulated 45° command, the largest duty step fell from 40 to 5 timer counts. The other three modes keep their timed pulses. Both profiles build for the TM4C123. Bench validation of the revised profile is pending. Codex assisted with the firmware revision and regression tests.
