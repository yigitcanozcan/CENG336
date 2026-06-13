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


GLOBAL digit1
GLOBAL digit2
GLOBAL digit3
GLOBAL digit4
GLOBAL digit5
GLOBAL digit6
GLOBAL loop1
GLOBAL loop2
GLOBAL loop3
GLOBAL led_counter1
GLOBAL led_counter2
GLOBAL seq_index
GLOBAL index0
GLOBAL index1
GLOBAL index2
GLOBAL index3
GLOBAL index4
GLOBAL index5
GLOBAL ten
GLOBAL buttons_pressed
GLOBAL pause_flag

; Define space for the variables in RAM
PSECT udata_acs
digit1:
    DS 1 ; Allocate 1 byte for var1
digit2:
    DS 1 
digit3:
    DS 1   
digit4: 
    DS 1
digit5:
    DS 1
digit6:
    DS 1
loop1:
    DS 1
loop2:
    DS 1
loop3:
    DS 1
led_counter1:
    DS 1
led_counter2:
    DS 1
seq_index:
    DS 1
index0:
    DS 1
index1:
    DS 1
index2:
    DS 1
index3:
    DS 1
index4:
    DS 1
index5:
    DS 1
ten:
    DS 1
buttons_pressed:
    DS 1
pause_flag:
    DS 1


PSECT resetVec,class=CODE,reloc=2
resetVec:
    goto       main

PSECT CODE
main:
    clrf digit1		
    clrf digit2		
    clrf digit3
    clrf digit4
    clrf digit5
    clrf digit6
    clrf loop1
    clrf loop2
    clrf loop3
    clrf led_counter1
    clrf led_counter2
    clrf seq_index
    clrf index0
    clrf index1
    clrf index2
    clrf index3
    clrf index4
    clrf index5
    clrf ten
    clrf buttons_pressed
    clrf pause_flag	  
    
    clrf TRISC ;this means PORTC is only for output
    clrf TRISD ;this means PORTD is only for output
    setf TRISE ;PORTE for input
    
    setf LATC  ;this means we set all bits to 1 for PORTC (LEDs on)
    setf LATD	;this means we set all bits to 1 for PORTD (LEDs on)
   
    
    call initial_busy_wait
    
    clrf LATD
    
    movlw 2
    movwf digit1
    movlw 5
    movwf digit2
    movlw 2
    movwf digit3
    movlw 1
    movwf digit4
    movlw 8
    movwf digit5
    movlw 4
    movwf digit6
    
    clrf index0
    movlw 1
    movwf index1
    movlw 2
    movwf index2
    movlw 3
    movwf index3
    movlw 4
    movwf index4
    movlw 5
    movwf index5
    
    movlw 10
    movwf ten
    
    ;first display is out of main loop!
    call display_digit1

main_loop:
    call led_blinking_clock
    call check_input
    goto main_loop
     
    
initial_busy_wait:  ;busy wait for 1000 ms
    movlw 6 ;3
    movwf loop1
    movlw 25 ;138
    movwf loop2
    outer_loop_start:
	middle_loop_start:
	    inner_loop_start:
		incf loop3
		bnc inner_loop_start
	    decfsz loop2
	    bra middle_loop_start
	decfsz loop1
	bra outer_loop_start
    return

led_blinking_clock:
    incf led_counter1           
    movlw 23                    
    cpfseq led_counter1         ; compare: If led_counter == 23, continue
    return

    clrf led_counter1		; I want a delay of 23*256 ns, since in main_loop delay (base case, no input)
    infsnz led_counter2
    call blink_led
    return

    
check_input:
    ; check RE7 (pause/resume pin)
    call re7_iddle
    ; check RE0 to RE5 (increment pins)
    call re0_iddle
    call re1_iddle
    call re2_iddle
    call re3_iddle
    call re4_iddle
    call re5_iddle
    return

blink_led:
    btg LATD, 0			; Toggle LED
    btfss pause_flag, 0		; pause_bit0 == 1 means stop, no need to display
    call update_display
    return
        
re7_iddle:
    btfsc PORTE, 7
    call re7_pressed
    btfsc buttons_pressed, 7
    call re7_released
    return
re7_pressed:   
    btfss buttons_pressed, 7	; if already set dont record press action again
    bsf buttons_pressed, 7	; record the press
    return
