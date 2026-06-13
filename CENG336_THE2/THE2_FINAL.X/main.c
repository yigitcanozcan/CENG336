
// ============================ //
// Do not edit this part!!!!    //
// ============================ //
// 0x300001 - CONFIG1H
#pragma config OSC = HSPLL      // Oscillator Selection bits (HS oscillator,
                                // PLL enabled (Clock Frequency = 4 x FOSC1))
#pragma config FCMEN = OFF      // Fail-Safe Clock Monitor Enable bit
                                // (Fail-Safe Clock Monitor disabled)
#pragma config IESO = OFF       // Internal/External Oscillator Switchover bit
                                // (Oscillator Switchover mode disabled)
// 0x300002 - CONFIG2L
#pragma config PWRT = OFF       // Power-up Timer Enable bit (PWRT disabled)
#pragma config BOREN = OFF      // Brown-out Reset Enable bits (Brown-out
                                // Reset disabled in hardware and software)
// 0x300003 - CONFIG1H
#pragma config WDT = OFF        // Watchdog Timer Enable bit
                                // (WDT disabled (control is placed on the SWDTEN bit))
// 0x300004 - CONFIG3L
// 0x300005 - CONFIG3H
#pragma config LPT1OSC = OFF    // Low-Power Timer1 Oscillator Enable bit
                                // (Timer1 configured for higher power operation)
#pragma config MCLRE = ON       // MCLR Pin Enable bit (MCLR pin enabled;
                                // RE3 input pin disabled)
// 0x300006 - CONFIG4L
#pragma config LVP = OFF        // Single-Supply ICSP Enable bit (Single-Supply
                                // ICSP disabled)
#pragma config XINST = OFF      // Extended Instruction Set Enable bit
                                // (Instruction set extension and Indexed
                                // Addressing mode disabled (Legacy mode))
#pragma config DEBUG = OFF      // Disable In-Circuit Debugger

// Timer Related Definitions
#define KHZ 1000UL
#define MHZ (KHZ * KHZ)
#define _XTAL_FREQ (40UL * MHZ)
// ============================ //
//             End              //
// ============================ //
#include <xc.h>

// ============================ //
//        DEFINITIONS           //
// ============================ //

// You can write struct definitions here...

// ============================ //
//          GLOBALS             //
// ============================ //
long int totalScore = 0;
int score = 100;
int size = 1;

int score_decrease_countdown = 200;
int gravity_countdown = 70;
int blink_countdown   = 100;
int initializationCounter = 200;
int resetCountdown = 400;
int initialized = 0 ;
int notOnReset = 1;
int stateHolder;

// You can write globals definitions here...

// ============================ //
//          FUNCTIONS           //
// ============================ //

char digits[10]={
    0b00111111,
    0b00000110,
    0b01011011,
    0b01001111,
    0b01100110,
    0b01101101,
    0b01111101,
    0b00000111,
    0b01111111,
    0b01101111
};
// You can write function definitions here...

int displayIndex = 0;
void handleDisplay(){
    int digit3 = totalScore/1 % 10;
    int digit2 = totalScore/10 % 10;
    int digit1 = totalScore/100 % 10;
    int digit0 = totalScore/1000 % 10;

    displayIndex = (displayIndex+1)%4;
    if(displayIndex == 0){
        LATH = 0b0000001;
        LATJ = digits[digit0];
    }else if(displayIndex == 1){
        LATH = 0b0000010;
        LATJ = digits[digit1];
    }else if(displayIndex == 2){
        LATH = 0b0000100;
        LATJ = digits[digit2];
    }else{
        LATH = 0b0001000;
        LATJ = digits[digit3];
    }

}

void _init(){
    while(! initialized){
        LATD = 0x00;//can be made LATD = 0x00 after clarification.
        handleDisplay();
    }
}



void setTimerInit(){
    TMR0H = 0xF3;
    TMR0L = 0xCB;
}
void start_game(){
    LATD = 0x81;
}

void init(){
    //for safety
    INTCONbits.GIE = 0;
    T0CONbits.TMR0ON = 0;
    // setting up ports
    TRISB = 0x01;
    TRISD = 0x00;
    TRISH = 0x00;
    TRISJ = 0x00;
   
    INTCONbits.PEIE =   1;
    INTCONbits.TMR0IE = 1;
   
    // timer configuration
    T0CONbits.T08BIT=0;
    T0CONbits.T0CS = 0;
    T0CONbits.PSA = 0;
    T0CONbits.T0PS0 = 1;
    T0CONbits.T0PS1 = 1;
    T0CONbits.T0PS2 = 0;
    setTimerInit();
   
   
    INTCONbits.GIE = 1;
    T0CONbits.TMR0ON = 1;
    _init();
    INTCONbits.INT0IE = 1;
    start_game();
    //last stuff
}


// ============================ //
//   INTERRUPT SERVICE ROUTINE  //
// ============================ //
void initiateReset(){
    stateHolder = LATD;
    LATD = 0xff;
    notOnReset = 0;
    resetCountdown = 400;
}


void HandleInteruptNormalTimer(){
    
        score_decrease_countdown -=1 ; 
        gravity_countdown -=1 ; 
        blink_countdown -=1 ; 
        
        if(!score_decrease_countdown){
            score_decrease_countdown = 200;
            score -= 10;
            if (score < 0 ){
                score = 0;
            }
        }
        
        
        if(!gravity_countdown){
            gravity_countdown = 70;
            if(!(LATD & 0b10000000)){
                LATD = (LATD & 0b00000001) | ((LATD & 0b11111110)<<1);
            }
        }
        
        if(!blink_countdown){
            blink_countdown   = 100;
            LATD = LATD ^ (0b00000001);
        }
    
}

void HandleInteruptResetTimer(){
    if (resetCountdown == 1){
        LATD = stateHolder;
        notOnReset = 1;
        score = 100;
    }else if(resetCountdown % 80 == 1){
        LATD ^= 0xff;
        resetCountdown -=1;
    }else{
        resetCountdown -=1;
    }
    
}

void HandleInteruptTimer(){
       
    
    if(initialized && notOnReset){
        HandleInteruptNormalTimer();
    }else if(initialized && (!notOnReset)){
        HandleInteruptResetTimer();
    }
    else{
        initializationCounter -= 1;
        if(!initializationCounter){
            initialized = 1;
        }
    }
        
}


void HandleInterruptInt0(){
        if(LATD & 0b00000010){
            // eats the food
            if(size == 5){
                size =  1;
            }else{
                size += 1;
            }
            totalScore += score ;
            LATD = (LATD & 0b00000001) | (0xff<<(8-size));
            
            initiateReset();
            
        }else{
            //normal upwards motion
            LATD = (LATD & 0b00000001) | ((LATD & 0b11111110)>>1);
        }
}

__interrupt(high_priority)
void HandleInterrupt()
{
    if(INTCONbits.TMR0IF){
        INTCONbits.TMR0IF = 0 ;
    
        HandleInteruptTimer();
        
        setTimerInit();
    }
    if(INTCONbits.INT0IF){
        INTCONbits.INT0IF = 0;
        if (initialized && notOnReset){
            HandleInterruptInt0();
        }

    }
    
    
    
}

// ============================ //
//            MAIN              //
// ============================ //
void main()
{
    init();
    while(1){
        handleDisplay();
    }
    // Main ...
}
