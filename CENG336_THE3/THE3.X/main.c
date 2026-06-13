// ============================ //
// Do not edit this part!!!!	//
// ============================ //

/*
 * File:   pragmas.h
 * Author: merve
 *
 * Created on May 3, 2024, 3:53 PM
 */
// pragmas are taken as fixed code piece from the homework folder.
#ifndef PRAGMAS_H
#define	PRAGMAS_H

#ifdef	__cplusplus
extern "C" {
#endif

#include <xc.h>
#include <p18cxxx.h>
#include <stdint.h>
#include <stdio.h>

#define _XTAL_FREQ   40000000

#pragma config  OSC = HSPLL, FCMEN = OFF, IESO = OFF
#pragma config  PWRT = OFF, BOREN = OFF, BORV = 3
#pragma config  WDT = OFF, WDTPS = 32768
#pragma config  MODE = MC, ADDRBW = ADDR20BIT, DATABW = DATA16BIT, WAIT = OFF
#pragma config  CCP2MX = PORTC, ECCPMX = PORTE, LPT1OSC = OFF, MCLRE = ON
#pragma config  STVREN = ON, LVP = OFF, BBSIZ = BB2K, XINST = OFF
#pragma config  CP0 = OFF, CP1 = OFF, CP2 = OFF, CP3 = OFF, CP4 = OFF, CP5 = OFF
#pragma config  CP6 = OFF, CP7 = OFF
#pragma config  CPB = OFF, CPD = OFF
#pragma config  WRT0 = OFF, WRT1 = OFF, WRT2 = OFF, WRT3 = OFF, WRT4 = OFF
#pragma config  WRT5 = OFF, WRT6 = OFF, WRT7 = OFF
#pragma config  WRTC = OFF, WRTB = OFF, WRTD = OFF
#pragma config  EBTR0 = OFF, EBTR1 = OFF, EBTR2 = OFF, EBTR3 = OFF, EBTR4 = OFF
#pragma config  EBTR5 = OFF, EBTR6 = OFF, EBTR7 = OFF
#pragma config  EBTRB = OFF
#pragma config DEBUG = ON


#ifdef	__cplusplus
}
#endif

#endif	/* PRAGMAS_H */


// ============================ //
//         	End          	//
// ============================ //
#include <xc.h>
#include <pic18f8722.h>

// ============================ //
//    	DEFINITIONS       	//
// ============================ //

// You can write struct definitions here...
// code piece to enable the receive/
inline void enable_rxtx( void )  { PIE1bits.RC1IE = 1;PIE1bits.TX1IE = 1;}

inline void enable_tx( void )  
//{ PIE1bits.TX1IE = 1;}
{TXSTA1bits.TXEN = 1;}


// ============================ //
//      	GLOBALS         	//
// ============================ //
//the seven segment display correspondents of the digits 0-9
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

int flag_started = 0; 	// showing if the program started to display
int flag_finished = 0;	//set after end command 
int display_flag_mode = 0; // 0 for money, 1 for empty space
int total_money = 0 ;// total money that we have earned
int digit_index_money = 0;  // which digit of the seven segment display we are showing currently.
 
int digit_index_space = 0;  // which digit of the empty space we are showing currently.

int empty_spaces[4] = {10,10,10,10}; // shows empty spaces for each floor

long int ms_counter_50 = 0;	// counter for timer, our timer is 50 ms.
long int parking_times[4][10];	// keeps track of the time a car parked in a spot


// in order to prevent led flickering we needed to make the command execution(which happens in isr) happen faster. To facilitate this we needed to implement several data structures. floor_i slot_i are variables of the next empty space candidate. 

int floor_i = 0;	// for fast retrieval of empty spots
int slot_i = 0;	// for fast retrieval of empty spots

// If a car is parked/subscribed then it will be parked/subscribed to the following location. Notice that it does not guarantee that the car is parked, but to determine whether or not, it is sufficient to check this location only.

char locations[1000] = {0};

// sets parked car location
void setLocation(int car_id, int floor, int slot){
	locations[car_id] = floor*10+slot;
}

// Returns the floor of the given car
int getLocationFloor(int car_id){
	return locations[car_id]/10;
}
// returns the slot of the given car
int getLocationSlot(int car_id){
	return locations[car_id]%10;
}
int parked_places_ids[4][10]; 	// 2d array for showing car IDs in parking lot 
int subscriptions[4][10];	// subscription info of parking spots

