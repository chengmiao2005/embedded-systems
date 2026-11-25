# 自动发牌机 · final_project

TM4C123 LaunchPad 控制两台直流减速电机：下方转盘将出牌口对准玩家，上方摩擦轮送牌。ST7735 彩屏和四个按键用于选择斗地主、德州扑克或自定义人数与每人张数。固件从 Keil 移植到 Code Composer Studio，工程结构与 Lab 4 一致。

![发牌机实物：左侧是屏幕、按键和开发板，右侧是上轮和转盘](docs/prototype.jpg)

**实物接线：** 上轮接驱动板 MOTOR-A（PE4 → INT1、PE5 → INT2）；下盘接 MOTOR-B（PB6 → INT3、PB7 → INT4）。[完整接线表与排查步骤](docs/接线与排查.md)

**验证范围：** 已完成 TI ARM 编译和实物上轮点动测试。当前按时间控制转位和搓牌，没有用传感器逐张确认出牌；界面上的已发张数是程序计数。

## 导入与测试

Windows 下已在英文短路径验证构建；如果旧版 TI 编译器在含中文或较长的检出路径中启动失败，可单独把本目录复制到例如 `C:\ccs-work\final_project` 后再导入。

1. 在 CCS 12 选择 File → Import… → Code Composer Studio → CCS Projects，选择当前 final_project 文件夹，勾选 final_project。保持 Copy projects into workspace 不勾选，点击 Finish。导入后在左侧展开 final_project 并打开 main.c。
2. 选 Debug 配置，执行 Project → Build Project。目标为 TM4C123GH6PM，编译器 TI ARM 20.2.7.LTS；启动文件、链接脚本和 CCS 版 TivaWare 库都在工程内。
3. 先断开电机电源再换线。用 LaunchPad 的调试 USB 连接，点击 Debug 下载，点 Resume 运行。首次测试取出纸牌，见接线说明。正常启动时不按键；没有原点开关时，先将转盘对准玩家 1。

| 要改什么 | 文件 |
|---|---|
| 引脚、单张搓牌时长、转盘速度、传感器开关 | config.h |
| 上轮独立点动、启动顺序 | main.c |
| 驱动正反转、停止、刹车 | motor.c |
| 发牌顺序与每张牌动作、转盘定位 | dealer.c、carousel.c |
| 按键、系统节拍 | bsp_keys.c、bsp_sys.c |
| 菜单、显示、字库 | ui.c、st7735.c、gfx.c、font_*.c |
| CCS 启动、内存分配、下载目标 | tm4c123gh6pm_startup_ccs.c、tm4c123gh6pm.cmd、targetConfigs/ |

`driverlib/`、`inc/` 是编译依赖。若 CCS 提示找不到 20.2.7.LTS，在 Preferences → Code Composer Studio → Build → Compilers 注册本机编译器目录。也可用 PowerShell：`& .\tools\build.ps1 -CompilerRoot 'C:\ti\ccs\tools\compiler\ti-cgt-arm_20.2.7.LTS'`（替换为实际路径），生成 `BuildCheck/CardDealer_CCS.out`。
