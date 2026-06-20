#include <xc.h>
#include "digital_keypad.h"

void init_digital_keypad(void)
{
    KEYPAD_PORT_DDR |= INPUT_LINES;
}

unsigned char read_digital_keypad(unsigned char mode)
{
    static unsigned char prev_key = ALL_RELEASED;
    static unsigned int count = 0;
    static unsigned char long_sent = 0;

    unsigned char key = KEYPAD_PORT & INPUT_LINES;

    if(mode == LEVEL_DETECTION)
        return key;

    /* KEY RELEASED */
    if(key == ALL_RELEASED)
    {
        /* ? If short press happened (no long press) */
        if(prev_key != ALL_RELEASED && long_sent == 0)
        {
            unsigned char temp = prev_key;
            prev_key = ALL_RELEASED;
            count = 0;
            return temp;   // SHORT PRESS HERE (ON RELEASE)
        }

        prev_key = ALL_RELEASED;
        count = 0;
        long_sent = 0;
        return ALL_RELEASED;
    }

    /* KEY HELD */
    if(key == prev_key)
    {
        count++;

        if(count > 50 && long_sent == 0)
        {
            long_sent = 1;

            if(key == SW4)
                return L_SW4;

            if(key == SW5)
                return L_SW5;
        }
    }
    else
    {
        prev_key = key;
        count = 0;
        long_sent = 0;
    }

    return ALL_RELEASED;
}