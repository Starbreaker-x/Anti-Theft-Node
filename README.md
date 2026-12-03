# Automotive Anti-Theft Sentry Node

Our CSE 321 (Real Time and Embedded Operating Systems) project uses an STM32 NUCLEO-F446RE to simulate a car security system. Two touch sensors act as the door handle and key. A PIR sensor detects motion, and an OLED shows the current status. A relay represents the door lock, with LEDs and a buzzer for the warning and alarm.

Team: Dhanwanth Parameswar and Ike Ubani.

## How it works

The system starts in **ARMED** with the door locked.

- Touch the door sensor to enter **WARNING**. The orange LED blinks, and you have 10 seconds to touch the key sensor.
- Touch the key during the warning to enter **DISARMED** and unlock the door.
- If the 10 seconds run out, the system enters **ALARM**. The red LED and buzzer pulse until the key is touched.
- Touch the key again while disarmed to lock the door and return to **ARMED**.

Motion updates the OLED but does not change the security state. In the current code, touching the key while armed does not unlock the door; touch the door sensor first.

## Hardware and pins

- NUCLEO-F446RE development board
- Door touch sensor (TTP223): PA0
- Key touch sensor (TTP223): PA1
- PIR motion sensor (HC-SR501): PC1
- Warning LED: PC0
- Alarm LED: PA9
- Relay input: PA4
- Buzzer input: PB0
- SSD1306 128x64 OLED: PB8 (SCL), PB9 (SDA)
- Breadboard power supply with 3.3V and 5V rails

The OLED uses I2C1 at 400 kHz with address `0x3C`. The relay and buzzer inputs are active low and use open-drain outputs. LOW turns them on; HIGH releases the pin. All modules need a common ground. Check the module supply and input voltage requirements before wiring the 3.3V and 5V rails.

## Code layout

Most of our code is in `Core/Src/main.c`, including all three RTOS tasks:

- `Input_Task`: reads the sensors, checks rising edges with a 20 ms debounce delay, and sends events to `xFSMQueue`.
- `FSM_Task`: handles state changes, the warning timer, and the relay, LEDs, and buzzer. It sends display updates to `xOLEDQueue`.
- `OLED_Task`: waits for display updates and writes them to the screen.

The FSM has the highest priority, followed by Input, then OLED. FreeRTOS runs through the CMSIS-RTOS2 API. The tick rate is 1 kHz, so the tick counts used for timing correspond to milliseconds.

Other useful files:

- `Core/Inc/main.h`: pin names and assignments
- `Core/Inc/FreeRTOSConfig.h`: RTOS settings
- `Core/Src/ssd1306.c` and `ssd1306_fonts.c`: OLED driver and fonts
- `Core/Inc/ssd1306_conf.h`: OLED settings
- `Anti_Theft_Node.ioc`: CubeMX configuration
- `Drivers/` and `Middlewares/`: STM32 drivers and FreeRTOS source

`Core/Src/freertos.c` is a generated template; the task implementations are in `main.c`.

## Build and run

1. Clone this repo and import it into STM32CubeIDE using **File > Import > General > Existing Projects into Workspace**.
2. Select the cloned folder and import `Anti_Theft_Node`.
3. Connect the Nucleo board through its ST-LINK USB port and build the project.
4. Use Run or Debug to flash the board. If debugging, resume execution to start the tasks.

Open `Anti_Theft_Node.ioc` in STM32CubeMX to inspect the pin and RTOS setup. Keep application edits inside the `USER CODE` sections when regenerating code.

## Current limitations

- Both queues are currently configured for `uint16_t` messages, but the tasks send `Event_Data` and `OLED_Data` structs. The message sizes need to match those structs in `main.c` and the CubeMX settings. This can leave received fields incomplete and likely explains the motion display issue we ran into.
- The OLED shows a fixed 10-second warning message, not a live countdown. The display code also uses `countdown == 7` as a motion flag.
- Motion is reported on rising edges only; there is no separate motion-cleared event.
- The key is a touch input, so this is a classroom simulation with no key authentication. The final build does not include the NFC, camera, SD card, or IMU from the original proposal.

## Credits

The SSD1306 driver and fonts are from [afiskon's STM32 SSD1306 library](https://github.com/afiskon/stm32-ssd1306). STM32CubeIDE and CubeMX generated the hardware setup and RTOS scaffolding.
