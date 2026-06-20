#include <xc.h>


extern unsigned char return_time;
extern unsigned char secs;
void __interrupt() isr(void)
{
    static unsigned int count = 0;
    
    if (TMR2IF == 1)
    {
        if (++count == 1000)
        {
            count = 0;
            if(return_time>0)
                return_time--;
            if(secs>0)
                secs--;
           
        }
        
        TMR2IF = 0;
    }
}