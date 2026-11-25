/**
 * @file    st7735.c
 * @brief   ST7735 128x160 SPI TFT 底层驱动
 *
 * 只使用 SSI0 的 TX/CLK，CS/DC/RST/BL 全部用普通 GPIO，方便任意接线。
 * 所有坐标都是“屏幕坐标”，内部自动加 LCD_X_OFFSET / LCD_Y_OFFSET。
 */
#include "st7735.h"

#include "config.h"
#include "bsp_sys.h"

#include "inc/hw_memmap.h"
#include "driverlib/gpio.h"
#include "driverlib/ssi.h"
#include "driverlib/sysctl.h"

#define LCD_CS_LOW()    GPIOPinWrite(LCD_PORT_BASE, LCD_PIN_CS, 0)
#define LCD_CS_HIGH()   GPIOPinWrite(LCD_PORT_BASE, LCD_PIN_CS, LCD_PIN_CS)
#define LCD_DC_LOW()    GPIOPinWrite(LCD_PORT_BASE, LCD_PIN_DC, 0)
#define LCD_DC_HIGH()   GPIOPinWrite(LCD_PORT_BASE, LCD_PIN_DC, LCD_PIN_DC)
#define LCD_RST_LOW()   GPIOPinWrite(LCD_PORT_BASE, LCD_PIN_RST, 0)
#define LCD_RST_HIGH()  GPIOPinWrite(LCD_PORT_BASE, LCD_PIN_RST, LCD_PIN_RST)

static void lcd_write_byte(uint8_t b)
{
    uint32_t dummy;

    SSIDataPut(LCD_SPI_BASE, (uint32_t)b);
    while (SSIBusy(LCD_SPI_BASE))
    {
    }
    /* 清掉 SPI 主模式收到的 dummy 字节，防止 RX FIFO 溢出 */
    while (SSIDataGetNonBlocking(LCD_SPI_BASE, &dummy))
    {
    }
}

static void lcd_cmd_begin(uint8_t cmd)
{
    LCD_CS_LOW();
    LCD_DC_LOW();
    lcd_write_byte(cmd);
    LCD_DC_HIGH();          /* 后面跟参数 */
}

static void lcd_cmd_end(void)
{
    LCD_CS_HIGH();
}

static void lcd_cmd(uint8_t cmd)
{
    lcd_cmd_begin(cmd);
    lcd_cmd_end();
}

static void lcd_data(uint8_t data)
{
    lcd_write_byte(data);
}

static void lcd_init_sequence(void)
{
    lcd_cmd(0x01);              /* SWRESET */
    Delay_ms(150);

    lcd_cmd(0x11);              /* SLPOUT */
    Delay_ms(120);

    lcd_cmd_begin(0xB1);        /* FRMCTR1 */
    lcd_data(0x01); lcd_data(0x2C); lcd_data(0x2D);
    lcd_cmd_end();

    lcd_cmd_begin(0xB2);        /* FRMCTR2 */
    lcd_data(0x01); lcd_data(0x2C); lcd_data(0x2D);
    lcd_cmd_end();

    lcd_cmd_begin(0xB3);        /* FRMCTR3 */
    lcd_data(0x01); lcd_data(0x2C); lcd_data(0x2D);
    lcd_data(0x01); lcd_data(0x2C); lcd_data(0x2D);
    lcd_cmd_end();

    lcd_cmd_begin(0xB4);        /* INVCTR */
    lcd_data(0x07);
    lcd_cmd_end();

    lcd_cmd_begin(0xC0);        /* PWCTR1 */
    lcd_data(0xA2); lcd_data(0x02); lcd_data(0x84);
    lcd_cmd_end();

    lcd_cmd_begin(0xC1);        /* PWCTR2 */
    lcd_data(0xC5);
    lcd_cmd_end();

    lcd_cmd_begin(0xC2);        /* PWCTR3 */
    lcd_data(0x0A); lcd_data(0x00);
    lcd_cmd_end();

    lcd_cmd_begin(0xC3);        /* PWCTR4 */
    lcd_data(0x8A); lcd_data(0x2A);
    lcd_cmd_end();

    lcd_cmd_begin(0xC4);        /* PWCTR5 */
    lcd_data(0x8A); lcd_data(0xEE);
    lcd_cmd_end();

    lcd_cmd_begin(0xC5);        /* VMCTR1 */
    lcd_data(0x0E);
    lcd_cmd_end();

    lcd_cmd(0x20);              /* INVOFF */

    lcd_cmd_begin(0x36);        /* MADCTL */
    lcd_data(LCD_MADCTL);
    lcd_cmd_end();

    lcd_cmd_begin(0x3A);        /* COLMOD: 16-bit RGB565 */
    lcd_data(0x05);
    lcd_cmd_end();

    lcd_cmd_begin(0xE0);        /* GMCTRP1 */
    lcd_data(0x02); lcd_data(0x1C); lcd_data(0x07); lcd_data(0x12);
    lcd_data(0x37); lcd_data(0x32); lcd_data(0x29); lcd_data(0x2D);
    lcd_data(0x29); lcd_data(0x25); lcd_data(0x2B); lcd_data(0x39);
    lcd_data(0x00); lcd_data(0x01); lcd_data(0x03); lcd_data(0x10);
    lcd_cmd_end();

    lcd_cmd_begin(0xE1);        /* GMCTRN1 */
    lcd_data(0x03); lcd_data(0x1D); lcd_data(0x07); lcd_data(0x06);
    lcd_data(0x2E); lcd_data(0x2C); lcd_data(0x29); lcd_data(0x2D);
    lcd_data(0x2E); lcd_data(0x2E); lcd_data(0x37); lcd_data(0x3F);
    lcd_data(0x00); lcd_data(0x00); lcd_data(0x02); lcd_data(0x10);
    lcd_cmd_end();

    lcd_cmd(0x13);              /* NORON */
    lcd_cmd(0x29);              /* DISPON */
    Delay_ms(50);
}

