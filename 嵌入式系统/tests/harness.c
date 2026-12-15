#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include "config.h"
#include "inc/hw_types.h"
#undef HWREG
static uint32_t reg_word;
#define HWREG(x) reg_word
#include "bsp_keys.c"
#include "carousel.c"
#include "dealer.c"
#include "ui.c"
#define Delay_ms board_busy_delay
#include "bsp_sys.c"
#undef Delay_ms

static uint32_t key_t0, key_t1;
static bool key_back;
static unsigned feed_starts, failed;
static bool feed_on;
static char big_value[32], remaining_value[64];
static bool saw_three_six;

void Delay_ms(uint32_t ms) { while(ms != 0) { --ms; SysTick_Handler(); } }
void SysCtlClockSet(uint32_t x) { }
uint32_t SysCtlClockGet(void) { return 80000000U; }
void SysTickPeriodSet(uint32_t x) { }
void SysTickEnable(void) { } void SysTickIntEnable(void) { }
bool IntMasterEnable(void) { return false; }
bool IntMasterDisable(void) { return false; }
void SysCtlPeripheralEnable(uint32_t x) { }
bool SysCtlPeripheralReady(uint32_t x) { return true; }
void GPIOPinTypeGPIOInput(uint32_t p, uint8_t q) { }
void GPIOPadConfigSet(uint32_t p,uint8_t q,uint32_t r,uint32_t s) { }
int32_t GPIOPinRead(uint32_t port, uint8_t pin) {
    if(port==KEY_OK_PORT && pin==(key_back ? KEY_BACK_PIN : KEY_OK_PIN) &&
        Millis()>=key_t0 && Millis()<key_t1) return 0;
    return pin;
}
void Motor_Stop(MotorId id) { if(id==MOTOR_FEED) feed_on=false; }
void Motor_Brake(MotorId id) { if(id==MOTOR_FEED) feed_on=false; }
void Motor_Run(MotorId id,int16_t speed) {
    if(id==MOTOR_FEED && speed>0 && !feed_on) {++feed_starts;feed_on=true;}
}
/* The new turntable path bypasses the percent API. This UI harness
 * observes feed starts only; turntable.c checks the exact PWM commands. */
void Motor_RunTicks(MotorId id, int32_t ticks)
{
    if (id != MOTOR_CAROUSEL || !ticks || ticks > (int32_t)MOTOR_PWM_PERIOD ||
        ticks < -(int32_t)MOTOR_PWM_PERIOD) { ++failed; }
}
const uint16_t COLOR_BG=0,COLOR_PANEL=1,COLOR_PANEL2=2,COLOR_LINE=3,COLOR_TEXT=4,COLOR_MUTED=5,COLOR_ACCENT=6,COLOR_GOLD=7,COLOR_GREEN=8,COLOR_RED=9,COLOR_WHITE=10,COLOR_DARK=11;
void GFX_Init(void){} void GFX_Clear(uint16_t c){}
void GFX_FillRect(uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint16_t c){}
void GFX_DrawRect(uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint16_t c){}
void GFX_HLine(uint16_t x,uint16_t y,uint16_t w,uint16_t c){}
void GFX_VLine(uint16_t x,uint16_t y,uint16_t w,uint16_t c){}
void GFX_DrawLine(int16_t a,int16_t b,int16_t c,int16_t d,uint16_t e){}
void GFX_FillCircle(int16_t a,int16_t b,int16_t c,uint16_t d){}
void GFX_DrawCircle(int16_t a,int16_t b,int16_t c,uint16_t d){}
void GFX_Text(uint16_t x,uint16_t y,const char *s,uint16_t a,uint16_t b){}
void GFX_TextCentered(uint16_t y,const char *s,uint16_t a,uint16_t b){
    if(y==114){
        snprintf(remaining_value, sizeof(remaining_value), "%s", s);
        if(strcmp(big_value,"3")==0 && strstr(s," 6 ")!=NULL) saw_three_six=true;
    }
}
uint16_t GFX_TextWidth(const char *s){return (uint16_t)strlen(s);}
uint16_t GFX_TextHeight(const char *s){return 16;}
void GFX_TextSmall(uint16_t x,uint16_t y,const char *s,uint16_t a,uint16_t b){}
void GFX_TextSmallCentered(uint16_t y,const char *s,uint16_t a,uint16_t b){}
uint16_t GFX_TextSmallWidth(const char *s){return (uint16_t)strlen(s);}
void GFX_BigNumber(uint16_t x,uint16_t y,const char *s,uint16_t a,uint16_t b){snprintf(big_value, sizeof(big_value), "%s", s);}
uint16_t GFX_BigNumberWidth(const char *s){return (uint16_t)strlen(s)*20;}

