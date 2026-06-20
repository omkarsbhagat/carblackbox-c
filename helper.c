#include <xc.h>
#include <string.h>
#include "clcd.h"
#include "digital_keypad.h"
#include "adc.h"
#include "ds1307.h"
#include "i2c.h"
#include "helper.h"
#include "external_eeprom.h"
#include "uart.h"

unsigned char clock_reg[3];
char time[7];
char log[11];

unsigned char pos = 0;
unsigned char log_count = 0;

unsigned char return_time = 5;
unsigned char secs;
extern unsigned char screen_flag;
unsigned char swd_pwd[4] = {'1','1','1','1'};

extern unsigned char reset_flag;
char *menu[] = {"VIEW LOG","CLEAR LOG","DOWNLOAD LOG","SET TIME","CHANGE PWD"};

static void get_time(void)
{
    clock_reg[0] = read_ds1307(HOUR_ADDR);
    clock_reg[1] = read_ds1307(MIN_ADDR);
    clock_reg[2] = read_ds1307(SEC_ADDR);

    time[0] = ((clock_reg[0] >> 4) & 0x03) + '0';
    time[1] = (clock_reg[0] & 0x0F) + '0';

    time[2] = ((clock_reg[1] >> 4) & 0x07) + '0';
    time[3] = (clock_reg[1] & 0x0F) + '0';

    time[4] = ((clock_reg[2] >> 4) & 0x07) + '0';
    time[5] = (clock_reg[2] & 0x0F) + '0';

    time[6] = '\0';
}

void display_dashboard(unsigned char event[], unsigned char speed)
{
    clcd_print("TIME      EVT SP", LINE1(0));

    get_time();

    clcd_putch(time[0], LINE2(0));
    clcd_putch(time[1], LINE2(1));
    clcd_putch(':', LINE2(2));

    clcd_putch(time[2], LINE2(3));
    clcd_putch(time[3], LINE2(4));
    clcd_putch(':', LINE2(5));

    clcd_putch(time[4], LINE2(6));
    clcd_putch(time[5], LINE2(7));

    clcd_print(event, LINE2(10));

    clcd_putch(speed / 10 + '0', LINE2(14));
    clcd_putch(speed % 10 + '0', LINE2(15));
}

void log_event(unsigned char *event, unsigned char speed)
{
    unsigned char i;
    unsigned char addr = pos * 10;

    get_time();

    for(i = 0; i < 6; i++)
        write_external_eeprom(addr + i, time[i]);

    write_external_eeprom(addr + 6, event[0]);
    write_external_eeprom(addr + 7, event[1]);

    write_external_eeprom(addr + 8, (speed / 10) + '0');
    write_external_eeprom(addr + 9, (speed % 10) + '0');

    pos++;
    if(pos >= 10)
        pos = 0;

    if(log_count < 10)
        log_count++;
}

unsigned char check_password(unsigned char key, unsigned char reset_flag)
{
    static unsigned char user_pwd[4];
    static unsigned char attempt = 1;
    static unsigned char i = 0;

    if(reset_flag == RESET_PASSWORD)
    {
        attempt = 3;
        i = 0;
        return_time = 5;
        key = 0;
    }

    if(key == SW4 && i < 4)
    {
        user_pwd[i] = '1';
        i++;
        clcd_putch('*', LINE2(i + 4));
        return_time = 5;
    }
    else if(key == SW5 && i < 4)
    {
        user_pwd[i] = '0';
        i++;
        clcd_putch('*', LINE2(i + 4));
        return_time = 5;
    }

    if(return_time == 0)
    {
        return RETURN_BACK;
    }

    if(i == 4)
    {
        if(strncmp(user_pwd, swd_pwd, 4) == 0)
        {
            clear_screen();
            clcd_write(DISP_ON_AND_CURSOR_OFF, 0);
            clcd_print("LOGIN SUCCESS", LINE1(0));
            __delay_ms(1500);
            TMR2ON = 0;
            return RETURN_SUCCESS;
        }
        else
        {
            attempt--;

            if(attempt == 0)
            {
                clear_screen();
                clcd_write(DISP_ON_AND_CURSOR_OFF, 0);
                clcd_print("YOU ARE LOCKED", LINE1(0));
                clcd_print("WAIT FOR ", LINE2(0));
                TMR2ON = 1;
                secs = 60;

                while(secs != 0)
                {
                    clcd_putch(secs / 10 + '0', LINE2(9));
                    clcd_putch(secs % 10 + '0', LINE2(10));
                }

                clcd_print("secs", LINE2(12));
                attempt = 3;
            }
            else
            {
                clear_screen();
                clcd_write(DISP_ON_AND_CURSOR_OFF, 0);
                clcd_print("WRONG PASSWORD", LINE1(0));
                clcd_print("ATTEMPTS LEFT", LINE2(0));
                clcd_putch(attempt + '0', LINE2(14));
                __delay_ms(1500);
            }

            clear_screen();
            clcd_write(DISP_ON_AND_CURSOR_ON, 0);
            clcd_print("ENTER PASSWORD", LINE1(0));
            i = 0;
            return_time = 5;
        }
    }
}