short awaiting_parkings_fifo[16];	// FIFO for waiting cars when there is no available place
int awaitingParkingHead = 0;
int awaitingParkingTail = 0;


int floor_display_index = 0; // which floors empty places are we showing now.

int timer_counter_ad = 0; // our timer is ticked every 50 ms. Thus we need to hold a counter to make the ad conversion start every 500 ms.
int timer_counter_sending = 0; // our timer is ticked every 50 ms. Thus we need to hold a counter to make the initiation of the sending event every 100ms.

char current_command[12] = {0,0,0,0,0,0,0,0,0,0,0,0}; //the current command that is being executed

char message_fifo[100][12];	// message FIFO maximum of 100 messages
int message_sending_head = 0;
int message_sending_tail = 0;




// You can write globals definitions here...

// ============================ //
//      	FUNCTIONS       	//
// ============================ //

// You can write function definitions here...

// ============================ //
//   INTERRUPT SERVICE ROUTINE  //
// ============================ //

// When RB4 is pressed change the display status
void handle_b_press(){
	display_flag_mode = !display_flag_mode;
}

// Starts AD conversion 
void start_a_d_conversion(){
	ADCON0bits.GO = 1;
}

// Sets Timer 0?s preload values
void preloadTimer(){
	TMR0H = 194;
	TMR0L = 247;
}

// Maps 10-bit ADC value  to a parking level index  for display based on potentiometer input.
void handle_a_d_conversion_finished(){
	int analogValue = ADRESH * 256 + ADRESL;
	floor_display_index = analogValue / 256;
}
// Clears the current message buffer at the tail of the FIFO queue.
void emptyMessageBuffer(){
	for(int i = 0; i < 12; i++){
    	message_fifo[message_sending_tail][i] = 0;
	}
}
// Formats and queues an empty space message with the total number of available spots.
void PopulateEmptySpaceMessage(){
	emptyMessageBuffer();
	int total_empty_places = empty_spaces[0] + empty_spaces[1] + empty_spaces[2] + empty_spaces[3] ;
	sprintf(message_fifo[message_sending_tail], "$EMP%02d#", total_empty_places);
	message_sending_tail = (message_sending_tail+1)%100;
}
// Formats and queues a parking message for a car with its assigned floor and spot
void PopulateParkingSpaceMessage(int car_id, char floor, int spot){
	emptyMessageBuffer();
	sprintf(message_fifo[message_sending_tail], "$SPC%03d%c%02d#", car_id,floor,spot);
	message_sending_tail = (message_sending_tail+1)%100;
}
// Formats and queues a parking fee message for the given car and the fee.
void PopulateParkingFeeMessage(int car_id, int ammount){
	emptyMessageBuffer();
	sprintf(message_fifo[message_sending_tail], "$FEE%03d%03d#", car_id, ammount);
	message_sending_tail = (message_sending_tail+1)%100;
}

// Formats and queues reservation message for the given car and reserv. fee
void PopulateReservedMessage(int car_id, int reservationFee){
	emptyMessageBuffer();
	sprintf(message_fifo[message_sending_tail], "$RES%03d%02d#", car_id, reservationFee);
	message_sending_tail = (message_sending_tail+1)%100;
}

// These functions are helpers for parsing. In this context parsing refers to determining whether a string/character is of the specified type.

// parse a char as digit
int parse_as_digit(char d){
	return ('0'<= d) && (d <= '9');
}
// parse a char as A,B,C or D
int parse_as_ABCD(char c){
	return ('A' <= c) && (c <= 'D');
}
// parse a command as $PRK#
int parse_as_prk(){
	return
    	(current_command[0]=='$') &&
    	(current_command[1]=='P') &&
    	(current_command[2]=='R') &&
    	(current_command[3]=='K') &&
    	parse_as_digit(current_command[4]) &&
    	parse_as_digit(current_command[5]) &&
    	parse_as_digit(current_command[6]) &&
    	(current_command[7]=='#')
    	;
}
// parse a command as $EXT#
int parse_as_ext(){
   	return
    	(current_command[0]=='$') &&
    	(current_command[1]=='E') &&
    	(current_command[2]=='X') &&
    	(current_command[3]=='T') &&
    	parse_as_digit(current_command[4]) &&
    	parse_as_digit(current_command[5]) &&
    	parse_as_digit(current_command[6]) &&
    	(current_command[7]=='#')
    	;
}
// parse a command as $SUB#
int parse_as_sub(){
	return
    	(current_command[0]=='$') &&
    	(current_command[1]=='S') &&
    	(current_command[2]=='U') &&
    	(current_command[3]=='B') &&
    	parse_as_digit(current_command[4]) &&
    	parse_as_digit(current_command[5]) &&
    	parse_as_digit(current_command[6]) &&
    	parse_as_ABCD(current_command[7]) &&
    	parse_as_digit(current_command[8]) &&
    	parse_as_digit(current_command[9]) &&
    	(current_command[10]=='#')
    	;
}

