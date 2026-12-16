#include <xc.h>
#include <stdio.h>
#include <stdlib.h>

// Configuration Bits
#pragma config FOSC = HS        // High-Speed Crystal/Resonator
#pragma config WDTE = OFF       // Watchdog Timer Disabled
#pragma config PWRTE = ON       // Power-up Timer Enabled
#pragma config BOREN = ON       // Brown-out Reset Enabled
#pragma config LVP = OFF        // Low-Voltage Programming Disabled
#pragma config CPD = OFF        // Data EEPROM Memory Code Protection Off
#pragma config WRT = OFF        // Flash Program Memory Write Enable Off
#pragma config CP = OFF         // Flash Program Memory Code Protection Off

#define _XTAL_FREQ 20000000     // 20MHz Crystal Frequency

// LCD Pin Definitions (Matched to Schematic)
#define RS RB0
#define EN RB1
#define D4 RB2
#define D5 RB3
#define D6 RB4
#define D7 RB5

// Keypad Pin Definitions (Matched to Schematic)
#define ROW_A RD0
#define ROW_B RD1
#define ROW_C RD2
#define ROW_D RD3
#define COL_1 RD4
#define COL_2 RD5
#define COL_3 RD6
#define COL_4 RD7

// --- LCD Functions ---
void Lcd_Port(char a) {
    D4 = (a & 1) ? 1 : 0;
    D5 = (a & 2) ? 1 : 0;
    D6 = (a & 4) ? 1 : 0;
    D7 = (a & 8) ? 1 : 0;
}

void Lcd_Cmd(char a) {
    RS = 0;
    Lcd_Port(a >> 4);
    EN = 1; __delay_ms(2); EN = 0;
    Lcd_Port(a & 0x0F);
    EN = 1; __delay_ms(2); EN = 0;
}

void Lcd_Clear(void) {
    Lcd_Cmd(0x01);
    __delay_ms(2);
}

void Lcd_Set_Cursor(char row, char col) {
    char temp = (row == 1) ? (0x80 + col - 1) : (0xC0 + col - 1);
    Lcd_Cmd(temp);
}

void Lcd_Init(void) {
    TRISB = 0x00; // Set PORTB as output
    PORTB = 0x00;
    __delay_ms(20);
    Lcd_Cmd(0x02); // 4-bit initialization
    Lcd_Cmd(0x28); // 2 lines, 5x7 matrix
    Lcd_Cmd(0x0C); // Display ON, Cursor OFF
    Lcd_Cmd(0x06); // Increment cursor
    Lcd_Clear();
}

void Lcd_Write_Char(char a) {
    RS = 1;
    Lcd_Port(a >> 4);
    EN = 1; __delay_us(50); EN = 0;
    Lcd_Port(a & 0x0F);
    EN = 1; __delay_us(50); EN = 0;
}

void Lcd_Write_String(const char *a) {
    for (int i = 0; a[i] != '\0'; i++)
        Lcd_Write_Char(a[i]);
}

// --- Keypad Functions ---
void Keypad_Init(void) {
    TRISD = 0xF0; // RD0-RD3 (Rows) as Output, RD4-RD7 (Cols) as Input
    PORTD = 0x00;
}

char Keypad_Scan(void) {
    // Scan Row A (7, 8, 9, /)
    ROW_A = 1; ROW_B = 0; ROW_C = 0; ROW_D = 0;
    __delay_us(50);
    if (COL_1) { while(COL_1); return '7'; }
    if (COL_2) { while(COL_2); return '8'; }
    if (COL_3) { while(COL_3); return '9'; }
    if (COL_4) { while(COL_4); return '/'; }

    // Scan Row B (4, 5, 6, *)
    ROW_A = 0; ROW_B = 1; ROW_C = 0; ROW_D = 0;
    __delay_us(50);
    if (COL_1) { while(COL_1); return '4'; }
    if (COL_2) { while(COL_2); return '5'; }
    if (COL_3) { while(COL_3); return '6'; }
    if (COL_4) { while(COL_4); return '*'; }

    // Scan Row C (1, 2, 3, -)
    ROW_A = 0; ROW_B = 0; ROW_C = 1; ROW_D = 0;
    __delay_us(50);
    if (COL_1) { while(COL_1); return '1'; }
    if (COL_2) { while(COL_2); return '2'; }
    if (COL_3) { while(COL_3); return '3'; }
    if (COL_4) { while(COL_4); return '-'; }

    // Scan Row D (ON/C, 0, =, +)
    ROW_A = 0; ROW_B = 0; ROW_C = 0; ROW_D = 1;
    __delay_us(50);
    if (COL_1) { while(COL_1); return 'C'; }
    if (COL_2) { while(COL_2); return '0'; }
    if (COL_3) { while(COL_3); return '='; }
    if (COL_4) { while(COL_4); return '+'; }

    return 0; // No key pressed
}

// --- Main Calculator Logic ---
void main(void) {
    Lcd_Init();
    Keypad_Init();

    long num1 = 0, num2 = 0, result = 0;
    char op = 0;
    char key;
    char buffer[16];
    unsigned char state = 0; // 0 = entering num1, 1 = entering num2

    Lcd_Set_Cursor(1, 1);
    Lcd_Write_String("Calculator Ready");
    __delay_ms(1000);
    Lcd_Clear();

    while (1) {
        key = Keypad_Scan();
        if (key != 0) {
            // Clear / Reset ('ON/C' button)
            if (key == 'C') {
                num1 = 0; num2 = 0; result = 0; op = 0; state = 0;
                Lcd_Clear();
            }
            // Number pressed (0-9)
            else if (key >= '0' && key <= '9') {
                if (state == 0) {
                    num1 = (num1 * 10) + (key - '0');
                } else {
                    num2 = (num2 * 10) + (key - '0');
                }
                Lcd_Write_Char(key);
            }
            // Operator pressed (+, -, *, /)
            else if (key == '+' || key == '-' || key == '*' || key == '/') {
                if (state == 0) {
                    op = key;
                    state = 1;
                    Lcd_Write_Char(key);
                }
            }
            // Equals pressed (=)
            else if (key == '=') {
                Lcd_Set_Cursor(2, 1);
                if (op == '/' && num2 == 0) {
                    Lcd_Write_String("Error: Div by 0");
                } else {
                    switch (op) {
                        case '+': result = num1 + num2; break;
                        case '-': result = num1 - num2; break;
                        case '*': result = num1 * num2; break;
                        case '/': result = num1 / num2; break;
                        default:  result = num1; break;
                    }
                    sprintf(buffer, "= %ld", result);
                    Lcd_Write_String(buffer);
                }
                // Reset variables for next calculation after displaying result
                num1 = 0; num2 = 0; op = 0; state = 0;
            }
        }
    }
}