unsigned char menu_screen(unsigned char reset_flag, unsigned char key)
{
    static unsigned char menu_pos;
    static unsigned char select_pos;

    static unsigned char prev_menu = 255;
    static unsigned char prev_select = 255;

    if(reset_flag == RESET_MENU)
    {
        menu_pos = 0;
        select_pos = 1;
        prev_menu = 255;
        prev_select = 255;
    }

    if(key == L_SW4 || key == L_SW5)
    {
        return (select_pos == 1) ? menu_pos : (menu_pos + 1);
    }

    if(key == SW4)
    {
        if(select_pos < 2)
            select_pos++;
        else
        {
            if(menu_pos < 4)
                menu_pos++;
            else
                menu_pos = 0;
        }
    }
    else if(key == SW5)
    {
        if(select_pos > 1)
            select_pos--;
        else
        {
            if(menu_pos > 0)
                menu_pos--;
            else
                menu_pos = 4;
        }
    }

    if(menu_pos != prev_menu || select_pos != prev_select)
    {
        clear_screen();

        if(select_pos == 1)
        {
            clcd_putch('*', LINE1(0));
            clcd_putch(' ', LINE2(0));

            clcd_print(menu[menu_pos], LINE1(2));

            if(menu_pos < 4)
                clcd_print(menu[menu_pos + 1], LINE2(2));
            else
                clcd_print("                ", LINE2(2));
        }
        else
        {
            clcd_putch(' ', LINE1(0));
            clcd_putch('*', LINE2(0));

            clcd_print(menu[menu_pos], LINE1(2));

            if(menu_pos < 4)
                clcd_print(menu[menu_pos + 1], LINE2(2));
            else
                clcd_print("                ", LINE2(2));
        }

        prev_menu = menu_pos;
        prev_select = select_pos;
    }

    return (select_pos == 1) ? menu_pos : (menu_pos + 1);
}

void view_log_screen(unsigned char key, unsigned char reset_flag)
{
    static unsigned char index = 0;
    static unsigned char key_lock = 0;
    static unsigned char first_time = 1;

    unsigned char i;
    unsigned int addr;

    if(reset_flag == RESET_VIEW_LOG)
    {
        index = 0;
        key_lock = 0;
        first_time = 1;
        clear_screen();
    }

    if(key == L_SW4 || key == L_SW5)
    {
        screen_flag = MENU_FLAG;
        reset_flag = RESET_MENU;
        clear_screen();
        return;
    }

    if(log_count == 0)
    {
        if(first_time)
        {
            clear_screen();
            clcd_print("NO LOGS FOUND", LINE1(0));
            clcd_print("                ", LINE2(0));
            first_time = 0;
        }

        if(key == ALL_RELEASED)
            key_lock = 0;

        if((key == L_SW4 || key == L_SW5) && key_lock == 0)
        {
            key_lock = 1;
            screen_flag = MENU_FLAG;
            reset_flag = RESET_MENU;
            clear_screen();
        }

        return;
    }

    if(key == ALL_RELEASED)
        key_lock = 0;

    if(key_lock == 0)
    {
        if(key == SW4)
        {
            if(index < (log_count - 1))
                index++;
            key_lock = 1;
            first_time = 1;
        }
        else if(key == SW5)
        {
            if(index > 0)
                index--;
            key_lock = 1;
            first_time = 1;
        }
    }

    if(first_time)
    {
        clear_screen();

        addr = index * 10;

        for(i = 0; i < 10; i++)
            log[i] = read_external_eeprom(addr + i);

        clcd_print("TIME   EVT SP ", LINE1(0));

        clcd_putch(log[0], LINE2(0));
        clcd_putch(log[1], LINE2(1));
        clcd_putch(':', LINE2(2));

        clcd_putch(log[2], LINE2(3));
        clcd_putch(log[3], LINE2(4));
        clcd_putch(':', LINE2(5));

        clcd_putch(log[4], LINE2(6));
        clcd_putch(log[5], LINE2(7));

        clcd_putch(log[6], LINE2(9));
        clcd_putch(log[7], LINE2(10));

        clcd_putch(log[8], LINE2(13));
        clcd_putch(log[9], LINE2(14));

        first_time = 0;
    }
}

void clear_log_screen(unsigned char key)
{
    unsigned char i;

    for(i = 0; i < 100; i++)
    {
        write_external_eeprom(i, 0xFF);
        __delay_ms(10);
    }

    log_count = 0;
    pos = 0;

    clcd_print("LOGS CLEARED", LINE1(0));

    if(key == L_SW4 || key == L_SW5)
    {
        screen_flag = MENU_FLAG;
        reset_flag = RESET_MENU;
        clear_screen();
        return;
    }
}