//Parses and executes the commands, updates the system state and queues the messages
void handleCommandExecution(){
    
    
	if(stringEqual("$GO#",current_command)){
//starts the system upon reception of the go command
    	flag_started = 1;
	}else if(stringEqual("$END#",current_command)){
//sets the flag_finished command. This does not have an effect as the hw task does not specify anything regarding it, but we still are using this flag to show that we are capable of doing anything regarding this if asked to. 
    	flag_finished = 1; 
	}else if(parse_as_prk()){//park
    	int parking_car_id;
    	sscanf(current_command,"$PRK%d#",&parking_car_id);
    	//if the user is subscribed than it is definitely subscribed to the following address.
    	int suspected_subscription_floor = getLocationFloor(parking_car_id);
    	int suspected_subscribtion_slot = getLocationSlot(parking_car_id);
	//check if the car is subscribed to the suspected location. And there is nobody in this location
    	if(subscriptions[suspected_subscription_floor][suspected_subscribtion_slot] == parking_car_id){
        	if(parked_places_ids[suspected_subscription_floor][suspected_subscribtion_slot] == -1){
//mark this place as parked by this user.           
	parked_places_ids[suspected_subscription_floor][suspected_subscribtion_slot] = parking_car_id;
//write the per50ms timestamp of the parking time.
            	parking_times[suspected_subscription_floor][suspected_subscribtion_slot] = ms_counter_50;
//reduce the number of empty spaces.
            	empty_spaces[suspected_subscription_floor] -=1;

//inform that the parking event have occurred.            PopulateParkingSpaceMessage(parking_car_id,'A'+suspected_subscription_floor,suspected_subscribtion_slot+1);
        	}
//this car is either served, or shall not be served(a subscribed and parked car reparking)
        	return;
    	}

    	//for unsubscribed users
//we start searching for an empty space from the last checked spot.
    	int starting_indexer = 10*floor_i+slot_i;
    	int current_indexer = starting_indexer;
    	do{
        	int i = current_indexer/10;
        	int j= current_indexer%10;
        	if((parked_places_ids[i][j] == -1)&&(subscriptions[i][j] == -1)){
            	parked_places_ids[i][j] = parking_car_id;
            	parking_times[i][j] = ms_counter_50;
            	empty_spaces[i] -= 1;

            	setLocation(parking_car_id,i,j);
            	PopulateParkingSpaceMessage(parking_car_id,'A'+i,j+1);

            	int next_indexer = (current_indexer+1)%40;
            	floor_i = next_indexer/10;
            	slot_i = next_indexer%10;


            	return;
        	}
        	current_indexer = (current_indexer+1)%40;
    	}while(current_indexer != starting_indexer);

	//we were not able to park the car. let us add it to the queue

    	awaiting_parkings_fifo[awaitingParkingTail] = parking_car_id;
    	awaitingParkingTail = (awaitingParkingTail+1)%16;

	}else if(parse_as_ext()){//exit
    	int exiting_car_id;
    	sscanf(current_command,"$EXT%d#",&exiting_car_id);
//if the exiting car is parked. Then it is parked to the below location.
    	int found_floor = getLocationFloor(exiting_car_id);
    	int found_slot = getLocationSlot(exiting_car_id);
//whether it is parked.
    	int found = (parked_places_ids[found_floor][found_slot] == exiting_car_id);
//if it is not parked then we do not do anything
    	if(!found){
        	return;
    	}
//if it is parked we do the following.

    	if(subscriptions[found_floor][found_slot]==exiting_car_id){
        	//a subscribed user is exiting
        	parked_places_ids[found_floor][found_slot] = -1;
        	empty_spaces[found_floor] += 1;
        	PopulateParkingFeeMessage(exiting_car_id,0);
    	}else{
        	//an unsubscribed user
        	parked_places_ids[found_floor][found_slot] = -1;
        	empty_spaces[found_floor] += 1;
//per 250 ms expenditure increase is computed by dividing the per 50ms increase to 5.
        	int expenditure = 1+(ms_counter_50-parking_times[found_floor][found_slot])/5;
        	total_money += expenditure;
        	PopulateParkingFeeMessage(exiting_car_id,expenditure);
        	if(awaitingParkingHead == awaitingParkingTail){
//if no car is waiting in the queue. Then exiting is easy. We just remove the car and we are done.
            	return;
        	}
//if some car is waiting we have to place it into the park.

        	int replacementCarId = awaiting_parkings_fifo[awaitingParkingHead];
        	awaitingParkingHead = (awaitingParkingHead+1)%16;

        	parked_places_ids[found_floor][found_slot] = replacementCarId;
        	setLocation(replacementCarId,found_floor,found_slot);
       	 
        	parking_times[found_floor][found_slot] = ms_counter_50;
        	empty_spaces[found_floor] -= 1;
        	PopulateParkingSpaceMessage(replacementCarId, 'A'+found_floor, found_slot+1);
    	}


	}else if(parse_as_sub()){//subscribe
    	int requested_slot;
    	int requesting_car_id;
    	char requested_floor;
    	sscanf(current_command,"$SUB%d%c%d#",&requesting_car_id,&requested_floor,&requested_slot);
    	int floor_index = requested_floor - 'A';
    	int slot_index = requested_slot - 1;
//whether or not we shall apply this subscription.
    	int possible = 1;
//somebody else is subscribed. not possible
    	if (subscriptions[floor_index][slot_index] != -1){
        	possible = 0;
    	}
//somebody else is parked. not possible
    	if (parked_places_ids[floor_index][slot_index] != -1){
        	possible = 0;
    	}
    	if(possible){
        	subscriptions[floor_index][slot_index] = requesting_car_id;
        	setLocation(requesting_car_id, floor_index, slot_index);
        	PopulateReservedMessage(requesting_car_id, 50);
        	total_money += 50;
    	}else{
        	PopulateReservedMessage(requesting_car_id, 0);
    	}
	}


}

