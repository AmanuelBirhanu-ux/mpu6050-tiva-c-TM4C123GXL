/*===========================================================================
 * gyro_test.c — MPU-6050 Test - MINIMAL WORKING VERSION
 *===========================================================================*/

#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <sys/stat.h>
#include <errno.h>

#include "inc/hw_memmap.h"
#include "inc/hw_types.h"
#include "driverlib/sysctl.h"
#include "driverlib/gpio.h"
#include "driverlib/pin_map.h"
#include "driverlib/i2c.h"
#include "driverlib/uart.h"
#include "driverlib/interrupt.h"

/*===========================================================================
 * FAULT HANDLERS
 *===========================================================================*/

void HardFault_Handler(void)
{
    while (1)
    {
    }
}

void MemManage_Handler(void)
{
    while (1)
    {
    }
}

void BusFault_Handler(void)
{
    while (1)
    {
    }
}

void UsageFault_Handler(void)
{
    while (1)
    {
    }
}

/*===========================================================================
 * MPU-6050 REGISTER MAP
 *===========================================================================*/

#define MPU6050_ADDR 0x68
#define MPU6050_WHO_AM_I 0x75
#define MPU6050_PWR_MGMT_1 0x6B
#define MPU6050_SMPLRT_DIV 0x19
#define MPU6050_CONFIG 0x1A
#define MPU6050_GYRO_CONFIG 0x1B
#define MPU6050_ACCEL_CONFIG 0x1C
#define MPU6050_ACCEL_XOUT_H 0x3B

/*===========================================================================
 * CONSTANTS
 *===========================================================================*/

#define SYS_CLOCK_HZ 80000000UL
#define UART0_BAUD 115200UL

#define I2C_SCL_PIN GPIO_PIN_2
#define I2C_SDA_PIN GPIO_PIN_3

#define LED_RED_PIN GPIO_PIN_1
#define LED_BLUE_PIN GPIO_PIN_2
#define LED_GREEN_PIN GPIO_PIN_3

/*===========================================================================
 * STRUCTURES
 *===========================================================================*/

typedef struct
{
    int16_t accel_x, accel_y, accel_z;
    int16_t gyro_x, gyro_y, gyro_z;
} IMURawData_t;

/*===========================================================================
 * FUNCTION DECLARATIONS
 *===========================================================================*/

static void prvInitClock(void);
static void prvInitGPIO(void);
static void prvInitUART0(void);
static void prvInitI2C0(void);
static void prvUART0SendChar(uint8_t c);
static void prvUART0SendString(const char *str);
static void prvDelayMs(uint32_t ms);

static bool prvI2CWaitBusy(void);
static bool prvI2CWrite(uint8_t addr, const uint8_t *buf, uint32_t len);
static bool prvI2CRead(uint8_t addr, uint8_t *buf, uint32_t len);
static bool prvMPU6050ReadRegs(uint8_t reg, uint8_t *buf, uint8_t len);
static bool prvMPU6050WriteReg(uint8_t reg, uint8_t val);
static bool prvMPU6050Init(void);
static bool prvMPU6050Read(IMURawData_t *pData);

static void prvLedSet(bool red, bool blue, bool green);

/*===========================================================================
 * UART FUNCTIONS
 *===========================================================================*/

static void prvUART0SendChar(uint8_t c)
{
    while (UARTCharPutNonBlocking(UART0_BASE, c) == false)
    {
    }
}

static void prvUART0SendString(const char *str)
{
    while (*str)
    {
        prvUART0SendChar((uint8_t)*str++);
    }
}

/*===========================================================================
 * LED FUNCTIONS
 *===========================================================================*/

static void prvLedSet(bool red, bool blue, bool green)
{
    uint8_t mask = 0;
    if (red)
        mask |= LED_RED_PIN;
    if (blue)
        mask |= LED_BLUE_PIN;
    if (green)
        mask |= LED_GREEN_PIN;
    GPIOPinWrite(GPIO_PORTF_BASE, LED_RED_PIN | LED_BLUE_PIN | LED_GREEN_PIN, mask);
}

/*===========================================================================
 * DELAY
 *===========================================================================*/

static void prvDelayMs(uint32_t ms)
{
    SysCtlDelay((ms * SysCtlClockGet()) / 3000);
}

/*===========================================================================
 * HARDWARE INIT
 *===========================================================================*/

static void prvInitClock(void)
{
    SysCtlClockSet(SYSCTL_SYSDIV_2_5 | SYSCTL_USE_PLL |
                   SYSCTL_XTAL_16MHZ | SYSCTL_OSC_MAIN);
    SysCtlDelay(100);
}

