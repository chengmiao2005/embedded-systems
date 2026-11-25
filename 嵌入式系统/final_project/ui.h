/**
 * @file    ui.h
 * @brief   ST7735 界面与按键交互
 */
#ifndef UI_H
#define UI_H

#include "bsp_keys.h"

void UI_Init(void);
void UI_Task(KeyEvent evt);

#endif /* UI_H */
