/* Host-only test. Compile with -I ../final_project, never add this to CCS.
 * Observe real carousel.c and motor.c through mocked TivaWare calls.
 * No GPIO, physical speed, overshoot or delivery-rate measurements. */
#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <limits.h>
#include "motor.c"
#include "carousel.c"

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr,"line %d: %s\n",__LINE__,#expr); exit(1); } } while(0)
#define PERIOD ((int)MOTOR_PWM_PERIOD)
#define BRAKE (PERIOD+1)
#define CAPACITY 4096
static uint32_t now, begin_at, interrupt_ms, pwm_width[2], period;
static uint8_t level[2], mux[2];
static int trace[CAPACITY], n;
static bool record;
static int port_index(uint32_t p) {
    CHECK(p==CAROUSEL_PWM_A_PORT || p==FEED_PWM_A_PORT);
    return p==CAROUSEL_PWM_A_PORT ? 0 : 1;
}
void SysCtlPeripheralEnable(uint32_t x) { (void)x; }
bool SysCtlPeripheralReady(uint32_t x) { (void)x; return true; }
void SysCtlPWMClockSet(uint32_t x) { CHECK(x==MOTOR_PWM_CLOCK_DIV); }
void PWMGenPeriodSet(uint32_t b,uint32_t g,uint32_t p) {
    CHECK(b==CAROUSEL_PWM_BASE && g==CAROUSEL_PWM_GEN); period=p;
}
void PWMGenConfigure(uint32_t b,uint32_t g,uint32_t cfg) {(void)b;(void)g;(void)cfg;}
void PWMGenEnable(uint32_t b,uint32_t g) {(void)b;(void)g;}
void PWMGenDisable(uint32_t b,uint32_t g) {(void)b;(void)g;}
void PWMOutputState(uint32_t b,uint32_t m,bool v) {(void)b;(void)m;(void)v;}
void GPIOPinConfigure(uint32_t cfg) {(void)cfg;}
void GPIOPinWrite(uint32_t p,uint8_t pins,uint8_t v) {
    int i=port_index(p);
    level[i]=(uint8_t)((level[i]&~pins)|(v&pins));
}
void GPIOPinTypeGPIOOutput(uint32_t p,uint8_t pins) {
    mux[port_index(p)] &= (uint8_t)~pins;
}
void GPIOPinTypePWM(uint32_t p,uint8_t pins) {
    CHECK(p==CAROUSEL_PWM_A_PORT && !mux[0]);
    CHECK(pins==CAROUSEL_PWM_A_PIN || pins==CAROUSEL_PWM_B_PIN);
    mux[0]=pins;
}
void PWMPulseWidthSet(uint32_t b,uint32_t out,uint32_t width) {
    CHECK(b==CAROUSEL_PWM_BASE && (out==CAROUSEL_PWM_A_OUT || out==CAROUSEL_PWM_B_OUT));
    CHECK(width>0 && width<period);
    pwm_width[out==CAROUSEL_PWM_A_OUT?0:1]=width;
}
static int command(int ch) {
    const MotorHw *hw=&s_motor[ch];
    if(mux[ch]){
        CHECK(ch==0 && level[0]==0);
        return mux[0]==hw->pin_a ? (int)pwm_width[0] : -(int)pwm_width[1];
    }
    if(!level[ch])return 0;
    if(level[ch]==hw->pin_a)return PERIOD;
    if(level[ch]==hw->pin_b)return -PERIOD;
    CHECK(level[ch]==(hw->pin_a|hw->pin_b));
    return BRAKE;
}
uint32_t Millis(void){return now;}
bool Keys_BackLongHeld(void){return now-begin_at>=interrupt_ms;}
void Delay_ms(uint32_t ms){
    if(record)while(ms--){
        CHECK(n<CAPACITY);
        trace[n++]=command(0);
        ++now;
    }
    else now+=ms;
}
static void begin(void) {
    Carousel_ConfirmCenter();
    interrupt_ms=UINT32_MAX; begin_at=now; n=0; record=true;
}
static void driver_checks(void){
    int i;
    Motor_Init();
    CHECK(period==4000U && command(0)==0 && command(1)==0);
    for(i=-100;i<=100;i++){
        Motor_Run(MOTOR_CAROUSEL,(int16_t)i);
        CHECK(command(0)==i*PERIOD/100);
    }
    Motor_Run(MOTOR_CAROUSEL,INT16_MIN); CHECK(command(0)==-PERIOD);
    Motor_Run(MOTOR_CAROUSEL,INT16_MAX); CHECK(command(0)==PERIOD);
    Motor_RunTicks((MotorId)42, -100); CHECK(command(0)==PERIOD && command(1)==0);
    Motor_RunTicks(MOTOR_CAROUSEL,INT32_MIN); CHECK(command(0)==-PERIOD);
    Motor_RunTicks(MOTOR_CAROUSEL,INT32_MAX); CHECK(command(0)==PERIOD);
    Motor_RunTicks(MOTOR_CAROUSEL,-2501); CHECK(command(0)==-2501);
    Motor_RunTicks(MOTOR_CAROUSEL,1); CHECK(command(0)==1);
    Motor_RunTicks(MOTOR_CAROUSEL,0); CHECK(command(0)==0);
    Motor_Run(MOTOR_FEED,55); CHECK(command(1)==PERIOD && !mux[1]);
    Motor_Run(MOTOR_FEED,-55); CHECK(command(1)==-PERIOD && !mux[1]);
    Motor_Stop(MOTOR_FEED); CHECK(command(1)==0);
    Motor_Brake(MOTOR_CAROUSEL); CHECK(command(0)==BRAKE);
    Motor_Stop(MOTOR_CAROUSEL); CHECK(command(0)==0);
}
static void curves(void) {
#if CAROUSEL_SMOOTH_DECEL
    uint32_t r,k;
    double worst=0.;
    CHECK(decel_ticks(0,0)==2000 && decel_ticks(0,1)==2000);
    for(r=2;r<=CAROUSEL_DECEL_MS;r++){
        unsigned prev=0;
        CHECK(decel_ticks(0,r)==2000 && decel_ticks(r-1,r)==2600);
        for(k=0;k<r;k++){
            unsigned ticks=decel_ticks(k,r);
            double ideal=2300.-300.*cos(3.141592653589793*(double)k/(r-1));
            double err=fabs((double)ticks-ideal);
            CHECK(ticks>=prev && ticks<=2600 && ticks>=2000);
            CHECK(abs((int)(ticks+decel_ticks(r-1-k,r))-4600)<=1);
            CHECK(err<0.65);
            if(err>worst)worst=err;
            prev=ticks;
        }
    }
    printf("half-cosine max error %.6f timer counts\n",worst);
#endif
}
static void trajectories(void) {
    int dir,delta,i,duration; unsigned runs=0;
    for(dir=-1;dir<=1;dir+=2)for(delta=1;delta<=180;delta++){
        int start=-90*dir, target=start+delta*dir, prior=PERIOD;
        begin(); record=false;
        CHECK(Carousel_MoveTo((int16_t)start,NULL));
        record=true; n=0; begin_at=now;
        CHECK(Carousel_MoveTo((int16_t)target,NULL));
        CHECK(Carousel_IsHomed() && Carousel_GetAngle()==target);
        duration=n-CAROUSEL_BRAKE_MS-CAROUSEL_SETTLE_MS;
        CHECK(duration>0);
        for(i=0;i<duration;++i){
            int magnitude=trace[i]*dir;
            CHECK(magnitude<=prior && magnitude>=2000);
            if(magnitude!=PERIOD)CHECK(magnitude<=2600);
            prior=magnitude;
        }
        CHECK(prior==2000);
        for(;i<n;++i)CHECK(trace[i]==BRAKE);
        CHECK(command(1)==0);
        ++runs;
    }
    printf("%u signed moves within the 180-degree arc passed\n",runs);
}
static void stops_and_jogs(void){
    static const unsigned at[]={5,130,500,760};
    unsigned k; bool stop;
    for(k=0;k<sizeof(at)/sizeof(*at);++k){
        begin();interrupt_ms=at[k];stop=false;
        CHECK(!Carousel_MoveTo(45,&stop));
        CHECK(stop && !Carousel_IsHomed() && command(0)==0);
        CHECK(!Carousel_MoveTo(0,NULL));
    }
    begin();
    CHECK(!Carousel_MoveTo(91,NULL) && !Carousel_MoveTo(-91,NULL) && n==0);
    CHECK(Carousel_MoveTo(0,NULL) && n==0);
    stop=true;CHECK(!Carousel_MoveTo(45,&stop) && !Carousel_IsHomed());
    begin();CHECK(Carousel_SetReturnTrim(26));
    CHECK(!Carousel_SetReturnTrim(32));
    CHECK(Carousel_MoveByPulse(-90,NULL));
    CHECK(n==100+CAROUSEL_BRAKE_MS && command(0)==0);
    n=0; CHECK(Carousel_MoveByPulse(0,NULL));
    CHECK(n==126+CAROUSEL_BRAKE_MS && command(0)==0);
    for(k=0;k<126;++k)CHECK(trace[k]==PERIOD);
    now=UINT32_MAX-40U;begin();
    CHECK(Carousel_MoveTo(45,NULL) && now<2000);
    puts("Stops, invalid targets, timed jogs, return trim and clock wrap passed");
}
static void report(const char *file) {
    int i,end,count=0,sum=0,prior=-1,biggest=0;
    FILE *fp=NULL;
    if(file){fp=fopen(file,"w");CHECK(fp);fprintf(fp,"elapsed_ms,signed_ticks\n");}
    begin();CHECK(Carousel_MoveTo(45,NULL));
    end=n-CAROUSEL_BRAKE_MS-CAROUSEL_SETTLE_MS;
    CHECK(end>220 && trace[0]==PERIOD && trace[110]==2600);
    for(i=0;i<end;++i){
        if(fp)fprintf(fp,"%d,%d\n",i,trace[i]);
        if(i<end-220)continue;
        if(trace[i]!=prior)++count;
        if(prior>=0 && prior-trace[i]>biggest)biggest=prior-trace[i];
        prior=trace[i];sum+=prior;
    }
    if(fp)CHECK(fclose(fp)==0);
    printf("smooth=%d move_ms=%d tail_ms=220 distinct=%d max_step=%d ticks sum=%d\n",
            CAROUSEL_SMOOTH_DECEL,end,count,biggest,sum);
#if CAROUSEL_SMOOTH_DECEL
    CHECK(count==204 && biggest==5 && sum==506000);
#else
    CHECK(count==16 && biggest==40 && sum==505800);
#endif
}
int main(int argc,char **argv){
    driver_checks();curves();trajectories();stops_and_jogs();
    report(argc>1?argv[1]:NULL);
    return 0;
}
