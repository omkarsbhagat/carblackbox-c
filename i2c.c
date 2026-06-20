#include <xc.h>
#include "i2c.h"

void init_i2c(unsigned long baud)
{
    SSPCON = 0x28;   // I2C Master mode
    SSPADD = (FOSC / (4 * baud)) - 1;
    SSPEN = 1;
}

// ? SAFE WAIT (NO FREEZE)
static void i2c_wait_for_idle(void)
{
    unsigned int timeout = 1000;

    while ((R_nW || (SSPCON2 & 0x1F)) && timeout--)
        ;

    // if timeout == 0 ? ignore (prevents hang)
}

void i2c_start(void)
{
    i2c_wait_for_idle();
    SEN = 1;
}

void i2c_rep_start(void)
{
    i2c_wait_for_idle();
    RSEN = 1;   // ? CORRECT repeated start
}

void i2c_stop(void)
{
    i2c_wait_for_idle();
    PEN = 1;
}

unsigned char i2c_read(unsigned char ack)
{
    unsigned char data;

    i2c_wait_for_idle();
    RCEN = 1;

    i2c_wait_for_idle();
    data = SSPBUF;

    // ? ACK / NACK control
    if (ack == 0)
        ACKDT = 0;   // ACK
    else
        ACKDT = 1;   // NACK

    ACKEN = 1;

    return data;
}

unsigned char i2c_write(unsigned char data)
{
    i2c_wait_for_idle();
    SSPBUF = data;

    return !ACKSTAT;
}