# Tiva C / MPU-6050 Gyroscope Test

A PlatformIO firmware project for the TI Tiva C LaunchPad (TM4C123GH6PM) that communicates with an MPU-6050 inertial measurement unit over I2C and reports raw acceleration and gyroscope data over UART0.

## Hardware

- Texas Instruments Tiva C LaunchPad **EK-TM4C123GXL** (`lptm4c123gh6pm`)
- MPU-6050 I2C module
- Two 10 kΩ pull-up resistors on I2C (recommended)
- USB cable for power, upload, and serial monitoring

## Pin Connections

| Signal | LaunchPad pin | MCU pin |
|---|---|---|
| I2C clock | SCL | PB2 |
| I2C data | SDA | PB3 |
| MPU-6050 VCC | 3.3 V | — |
| MPU-6050 GND | GND | — |
| UART RX | PA0 | USB ICDI UART |
| UART TX | PA1 | USB ICDI UART |

The MPU-6050 address is `0x68`. Confirm that the AD0 pin is grounded.

## Build and Upload

Install Visual Studio Code, PlatformIO IDE, and a USB connection to the LaunchPad.

```bash
pio run
pio run --target upload
pio device monitor --baud 115200
```

In Visual Studio Code, open the PlatformIO sidebar and use **Build**, **Upload**, or **Serial Monitor**.

## Output

The firmware:

1. Initializes the 80 MHz system clock.
2. Tests the RGB LED on GPIO port F.
3. Initializes UART0 at 115200 baud.
4. Initializes I2C0 on PB2/PB3.
5. Checks the MPU-6050 `WHO_AM_I` register.
6. Calibrates the sensor while it remains flat and still.
7. Prints acceleration and gyroscope samples to the serial monitor.

If no MPU-6050 is detected, the red LED flashes continuously and an error is printed over UART0.

## Project Structure

```text
.
├── platformio.ini       # Board, compiler, upload, and debug configuration
├── src/
│   ├── gyro_test.c      # Firmware entry point and sensor application
│   ├── driverlib/       # TivaWare peripheral driver library
│   ├── gcc/             # Linker script and startup code
│   └── inc/             # Tiva register and peripheral definitions
└── inc/                 # Additional project includes
```

## Development

Run a clean firmware build with:

```bash
pio run --target clean
pio run
```

Build output is written to `.pio/build/` and is not committed to source control.

## License

The original project code is licensed under the MIT License; see `LICENSE` for details.
Third-party files, including the Texas Instruments Tiva Peripheral Driver Library,
remain under their respective licenses and copyright notices included with those files.