static void prvInitGPIO(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOF);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOF))
    {
    }
    GPIOPinTypeGPIOOutput(GPIO_PORTF_BASE, LED_RED_PIN | LED_BLUE_PIN | LED_GREEN_PIN);
    GPIOPinWrite(GPIO_PORTF_BASE, LED_RED_PIN | LED_BLUE_PIN | LED_GREEN_PIN, 0);
}

static void prvInitUART0(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_UART0);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_UART0))
    {
    }

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOA);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOA))
    {
    }

    GPIOPinConfigure(GPIO_PA0_U0RX);
    GPIOPinConfigure(GPIO_PA1_U0TX);
    GPIOPinTypeUART(GPIO_PORTA_BASE, GPIO_PIN_0 | GPIO_PIN_1);

    UARTConfigSetExpClk(UART0_BASE, SysCtlClockGet(), UART0_BAUD,
                        UART_CONFIG_WLEN_8 | UART_CONFIG_STOP_ONE |
                            UART_CONFIG_PAR_NONE);
    UARTFIFOEnable(UART0_BASE);
    UARTEnable(UART0_BASE);

    prvUART0SendString("\r\n========================================\r\n");
    prvUART0SendString("  UART0 INITIALIZED                     \r\n");
    prvUART0SendString("========================================\r\n");
}

static void prvInitI2C0(void)
{
    SysCtlPeripheralEnable(SYSCTL_PERIPH_I2C0);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_I2C0))
    {
    }

    SysCtlPeripheralEnable(SYSCTL_PERIPH_GPIOB);
    while (!SysCtlPeripheralReady(SYSCTL_PERIPH_GPIOB))
    {
    }

    GPIOPinConfigure(GPIO_PB2_I2C0SCL);
    GPIOPinConfigure(GPIO_PB3_I2C0SDA);
    GPIOPinTypeI2CSCL(GPIO_PORTB_BASE, GPIO_PIN_2);
    GPIOPinTypeI2C(GPIO_PORTB_BASE, GPIO_PIN_3);

    I2CMasterInitExpClk(I2C0_BASE, SysCtlClockGet(), false);
    I2CMasterEnable(I2C0_BASE);

    prvUART0SendString("[OK] I2C0 initialized on PB2(SCL) PB3(SDA)\r\n");
}

/*===========================================================================
 * I2C HELPERS
 *===========================================================================*/

static inline bool prvI2CWaitBusy(void)
{
    uint32_t timeout = 5000000;
    while (I2CMasterBusy(I2C0_BASE))
    {
        if (--timeout == 0)
            return false;
    }
    return true;
}

static bool prvI2CWrite(uint8_t addr, const uint8_t *buf, uint32_t len)
{
    if (!prvI2CWaitBusy())
        return false;

    I2CMasterSlaveAddrSet(I2C0_BASE, addr, false);
    I2CMasterDataPut(I2C0_BASE, buf[0]);
    I2CMasterControl(I2C0_BASE, (len == 1) ? I2C_MASTER_CMD_SINGLE_SEND
                                           : I2C_MASTER_CMD_BURST_SEND_START);
    if (!prvI2CWaitBusy())
        return false;
    if (I2CMasterErr(I2C0_BASE) != I2C_MASTER_ERR_NONE)
        return false;

    for (uint32_t i = 1; i < len; i++)
    {
        I2CMasterDataPut(I2C0_BASE, buf[i]);
        I2CMasterControl(I2C0_BASE, (i == len - 1) ? I2C_MASTER_CMD_BURST_SEND_FINISH
                                                   : I2C_MASTER_CMD_BURST_SEND_CONT);
        if (!prvI2CWaitBusy())
            return false;
        if (I2CMasterErr(I2C0_BASE) != I2C_MASTER_ERR_NONE)
            return false;
    }
    return true;
}

static bool prvI2CRead(uint8_t addr, uint8_t *buf, uint32_t len)
{
    if (!prvI2CWaitBusy())
        return false;

    I2CMasterSlaveAddrSet(I2C0_BASE, addr, true);

    if (len == 1)
    {
        I2CMasterControl(I2C0_BASE, I2C_MASTER_CMD_SINGLE_RECEIVE);
        if (!prvI2CWaitBusy())
            return false;
        if (I2CMasterErr(I2C0_BASE) != I2C_MASTER_ERR_NONE)
            return false;
        buf[0] = (uint8_t)I2CMasterDataGet(I2C0_BASE);
    }
    else
    {
        I2CMasterControl(I2C0_BASE, I2C_MASTER_CMD_BURST_RECEIVE_START);
        if (!prvI2CWaitBusy())
            return false;
        if (I2CMasterErr(I2C0_BASE) != I2C_MASTER_ERR_NONE)
            return false;
        buf[0] = (uint8_t)I2CMasterDataGet(I2C0_BASE);

        for (uint32_t i = 1; i < len - 1; i++)
        {
            I2CMasterControl(I2C0_BASE, I2C_MASTER_CMD_BURST_RECEIVE_CONT);
            if (!prvI2CWaitBusy())
                return false;
            if (I2CMasterErr(I2C0_BASE) != I2C_MASTER_ERR_NONE)
                return false;
            buf[i] = (uint8_t)I2CMasterDataGet(I2C0_BASE);
        }

        I2CMasterControl(I2C0_BASE, I2C_MASTER_CMD_BURST_RECEIVE_FINISH);
        if (!prvI2CWaitBusy())
            return false;
        if (I2CMasterErr(I2C0_BASE) != I2C_MASTER_ERR_NONE)
            return false;
        buf[len - 1] = (uint8_t)I2CMasterDataGet(I2C0_BASE);
    }

    return true;
}