typedef enum {INBUF = 0, OUTBUF = 1} buf_t;

#define BUFSIZE 128    	/* Static buffer size. Maximum amount of data */
uint8_t inbuf[BUFSIZE];   /* Preallocated buffer for incoming data */
uint8_t outbuf[BUFSIZE];  /* Preallocated buffer for outgoing data  */
uint8_t head[2] = {0, 0}; /* head for pushing, tail for popping */
uint8_t tail[2] = {0, 0};

/* Check if a buffer had data or not */
#pragma interrupt_level 2 // Prevents duplication of function
uint8_t buf_isempty( buf_t buf ) { return (head[buf] == tail[buf])?1:0; }
/* Place new data in buffer */
//#pragma interrupt_level 2 // Prevents duplication of function
void buf_push( uint8_t v, buf_t buf) {
	if (buf == INBUF) inbuf[head[buf]] = v;
	else outbuf[head[buf]] = v;
	head[buf]++;
	if (head[buf] == BUFSIZE) head[buf] = 0;
	if (head[buf] == tail[buf]) {}
}
/* Retrieve data from buffer */
#pragma interrupt_level 2 // Prevents duplication of function
uint8_t buf_pop( buf_t buf ) {
	uint8_t v;
	if (buf_isempty(buf)) {
    	return 0;
	} else {
    	if (buf == INBUF) v = inbuf[tail[buf]];
    	else v = outbuf[tail[buf]];
    	tail[buf]++;
    	if (tail[buf] == BUFSIZE) tail[buf] = 0;
    	return v;
	}
}

// Queues the messages 
void populateOutputBuffer(){
	if(message_sending_head == message_sending_tail){
    	PopulateEmptySpaceMessage();		/* if the message FIFO is empty, directly populate empty space message to buffer */
	}

	for(int i=0;message_fifo[message_sending_head][i]!=0;i++){
    	buf_push(message_fifo[message_sending_head][i], OUTBUF);
	}
	message_sending_head = (message_sending_head+1)%100;	/* advance queue head*/

}


void handle_timer_event(){
	timer_counter_ad  = (timer_counter_ad+1)%10; /* our timer is 50 ms, AD counter checks for 500 ms. */
	if(!timer_counter_ad){		// every 500 ms start ADC
    	start_a_d_conversion();
	}

	if(!flag_started){	// if no GO command do nothing
    	return;
	}

    	ms_counter_50 += 1;
	timer_counter_sending = (timer_counter_sending+1)%2;	/* for 100 ms check */
	if(!timer_counter_sending){
    	populateOutputBuffer();	// populate ouput buffer every 100 ms
    	enable_tx();			// enable TX only
    	TXREG1 = buf_pop(OUTBUF);	// pop from output buffer to txreg1
	}

}