void download_log_screen(unsigned char key, unsigned char reset_flag)
{
    static unsigned char done = 0;
    unsigned char i, j;
    unsigned int addr;

    if(reset_flag == RESET_DOWNLOAD_LOG)
    {
        done = 0;
        clear_screen();
    }

    if(key == L_SW4 || key == L_SW5)
    {
        screen_flag = MENU_FLAG;
        reset_flag = RESET_MENU;
        clear_screen();
        return;
    }

    if(done == 0)
    {
        clear_screen();

        if(log_count == 0)
        {
            clcd_print("NO LOGS", LINE1(0));
            puts("No logs found\r\n");
            done = 1;
            return;
        }

        clcd_print("DOWNLOADING...", LINE1(0));

        puts("\r\n--- LOG DATA ---\r\n");

        for(i = 0; i < log_count; i++)
        {
            addr = i * 10;

            for(j = 0; j < 10; j++)
                log[j] = read_external_eeprom(addr + j);

            putchar(log[0]);
            putchar(log[1]);
            putchar(':');

            putchar(log[2]);
            putchar(log[3]);
            putchar(':');

            putchar(log[4]);
            putchar(log[5]);
            putchar(' ');

            putchar(log[6]);
            putchar(log[7]);
            putchar(' ');

            putchar(log[8]);
            putchar(log[9]);

            puts("\r\n");
        }

        puts("----------------\r\n");

        clcd_print("DONE", LINE2(0));

        done = 1;
    }

    if(key == L_SW4 || key == L_SW5)
    {
        screen_flag = MENU_FLAG;
        reset_flag = RESET_MENU;
        clear_screen();
    }
}

void change_password_screen(unsigned char key, unsigned char reset_flag)
{
    static unsigned char pwd[4];
    static unsigned char i = 0;
    static unsigned char key_lock = 0;

    if(reset_flag == RESET_CHANGE_PASSWORD)
    {
        i = 0;
        key_lock = 0;
        clear_screen();
        clcd_print("NEW PASSWORD", LINE1(0));
    }

    if(key == ALL_RELEASED)
        key_lock = 0;

    if((key == L_SW4 || key == L_SW5) && key_lock == 0)
    {
        key_lock = 1;
        screen_flag = MENU_FLAG;
        reset_flag = RESET_MENU;
        clear_screen();
        return;
    }

    if(key_lock == 0)
    {
        if(key == SW4 && i < 4)
        {
            pwd[i++] = '1';
            clcd_putch('*', LINE2(i+4));
            key_lock = 1;
        }
        else if(key == SW5 && i < 4)
        {
            pwd[i++] = '0';
            clcd_putch('*', LINE2(i+4));
            key_lock = 1;
        }
    }

    if(i == 4)
    {
        unsigned char j;

        for(j = 0; j < 4; j++)
        {
            swd_pwd[j] = pwd[j];
        }

        clear_screen();
        clcd_print("PWD CHANGED", LINE1(0));
        __delay_ms(1000);

        screen_flag = MENU_FLAG;
        reset_flag = RESET_MENU;
        clear_screen();
    }
}

void set_time_screen(unsigned char key, unsigned char reset_flag)
{
    static unsigned char hh, mm, ss;
    static unsigned char field = 0;
    static unsigned char first = 1;

    if(reset_flag == RESET_SET_TIME)
    {
        unsigned char temp;

        temp = read_ds1307(HOUR_ADDR);
        hh = ((temp >> 4) * 10) + (temp & 0x0F);

        temp = read_ds1307(MIN_ADDR);
        mm = ((temp >> 4) * 10) + (temp & 0x0F);

        temp = read_ds1307(SEC_ADDR);
        ss = ((temp >> 4) * 10) + (temp & 0x0F);

        field = 0;
        first = 1;
        clear_screen();
    }

    if(key == L_SW4 || key == L_SW5)
    {
        write_ds1307(HOUR_ADDR, ((hh/10)<<4) | (hh%10));
        write_ds1307(MIN_ADDR,  ((mm/10)<<4) | (mm%10));
        write_ds1307(SEC_ADDR,  ((ss/10)<<4) | (ss%10));

        screen_flag = MENU_FLAG;
        reset_flag = RESET_MENU;
        clear_screen();
        return;
    }

    if(key == SW4)
    {
        if(field == 0) hh = (hh + 1) % 24;
        else if(field == 1) mm = (mm + 1) % 60;
        else ss = (ss + 1) % 60;

        first = 1;
    }

    if(key == SW5)
    {
        field = (field + 1) % 3;
    }

    if(first)
    {
        clear_screen();

        clcd_print("SET TIME", LINE1(0));

        clcd_putch(hh/10 + '0', LINE2(0));
        clcd_putch(hh%10 + '0', LINE2(1));
        clcd_putch(':', LINE2(2));

        clcd_putch(mm/10 + '0', LINE2(3));
        clcd_putch(mm%10 + '0', LINE2(4));
        clcd_putch(':', LINE2(5));

        clcd_putch(ss/10 + '0', LINE2(6));
        clcd_putch(ss%10 + '0', LINE2(7));

        first = 0;
    }
}