static void cycle(void) { Keys_Scan(); UI_Task(Keys_GetEvent()); Dealer_Task(); SysTick_Handler(); }
static void schedule(unsigned offset, unsigned width,bool back) {
    key_back=back; key_t0=Millis()+offset; key_t1=key_t0+width;
}
static void expect(bool ok,const char *what) {
    if(!ok){printf("FAIL %s at t=%u screen=%u phase=%u dealt=%u launches=%u\n",what,(unsigned)Millis(),(unsigned)s_screen,(unsigned)s_st.phase,(unsigned)s_st.dealt_cards,feed_starts);failed++;}
}
static bool await_screen(UiScreen wanted,unsigned limit) {
    uint32_t begin=Millis();
    while(s_screen!=wanted && Millis()-begin<limit)cycle();
    return s_screen==wanted;
}
static bool await_phase(DealerPhase wanted,unsigned dealt) {
    uint32_t begin=Millis();
    while((s_st.phase!=wanted || s_st.dealt_cards!=dealt) && Millis()-begin<150000U)cycle();
    return s_st.phase==wanted && s_st.dealt_cards==dealt;
}
static void begin_game(DealMode mode) {
    key_t0=key_t1=0; key_back=false;feed_starts=0;feed_on=false;saw_three_six=false;
    big_value[0]=remaining_value[0]=0;Keys_Init();Carousel_Init();Dealer_Init();UI_Init();
    enter_config(mode);s_row=value_rows(mode);UI_Task(KEY_EVT_OK);
    expect(s_screen==SCR_RUN,"custom game launched via setting-page OK");
}
static void run_case(DealerPhase when,unsigned dealt,unsigned offset,unsigned expected,DealMode mode){
    unsigned starts, total, prev_fail=failed;
    begin_game(mode);total=s_st.total_cards;
    expect(await_phase(when,dealt),"reach injection phase");
    schedule(offset,65U,false);
    if(!await_screen(SCR_PAUSED,2500U)){expect(false,"65 ms tap fully inside blocked action enters pause");return;}
    expect(s_st.dealt_cards==expected,"pause count matches safe boundary");
    starts=feed_starts;expect(!feed_on,"feed stopped in pause");
    {uint32_t until=Millis()+1250U;while(Millis()<until)cycle();}
    expect(feed_starts==starts && s_st.dealt_cards==expected && s_screen==SCR_PAUSED,"pause stable for over one second");
    schedule(5U,65U,false);expect(await_screen(SCR_RUN,500U),"second physical OK resumes");
    expect(await_screen(SCR_DONE,150000U),"completion");
    expect(s_st.dealt_cards==total && feed_starts==total,"resume without extra/missing feed");
    if(mode==DEAL_MODE_CUSTOM)expect(saw_three_six,"real UI rendered completed 3 and remaining 6");
    if(failed==prev_fail)printf("PASS phase=%u prior=%u paused=%u pulses=%u\n",(unsigned)when,dealt,expected,starts);
}
static void run_stop(bool from_paused){
    unsigned before;
    begin_game(DEAL_MODE_CUSTOM);
    expect(await_phase(DEAL_FEED,0),"reach first feed");
    if(from_paused){
        schedule(50,65,false);
        expect(await_screen(SCR_PAUSED,2500),"paused before BACK test");
    }
    schedule(10,1400,true);
    expect(await_screen(SCR_ALIGN,2500),"long BACK ends round and requests center confirmation");
    before=feed_starts;
    { uint32_t until=Millis()+1800;while(Millis()<until)cycle(); }
    expect(s_st.phase==DEAL_IDLE && before==feed_starts,"long BACK leaves motors idle");
    if(!failed)printf("PASS BACK from %s\n",from_paused?"paused":"running");
}
static void run_noise(void){
    begin_game(DEAL_MODE_CUSTOM);
    expect(await_phase(DEAL_FEED,0),"first feed starts");
    schedule(50,8,false);
    expect(await_screen(SCR_DONE,150000),"8 ms bounce ignored");
    expect(feed_starts==9 && s_st.dealt_cards==9 && saw_three_six,"normal run counted nine and displayed 3 / 6");
    if(!failed)puts("PASS debouncing and UI 3 / 6");
}
static void run_last_move(unsigned width){
    begin_game(DEAL_MODE_CUSTOM);
    expect(await_phase(DEAL_PARK,9),"nine movements completed before parking");
    schedule(5,width,false);
    expect(await_screen(SCR_DONE,2500),"final movement completes");
    {uint32_t until=Millis()+width+200;while(Millis()<until)cycle();}
    expect(s_screen==SCR_DONE && feed_starts==9,"late or held OK did not launch a new round");
    schedule(5,65,false);
    expect(await_screen(SCR_RUN,500),"fresh OK can start the next round");
    if(!failed)printf("PASS final park OK width %u ms\n",width);
}
int main(int argc,char **argv){
    int scenario=argc>1?atoi(argv[1]):0;
    if(scenario < 0 || scenario > 10) return 2;
    if(scenario==0)run_case(DEAL_FEED,0,50,1,DEAL_MODE_CUSTOM);
    if(scenario==1)run_case(DEAL_MOVE,1,5,1,DEAL_MODE_CUSTOM);
    if(scenario==2)run_case(DEAL_SETTLE,0,5,0,DEAL_MODE_CUSTOM);
    if(scenario==3)run_case(DEAL_RETRACT,0,5,1,DEAL_MODE_CUSTOM);
    if(scenario==4)run_case(DEAL_FEED,51,55,52,DEAL_MODE_DDZ);
    if(scenario==5)run_case(DEAL_MOVE,1,122,1,DEAL_MODE_CUSTOM);
    if(scenario==6)run_stop(false);
    if(scenario==7)run_stop(true);
    if(scenario==8)run_noise();
    if(scenario==9)run_last_move(65);
    if(scenario==10)run_last_move(460);
    return failed ? 1 : 0;
}
