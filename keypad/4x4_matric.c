#include <xc.h>
#include <stdio.h>

#define _XTAL_FREQ 20000000

// CONFIGURATION BITS
#pragma config FOSC = HS
#pragma config WDTE = OFF
#pragma config PWRTE = ON
#pragma config BOREN = ON
#pragma config LVP = OFF
#pragma config CPD = OFF
#pragma config WRT = OFF
#pragma config CP = OFF

// LCD CONNECTIONS
#define RS RB0
#define EN RB1

// LCD FUNCTIONS
void lcd_pulse()
{
    EN = 1;
    __delay_ms(2);
    EN = 0;
    __delay_ms(2);
}

void lcd_nibble(unsigned char data)
{
    PORTB = (PORTB & 0x0F) | (data & 0xF0);
    lcd_pulse();
}

void lcd_cmd(unsigned char cmd)
{
    RS = 0;
    lcd_nibble(cmd);
    lcd_nibble(cmd << 4);
    __delay_ms(2);
}

void lcd_data(unsigned char data)
{
    RS = 1;
    lcd_nibble(data);
    lcd_nibble(data << 4);
}

void lcd_string(const char *str)
{
    while(*str)
    {
        lcd_data(*str++);
    }
}

void lcd_init()
{
    __delay_ms(20);

    RS = 0;
    EN = 0;

    lcd_nibble(0x30);
    __delay_ms(5);
    lcd_nibble(0x30);
    __delay_ms(2);
    lcd_nibble(0x30);
    lcd_nibble(0x20);

    lcd_cmd(0x28);
    lcd_cmd(0x0C);
    lcd_cmd(0x06);
    lcd_cmd(0x01);

    __delay_ms(2);
}

// 4x4 KEYPAD
char keypad()
{
    char keys[4][4] =
    {
        {'C','0','=','+'},
        {'1','2','3','-'},
        {'4','5','6','*'},
        {'7','8','9','/'}
    };

    unsigned char row, col;

    for(row = 0; row < 4; row++)
    {
        PORTD = (0x0F & ~(1 << row));

        __delay_ms(5);

        for(col = 0; col < 4; col++)
        {
            if(!(PORTD & (1 << (col + 4))))
            {
                __delay_ms(30);

                if(!(PORTD & (1 << (col + 4))))
                {
                    while(!(PORTD & (1 << (col + 4))));

                    return keys[row][col];
                }
            }
        }
    }

    return 0;
}

// MAIN PROGRAM
void main()
{
    long num1 = 0;
    long num2 = 0;
    long result = 0;

    char op = 0;
    char key;

    char buffer[17];

    unsigned char state = 0;

    ADCON1 = 0x06;

    TRISB = 0x00;
    TRISD = 0xF0;

    PORTB = 0x00;
    PORTD = 0x0F;

    lcd_init();

    lcd_cmd(0x80);
    lcd_string("CALCULATOR");
    lcd_cmd(0xC0);
    lcd_string("READY...");
    __delay_ms(1500);

    lcd_cmd(0x01);

    while(1)
    {
        key = keypad();

        if(key == 0)
            continue;

        // CLEAR
        if(key == 'C')
        {
            num1 = 0;
            num2 = 0;
            result = 0;
            op = 0;
            state = 0;

            lcd_cmd(0x01);
            continue;
        }

        // NUMBER INPUT
        if(key >= '0' && key <= '9')
        {
            if(state == 0)
            {
                num1 = num1 * 10 + (key - '0');
            }
            else if(state == 1)
            {
                num2 = num2 * 10 + (key - '0');
            }
            else
            {
                continue;
            }

            lcd_cmd(0x01);

            sprintf(buffer, "%ld", num1);
            lcd_string(buffer);

            if(op != 0)
            {
                lcd_data(' ');
                lcd_data(op);
                lcd_data(' ');

                sprintf(buffer, "%ld", num2);
                lcd_string(buffer);
            }
        }

        // OPERATOR INPUT
        else if(key == '+' || key == '-' ||
                key == '*' || key == '/')
        {
            if(state == 0)
            {
                op = key;
                state = 1;

                lcd_cmd(0x01);

                sprintf(buffer, "%ld", num1);
                lcd_string(buffer);

                lcd_data(' ');
                lcd_data(op);
                lcd_data(' ');
            }
        }

        // EQUAL OPERATION
        else if(key == '=')
        {
            if(state == 1)
            {
                if(op == '+')
                    result = num1 + num2;

                else if(op == '-')
                    result = num1 - num2;

                else if(op == '*')
                    result = num1 * num2;

                else if(op == '/')
                {
                    if(num2 == 0)
                    {
                        lcd_cmd(0x01);
                        lcd_string("DIVIDE BY ZERO");
                        state = 2;
                        continue;
                    }

                    result = num1 / num2;
                }

                lcd_cmd(0x01);

                lcd_string("RESULT:");

                lcd_cmd(0xC0);

                sprintf(buffer, "%ld", result);
                lcd_string(buffer);

                state = 2;
            }
        }
    }
}