// This function checks if two strings are equal.
int stringEqual(char* str1, char* str2){
	int i = 0;
	while(1){
    	if(str1[i] == 0 || str2[i] == 0){
        	return str1[i] ==  str2[i];
    	}
    	if(str1[i] !=  str2[i]){
        	return 0;
    	}
    	i++;
	}

}



// makes current_command all zeros (clear)
void clear_current_command(){
	for(int i = 0 ; i <12; i++){
    	current_command[i] = 0;
	}
}

/* **** ISR functions **** */
// handles the received command
void receive_isr() {
	char reading = RCREG1;
	buf_push(reading, INBUF); // Buffer incoming byte
	if(reading=='#'){	// if stop character is read
    	clear_current_command();
    	int i = 0;
    	while(1){
        	reading = buf_pop(INBUF);
        	int j = i;
        	if(i==11){	// i violates the biggest index
            	j=10;	// set to largest possible index
        	}
        	current_command[j] = reading;

        	if(reading == '#'){
            	handleCommandExecution();
            	break;
        	}
        	i++;
    	}
	}
}
// Sends next byte from output buffer if available. Disables transmitter if done.
void transmit_isr() {
	PIR1bits.TX1IF = 0;	// Acknowledge interrupt
	// If all bytes are transmitted, turn off transmission
	if (buf_isempty(OUTBUF)){
    	while(!TXSTA1bits.TRMT);
    	TXSTA1bits.TXEN = 0;
	}
	// Otherwise, send next byte
	else TXREG1 = buf_pop(OUTBUF);
}
// Interrupt handler for UART TX/RX, Timer0, PORTB change and ADC
__interrupt(high_priority)
void HandleInterrupt()
{
    

	if(PIR1bits.RC1IF){
   	 
    	if(RCSTA1bits.OERR){	// we did not encounter FERR, only check for OERR
        	RCSTA1bits.CREN = 0;	// clear and then set CREN to keep receiving errors.
        	Nop();
        	RCSTA1bits.CREN = 1;
    	}
   	 
    	receive_isr();
   	 
   	 
   	 
 
    	PIR1bits.RC1IF = 0;  	// Acknowledge interrupt
    	return;
	}
	//handle timer0 interrupt
	if(INTCONbits.T0IF){

    	preloadTimer();
    	handle_timer_event();

    	INTCONbits.T0IF = 0;
   	 
    	return;
	}
    	// Handle RB4 interrupt
	if(INTCONbits.RBIF){
    	if((!PORTBbits.RB4) && flag_started){
        	handle_b_press();
    	}

    	INTCONbits.RBIF = 0;
   	 
    	return;
	}

	// handle ADC result
	if(PIR1bits.ADIF){
    	handle_a_d_conversion_finished();
    	PIR1bits.ADIF = 0;
   	 
    	return;
	}
	// UART transmit interrupt
	if(PIR1bits.TX1IF){
    	transmit_isr();
    	return;
	}
	// ISR ...
}

// critical definitions for 115200 bps baud rate, using datasheet tables.
#define SPBRG_VAL (86)
void init_serial() {
	// SYNC = 0, BRGH = 1, BRG16 = 1. We are working on a board, not on a simulator.

	TXSTA1bits.TX9 = 0;	// No 9th bit
	TXSTA1bits.TXEN = 0;   // Transmission is disabled for the time being
	TXSTA1bits.SYNC = 0;
	TXSTA1bits.BRGH = 1;	// CHANGED BRGH since it is set to 0 for the simulator.
	RCSTA1bits.SPEN = 1;   // Enable serial port
	RCSTA1bits.RX9 = 0;	// No 9th bit
	RCSTA1bits.CREN = 1;   // Continuous reception
	BAUDCON1bits.BRG16 = 1;

	SPBRGH1 = (SPBRG_VAL >> 8) & 0xff;
	SPBRG1 = SPBRG_VAL & 0xff;
}