/*===========================================================================
 * MPU-6050 FUNCTIONS
 *===========================================================================*/

static bool prvMPU6050WriteReg(uint8_t reg, uint8_t val)
{
    uint8_t buf[2] = {reg, val};
    return prvI2CWrite(MPU6050_ADDR, buf, 2);
}

static bool prvMPU6050ReadRegs(uint8_t reg, uint8_t *buf, uint8_t len)
{
    if (!prvI2CWaitBusy())
        return false;

    // Write register address
    I2CMasterSlaveAddrSet(I2C0_BASE, MPU6050_ADDR, false);
    I2CMasterDataPut(I2C0_BASE, reg);
    I2CMasterControl(I2C0_BASE, I2C_MASTER_CMD_BURST_SEND_START);
    if (!prvI2CWaitBusy())
        return false;
    if (I2CMasterErr(I2C0_BASE) != I2C_MASTER_ERR_NONE)
        return false;

    // Read data
    return prvI2CRead(MPU6050_ADDR, buf, len);
}

static bool prvMPU6050Init(void)
{
    uint8_t who_am_i = 0;

    prvUART0SendString("\r\nMPU-6050: Initializing...\r\n");

    if (!prvMPU6050ReadRegs(MPU6050_WHO_AM_I, &who_am_i, 1))
    {
        prvUART0SendString("[ERROR] WHO_AM_I read failed!\r\n");
        return false;
    }

    if (who_am_i != 0x68)
    {
        prvUART0SendString("[ERROR] Wrong device ID! Expected 0x68\r\n");
        return false;
    }

    prvUART0SendString("[OK] Device ID correct (0x68)\r\n");

    if (!prvMPU6050WriteReg(MPU6050_PWR_MGMT_1, 0x00))
    {
        prvUART0SendString("[ERROR] Power management write failed!\r\n");
        return false;
    }
    prvDelayMs(100);

    if (!prvMPU6050WriteReg(MPU6050_SMPLRT_DIV, 0x07))
    {
        prvUART0SendString("[ERROR] SMPLRT_DIV write failed!\r\n");
        return false;
    }

    if (!prvMPU6050WriteReg(MPU6050_CONFIG, 0x03))
    {
        prvUART0SendString("[ERROR] CONFIG write failed!\r\n");
        return false;
    }

    if (!prvMPU6050WriteReg(MPU6050_GYRO_CONFIG, 0x00))
    {
        prvUART0SendString("[ERROR] GYRO_CONFIG write failed!\r\n");
        return false;
    }

    if (!prvMPU6050WriteReg(MPU6050_ACCEL_CONFIG, 0x00))
    {
        prvUART0SendString("[ERROR] ACCEL_CONFIG write failed!\r\n");
        return false;
    }

    prvUART0SendString("[OK] MPU-6050 Initialized!\r\n");
    return true;
}

static bool prvMPU6050Read(IMURawData_t *pData)
{
    uint8_t raw[14];

    if (!prvMPU6050ReadRegs(MPU6050_ACCEL_XOUT_H, raw, 14))
    {
        return false;
    }

    pData->accel_x = (int16_t)((raw[0] << 8) | raw[1]);
    pData->accel_y = (int16_t)((raw[2] << 8) | raw[3]);
    pData->accel_z = (int16_t)((raw[4] << 8) | raw[5]);
    pData->gyro_x = (int16_t)((raw[8] << 8) | raw[9]);
    pData->gyro_y = (int16_t)((raw[10] << 8) | raw[11]);
    pData->gyro_z = (int16_t)((raw[12] << 8) | raw[13]);

    return true;
}

/*===========================================================================
 * CALIBRATION
 *===========================================================================*/

