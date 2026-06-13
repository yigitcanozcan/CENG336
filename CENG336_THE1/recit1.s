PROCESSOR 18F8722

#include <xc.inc>

; CONFIGURATION (DO NOT EDIT)
; CONFIG1H
CONFIG OSC = HSPLL      ; Oscillator Selection bits (HS oscillator, PLL enabled (Clock Frequency = 4 x FOSC1))
CONFIG FCMEN = OFF      ; Fail-Safe Clock Monitor Enable bit (Fail-Safe Clock Monitor disabled)
CONFIG IESO = OFF       ; Internal/External Oscillator Switchover bit (Oscillator Switchover mode disabled)
; CONFIG2L
CONFIG PWRT = OFF       ; Power-up Timer Enable bit (PWRT disabled)
CONFIG BOREN = OFF      ; Brown-out Reset Enable bits (Brown-out Reset disabled in hardware and software)
; CONFIG2H
CONFIG WDT = OFF        ; Watchdog Timer Enable bit (WDT disabled (control is placed on the SWDTEN bit))
; CONFIG3H
CONFIG LPT1OSC = OFF    ; Low-Power Timer1 Oscillator Enable bit (Timer1 configured for higher power operation)
CONFIG MCLRE = ON       ; MCLR Pin Enable bit (MCLR pin enabled; RE3 input pin disabled)
; CONFIG4L
CONFIG LVP = OFF        ; Single-Supply ICSP Enable bit (Single-Supply ICSP disabled)
CONFIG XINST = OFF      ; Extended Instruction Set Enable bit (Instruction set extension and Indexed Addressing mode disabled (Legacy mode))
CONFIG DEBUG = OFF      ; Disable In-Circuit Debugger


GLOBAL var1
GLOBAL var2
GLOBAL result
GLOBAL counter

; Define space for the variables in RAM
PSECT udata_acs
var1:
    DS 1 ; Allocate 1 byte for var1
var2:
    DS 1 
temp_result:
    DS 1   
result: 
    DS 1
counter:
    DS 1


PSECT resetVec,class=CODE,reloc=2
resetVec:
    goto       main

PSECT CODE
main:
    clrf var1	; var1 = 0		
    clrf var2   ; var2 = 0		
    clrf result ; result = 0
    clrf counter
    
    clrf TRISA ; set PORTA output
    setf TRISB ; set PORTB input
    movlw 00001111B
    movwf TRISC ; first 4 bits output, last 4 bits input
    
    ;!!! for input always use PORT, PORT and LAT can be used for output !!!
    
    setf PORTE
    setf LATE ;these two are equivalent, since they are used for output
    
    movff PORTB, var1
    
    call busy_wait

main_loop:
    ; RR approach
    call check_input
    call update_display
    goto main_loop
    
busy_wait:
    ;for i in 255..0
	;for j in 0..255
	;pass
    setf var2 ; var2 = 255
    outer_loop_start:
	inner_loop_start:
	    incf var1
	    bnc inner_loop_start
	decfsz var2
	bra outer_loop_start
    return

rb0_pressed:
    return
check_input:
    btfsc PORTB, 0 ; check if RB0 = 1
    rcall rb0_pressed
    return

update_display:
    incfsz counter
    return
    counter_overflowed:
	comf PORTE  ; flips all bits of PORTA
	return
end resetVec
