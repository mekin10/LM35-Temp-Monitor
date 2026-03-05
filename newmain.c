/*
 * File:   newmain.c
 * Author: Mekin
 *
 * Created on November 27, 2025, 4:16 PM
 */

// CONFIG1H
#pragma config OSC = INTIO67        // Internal oscillator block, port function on RA6/7
#pragma config FCMEN = OFF          // Fail-Safe Clock Monitor disabled
#pragma config IESO = OFF           // Internal/External Oscillator Switchover disabled

// CONFIG2L
#pragma config PWRT = ON            // Power-up Timer enabled
#pragma config BOREN = OFF          // Brown-out Reset disabled

// CONFIG2H
#pragma config WDT = OFF            // Watchdog Timer disabled
#pragma config WDTPS = 128          // Watchdog Timer Postscale

// CONFIG3H
#pragma config CCP2MX = PORTC       // CCP2 input/output is multiplexed with RC1
#pragma config MCLRE = ON           // MCLR enabled

// CONFIG4L
#pragma config STVREN = ON          // Stack Overflow Reset enabled
          // Low-voltage programming disabled
            // Low-voltage programming disabled


#include <xc.h>
#include <stdio.h>
#include <stdint.h>

#define _XTAL_FREQ 8000000     // Using 8 MHz internal oscillator



// LCD Pins
#define RS LATDbits.LATD0
#define EN LATDbits.LATD1
#define D4 LATDbits.LATD2
#define D5 LATDbits.LATD3
#define D6 LATDbits.LATD4
#define D7 LATDbits.LATD5

void lcd_cmd(unsigned char);
void lcd_data(unsigned char);
void lcd_init(void);
void lcd_clear(void);
void lcd_print(char *str);

// LCD helper
void lcd_pulse() {
    EN = 1; __delay_ms(2);
    EN = 0; __delay_ms(2);
}

// Send command
void lcd_cmd(unsigned char cmd) {
    RS = 0;
    D4 = (cmd >> 4) & 1;
    D5 = (cmd >> 5) & 1;
    D6 = (cmd >> 6) & 1;
    D7 = (cmd >> 7) & 1;
    lcd_pulse();

    D4 = cmd & 1;
    D5 = (cmd >> 1) & 1;
    D6 = (cmd >> 2) & 1;
    D7 = (cmd >> 3) & 1;
    lcd_pulse();
}

// Send data
void lcd_data(unsigned char data) {
    RS = 1;
    D4 = (data >> 4) & 1;
    D5 = (data >> 5) & 1;
    D6 = (data >> 6) & 1;
    D7 = (data >> 7) & 1;
    lcd_pulse();

    D4 = data & 1;
    D5 = (data >> 1) & 1;
    D6 = (data >> 2) & 1;
    D7 = (data >> 3) & 1;
    lcd_pulse();
}

// LCD Init
void lcd_init() {
    TRISD = 0x00;   // All RD pins output
    __delay_ms(20);

    lcd_cmd(0x02);  // 4-bit
    lcd_cmd(0x28);  // 4-bit, 2-line
    lcd_cmd(0x0C);  // Display ON
    lcd_cmd(0x06);  // Increment
    lcd_cmd(0x01);  // Clear
}

void lcd_clear() {
    lcd_cmd(0x01);
}

void lcd_print(char *str) {
    while (*str)
        lcd_data(*str++);
}

// ADC Init for LM35
void adc_init() {
    ADCON1 = 0x0E; // AN0 analog
    ADCON2 = 0xA9; // Right justify, Fosc/8, 4TAD
    ADCON0 = 0x01; // Enable ADC on AN0
}

// Read ADC
unsigned int adc_read() {
    ADCON0bits.GO = 1;
    while (ADCON0bits.GO);
    return ((ADRESH << 8) + ADRESL);
}

void main(void) {

    OSCCON = 0x72;  // 8MHz internal clock

    TRISB = 0x00;   // All LEDs output
    LATB = 0x00;

    adc_init();
    lcd_init();

    char line1[20];
    char line2[20];

    while (1) {
        unsigned int adc = adc_read();

        // LM35 → 10mV per °C → ADC*(5000/1023) mV
        float temp = adc * 0.488;  // Approx. °C

        // LED control
        if (temp > 40.9) {
            LATBbits.LATB0 = 1; // RED
            LATBbits.LATB1 = 0;
            LATBbits.LATB2 = 0;
            sprintf(line2, "LED: RED ON    ");
        }
        else if (temp >= 15 && temp <= 40.9) {
            LATBbits.LATB0 = 0;
            LATBbits.LATB1 = 1; // GREEN
            LATBbits.LATB2 = 0;
            sprintf(line2, "LED: GREEN ON   ");
        }
        else {
            LATBbits.LATB0 = 0;
            LATBbits.LATB1 = 0;
            LATBbits.LATB2 = 1; // WHITE
            sprintf(line2, "LED: WHITE ON   ");
        }

        lcd_clear();

        sprintf(line1, "TEMP: %.1f C     ", temp);
        lcd_cmd(0x80);   // Row 1
        lcd_print(line1);

        lcd_cmd(0xC0);   // Row 2
        lcd_print(line2);

        __delay_ms(500);
    }
}