// All the necessary initializations for before program run
void init(){
	for(int i = 0 ; i < 4 ; i++){
    	for(int j = 0 ; j < 10;j++){
        	parked_places_ids[i][j]  = -1;
        	subscriptions[i][j]  	= -1;
    	}
	}

	TRISJ = 0;	// set as output
	TRISH = 0;	// set as output
	TRISB = 0b00010000; // only RB4 change is input
	TRISC = 0xBF;	// RC7 = 1, RC6 = 0 for serial communication
    


	//timer configuration
	T0CONbits.T08BIT = 0;	// 16 bit timer
	T0CONbits.T0CS = 0;		// internal instruction cycle clock selected
	T0CONbits.PSA = 0;		// prescaler assigned
	T0CONbits.T0PS = 0b100;	// precaler set to 32

	preloadTimer();
	INTCONbits.TMR0IE = 1;	// timer interrupts enabled
	INTCONbits.PEIE_GIEL = 1;	// peripheral interrupts

	//interrupt configuration
	RCONbits.IPEN=0;		// priority disabled
	INTCONbits.RBIE = 1;	// RB port change interrupt enabled

	//AD related stuff
	TRISHbits.RH4 = 1;
	ADCON0bits.CHS = 0b1100;	// analog channel selection (channel 12)
	ADCON1bits.VCFG0 = 0;	// voltage selection
	ADCON1bits.VCFG1 = 0;	// voltage
	ADCON1bits.PCFG = 0;	// A/D Port Configuration Control
	ADCON2bits.ADFM = 1;		// right justified
	ADCON2bits.ACQT = 0b111;		// A/D Acquisition Time Select bits
	ADCON2bits.ADCS = 0b110;		// A/D Conversion Clock Select bits
	PIE1bits.ADIE = 1;		// A/D Converter Interrupt enabled
	ADCON0bits.ADON = 1;	// AD converter on 

	//serial communication related stuff
	init_serial();

	enable_rxtx();
	T0CONbits.TMR0ON = 1;	// timer0 is on
	start_a_d_conversion();
	INTCONbits.GIE = 1;		// enable global interrupts
}

// this function handles the display in the 7 segment display to be updated.
void display(){
// if the go command is not received yet then do an early return, write nothing to the 7 segment display.
	if(!flag_started){
    	LATH = 0 ;
    	return;
	}
// display_flag_mode variable dictates whether we will display money or em?ty parking spaces.
	if(display_flag_mode){
    	//empty parking spaces
    	int current_digit;
//get the current empty space count where floor_display_index refers to the concerned floor. 
    	int current_empty_space = empty_spaces[floor_display_index];

//get the current empty space count?s digit that we will write and write that digit to the proper place in the 7 segment display.
    	if(digit_index_space == 0){
        	current_digit = current_empty_space % 10;  // Extract the units digit of the current empty space count
        	LATH = 0b1000; 				// Enable the rightmost digit on the display
        	LATJ = digits[current_digit];			// output the segment encoding for the current digit to LATJ
    	}else if(digit_index_space == 1){
        	current_digit = current_empty_space/10 % 10; // extract the tens digit
        	LATH = 0b100;				// enable the second-rightmost digit
        	LATJ = digits[current_digit];			// Output the current digit
    	}

    	digit_index_space = (digit_index_space + 1)%2 ; // Incr the digit idx for next refesh
	}else {
    	// display the money

	//very similar to empty places printing, we print the digit that we are concerned with.

    	int current_digit;
	// 7 segment display of total money, same logic as the2.
    	if(digit_index_money == 0){
        	current_digit = total_money % 10;
        	LATH = 0b1000;				// ones digit
        	LATJ = digits[current_digit];
    	}else if(digit_index_money == 1){
        	current_digit = total_money/10 % 10;                              
        	LATH = 0b100;				// Extract the tens digit
        	LATJ = digits[current_digit];                            // Output digit
    	}else if(digit_index_money == 2){
        	current_digit = total_money/100 % 10;	// Extract the hundreds digit
        	LATH = 0b10;					// Enable the second digit from left
        	LATJ = digits[current_digit];			//output digit
    	}else if(digit_index_money == 3){
        	current_digit = total_money/1000 % 10;	//extract the thousands digit
        	LATH = 0b1;					//enable leftmost digit
        	LATJ = digits[current_digit]; 			// Output digit
    	}

    	digit_index_money = (digit_index_money + 1)%4 ; // Incr. the digit idx for the next refresh, wrap around after 4 digits

	}
}
// ============================ //
//        	MAIN          	//
// ============================ //

void main()
{
	// first initialise the setup
	init();
	while(1){
// always repeat the display task, this prevents the flickering of the seven segment display. This display function does not use any variables that are used or manipulated in the interrupts thus there is no need for mutual exclusion locks.
    	display();
	}
	// Main ...
}


