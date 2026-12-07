# STM32 Smart Door Lock System

![STM32](https://img.shields.io/badge/MCU-STM32F411RE-blue)
![Language](https://img.shields.io/badge/Language-Embedded%20C-orange)
![IDE](https://img.shields.io/badge/IDE-STM32CubeIDE-green)
![Platform](https://img.shields.io/badge/Platform-ARM%20Cortex--M4-blueviolet)
![Status](https://img.shields.io/badge/Status-Completed-brightgreen)

## 1. Project Overview

A password-based smart door lock system developed using the STM32 NUCLEO-F411RE microcontroller.

The system integrates a matrix keypad, LCD display, servo motor, and buzzer to provide password authentication, automatic door control, real-time user feedback, and an alarm mechanism.

This project demonstrates practical applications of embedded C programming, microcontroller peripherals, hardware-software integration, and embedded system debugging.

## 2. Key Features

- Four-digit password authentication.
- Password confirmation using the '#' key.
- Input clearing using the '*' key.
- Automatic door unlocking and locking using a servo motor.
- Real-time status display on a 16x2 LCD.
- Incorrect password detection.
- Automatic 30-second lockout after three consecutive incorrect attempts.
- Audible alarm during the lockout period.
- Automatic recovery after the lockout period.

## 3. Hardware Components

| Component | Description |
|---|---|
| STM32 NUCLEO-F411RE | Main microcontroller board |
| 4x4 Matrix Keypad | Password input |
| LCD 1602 | User interface and status display |
| PCF8574 I2C Module | LCD communication interface |
| SG90 Servo Motor | Door locking mechanism |
| Buzzer | Audible security alarm |
| S8050 NPN Transistor | Buzzer driving circuit |
| Resistors and Diode | Supporting circuit components |
| Breadboard and Jumper Wires | Hardware connections |
| External 5V Power Supply | Peripheral power supply |

## 4. Technologies and Tools

| Technology | Application |
|---|---|
| Embedded C | Firmware development |
| ARM Cortex-M4 | Microcontroller architecture |
| GPIO | Keypad scanning and buzzer control |
| PWM | Servo motor position control |
| I2C | LCD communication |
| TIM2 | PWM signal generation |
| HAL Library | Peripheral control |
| STM32CubeMX | Hardware configuration |
| STM32CubeIDE | Development and debugging |
| ST-LINK | Firmware programming and debugging |
| Git and GitHub | Version control and source code management |

## 5. System Architecture

The system consists of three main functional stages:

**Input Layer**

- 4x4 matrix keypad.
- User password input.

**Processing Layer**

- STM32F411RE microcontroller.
- Password verification.
- Incorrect attempt counting.
- Lockout timing and control logic.

**Output Layer**

- LCD display for visual feedback.
- Servo motor for door control.
- Buzzer for security alerts.

## 6. Pin Configuration

| Peripheral | STM32 Pin | Function |
|---|---|---|
| Keypad Row 1 | PA10 | GPIO Output |
| Keypad Row 2 | PB3 | GPIO Output |
| Keypad Row 3 | PB5 | GPIO Output |
| Keypad Row 4 | PB4 | GPIO Output |
| Keypad Column 1 | PA8 | GPIO Input |
| Keypad Column 2 | PA9 | GPIO Input |
| Keypad Column 3 | PC7 | GPIO Input |
| Keypad Column 4 | PB6 | GPIO Input |
| Servo Motor | PB10 | TIM2_CH3 PWM |
| Buzzer | PA7 | GPIO Output |
| LCD SCL | PB8 | I2C1 Clock |
| LCD SDA | PB9 | I2C1 Data |

## 7. Firmware Design

The firmware is organized into functional modules to handle individual hardware components and system operations.

| Function | Purpose |
|---|---|
| Keypad_Read() | Scans the keypad and detects pressed keys |
| Servo_SetAngle() | Controls the servo motor position |
| LCD_Init() | Initializes the LCD display |
| LCD_Command() | Sends LCD control commands |
| LCD_Data() | Sends character data to the LCD |
| LCD_Print() | Displays text on the LCD |
| LCD_ShowReady() | Displays the password input prompt |
| LCD_ShowPIN() | Updates the password input display |
| Buzzer_Set() | Controls the buzzer output |
| Buzzer_ToneCycle() | Generates the audible alarm signal |

## 8. System Operation

### Correct Password

1. The user enters a four-digit password.
2. The password is confirmed using the '#' key.
3. The microcontroller verifies the entered password.
4. The LCD displays RIGHT.
5. The servo motor unlocks the door.
6. The door automatically locks again after five seconds.

### Incorrect Password

1. The microcontroller detects an incorrect password.
2. The LCD displays WRONG.
3. The incorrect attempt counter increases.
4. The system allows the user to try again.

### Security Lockout

After three consecutive incorrect password attempts:

- The LCD displays BLOCK 30S.
- The buzzer generates an audible alarm.
- Password input is temporarily disabled.
- The system returns to its normal operating state after 30 seconds.

## 9. Technical Implementation

### GPIO and Matrix Keypad

The keypad is scanned by controlling the row outputs and reading the column inputs. This technique allows 16 keys to be detected using only eight GPIO pins.

### PWM Servo Control

The servo motor is controlled through TIM2 Channel 3 using a PWM signal with a frequency of approximately 50 Hz.

The pulse width is adjusted to control the locking and unlocking positions.

### I2C Communication

The LCD communicates with the STM32 through the PCF8574 I2C interface.

This reduces the number of required GPIO pins by using two communication lines: SDA and SCL.

### Security Timing

The lockout duration is managed using the HAL_GetTick() function, which provides a millisecond-based system time reference.

### Buzzer Driving Circuit

An NPN transistor is used as a switching device to drive the buzzer without supplying its operating current directly from the microcontroller GPIO pin.

## 10. Repository Structure

| Directory / File | Description |
|---|---|
| Core/Inc/ | Header files |
| Core/Src/ | Application source code |
| Core/Startup/ | Microcontroller startup code |
| Drivers/ | STM32 HAL and CMSIS libraries |
| .settings/ | IDE configuration |
| ProjectMCP.ioc | STM32CubeMX configuration |
| .project | Project configuration |
| .cproject | Compiler and build configuration |
| README.md | Project documentation |

The main application firmware is available in [Core/Src/main.c](Core/Src/main.c).

## 11. Build and Run

1. Clone or download this repository.
2. Open STM32CubeIDE.
3. Import the project as an existing STM32CubeIDE project.
4. Connect the STM32 NUCLEO-F411RE board through USB.
5. Connect the hardware peripherals according to the pin configuration.
6. Build the project.
7. Flash the firmware to the microcontroller.
8. Test the password authentication system.

## 12. Experimental Results

The prototype was implemented and tested on physical hardware.

| Test Case | Expected Behavior |
|---|---|
| Correct password | Door unlocks |
| Incorrect password | LCD displays WRONG |
| Three incorrect attempts | Alarm and 30-second lockout |
| Lockout expiration | System returns to normal operation |
| Servo operation | Automatic locking and unlocking |
| LCD communication | User status information is displayed |

## 13. Project Demonstration

Hardware photographs, circuit diagrams, and demonstration video will be added to this section.

## 14. Knowledge and Skills Acquired

- Embedded C programming.
- STM32 peripheral configuration.
- ARM Cortex-M microcontroller fundamentals.
- GPIO input and output control.
- Matrix keypad scanning algorithms.
- Timer and PWM configuration.
- I2C communication.
- LCD interfacing.
- Transistor-based peripheral driving.
- Hardware-software integration.
- Firmware debugging and troubleshooting.
- Git-based version control.

## 15. Future Improvements

- Password modification through the keypad.
- Non-volatile password storage.
- Interrupt-based input processing.
- Non-blocking firmware architecture.
- RFID authentication.
- Custom PCB design.
- Low-power operating modes.
- Improved authentication and security mechanisms.

## 16. Project Status

**Completed — Functional Hardware Prototype**

This project was developed for educational purposes and demonstrates the fundamental principles of embedded access control systems. It is not intended to serve as a production-grade security system.

## Author

**Nhan Nguyen**

Engineering Student | Embedded Systems | Digital IC Design

GitHub: [NhanNCSE204719](https://github.com/NhanNCSE204719)
## Project Demonstration

The following video demonstrates the practical
operation of the STM32 Smart Door Lock System.

[Watch Project Demo](C:\Users\HP\Documents\STM32-Smart-Door-Lock\STM32-Smart-Door-Lock\Demo)
