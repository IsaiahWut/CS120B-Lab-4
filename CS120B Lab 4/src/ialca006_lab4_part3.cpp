/*        Your Name & E-mail: Isaiah Alcayde ialca006@ucr.edu

*          Discussion Section: 022

 *         Assignment: Lab 4  Exercise 3

 *         Exercise Description:

 *        

 *         I acknowledge all content contained herein, excluding template or example code, is my own original work.

 *

 *         Demo Link: 
}

 */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <util/delay.h>
#include "timerISR-4.h"

unsigned char SetBit(unsigned char x, unsigned char k, unsigned char b) {
  return (b ? (x | (0x01 << k)) : (x & ~(0x01 << k)) );
  // Set bit to 1 Set bit to 0
}

unsigned char GetBit(unsigned char x, unsigned char k) {
  return ((x & (0x01 << k)) != 0);
}
// Provided ADC functions
void ADC_init() {
  ADMUX = 0x40;
  ADCSRA = 0x87;
  ADCSRB = 0x00;
}

unsigned int ADC_read(unsigned char chnl){ // used when getting 0-1023 from an analog pin
//                                  ^^^^ unsigned char chnl selects which pin you're reading the analog signal from 
    ADMUX |= 0xFF & chnl;
    ADCSRA = ADCSRA | 0x40;
    while((ADCSRA >> 6)&0x01) {} 

    uint8_t low, high;

    low = ADCL;
    high = ADCH;

    return ((high << 8) | low);
}

// the last bit is used for decimal point - used for exercise 3
// 7 bits, last 8th bit is decimal point
int nums[17] = {0b0111111, // 0
                0b0000110, // 1
                0b1011011, // 2
                0b1001111, // 3 
                0b1100110, // 4
                0b1101101, // 5
                0b1111101, // 6
                0b0000111, // 7
                0b1111111, // 8
                0b1101111, // 9
                0b1110111, // a
                0b1111100, // b
                0b0111001, // c 
                0b1011110, // d
                0b1111001, // e
                0b1110001, // f 
                0b1000000  // -
                }; 

// global variables
int countdown = 9;
int timerCount = 0;
int buzzCounter = 0;
int lightVal = 500;

//TODO: complete outNum()
// cannot use old outNum function, we have 4 displays instead of 1
// need to take in number we want displayed and also which place it needs to be displayed
void outNum(int num, int place){
    unsigned char temp = nums[num]; // put our counter variable into the nums array to find the 8 proper bits
    
    // pins 3, 4, 12, 5, 6, 7, 13
    //      a, b, c,  d, e, f,  g
    // pins are not sequential, we need to write to PORTB individually
    unsigned char a = (temp >> 0) & 1; // isolating and finding the bit for A
    unsigned char b = (temp >> 1) & 1;
    unsigned char c = (temp >> 2) & 1;
    unsigned char d = (temp >> 3) & 1;
    unsigned char e = (temp >> 4) & 1;
    unsigned char f = (temp >> 5) & 1;
    unsigned char g = (temp >> 6) & 1;

    
    // port d is responsible for a, b, d, e, f
    // use set bit function to set each pin to its respective bit
    // port, the bit we want to change, the value we want
    // setting the number values to its respective wire to the correct LED spot
    PORTD = SetBit(PORTD, 3, a);
    PORTD = SetBit(PORTD, 4, b);
    PORTB = SetBit(PORTB, 4, c);
    PORTD = SetBit(PORTD, 5, d);
    PORTD = SetBit(PORTD, 6, e);
    PORTD = SetBit(PORTD, 7, f);
    PORTB = SetBit(PORTB, 5, g);

    // to light it up on all digits, we must interact with D4, D3, D2, D1
    // these are pins 9, 10, 11, 8 respectively
    // now we need to specify which digit we want to display in
    PORTB = PORTB | 0b00001111; // sets the D1 D2 D3 D4 to off, then we specify which digit we want displayed
    if(place == 1){ // if we want to specify D1, we want to make sure that it is 0 because that indicates displayability
      PORTB = SetBit(PORTB, 1, 0);
    }
    else if(place == 2){
      PORTB = SetBit(PORTB, 3, 0);
    }
    else if(place == 3){
      PORTB = SetBit(PORTB, 2, 0);
    }
    else if(place == 4){ // 
      PORTB = SetBit(PORTB, 0, 0);
    }
}

// display dashes function to display intiailization start
void DisplayDashes(){
  // only LED g must be lit up which is at pin 13,
  // to light it up on all digits, we must interact with D4, D3, D2, D1
  // these are pins 9, 10, 11, 8 respectively
  // setting these to 0 means they are displayable
  // setting 1 to A-G 7SD turns on the individual LED
  PORTB = (PORTB & 0b11000000) | 0b00100000; // turn on displayability and turn on the dash sign (g)
  PORTD = (PORTD & 0b00000100); // set everything off except buzzer
}