static void prvCalibrateMPU6050(void)
{
    IMURawData_t raw;
    int32_t sum_ax = 0, sum_ay = 0, sum_az = 0;
    int32_t sum_gx = 0, sum_gy = 0, sum_gz = 0;
    int samples = 100;

    prvUART0SendString("\r\n[INFO] Calibrating MPU-6050...\r\n");
    prvUART0SendString("[INFO] Keep sensor flat and still!\r\n");
    prvDelayMs(2000);

    for (int i = 0; i < samples; i++)
    {
        if (prvMPU6050Read(&raw))
        {
            sum_ax += raw.accel_x;
            sum_ay += raw.accel_y;
            sum_az += raw.accel_z;
            sum_gx += raw.gyro_x;
            sum_gy += raw.gyro_y;
            sum_gz += raw.gyro_z;
        }
        prvDelayMs(5);
    }

    int16_t cal_ax = sum_ax / samples;
    int16_t cal_ay = sum_ay / samples;
    int16_t cal_az = (sum_az / samples) - 16384;
    int16_t cal_gx = sum_gx / samples;
    int16_t cal_gy = sum_gy / samples;
    int16_t cal_gz = sum_gz / samples;

    char buf[128];
    snprintf(buf, sizeof(buf),
             "[CAL] Accel: X:%d Y:%d Z:%d | Gyro: X:%d Y:%d Z:%d\r\n",
             cal_ax, cal_ay, cal_az, cal_gx, cal_gy, cal_gz);
    prvUART0SendString(buf);
    prvUART0SendString("[OK] Calibration complete!\r\n");
}

/*===========================================================================
 * MAIN
 *===========================================================================*/

int main(void)
{
    prvInitClock();
    prvInitGPIO();
    prvInitUART0();
    prvInitI2C0();

    prvUART0SendString("\r\n========================================\r\n");
    prvUART0SendString("   MPU-6050 GYRO TEST v3.0          \r\n");
    prvUART0SendString("========================================\r\n");
    prvUART0SendString("UART0 Baud: 115200\r\n");
    prvUART0SendString("I2C0 on PB2(SCL) PB3(SDA)\r\n");
    prvUART0SendString("Pull-ups: 10kΩ on SCL and SDA\r\n\n");

    // LED Test
    prvUART0SendString("LED Test: ");
    for (int i = 0; i < 3; i++)
    {
        prvLedSet(true, false, false);
        prvDelayMs(100);
        prvLedSet(false, true, false);
        prvDelayMs(100);
        prvLedSet(false, false, true);
        prvDelayMs(100);
        prvLedSet(false, false, false);
        prvDelayMs(100);
    }
    prvUART0SendString("Done\r\n");

    // Initialize MPU-6050
    if (!prvMPU6050Init())
    {
        prvUART0SendString("\r\n[ERROR] MPU-6050 NOT FOUND!\r\n");
        while (1)
        {
            prvLedSet(true, false, false);
            prvDelayMs(500);
            prvLedSet(false, false, false);
            prvDelayMs(500);
        }
    }

    // Calibrate
    prvCalibrateMPU6050();

    prvUART0SendString("\r\n========================================\r\n");
    prvUART0SendString("  AX     AY     AZ     |  GX     GY     GZ\r\n");
    prvUART0SendString("========================================\r\n");

    // ================================================================
    // SIMPLE MAIN LOOP - NO MATH FUNCTIONS
    // ================================================================

    prvUART0SendString("[DEBUG] Main loop starting...\r\n");
    uint32_t counter = 0;

    while (1)
    {
        IMURawData_t raw;
        if (prvMPU6050Read(&raw))
        {
            char buf[128];
            snprintf(buf, sizeof(buf),
                     "[%4lu]  %6d %6d %6d  |  %6d %6d %6d\r\n",
                     counter++,
                     raw.accel_x, raw.accel_y, raw.accel_z,
                     raw.gyro_x, raw.gyro_y, raw.gyro_z);
            prvUART0SendString(buf);
            prvLedSet(false, false, (counter % 10) < 5);
        }
        else
        {
            prvUART0SendString(".");
            prvLedSet(true, false, false);
            prvDelayMs(10);
            prvLedSet(false, false, false);
        }

        prvDelayMs(50);
    }
}

/*===========================================================================
 * System call stubs for newlib
 *===========================================================================*/

void *_sbrk(int incr)
{
    extern char _end;
    static char *heap_end = NULL;
    char *prev_heap_end;
    char *stack_top = (char *)0x20008000;

    if (heap_end == 0)
    {
        heap_end = &_end;
    }

    prev_heap_end = heap_end;

    if (heap_end + incr > stack_top)
    {
        return (void *)-1;
    }

    heap_end += incr;
    return (void *)prev_heap_end;
}

int _close(int file) { return -1; }
int _fstat(int file, struct stat *st)
{
    st->st_mode = 0;
    return 0;
}
int _isatty(int file) { return 1; }
int _lseek(int file, int ptr, int dir) { return 0; }
int _read(int file, char *ptr, int len) { return 0; }
int _write(int file, char *ptr, int len) { return len; }
void _exit(int status)
{
    while (1)
        ;
}
int _kill(int pid, int sig) { return -1; }
int _getpid(void) { return 1; }