void ST7735_Init(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_SSI0);
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_SSI0)) { }
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA)) { }

    /* CS/DC/RST/BL 先拉高，避免上电毛刺 */
    GPIOPinTypeGPIOOutput(LCD_PORT_BASE,
                          LCD_PIN_CS | LCD_PIN_DC | LCD_PIN_RST | LCD_PIN_BL);
    LCD_CS_HIGH();
    LCD_DC_HIGH();
    LCD_RST_HIGH();

#if LCD_BL_ENABLE
    GPIOPinWrite(LCD_PORT_BASE, LCD_PIN_BL,
                 LCD_BL_ACTIVE_HIGH ? 0 : LCD_PIN_BL);
#endif

    GPIOPinConfigure(GPIO_PA2_SSI0CLK);
    GPIOPinConfigure(GPIO_PA5_SSI0TX);
    GPIOPinTypeSSI(LCD_PORT_BASE, LCD_PIN_SCK | LCD_PIN_MOSI);

    SSIConfigSetExpClk(LCD_SPI_BASE, SysCtlClockGet(),
                       SSI_FRF_MOTO_MODE_0, SSI_MODE_MASTER,
                       LCD_SPI_HZ, 8);
    SSIEnable(LCD_SPI_BASE);

    /* 硬件复位 */
    LCD_RST_HIGH();
    Delay_ms(5);
    LCD_RST_LOW();
    Delay_ms(20);
    LCD_RST_HIGH();
    Delay_ms(120);

    lcd_init_sequence();

    /* 清屏，避免上电显示随机雪花 */
    ST7735_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, 0x0000);
}

void ST7735_Backlight(bool on)
{
#if LCD_BL_ENABLE
    uint8_t level;

    if (on)
    {
        level = (LCD_BL_ACTIVE_HIGH != 0) ? (uint8_t)LCD_PIN_BL : 0U;
    }
    else
    {
        level = (LCD_BL_ACTIVE_HIGH != 0) ? 0U : (uint8_t)LCD_PIN_BL;
    }
    GPIOPinWrite(LCD_PORT_BASE, LCD_PIN_BL, level);
#else
    (void)on;
#endif
}

void ST7735_SetWindow(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1)
{
    uint16_t xs = (uint16_t)(x0 + LCD_X_OFFSET);
    uint16_t xe = (uint16_t)(x1 + LCD_X_OFFSET);
    uint16_t ys = (uint16_t)(y0 + LCD_Y_OFFSET);
    uint16_t ye = (uint16_t)(y1 + LCD_Y_OFFSET);

    lcd_cmd_begin(0x2A);        /* CASET */
    lcd_data((uint8_t)(xs >> 8)); lcd_data((uint8_t)xs);
    lcd_data((uint8_t)(xe >> 8)); lcd_data((uint8_t)xe);
    lcd_cmd_end();

    lcd_cmd_begin(0x2B);        /* RASET */
    lcd_data((uint8_t)(ys >> 8)); lcd_data((uint8_t)ys);
    lcd_data((uint8_t)(ye >> 8)); lcd_data((uint8_t)ye);
    lcd_cmd_end();

    lcd_cmd_begin(0x2C);        /* RAMWR，保持 CS 低，准备流式写像素 */
}

void ST7735_PushColor(uint16_t color)
{
    SSIDataPut(LCD_SPI_BASE, (uint32_t)(color >> 8));
    while (SSIBusy(LCD_SPI_BASE)) { }
    SSIDataPut(LCD_SPI_BASE, (uint32_t)(color & 0xFFU));
    while (SSIBusy(LCD_SPI_BASE)) { }
}

void ST7735_EndWindow(void)
{
    LCD_CS_HIGH();
}

void ST7735_DrawPixel(uint16_t x, uint16_t y, uint16_t color)
{
    if ((x >= LCD_WIDTH) || (y >= LCD_HEIGHT))
    {
        return;
    }
    ST7735_SetWindow(x, y, x, y);
    ST7735_PushColor(color);
    ST7735_EndWindow();
}

void ST7735_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color)
{
    uint32_t count;
    uint16_t x1;
    uint16_t y1;

    if ((w == 0U) || (h == 0U))
    {
        return;
    }
    if ((x >= LCD_WIDTH) || (y >= LCD_HEIGHT))
    {
        return;
    }

    x1 = (uint16_t)(x + w - 1U);
    y1 = (uint16_t)(y + h - 1U);
    if (x1 >= LCD_WIDTH)  { x1 = LCD_WIDTH - 1U; }
    if (y1 >= LCD_HEIGHT) { y1 = LCD_HEIGHT - 1U; }

    ST7735_SetWindow(x, y, x1, y1);
    count = (uint32_t)(x1 - x + 1U) * (uint32_t)(y1 - y + 1U);
    while (count--)
    {
        ST7735_PushColor(color);
    }
    ST7735_EndWindow();
}
