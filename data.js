const recordings = [
  {
    "id": "dealer-demo",
    "en": "Automatic card dealer",
    "cn": "自动发牌机",
    "label": "Full demonstration",
    "zlabel": "完整演示",
    "length": "02:47",
    "audio": true,
    "desc": "Four dealing modes, two motor tests and a nine-cycle run on the prototype.",
    "zh": "四种发牌模式、上下电机点动测试，以及实机完成九次送牌动作的全过程。",
    "chapters": [
      {
        "time": 0,
        "en": "Automatic card dealer",
        "cn": "自动发牌机",
        "source": "Prototype",
        "caption": "The lower motor aims the hopper. The upper rollers feed the top card.",
        "zh": "下盘电机带动牌仓换位，上方双轮负责送出顶牌。"
      },
      {
        "time": 6,
        "en": "Testing the upper rollers",
        "cn": "上轮点动测试",
        "source": "Bench recording",
        "caption": "With the hopper empty, hold SW2 through reset. Release it, then tap SW1. Each tap runs the upper motor for 300 ms. Watch the black tread move.",
        "zh": "先取出纸牌。按住 SW2 复位，松开后短按 SW1。每按一次，上轮电机驱动 300 毫秒。回放中可以看到黑色轮胎转动。"
      },
      {
        "time": 14,
        "en": "Moving the lower turntable",
        "cn": "下盘双向点动",
        "source": "Bench recording",
        "caption": "Hold SW1 through reset. Release both buttons and wait for READY. Tap SW1 to jog right or SW2 to jog left. Reset to exit the test.",
        "zh": "按住 SW1 复位。松开两个按键，等到显示 READY。短按 SW1 向右点动，短按 SW2 向左点动。复位可退出测试。"
      },
      {
        "time": 22,
        "en": "Adjusting the return to centre",
        "cn": "回中微调操作",
        "source": "Bench recording",
        "caption": "Hold Confirm in the main menu to open the trim screen. The default is +2 ms. Up adds 2 ms and Down subtracts 2 ms. Only the move from the right end to centre uses this correction. This recording reaches +10 ms. Confirm applies the value. Back cancels.",
        "zh": "在主菜单长按确认键，进入回中微调。默认补偿为 +2 毫秒。上键增加 2 毫秒，下键减少 2 毫秒。只改变下盘从右端回到中位的驱动时间。实拍中调到了 +10 毫秒。按确认键应用，按返回键取消。"
      },
      {
        "time": 37,
        "en": "Calibrating the two hoppers",
        "cn": "新旧牌仓标定",
        "source": "Firmware replay",
        "caption": "In separate trials, the original hopper needed 100 + 16 = 116 ms. The rebuilt hopper needed 126 ms. A reset restores the +2 ms default.",
        "zh": "在单独的对中测试中，旧牌仓使用 100 加 16，共 116 毫秒。新牌仓用 100 加 26，共 126 毫秒。复位后会恢复为默认的 +2 毫秒。"
      },
      {
        "time": 46,
        "en": "Setting up a custom deal",
        "cn": "自定义人数与张数",
        "source": "Bench recording",
        "caption": "In Custom, use Up and Down to move between players, cards and Start. Press Confirm to edit the highlighted number. Back leaves the field. Changing the player count updates the total immediately. Five players with three cards each need 15 cards.",
        "zh": "自定义模式下，用上、下键选择人数、每人张数或开始发牌。短按确认键进入编辑。返回键可以退出当前字段。人数改变后，屏幕随即重新计算总张数。五个人每人三张，总计十五张。"
      },
      {
        "time": 60,
        "en": "How many cards fit in one deck?",
        "cn": "八人模式的张数上限",
        "source": "Firmware replay",
        "caption": "With eight players, six cards each use 48 of the 52 cards. Seven each would need 56 cards. The menu stops at six.",
        "zh": "八个人每人六张，共用四十八张，还剩四张。每人七张需要五十六张，超过一副牌的总数，菜单最多设到六张。"
      },
      {
        "time": 67,
        "en": "Moving before feeding",
        "cn": "上下电机协作",
        "source": "Bench recording",
        "caption": "Align the outlet by hand before power-up. The order is centre, left, right. During the sweep, the upper rollers stay off as the outlet passes centre. The turntable brakes for 180 ms and settles for 120 ms before feeding.",
        "zh": "上电前先手动对中。三人发牌顺序为中、左、右。从左到右的过程中，上轮停止送牌，经过中位时不停留。下盘制动 180 毫秒，再等 120 毫秒，之后上轮才送牌。"
      },
      {
        "time": 76,
        "en": "Pausing and resuming a deal",
        "cn": "暂停、继续与进度",
        "source": "Bench recording",
        "caption": "Watch the LCD in this empty-hopper run. The plan has nine feed cycles. The operator selects Start and taps Confirm to run the plan. The display counts completed cycles and subtracts them from nine. A tap on Confirm requests a pause. The controller finishes the current action. Four cycles are complete. The controller keeps the next step in memory. Tap Confirm again. The display returns to 4 of 9 and the run continues. The display reaches 9 and changes to DONE. No cards were loaded.",
        "zh": "这次空仓试验计划执行九次送牌，请注意看右边的小屏。选中“开始发牌”后，短按确认键启动。屏幕显示已经完成的送牌次数和剩余次数。短按确认键请求暂停。程序先完成当前动作，再进入暂停状态。暂停前已完成四次。程序保留当前步骤和计数。再次短按确认键。恢复时显示四次，随后继续执行。计数到九后显示完成。这次试验没有装牌。"
      },
      {
        "time": 102,
        "en": "Repeat, stop and realign",
        "cn": "重发、终止与对中",
        "source": "Firmware replay",
        "caption": "On the completion screen, Confirm starts another deal. Back opens the menu. Hold Back for about one second to stop a running or paused deal. Switch off motor power, centre the outlet by hand, then press Confirm.",
        "zh": "普通模式完成后，按确认键可重发，按返回键回到菜单。在运行或暂停时，长按返回键约一秒可终止本局。断开电机电源，把出牌口手动对准中线，再按确认键。"
      },
      {
        "time": 110,
        "en": "Three-card position check",
        "cn": "三张发牌测试",
        "source": "Firmware replay",
        "caption": "The position check schedules one feed at each of three headings. The order is centre, left, right. The turntable stays at the right end. After this test, align the outlet by hand before the next deal.",
        "zh": "三张测试在三个方向各执行一次送牌。顺序为中、左、右。完成后下盘停在右端。本项测试结束后，要手动对中才能开始下一局。"
      },
      {
        "time": 119,
        "en": "Dou Dizhu",
        "cn": "斗地主与三张底牌",
        "source": "Firmware replay",
        "caption": "Dou Dizhu gives three players one card each per round. Seventeen rounds account for the first 51 feed commands. For the reserve, the turntable moves once to the left 45° position. The rollers feed three times there. The 52 steps call for 54 feeds.",
        "zh": "斗地主每轮依次给三名玩家各发一张。十七轮共执行五十一次送牌指令。之后下盘转到左侧 45 度的底牌位置。在同一个位置连续送出三张底牌。总共五十二个步骤、五十四次送牌。"
      },
      {
        "time": 134,
        "en": "Texas Hold’em",
        "cn": "德州扑克",
        "source": "Firmware replay",
        "caption": "For six players, two rounds give twelve private cards. Each street starts with a burn at the right end. The board is on the left. Three cards form the flop. The turn and river add one card each. Twelve private cards, three burns and five board cards total 20 commands.",
        "zh": "六人德州扑克先发两轮手牌，合计十二张。每一轮公共牌之前先向右端烧一张牌，公共牌发在左端。翻牌连续送三张，转牌和河牌各送一张。十二张手牌、三张烧牌和五张公共牌，共二十次送牌。"
      },
      {
        "time": 150,
        "en": "V4.0 turntable speed control",
        "cn": "新版下盘 PWM 曲线",
        "source": "Host test",
        "caption": "A later firmware test compares two ways to slow the turntable in Hold’em. The largest duty change fell from 40 to 5 timer ticks. Position still needs a bench test.",
        "zh": "后续 V4.0 程序测试对比了德州模式下的两种下盘减速方式。最大相邻指令变化从四十降到五个计时器计数。实际定位精度仍需实测。"
      },
      {
        "time": 157,
        "en": "Testing with a loaded hopper",
        "cn": "装牌问题与改进",
        "source": "Bench photographs",
        "caption": "In loaded tests, one pulse sometimes released no card or several cards. Raising one end of the deck did not eliminate either error. Next, compare 55% and full drive for 300 ms and count cards at the outlet.",
        "zh": "装牌后，一次驱动有时漏送，有时连送多张。抬高牌堆一端后，两种问题依然存在。下一步计划固定驱动时间为 300 毫秒，对比 55% 占空比和满幅驱动，逐次清点出牌。"
      }
    ]
  },
  {
    "id": "feed-roller-jog",
    "en": "Upper feed rollers",
    "cn": "上轮点动",
    "label": "Upper feed rollers",
    "zlabel": "上轮点动",
    "length": "00:04",
    "desc": "One tap commands a 300 ms pulse. Watch the black rollers while the hopper stays still.",
    "zh": "短按一次，上轮电机驱动 300 毫秒。留意黑色搓牌轮转动时牌仓保持不动。",
    "audio": false,
    "chapters": [
      {
        "time": 0,
        "en": "First roller pulse",
        "cn": "第一次点动",
        "caption": "Hold SW2 through reset, release it and tap SW1. This test uses an empty hopper.",
        "zh": "按住 SW2 复位。松开后短按 SW1。本次测试未装牌。",
        "source": "Bench recording"
      },
      {
        "time": 2.1,
        "en": "Watch the second pulse",
        "cn": "第二次点动",
        "caption": "Both rollers share the upper motor. Compare their tread with the fixed side panels.",
        "zh": "上方两只黑轮由同一台电机驱动。对照静止的侧板观察轮胎花纹。",
        "source": "Bench recording"
      }
    ]
  },
  {
    "id": "turntable-jog",
    "en": "Lower turntable",
    "cn": "下盘点动",
    "label": "Lower turntable",
    "zlabel": "下盘点动",
    "length": "00:02",
    "desc": "Compare the outlet position at the start, the side and the return.",
    "zh": "依次观察起始朝向、转向侧面以及返回后的仓口位置。",
    "audio": false,
    "chapters": [
      {
        "time": 0,
        "en": "Starting position",
        "cn": "起始位置",
        "caption": "Hold SW1 through reset and release both keys. Wait for READY before jogging.",
        "zh": "按住 SW1 复位，松开两个按键，出现 READY 后再点动。",
        "source": "Bench recording"
      },
      {
        "time": 0.9,
        "en": "Side position",
        "cn": "转向侧面",
        "caption": "SW1 jogs right and SW2 jogs left when viewed from the front of the outlet.",
        "zh": "从出牌口正面看，SW1 点动向右，SW2 点动向左。",
        "source": "Bench recording"
      },
      {
        "time": 1.6,
        "en": "Return movement",
        "cn": "转回起始方向",
        "caption": "One pulse controls the lower motor. The upper rollers are a separate test.",
        "zh": "点动控制下盘电机。上方搓牌轮另有单独的测试。",
        "source": "Bench recording"
      }
    ]
  },
  {
    "id": "menu-and-buttons",
    "en": "Custom settings",
    "cn": "自定义设置",
    "label": "Custom settings",
    "zlabel": "自定义设置",
    "length": "00:14",
    "desc": "Follow the highlight as the operator changes the player count.",
    "zh": "跟随高亮行观察人数和计划总张数的变化。",
    "audio": false,
    "chapters": [
      {
        "time": 0,
        "en": "Navigate the menu",
        "cn": "选择设置行",
        "caption": "Up and Down move between the number of players, cards per player and Start.",
        "zh": "上、下键切换人数、每人张数和开始发牌。",
        "source": "Bench recording"
      },
      {
        "time": 6.5,
        "en": "Edit the player count",
        "cn": "调整人数",
        "caption": "Press Confirm to edit a value. The blue underline marks the field.",
        "zh": "按确认键进入编辑，蓝色下划线标记正在调整的数值。",
        "source": "Bench recording"
      },
      {
        "time": 9.8,
        "en": "Check the total",
        "cn": "查看总张数",
        "caption": "With three cards per person, four players need 12 cards and five need 15.",
        "zh": "每人三张时，四人共十二张，五人共十五张。",
        "source": "Bench recording"
      }
    ]
  },
  {
    "id": "pause-resume",
    "en": "Pause, resume and finish",
    "cn": "暂停、继续和完成",
    "label": "Pause, resume and finish",
    "zlabel": "暂停、继续和完成",
    "length": "00:25",
    "desc": "An empty-hopper test with three players and three cycles per player.",
    "zh": "实机空仓测试，设置为三人、每人三次。",
    "audio": false,
    "chapters": [
      {
        "time": 0,
        "en": "Set up nine cycles",
        "cn": "设置九次送牌",
        "caption": "The operator navigates to Start and confirms the 3 × 3 plan.",
        "zh": "选择“开始发牌”，确认三人各三张的计划。",
        "source": "Bench recording"
      },
      {
        "time": 7.55,
        "en": "Run the plan",
        "cn": "启动发牌",
        "caption": "The first cycle goes to the centre. The progress screen shows the completed and remaining counts.",
        "zh": "第一次送牌在中位。进度页显示已执行和剩余次数。",
        "source": "Bench recording"
      },
      {
        "time": 10.8,
        "en": "Request a pause",
        "cn": "请求暂停",
        "caption": "The LCD reaches 4 of 9 before PAUSED appears. Tap Confirm to request a pause at an action boundary.",
        "zh": "进入暂停前，小屏已显示四次。短按确认键提出请求，程序在当前动作结束后暂停。",
        "source": "Bench recording"
      },
      {
        "time": 12.4,
        "en": "Pause indicator",
        "cn": "暂停标识",
        "caption": "Two bars indicate that the controller has paused. It retains the current step and count.",
        "zh": "两条竖线表示已暂停。程序保留当前步骤和计数。",
        "source": "Bench recording"
      },
      {
        "time": 19.4,
        "en": "Resume at four",
        "cn": "从四次继续",
        "caption": "A second tap on Confirm resumes the same deal. Four cycles are complete and five remain.",
        "zh": "再次短按确认键继续本局。已经执行四次，还剩五次。",
        "source": "Bench recording"
      },
      {
        "time": 23.65,
        "en": "Finish all nine cycles",
        "cn": "执行完九次",
        "caption": "The counter reaches nine, the turntable parks and the screen changes to DONE.",
        "zh": "计数到九，下盘回中，屏幕显示完成。",
        "source": "Bench recording"
      }
    ]
  },
  {
    "id": "earlier-bench",
    "en": "Original bench video",
    "cn": "原版实拍合辑",
    "label": "Original bench video",
    "zlabel": "原版实拍合辑",
    "length": "01:02",
    "desc": "The earlier recording preserves the original trim and three-player demonstration.",
    "zh": "保留原版的回中微调与三人发牌演示。",
    "audio": true,
    "chapters": [
      {
        "time": 0,
        "en": "Hardware overview",
        "cn": "样机概览",
        "caption": "The rotating hopper carries the rollers. The control panel is connected to the LaunchPad.",
        "zh": "下盘带动牌仓，搓牌轮安装在上方。按键与显示屏接到开发板。",
        "source": "Original video"
      },
      {
        "time": 5.7,
        "en": "Return trim",
        "cn": "回中微调",
        "caption": "This clip shows the adjustment up to +10 ms. The final settings came from separate alignment trials.",
        "zh": "实拍调至 +10 毫秒。两代牌仓的最终数值来自另外的对中测试。",
        "source": "Original video"
      },
      {
        "time": 26,
        "en": "Custom deal",
        "cn": "自定义发牌",
        "caption": "Watch the hopper move between three positions. The longer pause-and-resume clip shows the complete run.",
        "zh": "观察牌仓在三个位置之间切换。完整的九次运行见“暂停、继续和完成”。",
        "source": "Original video"
      },
      {
        "time": 54,
        "en": "Pause display",
        "cn": "暂停显示",
        "caption": "A short press of Confirm requests a pause. Tap it again to continue.",
        "zh": "短按确认键请求暂停，再次短按继续。",
        "source": "Original video"
      }
    ]
  }
];
