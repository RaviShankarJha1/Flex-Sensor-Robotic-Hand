#include <REG52.H>
#include "protocol.h"

typedef unsigned char u8;
typedef unsigned int u16;

sbit SDA = P2^0;
sbit SCL = P2^1;

#define PCA_ADDR  0x80  /* 7-bit address 0x40, write */
#define MODE1     0x00
#define PRESCALE  0xFE
#define LED0_ON_L 0x06

static u8 rx_angles[FINGER_COUNT], rx_index;
static volatile u8 pending[FINGER_COUNT], packet_ready;

void I2C_Delay(void)
{
    volatile u8 i;
    for (i = 0; i < 10; ++i) {}
}

void Delay_ms(u16 ms)
{
    volatile u16 j;
    while (ms--) for (j = 0; j < 120; ++j) {}
}

void I2C_Start(void)
{
    SDA = 1; SCL = 1; I2C_Delay();
    SDA = 0; I2C_Delay();
    SCL = 0;
}

void I2C_Stop(void)
{
    SDA = 0; SCL = 1; I2C_Delay();
    SDA = 1; I2C_Delay();
}

void I2C_Write(u8 value)
{
    u8 i;
    for (i = 0; i < 8; ++i) {
        SDA = (value & 0x80) != 0;
        I2C_Delay();
        SCL = 1; I2C_Delay();
        SCL = 0;
        value <<= 1;
    }
    /* Release SDA for the ACK clock. ACK is not sampled. */
    SDA = 1; I2C_Delay();
    SCL = 1; I2C_Delay();
    SCL = 0;
}

void PCA_Write(u8 reg, u8 value)
{
    I2C_Start();
    I2C_Write(PCA_ADDR);
    I2C_Write(reg);
    I2C_Write(value);
    I2C_Stop();
}

void SetServo(u8 channel, u8 angle)
{
    u8 reg = LED0_ON_L + channel * 4;
    u16 pulse = pulse_counts(angle);
    PCA_Write(reg, 0);
    PCA_Write(reg + 1, 0);
    PCA_Write(reg + 2, (u8)pulse);
    PCA_Write(reg + 3, (u8)(pulse >> 8));
}

void PCA_Init(void)
{
    PCA_Write(MODE1, 0x10);
    Delay_ms(5);
    PCA_Write(PRESCALE, 121);
    PCA_Write(MODE1, 0x20);
    Delay_ms(10);
    PCA_Write(MODE1, 0xA0);
    Delay_ms(10);
}

/* 9600 baud, standard 12-clock 8051 at 11.0592 MHz. */
void UART_Init(void)
{
    SCON = 0x50;
    TMOD = (TMOD & 0x0F) | 0x20;
    TH1 = 0xFD;
    TL1 = 0xFD;
    PCON &= 0x7F;
    TR1 = 1;
    ES = 1;
    EA = 1;
}

void UART_ISR(void) interrupt 4
{
    u8 received, i;
    if (RI) {
        received = SBUF;
        RI = 0;
        if (receive_angle_byte(received, &rx_index, rx_angles)) {
            for (i = 0; i < FINGER_COUNT; ++i) pending[i] = rx_angles[i];
            packet_ready = 1;
        }
    }
    if (TI) TI = 0;
}

void main(void)
{
    u8 i, local_angles[FINGER_COUNT];
    SDA = 1;
    SCL = 1;
    Delay_ms(100);
    PCA_Init();
    UART_Init();
    for (i = 0; i < FINGER_COUNT; ++i) SetServo(i + 1, 90);
    while (1) {
        if (packet_ready) {
            EA = 0;
            for (i = 0; i < FINGER_COUNT; ++i) local_angles[i] = pending[i];
            packet_ready = 0;
            EA = 1;
            for (i = 0; i < FINGER_COUNT; ++i) SetServo(i + 1, local_angles[i]);
        }
    }
}
