/*
 * File:   main.c
 * Author: Omkar
 *
 * Created on 25 March, 2026, 9:29 AM
 */


#include <xc.h>
#include <string.h>

#include "clcd.h"
#include "digital_keypad.h"
#include "adc.h"
#include "ds1307.h"
#include "i2c.h"
#include "helper.h"
#include "external_eeprom.h"
#include "timers.h"
#include "uart.h"

#pragma config WDTE = OFF
#pragma config FOSC = HS

#define _XTAL_FREQ 20000000

char *gear[] = {"GN","GR","G1","G2","G3","G4"};
unsigned char screen_flag = DASH_BOARD;
unsigned char reset_flag = RESET_NOTHING;

static void init_config(void)
{
    init_i2c(100000);
    init_ds1307();
    init_digital_keypad();
    init_clcd();
    init_adc();
    init_timer2();
    init_uart(9600);
    PEIE = 1;
    GIE  = 1;
}

void main(void)
{
    ADCON1 = 0x0E;

    unsigned char speed = 0;
    unsigned char key;
    unsigned char gr = 2;
    unsigned char long_press_lock = 0;
    char event[3] = "ON";

    init_config();
    clear_screen();

    while(1)
    {
        speed = (unsigned char)(read_adc(CHANNEL0) / 10);
        if(speed > 99) speed = 99;

        key = read_digital_keypad(STATE);

        if(key == ALL_RELEASED)
            long_press_lock = 0;

        __delay_ms(10);

        if(key == SW1)
        {
            strcpy(event, "C ");
            log_event(event, speed);
        }
        else if(key == SW2)
        {
            if(gr < 5) gr++;
            strcpy(event, gear[gr]);
            log_event(event, speed);
        }
        else if(key == SW3)
        {
            if(gr > 0) gr--;
            strcpy(event, gear[gr]);
            log_event(event, speed);
        }
        else if((key == SW4 || key == SW5) && screen_flag == DASH_BOARD)
        {
            screen_flag = PASSWORD_SCREEN;
            reset_flag  = RESET_PASSWORD;

            clear_screen();
            clcd_print("Enter Password", LINE1(0));
            clcd_write(DISP_ON_AND_CURSOR_ON, 0);

            TMR2ON = 1;
        }

        switch(screen_flag)
        {
            case DASH_BOARD:
                display_dashboard(event, speed);
                break;

            case PASSWORD_SCREEN:
                switch(check_password(key, reset_flag))
                {
                    case RETURN_BACK:
                        screen_flag = DASH_BOARD;
                        clear_screen();
                        clcd_write(DISP_ON_AND_CURSOR_OFF, 0);
                        TMR2ON = 0;
                        break;

                    case RETURN_SUCCESS:
                        screen_flag = MENU_FLAG;
                        reset_flag  = RESET_MENU;
                        clear_screen();
                        clcd_write(DISP_ON_AND_CURSOR_OFF, 0);
                        TMR2ON = 0;
                        break;
                }
                break;

            case MENU_FLAG:
            {
                static unsigned char menu_index;

                menu_index = menu_screen(reset_flag, key);
                
                if(key == SW6)
                {
                    screen_flag = DASH_BOARD;
                    reset_flag  = RESET_NOTHING;

                    clear_screen();
                    break;
                }

                if((key == L_SW4 || key == L_SW5) && long_press_lock == 0)
                {
                    long_press_lock = 1;

                    switch(menu_index)
                    {
                        case 0: screen_flag = VIEW_LOG; break;
                        case 1: screen_flag = CLEAR_LOG; reset_flag=RESET_CLEAR_LOG; break;
                        case 2: screen_flag = DOWNLOAD_LOG; reset_flag = RESET_DOWNLOAD_LOG; break;
                        case 3: screen_flag = SET_TIME; reset_flag= RESET_SET_TIME; break;
                        case 4: screen_flag = CHANGE_PASSWORD; reset_flag = RESET_CHANGE_PASSWORD; break;
                    }

                    clear_screen();
                }
            }
            break;

            case VIEW_LOG:
                view_log_screen(key, reset_flag);
                if((key == L_SW4 || key == L_SW5) && long_press_lock == 0)
                {
                    long_press_lock = 1;
                    screen_flag = MENU_FLAG;
                    reset_flag  = RESET_MENU;
                    clear_screen();
                }
                clcd_print("VIEW LOG        ", LINE1(0));
                break;

            case CLEAR_LOG:
            {
                static unsigned char done = 0;

                if(done == 0)
                {
                    clear_log_screen(key);
                    done = 1;
                }

                if((key == L_SW4 || key == L_SW5) && long_press_lock == 0)
                {
                    long_press_lock = 1;
                    done = 0;
                    screen_flag = MENU_FLAG;
                    reset_flag = RESET_MENU;
                    clear_screen();
                }
                break;
            }

            case DOWNLOAD_LOG:
                download_log_screen(key, reset_flag);
                if((key == L_SW4 || key == L_SW5) && long_press_lock == 0)
                {
                    long_press_lock = 1;
                    screen_flag = MENU_FLAG;
                    reset_flag  = RESET_MENU;
                    clear_screen();
                }
                clcd_print("DOWNLOAD LOG    ", LINE1(0));
                break;

            case SET_TIME:
                set_time_screen(key, reset_flag);
                if((key == L_SW4 || key == L_SW5) && long_press_lock == 0)
                {
                    long_press_lock = 1;
                    screen_flag = MENU_FLAG;
                    reset_flag  = RESET_MENU;
                    clear_screen();
                }
                clcd_print("SET TIME        ", LINE1(0));
                break;

            case CHANGE_PASSWORD:
                change_password_screen(key, reset_flag);
                if((key == L_SW4 || key == L_SW5) && long_press_lock == 0)
                {
                    long_press_lock = 1;
                    screen_flag = MENU_FLAG;
                    reset_flag  = RESET_MENU;
                    clear_screen();
                }
                clcd_print("CHANGE PASSWORD ", LINE1(0));
                break;
        }

        reset_flag = RESET_NOTHING;
    }
}