re7_released:			;checking release
    btfsc PORTE, 7
    return
    bcf buttons_pressed, 7
    btg pause_flag, 0
    return
    
update_display:
    movf seq_index, W	;seq_index -> WREG 
    cpfslt index0	;if seq_indx == 0, display_digit1
    bra display_digit1
    cpfslt index1	
    bra display_digit2
    cpfslt index2	
    bra display_digit3
    cpfslt index3	
    bra display_digit4
    cpfslt index4	
    bra display_digit5
    cpfslt index5	
    bra display_digit6
    
    return  ; it will branch always, just good practice...


display_digit1:
    movf digit1, W	; if no change on digit, do not perform an unnecessary write!
    cpfseq PORTC	; if PORTC == digitX, then skip writing
    movff digit1, LATC
    incf seq_index
    return
display_digit2:
    movf digit2, W
    cpfseq PORTC
    movff digit2, LATC
    incf seq_index
    return
display_digit3:
    movf digit3, W
    cpfseq PORTC
    movff digit3, LATC
    incf seq_index
    return
display_digit4:
    movf digit4, W
    cpfseq PORTC
    movff digit4, LATC
    incf seq_index
    return    
display_digit5:
    movf digit5, W
    cpfseq PORTC
    movff digit5, LATC
    incf seq_index
    return    
display_digit6:
    movf digit6, W
    cpfseq PORTC
    movff digit6, LATC
    clrf seq_index
    return

       
re0_iddle:
    btfsc PORTE, 0
    call re0_pressed
    btfsc buttons_pressed, 0
    call re0_released
    return
re0_pressed:
    btfss buttons_pressed, 0
    bsf buttons_pressed, 0
    return
re0_released:
    btfsc PORTE, 0
    return
    bcf buttons_pressed, 0 ; release happened at RE0
    incf digit1	    ; increment digit1
    movf digit1, W
    cpfsgt ten	    ; if 10, then 0
    clrf digit1
    return
   
re1_iddle:
    btfsc PORTE, 1
    call re1_pressed
    btfsc buttons_pressed, 1
    call re1_released
    return
re1_pressed:
    btfss buttons_pressed, 1
    bsf buttons_pressed, 1
    return
re1_released:
    btfsc PORTE, 1
    return
    bcf buttons_pressed, 1
    incf digit2	    
    movf digit2, W
    cpfsgt ten	   
    clrf digit2
    return
    
re2_iddle:
    btfsc PORTE, 2
    call re2_pressed
    btfsc buttons_pressed, 2
    call re2_released
    return
re2_pressed:
    btfss buttons_pressed, 2
    bsf buttons_pressed, 2
    return
re2_released:
    btfsc PORTE, 2
    return
    bcf buttons_pressed, 2
    incf digit3	    
    movf digit3, W
    cpfsgt ten	   
    clrf digit3
    return

re3_iddle:
    btfsc PORTE, 3
    call re3_pressed
    btfsc buttons_pressed, 3
    call re3_released
    return
re3_pressed:
    btfss buttons_pressed, 3
    bsf buttons_pressed, 3
    return
re3_released:
    btfsc PORTE, 3
    return
    bcf buttons_pressed, 3
    incf digit4	    
    movf digit4, W
    cpfsgt ten	   
    clrf digit4
    return
    
re4_iddle:
    btfsc PORTE, 4
    call re4_pressed
    btfsc buttons_pressed, 4
    call re4_released
    return
re4_pressed:
    btfss buttons_pressed, 4
    bsf buttons_pressed, 4
    return
re4_released:
    btfsc PORTE, 4
    return
    bcf buttons_pressed, 4
    incf digit5	    
    movf digit5, W
    cpfsgt ten	   
    clrf digit5
    return
    
re5_iddle:
    btfsc PORTE, 5
    call re5_pressed
    btfsc buttons_pressed, 5
    call re5_released
    return
re5_pressed:
    btfss buttons_pressed, 5
    bsf buttons_pressed, 5
    return
re5_released:
    btfsc PORTE, 5
    return
    bcf buttons_pressed, 5
    incf digit6	    
    movf digit6, W
    cpfsgt ten	   
    clrf digit6
    return

; When an inc occurs on a digit after I started to display it, I do not change it at that turn, show it next turn :)    

    
end resetVec