// counts down from 9 to 0 on the 4D7S display
void CountdownDisplay(){
  ADMUX = 0x42; // force channel 2 before reading
  unsigned int light = ADC_read(2); // read the photoresistor value at pin A2

  outNum(countdown, 4); // send in the countdown value to be displayed to outNum. specify 4 because we want the display in rightmost place D4
  if(light >= lightVal){
    timerCount++;
    if(timerCount >= 10){ // after 1 second has passed, begin counting down from 9
      timerCount = 0;
      countdown--;
    }
  }
}

// Provided map()
long map(long x, long in_min, long in_max, long out_min, long out_max) {
  return (x - in_min) * (out_max - out_min) / (in_max - in_min) + out_min;
}

void CallibrateDisplay(int potentiometer){
    outNum(map(potentiometer, 0, 1023, 1, 15), 1); // maps the range from 1 to 15 for how long the timer is
}

enum states {Start, Off, Wait, Countdown, Callibrate, Buzz} state; //TODO: finish the enum for the SM

int holdCount = 0; // keeps track of how long the button hold is
int startVal = 9; // saved callibration vaue, default will be 9
int callibrationVal = 9; // value shown on LHS during callibration mode display

void Tick() {
  // TODO: Implement your Tick Function
  ADMUX = 0x41; // force channel 1
  unsigned int potentiometer = ADC_read(1); // potentiometer is connected to A1, read channel 1

  switch(state){ // state transitions
    case Start:
      state = Off;
      break;
    case Off:
      if((PINC >> 0) & 0x01){ // if button press move to wait
        holdCount = 0;
        state = Wait;
      }
      else{ // no button press
        state = Off;
      }
      break;
    case Wait:
      if((PINC >> 0) & 0x01){ // button still held
        holdCount++; // keeps track of how long button is being held
        state = Wait; // stay here until button released
      }
      else{
        // button released
        if(holdCount >= 20){ // if held for more than 2 seconds, move into callibration state
          holdCount = 0;
          state = Callibrate;
        }
        else{ // short release, move into Countdown state
          holdCount = 0; // reset holdCount timer
          countdown = startVal;  // assign callibration variable if it was updated
          timerCount = 0;
          state = Countdown;
        }
      }
      break;
    case Countdown:
      // only one condition here, if button is released then we start countdown from 9
      if(countdown <= 0){ // if countdown is finished, move into buzz state
        buzzCounter = 0;
        state = Buzz;
      }
      else{//if coutndown not done yet, then just stay here
        state = Countdown;
      }
      break;
      // ------------------------------------------------------------
    case Callibrate:
      if((PINC >> 0) & 0x01){ // if button is held in callibration state, move back to off state
        holdCount++;
        state = Callibrate;
      }
      else{
        if(holdCount >= 20){ // if button is held for more than 2 seconds, time to move back to off state out of callibration
          // also assign the callibration val to the start value since we are moving out now
          holdCount = 0;
          startVal = callibrationVal;
          state = Off;
        }
        else{ // if button not being touched, then we are callibrating right now, stay here
          state = Callibrate;
        }
      }
      break;
      // ------------------------------------------------------------
    case Buzz:
      // transition to Off state after one second has passed
      if(buzzCounter >= 10){ // if one second has passed, move back to off state 10 * 100ms = 1 second
        buzzCounter = 0;
        state = Off;
      }
      else{
        state = Buzz;
      }
      break;
    default:
      state = Start;
      break;
  } // state transitions

  switch(state){ // state actions
    case Off:
      DisplayDashes();
      // set buzzer to off
      PORTD = SetBit(PORTD, 2, 0); // turn buzzer off
      break;
    case Wait:
      break;
    case Countdown:
      // begin countdown 
      CountdownDisplay();
      break;

    case Callibrate: // callibration state actions
      CallibrateDisplay(potentiometer); // displays the callibration value on the LHS of the display 
      // also assign the value 
      // the value should be set to callibration val, at the end callibration val is set to startVal
      callibrationVal = map(potentiometer, 0, 1023, 1, 15);
      break;

    case Buzz:
      // buzzer is on
      PORTD = SetBit(PORTD, 2, 1); // turn buzzer on
      buzzCounter++;
      break;
    default:
      break;
  } // state actions
}

int main(void){
  // TODO: Initialize your I/O pins
  // port c has buzzer, potentiometer, and button
  DDRC = 0x00;  // initialize analog inputs
  PORTC = 0b00000111; // button and potentiometer connected at A0, A1, respectively, A2 is the photoresistor

  // initialize outputs
  // buzzer at 2, 4D7S [3 =  (a), 4 = (b), 5 = d, 6 = e, 7 = f]
  DDRD = 0b11111100;
  PORTD = 0b00000000;

  // initialize outputs (2nd half of 4D7S)
  // 8 = D1, 9 = D4, 10 = D3, 11 = D2, 12 = c, 13 = g
  DDRB = 0b00111111;
  PORTB = 0b00001111;

  ADC_init();
  TimerSet(100); // set 100ms period
  TimerOn(); // turn on timer
  while (1){
    Tick(); // Execute one synchSM tick
    while (!TimerFlag){} // Wait for SM period
    TimerFlag = 0;
  }
  return 0;
}