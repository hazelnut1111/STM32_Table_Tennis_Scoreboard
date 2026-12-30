# STM32 Table Tennis Scoreboard

## 1. Project Overview

In this project, I am building a table tennis scoreboard
using STM32F103C8T6.

The seven-segment display shows the scores, and the OLED
displays the game number and winner.

Through this project, I want to practice I2C communication,
writing device drivers, handling button interrupts, and
using FSM to manage game rules.

I also plan to add a buzzer and SPI Flash to save match
records.

## 2. Hardware and Development Environment

### 2.1 Hardware

- STM32F103C8T6
- ST-Link V2
- CH340 USB-to-TTL module
- 0.96-inch I2C OLED display (SSD1315)
- Four-digit seven-segment display
- Breadboard and jumper wires

### 2.2 Development Environment

- macOS
- STM32CubeMX
- STM32CubeCLT
- CLion
- ARM GNU Toolchain
- OpenOCD

## 3. I2C Address Scanner

### 3.1 Purpose

Before controlling the OLED, I used an I2C scanner
to check if the STM32 could communicate with the
display and find its I2C address.

### 3.2 STM32CubeMX Configuration

#### I2C1 Settings

| Parameter | Setting |
|-----------|---------|
| Mode | I2C |
| Speed Mode | Standard Mode |
| Clock Speed | 100 kHz |
| Addressing Mode | 7-bit |
| SCL | PB6 |
| SDA | PB7 |

![I2C Configuration](docs/images/i2c_setup.png)

*Figure 1. I2C1 configuration in STM32CubeMX.*

#### USART1 Settings

USART1 is used to print the I2C scanning results
to the serial terminal.

| Parameter | Setting |
|-----------|---------|
| Mode | Asynchronous |
| Baud Rate | 115200 |
| Word Length | 8 Bits |
| Parity | None |
| Stop Bits | 1 |
| Hardware Flow Control | None |
| TX | PA9 |
| RX | PA10 |

![USART1 Configuration](docs/images/usart_setup.png)

*Figure 2. USART1 configuration in STM32CubeMX.*

### 3.3 Hardware Wiring

#### OLED to STM32

| OLED | STM32 |
|------|-------|
| VCC | 3.3V |
| GND | GND |
| SCL | PB6 |
| SDA | PB7 |

#### CH340 to STM32

| CH340 | STM32 |
|-------|-------|
| TXD | PA10 (RX) |
| RXD | PA9 (TX) |
| GND | GND |

The OLED is powered by the STM32 3.3V pin.
The CH340 module is used to display the scanning
results in the serial terminal.

### 3.4 I2C Scanner Implementation

I used `HAL_I2C_IsDeviceReady()` to scan I2C addresses
from `0x08` to `0x77`.

The 7-bit address is shifted left by one bit (`addr << 1`)
because the STM32 HAL requires this address format.

- ACK: The device responds to the address.
- NACK: No acknowledgment is received.

When a device responds successfully, its address is
printed to the serial terminal using UART.

### 3.5 Testing and Results

After flashing the program, I opened the serial terminal
to check the scanning results.

The STM32 successfully detected an I2C device at `0x3C`.

![I2C Scanner Result](docs/images/search_OLED.png)

*Figure 3. I2C device detected at address 0x3C.*

This confirmed that the I2C communication between
the STM32 and OLED was working.

## 4. OLED Display Driver

### 4.1 OLED Controller and Datasheet
Reference:

- [SSD1315 Datasheet](https://cursedhardware.github.io/epd-driver-ic/SSD1315.pdf)

I referred to the SSD1315 datasheet to understand
the initialization commands and their parameters.

Instead of using an existing OLED library, I implemented
the initialization function using STM32 HAL I2C.

The initialization includes:

- Display ON/OFF
- Display clock and multiplex ratio
- Display offset and start line
- Charge pump
- Memory addressing mode
- Column and page address range
- Segment remap and COM scan direction
- COM pin configuration
- Contrast control
- Pre-charge period
- VCOMH voltage level
- Normal display mode

I checked the command tables and bit definitions
to determine the hexadecimal values.

After initialization, I tested the OLED by turning
all pixels on and off. The OLED worked normally.
#### Initialization Command Table

| Command | Parameter | Description |
|---|---|---|
| 0xAE | - | Display OFF |
| 0xD5 | 0x80 | Default display clock |
| 0xA8 | 0x3F | 64 MUX ratio |
| 0xD3 | 0x00 | No display offset |
| 0x40 | - | Start line 0 |
| 0x8D | 0x14 | Enable charge pump (7.5 V) |
| 0x20 | 0x00 | Horizontal addressing mode |
| 0x21 | 0x00, 0x7F | Column 0 to 127 |
| 0x22 | 0x00, 0x07 | Page 0 to 7 |
| 0xA1 | - | Segment remap |
| 0xC8 | - | Reverse COM scan direction |
| 0xDA | 0x12 | Alternative COM pin configuration |
| 0x81 | 0x7F | Default contrast |
| 0xD9 | 0x22 | Default pre-charge period |
| 0xDB | 0x20 | VCOMH level (0.77 x VCC) |
| 0xA4 | - | Display RAM content |
| 0xA6 | - | Normal display mode |
| 0xAF | - | Display ON |
#### Key Initialization Settings

| Command | Parameter | Reason |
|---|---|---|
| 0xD5 | 0x80 | Default clock and divide ratio |
| 0xA8 | 0x3F | 64-row display (64 - 1 = 63) |
| 0x20 | 0x00 | Horizontal addressing mode |
| 0xD9 | 0x22 | Default pre-charge period |
| 0xDB | 0x20 | Default VCOMH level |

### 4.2 Framebuffer & Pixel Control

The OLED has a resolution of 128 × 64 pixels.
Each pixel is represented by one bit.

Framebuffer size:

128 × 64 / 8 = 1024 bytes

```c
static uint8_t framebuffer[128 * 64 / 8];
```

The framebuffer stores the display data in STM32 RAM
before sending it to the OLED through I2C.

#### Pixel Address Calculation

The display is divided into 8 pages.
Each page contains 128 columns and 8 vertical pixels.

For a pixel at (x, y):

- Page = y / 8
- Buffer index = (y / 8) * 128 + x
- Bit position = y % 8

For example, for pixel (30, 25):

- Page = 25 / 8 = 3
- Buffer index = 3 * 128 + 30 = 414
- Bit position = 25 % 8 = 1

#### Bit Manipulation

Bitwise operations are used to control individual pixels
without affecting other pixels in the same byte.

```c
if (color)
{
    framebuffer[index] |= (1 << bit);
}
else
{
    framebuffer[index] &= ~(1 << bit);
}
```

- `|` (OR): Turn on a pixel.
- `&` (AND) and `~` (NOT): Turn off a pixel.
- `<<` (Left Shift): Select the target bit.

#### Screen Update

`SSD1315_DrawPixel()` only modifies the framebuffer in RAM.

`SSD1315_UpdateScreen()` transfers the framebuffer to
the OLED through I2C.

#### Test Result

I drew a horizontal line and a vertical line to test
pixel positioning and framebuffer updates.

Both lines were displayed correctly on the OLED.

![OLED Pixel Test](docs/images/OLED_test.png)

### 4.3 Font and String Display

#### 5x7 Bitmap Font

The SSD1315 does not provide a built-in character font.
I used a 5x7 bitmap font to display characters.

Each character consists of 5 columns and 7 rows.
Each column is stored as one byte, and each bit
represents one pixel.

For example, the letter A is represented as:

```c
static const uint8_t font_A[5] =
{
    0x7E, 0x09, 0x09, 0x09, 0x7E
};
```

The `SSD1315_DrawChar()` function reads each bit
and uses `SSD1315_DrawPixel()` to draw the character
into the framebuffer.

![OLED Character Test](docs/images/OLED_A.png)

#### Font Table

I expanded the bitmap font into a two-dimensional
array to support uppercase letters A-Z.

```c
static const uint8_t font_letters[26][5];
```

Each character is mapped to an array index using
its ASCII value.

```c
uint8_t index = ch - 'A';
```

For example:

- A: 65 - 65 = 0
- B: 66 - 65 = 1
- Z: 90 - 65 = 25

I tested multiple characters by displaying "HELLO"
with `SSD1315_DrawChar()`.

![OLED Font Test](docs/images/OLED_HELLO.png)

#### String Display

I implemented `SSD1315_DrawString()` to display
multiple characters using a single function call.

The function uses a pointer to read each character
until the null terminator (`\0`) is reached.

```c
while (*str != '\0')
{
    if (x + 5 > SSD1315_WIDTH)
    {
        break;
    }

    SSD1315_DrawChar(x, y, *str);
    x += 6;
    str++;
}
```

Each character occupies 5 pixels with an additional
1-pixel spacing.

The function was tested by displaying "HELLO".

![OLED String Test](docs/images/OLED_HELLO2.png)

#### Number Display

I added another font table to support digits 0-9.

```c
static const uint8_t font_numbers[10][5];
```

The `SSD1315_DrawChar()` function selects the
appropriate font table based on the input character.

```c
const uint8_t *font;

if (ch >= 'A' && ch <= 'Z')
{
    font = font_letters[ch - 'A'];
}
else if (ch >= '0' && ch <= '9')
{
    font = font_numbers[ch - '0'];
}
else
{
    return;
}
```

This allows the same drawing function to support
both uppercase letters and numbers.

I tested the function by displaying "GAME 1"
and "0123456789".

![OLED Number Test](docs/images/OLED_game1.png)

### 4.4 OLED Layout

#### Line Drawing

I added two functions to draw horizontal and
vertical lines.

```c
SSD1315_DrawHLine(x, y, length);
SSD1315_DrawVLine(x, y, length);
```

Both functions use `SSD1315_DrawPixel()` and
check the display boundaries.

#### Scoreboard Layout

I designed a simple OLED layout to show:

- Current game number
- Player A and Player B
- Games won by each player
- Game status

I used horizontal and vertical lines to separate
the display into different sections.

![OLED Scoreboard Layout](docs/images/OLED_layout.png)

#### Dynamic Display Update

I created `Scoreboard_UpdateOLED()` to update
the game number, games won, and game status.

I used `snprintf()` to convert numbers into strings
for OLED display.

```c
Scoreboard_UpdateOLED(1, 0, 0, "READY");

HAL_Delay(3000);

Scoreboard_UpdateOLED(2, 1, 0, "PLAYING");
```

The display was updated successfully after 3 seconds.


https://github.com/user-attachments/assets/62ad2919-0ba8-4e29-84da-ff073feece4f


## 5. Seven-Segment Display

The four-digit seven-segment display is used to show
the current scores of Player A and Player B.

### 5.1 Display Type and Pin Configuration

The display used in this project is a 5461BS-1,
a four-digit common-anode seven-segment display.

Reference:
[5461BS Datasheet](https://www.alldatasheet.com/html-pdf/2138353/TOPLITE/5461BS/1385/4/5461BS.html)

#### Pin Configuration

| Function | Pin |
|---|---|
| Segment A | 11 |
| Segment B | 7 |
| Segment C | 4 |
| Segment D | 2 |
| Segment E | 1 |
| Segment F | 10 |
| Segment G | 5 |
| Decimal Point | 3 |
| DIG1 | 12 |
| DIG2 | 9 |
| DIG3 | 8 |
| DIG4 | 6 |

#### Pin Verification

Before connecting the display to the STM32,
I used a multimeter in diode test mode to verify
the segment pins and common-anode configuration.

The measured forward voltage was approximately 1.763 V.

#### Current-Limiting Resistor

Supply voltage: 3.3 V

Target segment current: 5 mA

R = (3.3 - 1.763) / 0.005

R = 307.4 ohms

A 330-ohm resistor was selected for the initial test.

The estimated segment current was approximately 4.66 mA,
without considering transistor or GPIO voltage drops.

When all seven segments are on, the total current
could reach approximately 32.6 mA.

Therefore, a PNP transistor was initially selected
as a high-side switch for the common-anode pin.

### 5.2 PNP Driver Prototype (Version 1)

A 2N3906 PNP transistor was used as a high-side
switch to control the common-anode pin.

Reference:
[2N3906 Datasheet](https://www.alldatasheet.com/html-pdf/11471/ONSEMI/2N3906/365/2/2N3906.html)

#### Base Resistor Calculation

Estimated maximum digit current: 32.6 mA

Forced current gain: 10

Base current:

Ib = 32.6 / 10 = 3.26 mA

Using VBE = 0.95 V and GPIO VOL = 0.2 V
as design assumptions:

Rb = (3.3 - 0.95 - 0.2) / 0.00326

Rb = 659.5 ohms

A 680-ohm resistor was selected for the prototype.

A 10k-ohm pull-up resistor was also added to keep
the transistor off during startup.

#### GPIO Configuration

| Function | STM32 Pin |
|---|---|
| Segment A | PA0 |
| Segment B | PA1 |
| Segment C | PA2 |
| Segment D | PA3 |
| Segment E | PA4 |
| Segment F | PA5 |
| Segment G | PA6 |
| Decimal Point | PA7 |
| DIG1 | PB0 |
| DIG2 | PB1 |
| DIG3 | PB8 |
| DIG4 | PB9 |

All pins were configured as GPIO outputs with
an initial HIGH level for the PNP design.

![GPIO Configuration](docs/images/PIN_setup1.png)

#### Single Segment Test

Before connecting all four digits, I tested
Segment E of the first digit using one PNP transistor.

| GPIO Output | Transistor | Segment |
|---|---|---|
| LOW | ON | ON |
| HIGH | OFF | OFF |

The following code was used to test GPIO control:

```c
HAL_GPIO_WritePin(DIG1_GPIO_Port, DIG1_Pin, GPIO_PIN_RESET);
HAL_Delay(500);

HAL_GPIO_WritePin(DIG1_GPIO_Port, DIG1_Pin, GPIO_PIN_SET);
HAL_Delay(500);
```

The segment blinked successfully at 500 ms intervals,
while the OLED continued to operate normally.

![PNP Driver Test](docs/images/SEG_test1.png)


https://github.com/user-attachments/assets/e33f16bf-678e-435c-898d-13b7ad5e74f3


#### Design Considerations

The single-segment prototype worked successfully.

However, extending this design to four digits
would require four transistors and additional resistors.

*To reduce wiring complexity and save breadboard space
for buttons and other peripherals, I decided to
evaluate a simplified GPIO driver design.*

### 5.3 Direct GPIO Drive (Version 2)

After testing the PNP transistor circuit, I decided
to simplify the hardware by using direct GPIO control
with a lower segment current.

Each segment uses two 1kΩ resistors in series,
giving a total resistance of 2kΩ.

Only one digit is enabled at a time to limit the
current supplied by each digit GPIO.

For this common-anode display:

- Digit HIGH: enabled
- Digit LOW: disabled
- Segment LOW: ON (when the digit is enabled)
- Segment HIGH: OFF (when the digit is enabled)

The decimal point is not used in this project.
**Segment Pin Assignment**

| Segment | Display Pin | STM32 | Resistance |
|---|---|---|---|
| A | 11 | PA0 | 2kΩ |
| B | 7 | PA1 | 2kΩ |
| C | 4 | PA2 | 2kΩ |
| D | 2 | PA3 | 2kΩ |
| E | 1 | PA4 | 2kΩ |
| F | 10 | PA5 | 2kΩ |
| G | 5 | PA6 | 2kΩ |
| DP | 3 | Not connected | - |

**Digit Pin Assignment**

| Digit | Display Pin | STM32 |
|---|---|---|
| DIG1 | 12 | PB0 |
| DIG2 | 9 | PB1 |
| DIG3 | 8 | PB8 |
| DIG4 | 6 | PB9 |

The four digits share the same seven segment lines.
A total of 11 GPIO pins and 14 resistors are used.
**Current Calculation**

The measured forward voltage of the LED was 1.763V.

With a 3.3V supply and a 2kΩ resistor per segment,
the estimated current is:

I = (3.3 - 1.763) / 2000 = 0.769mA

When all seven segments are ON:

I_total = 7 × 0.769 = 5.38mA

The estimated total current is below the 8mA
GPIO design target.

**Current Verification**

To verify the current, I displayed the number 8
on the first digit and measured the voltage across
each pair of resistors using a multimeter.

The current was calculated using Ohm's law:

I = V / R

| Measurement | Voltage Drop | Calculated Current |
|---|---|---|
| 1 | 1.27V | 0.635mA |
| 2 | 1.25V | 0.625mA |
| 3 | 1.23V | 0.615mA |
| 4 | 1.28V | 0.640mA |
| 5 | 1.28V | 0.640mA |
| 6 | 1.26V | 0.630mA |
| 7 | 1.20V | 0.600mA |
| Total | - | 4.385mA |

The calculated total current was approximately 4.39mA,
which was below the 8mA design target.

The display brightness was also acceptable during
the static GPIO test.
![STM32 GPIO Electrical Characteristics](docs/images/STM32_data.png)

*STM32 GPIO electrical characteristics from the datasheet.*

**Four-Digit Sequential Test**

After verifying the current, I connected the
remaining three digit pins.

I used HAL_Delay(500) to turn on each digit
for 500ms and display the number 8.

Each digit was turned off before enabling
the next one.

All four digits were tested successfully,
and the OLED continued to work normally.

**Demo Videos**

- [Direct GPIO Drive Test]


https://github.com/user-attachments/assets/ed7d0371-213e-4834-a778-3e7be1e9406a


- [Four-Digit Sequential Test]


https://github.com/user-attachments/assets/00cc4ccc-38f6-4c39-b83e-bf12ad64c9ef



**Troubleshooting**

Some segments did not light up during testing.

After checking the wiring and reseating the
loose connections, all four digits worked normally.

### 5.4 Timer-Based Multiplexing

Instead of using `HAL_Delay()` to switch between digits,
TIM2 was used to refresh the four-digit seven-segment display
through periodic interrupts.

#### 5.4.1 Timer Configuration

TIM2 was configured to generate an interrupt every 1 ms.

| Parameter | Value |
|---|---|
| Timer Clock | 8 MHz |
| Prescaler (PSC) | 7 |
| Counter Period (ARR) | 999 |
| Counter Frequency | 1 MHz |
| Interrupt Frequency | 1000 Hz |
| Digit Scan Interval | 1 ms |
| Full Refresh Period | 4 ms |
| Refresh Rate per Digit | 250 Hz |
| Duty Cycle | Approximately 25% |

![TIM2 Configuration](docs/images/Timer_setup.png)

*TIM2 configuration in STM32CubeMX.*

**Timer Calculation**

- Counter Frequency = 8,000,000 / (7 + 1) = 1 MHz
- Interrupt Frequency = 1,000,000 / (999 + 1) = 1000 Hz
- Interrupt Period = 1 / 1000 = 1 ms
- Full Refresh Period = 1 × 4 = 4 ms
- Refresh Rate per Digit = 1000 / 4 = 250 Hz
- Duty Cycle ≈ 1 / 4 × 100% = 25%

Each interrupt refreshes one digit.
All four digits are refreshed every 4 ms.

#### 5.4.2 Seven-Segment Driver

Two separate files were created to organize the display driver:

- `seven_segment.h`
- `seven_segment.c`

The driver includes:

- Lookup table for numbers 0–9
- GPIO pin mapping
- Four-digit display buffer
- Current digit index
- Segment control and digit scanning functions

#### 5.4.3 Multiplexing Process

Each timer interrupt performs the following steps:

1. Turn off all digits.
2. Update the segment pattern.
3. Enable the current digit.
4. Move to the next digit.
5. Return to the first digit after the fourth digit.

Turning off all digits before updating the segment pattern
helps prevent ghosting.

#### 5.4.4 Timer Interrupt

TIM2 is started using:

```c
HAL_TIM_Base_Start_IT(&htim2);
```

The scanning function is called inside
`HAL_TIM_PeriodElapsedCallback()`.

This allows the display to refresh independently of the
main loop without using blocking delays.

#### 5.4.5 Test Result

The four-digit display successfully displayed `1234`
while the OLED displayed the game information.

- [Timer Multiplexing Test]


https://github.com/user-attachments/assets/1cada86e-2814-45e9-8a8a-82a2bbae2e55



### 5.5 Dynamic Score Update

After completing timer-based multiplexing,
I added a function to update the scores
of both players dynamically.

#### 5.5.1 Score Conversion

Each player uses two digits to display
their current score.

The score is separated into tens and ones
using division (`/`) and modulo (`%`).

| Buffer Index | Description |
| --- | --- |
| 0 | Player A - Tens |
| 1 | Player A - Ones |
| 2 | Player B - Tens |
| 3 | Player B - Ones |

For example, when Player A has 8 points
and Player B has 12 points, the display
buffer contains `{0, 8, 1, 2}`.
#### 5.5.2 Shared Display Buffer

The main program updates the scores,
while TIM2 reads the buffer every 1 ms
to refresh the display.

```c
static volatile uint8_t display_buffer[4] = {0, 0, 0, 0};
```

I used `volatile` because the buffer
is shared between the main program
and the interrupt.

However, `volatile` alone cannot prevent
the interrupt from reading the buffer
while it is being updated.

To avoid this problem, I temporarily
disabled interrupts during the update.

#### 5.5.3 Implementation

I created `SevenSegment_SetScore()`
to update the scores of both players.

Before updating the buffer, I saved
the current interrupt state and
temporarily disabled interrupts.

Once the update was finished,
I restored the original interrupt state.

```c
void SevenSegment_SetScore(uint8_t scoreA, uint8_t scoreB)
{
    // Save the current interrupt state
    uint32_t primask = __get_PRIMASK();

    // Disable interrupts
    __disable_irq();

    // Player A
    display_buffer[0] = scoreA / 10;
    display_buffer[1] = scoreA % 10;

    // Player B
    display_buffer[2] = scoreB / 10;
    display_buffer[3] = scoreB % 10;

    // Restore the interrupt state
    __set_PRIMASK(primask);
}
```

#### 5.5.4 Test Result

I tested the function by changing
the scores of both players.

The display updated correctly while
TIM2 continued scanning all four digits.

The OLED also worked normally
during the test.

- [Dynamic Score Update Test]


https://github.com/user-attachments/assets/e3ddc680-e1de-411a-a322-fd0cc268b0c2



## 6. Button Input and EXTI

### 6.1 Button Wiring

| Button | GPIO | Function |
|---|---|---|
| BTN_A | PB12 | Player A score |
| BTN_B | PB13 | Player B score |
| BTN_C | PB14 | Game control |

### 6.2 GPIO and NVIC Configuration

- GPIO Mode: EXTI Falling Edge
- Pull-up: Internal Pull-up
- EXTI15_10 Priority: 1
- TIM2 Priority: 0

![Button GPIO Configuration](docs/images/BTN_GPIO.png)

![NVIC Configuration](docs/images/NVIC_setup.png)

### 6.3 Button Interrupt Testing

I tested all three buttons by toggling the onboard LED
inside `HAL_GPIO_EXTI_Callback()`.

All three buttons successfully triggered interrupts.
The OLED and seven-segment display continued to work normally.

However, the LED sometimes toggled multiple times
during a single button press or release, likely due to
mechanical switch bounce.

TIM2 was assigned a higher interrupt priority than EXTI15_10 to minimize timing disruptions during seven-segment display multiplexing.

This allows TIM2 to preempt the button interrupt handler, helping maintain a stable display refresh rate even when button interrupts occur.

### 6.4 Button Driver Implementation

I created a separate button module to handle button
interrupts, software debouncing, and button events.

- `button.h`: Button IDs and public function declarations.
- `button.c`: GPIO mapping, button states, debounce logic,
  and event handling.

#### 6.4.1 Button Data Structure

Each button maintains its own state, timestamp,
event flag, and interrupt flag.

```c
typedef struct
{
    Button_State state;
    uint32_t last_tick;
    uint8_t event;
    volatile uint8_t irq_pending;
} Button_Data;

static Button_Data buttons[BUTTON_COUNT];
```

Using a structure array allows all buttons to share
the same processing logic while maintaining independent
debounce states.

The interrupt flag is declared as `volatile` because
it is modified inside an interrupt handler.

#### 6.4.2 Driver Functions

| Function | Description |
|---|---|
| Button_Init() | Initialize button states |
| Button_EXTI() | Set the interrupt flag |
| Button_Process() | Process the debounce state machine |
| Button_GetEvent() | Read and clear a valid button event |

#### 6.4.3 Software Debounce FSM

Four states are used to handle button presses and releases:

| State | Description |
|---|---|
| BUTTON_IDLE | Wait for a button press |
| BUTTON_DEBOUNCE_PRESS | Confirm a stable press |
| BUTTON_PRESS | Wait for button release |
| BUTTON_DEBOUNCE_RELEASE | Confirm a stable release |

A 20 ms debounce interval is used for both press
and release detection.

```c
#define DEBOUNCE_TIME 20U
```

The debounce timing is checked using `HAL_GetTick()`
instead of `HAL_Delay()`.

This allows all three buttons to be processed without
blocking the main loop.

#### 6.4.4 Interrupt and Main Loop Separation

The EXTI callback only notifies the button module.

```c
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    Button_EXTI(GPIO_Pin);
}
```

The debounce state machine runs in the main loop.

```c
Button_Process();
```

Critical sections are used to protect the shared
interrupt flags from race conditions.

This design keeps the interrupt handler short and
separates button processing from application logic.

#### 6.4.5 Test Result

- All three buttons worked independently.
- Each button press generated one valid event.
- Holding a button did not generate repeated events.
- Releasing a button did not generate extra events.
- The OLED and seven-segment display worked normally.

All functional tests passed.

## 7. Scoreboard Application

### 7.1 Basic Score Counting

After testing the button and seven-segment drivers
separately, I combined them in `main.c` to build
a simple scoreboard.

#### 7.1.1 Score Variables

I created two variables to keep track of each
player's score.

```c
static uint8_t scoreA = 0;
static uint8_t scoreB = 0;
```

Both scores start at zero when the system powers on.

#### 7.1.2 Button Functions

| Button | Function |
|---|---|
| A | Add one point to Player A |
| B | Add one point to Player B |
| C | Reset both scores to zero |

`Button_Process()` runs continuously in the main loop
to handle button debouncing.

Once a valid button event is detected, the corresponding
score is updated.

For example, when Button A is pressed:

```c
if (Button_GetEvent(BUTTON_A))
{
    if (scoreA < 99)
    {
        scoreA++;
    }

    SevenSegment_SetScore(scoreA, scoreB);
}
```

I used the same logic for Button B, while Button C
resets both scores to zero.

For now, each player's score is limited to 99 because
each player has only two digits on the display.

#### 7.1.3 Driver Integration

Since the button and seven-segment drivers were already
implemented, I did not need to change either driver.

The main loop handles the score updates, while TIM2
continues scanning the seven-segment display every 1 ms.

This keeps the scoring logic separate from the
hardware control.

#### 7.1.4 Test Result

- Both players' scores increased correctly.
- Holding a button did not cause repeated counting.
- Button C reset both scores to zero.
- The seven-segment display remained stable.
- The OLED continued to work normally.

The basic scoreboard now works as expected.
The next step is to add the actual table tennis
scoring rules and match logic.

[Demo Video]


https://github.com/user-attachments/assets/c5586e0e-490f-4890-9b0f-00d611b964b1



### 7.2 Scoreboard Module and Match FSM

After testing the basic score counting, I added the actual
table tennis scoring rules and match logic.

Instead of handling everything in `main.c`, I created two
separate files:

- `scoreboard.h`
- `scoreboard.c`

This keeps the scoring logic separate from the button
and display drivers.

#### 7.2.1 Scoring Rules

The scoreboard follows these rules:

- Each game is played to 11 points.
- A player must win by at least 2 points.
- If the score reaches 10:10, the game continues until
  one player leads by 2 points.
- Scoring is locked after a game ends.
- Button C starts the next game.
- The first player to win 3 games wins the match.
- All buttons are locked after the match ends.

#### 7.2.2 Scoreboard Data Structure

I used an `enum` to define four match states in
`scoreboard.h`.

```c
typedef enum {
    MATCH_READY = 0,
    MATCH_PLAYING,
    GAME_OVER,
    MATCH_OVER
} Match_State;
```

| State | Description |
| --- | --- |
| MATCH_READY | Waiting for the first point |
| MATCH_PLAYING | Game in progress |
| GAME_OVER | Waiting for the next game |
| MATCH_OVER | The match has ended |

I also used a `struct` to store all the match data
in one place.

```c
typedef struct {
    uint16_t scoreA;
    uint16_t scoreB;
    uint8_t winsA;
    uint8_t winsB;
    uint8_t game;
    Match_State state;
} Scoreboard_Data;
```

- `scoreA` and `scoreB`: Current scores.
- `winsA` and `winsB`: Number of games won.
- `game`: Current game number.
- `state`: Current match state.

In `scoreboard.c`, I declared the scoreboard data
as a static variable.

```c
static Scoreboard_Data scoreboard;
```

This keeps the original data private to `scoreboard.c`.
Other modules can get a copy of the data through
`Scoreboard_GetData()` instead of modifying it directly.

```c
Scoreboard_Data Scoreboard_GetData(void)
{
    return scoreboard;
}
```

This makes the match data easier to manage and keeps
the scoring logic separate from the display and button
drivers.

#### 7.2.3 Match Initialization and Winner Detection

I defined three constants for the scoring rules
in `scoreboard.c`.

```c
#define WIN_SCORE 11U
#define WIN_MARGIN 2U
#define WIN_GAMES 3U
```

This makes the scoring rules easier to read and modify.

When the system starts, `Scoreboard_Init()` resets
the scores and game wins, sets the game number to 1,
and changes the match state to `MATCH_READY`.

```c
void Scoreboard_Init(void)
{
    scoreboard.scoreA = 0;
    scoreboard.scoreB = 0;
    scoreboard.winsA = 0;
    scoreboard.winsB = 0;
    scoreboard.game = 1;
    scoreboard.state = MATCH_READY;
}
```

After each valid point, `Scoreboard_CheckWinner()`
checks whether either player has won the game.

```c
static void Scoreboard_CheckWinner(void)
{
    if (scoreboard.scoreA >= WIN_SCORE &&
        scoreboard.scoreA >= scoreboard.scoreB + WIN_MARGIN)
    {
        scoreboard.winsA++;
        scoreboard.state = GAME_OVER;
    }
    else if (scoreboard.scoreB >= WIN_SCORE &&
             scoreboard.scoreB >= scoreboard.scoreA + WIN_MARGIN)
    {
        scoreboard.winsB++;
        scoreboard.state = GAME_OVER;
    }

    if (scoreboard.winsA >= WIN_GAMES ||
        scoreboard.winsB >= WIN_GAMES)
    {
        scoreboard.state = MATCH_OVER;
    }
}
```

A player must reach at least 11 points and lead by
at least 2 points to win a game.

For example:

| Score (A:B) | Result |
| --- | --- |
| 11:8 | Player A wins |
| 10:10 | Continue playing |
| 11:10 | Continue playing |
| 12:10 | Player A wins |
| 10:12 | Player B wins |

Once a player wins a game, the game win count is
increased and the state changes to `GAME_OVER`.

If either player reaches 3 game wins, the state
changes to `MATCH_OVER`.

The same winner detection function is used for both
players, so there is no need to duplicate the scoring
rules.
#### 7.2.4 Point Counting and Game Transition

I created separate functions for adding points
and starting the next game.

When a player scores the first point, the state
changes from `MATCH_READY` to `MATCH_PLAYING`.

```c
void Scoreboard_AddPointA(void)
{
    if (scoreboard.state == MATCH_READY)
        scoreboard.state = MATCH_PLAYING;

    if (scoreboard.state != MATCH_PLAYING)
        return;

    if (scoreboard.scoreA == UINT16_MAX)
        return;

    scoreboard.scoreA++;

    Scoreboard_CheckWinner();
}
```

`Scoreboard_AddPointB()` uses the same logic
for Player B.

Points can only be added when the game is in progress.
Once a game or match ends, further scoring is blocked.

I also added a check to prevent integer overflow
when the score reaches `UINT16_MAX`.

Button C calls `Scoreboard_NextGame()` to start
the next game.

```c
void Scoreboard_NextGame(void)
{
    if (scoreboard.state != GAME_OVER)
        return;

    scoreboard.scoreA = 0;
    scoreboard.scoreB = 0;
    scoreboard.game++;
    scoreboard.state = MATCH_READY;
}
```

The current scores are reset, but the number of
games won by each player is preserved.

Button C has no effect during an active game or
after the match ends.

| State | Button A | Button B | Button C |
| --- | --- | --- | --- |
| MATCH_READY | Add point | Add point | No action |
| MATCH_PLAYING | Add point | Add point | No action |
| GAME_OVER | No action | No action | Next game |
| MATCH_OVER | No action | No action | No action |

Using a finite state machine (FSM) makes it easier
to control which actions are allowed in each state.

#### 7.2.5 Match State Diagram

The following diagram shows how the match state
changes during a game.

```mermaid
stateDiagram-v2
    [*] --> MATCH_READY
    MATCH_READY --> MATCH_PLAYING: First point
    MATCH_PLAYING --> MATCH_PLAYING: Add point
    MATCH_PLAYING --> GAME_OVER: Game won, fewer than 3 wins
    GAME_OVER --> MATCH_READY: Button C
    MATCH_PLAYING --> MATCH_OVER: Third game won
    MATCH_OVER --> [*]
```

The match starts in `MATCH_READY` and moves to
`MATCH_PLAYING` when the first point is scored.

After a game ends, the system waits for Button C
before starting the next game.

Once a player wins three games, the match enters
`MATCH_OVER` and all button actions are blocked.
#### 7.2.6 Test Result

I tested the scoring rules using the three buttons
and the four-digit seven-segment display.

| Test | Result |
| --- | --- |
| Normal score counting | Passed |
| 11-point winning condition | Passed |
| Deuce and 2-point winning margin | Passed |
| Score locking after a game | Passed |
| Button C during an active game | Passed |
| Starting the next game | Passed |
| Preserving game wins | Passed |
| Best-of-five match | Passed |
| Button locking after the match | Passed |

The scoring logic and match state transitions
worked as expected.

During testing, I also noticed that there was no
way to correct an accidentally added point.
I decided to add a long-press score correction
feature later.

### 7.3 OLED Integration and Display Optimization

After testing the scoring logic, I integrated the
OLED with the scoreboard module.

Both displays now use the same match data but
display different information.

| Display | Information |
| --- | --- |
| Seven-segment display | Current scores |
| OLED | Game number, game wins, and match status |

#### 7.3.1 Match Status Display

Since the match state is stored as an `enum`,
I created a function to convert it into readable
text for the OLED.

```c
static const char *Scoreboard_GetStatusText(Scoreboard_Data data)
{
    switch (data.state)
    {
        case MATCH_READY:
            return "READY";

        case MATCH_PLAYING:
            return "PLAYING";

        case GAME_OVER:
            return (data.scoreA > data.scoreB)
                   ? "A WINS GAME" : "B WINS GAME";

        case MATCH_OVER:
            return (data.winsA > data.winsB)
                   ? "A WINS MATCH" : "B WINS MATCH";

        default:
            return "UNKNOWN";
    }
}
```

| Match State | OLED Status |
| --- | --- |
| MATCH_READY | READY |
| MATCH_PLAYING | PLAYING |
| GAME_OVER | A/B WINS GAME |
| MATCH_OVER | A/B WINS MATCH |

This function only handles the display text
without changing the original match data.

I kept this function in `main.c` because it is
part of the display logic rather than the scoring
rules.
#### 7.3.2 Dynamic Text Alignment

The original status text was displayed at a fixed
X position.

```c
SSD1315_DrawString(49, 56, status);
```

However, the new status messages have different
lengths, so a fixed position does not always
keep the text centered.

Since the OLED is 128 pixels wide and each character
uses 5 pixels with 1 pixel of spacing, I calculated
the starting X position based on the string length.

```c
uint8_t status_width = strlen(status) * 6;
uint8_t status_x = (128 - status_width) / 2;

SSD1315_DrawString(status_x, 56, status);
```

The calculation is:

- Text width = String length × 6
- X position = (128 - Text width) / 2

For example:

| Status | Text Width (px) | X Position |
| --- | ---: | ---: |
| READY | 30 | 49 |
| PLAYING | 42 | 43 |
| A WINS GAME | 66 | 31 |
| A WINS MATCH | 72 | 28 |

This allows different status messages to be
automatically centered without manually setting
the X position for each message.

The current implementation is designed for short
status messages of up to 21 characters.

#### 7.3.3 Display Update and Change Detection

Instead of updating both displays every time
a button is pressed, I created a common function
to compare the previous and current match data.

```c
static void Scoreboard_UpdateDisplay(Scoreboard_Data previous,
                                     Scoreboard_Data current)
{
    // Update the seven-segment display
    if (previous.scoreA != current.scoreA ||
        previous.scoreB != current.scoreB)
    {
        SevenSegment_SetScore(
            current.scoreA > 99 ? 99 : current.scoreA,
            current.scoreB > 99 ? 99 : current.scoreB
        );
    }

    // Update the OLED
    if (previous.game != current.game ||
        previous.winsA != current.winsA ||
        previous.winsB != current.winsB ||
        previous.state != current.state)
    {
        Scoreboard_UpdateOLED(
            current.game,
            current.winsA,
            current.winsB,
            Scoreboard_GetStatusText(current)
        );
    }
}
```

The seven-segment display buffer is updated when
either player's score changes.

The OLED is only updated when the game number,
game wins, or match state changes.

| Event | Seven-Segment Update | OLED Update |
| --- | --- | --- |
| First point | Yes | Yes |
| Normal scoring | Yes | No |
| Game won | Yes | Yes |
| Next game | Yes | Yes |
| Match won | Yes | Yes |
| Invalid button action | No | No |

This reduces unnecessary I2C transfers and avoids
refreshing the OLED when its content has not changed.

Since each player only has two digits on the
seven-segment display, the displayed score is
limited to 99 without changing the actual score
stored in the scoreboard module.

The TIM2 interrupt continues scanning the
seven-segment display every 1 ms, even when
the display buffer does not change.#### 7.3.4 Main Loop Integration

After creating the scoreboard and display functions,
I simplified the main loop.

```c
Button_Process();

if (Button_GetEvent(BUTTON_A))
{
    Scoreboard_AddPointA();
}

if (Button_GetEvent(BUTTON_B))
{
    Scoreboard_AddPointB();
}

if (Button_GetEvent(BUTTON_C))
{
    Scoreboard_NextGame();
}

Scoreboard_Data current = Scoreboard_GetData();

Scoreboard_UpdateDisplay(data, current);

data = current;
```

The main loop follows these steps:

1. Process button states and software debounce.
2. Check for button events.
3. Update the match data through the scoreboard module.
4. Get the latest match data.
5. Compare the previous and current data.
6. Update the displays if needed.
7. Save the current data for the next iteration.

The main loop no longer handles the scoring rules
or display details directly.

Each module has its own responsibility, which makes
the code easier to read, maintain, and debug.

The TIM2 interrupt continues handling the
seven-segment multiplexing independently of
the main loop.

#### 7.3.5 Test Result and Demo

I tested the complete scoring system with both
the OLED and the seven-segment display.

| Test | Result |
| --- | --- |
| Initial display | Passed |
| Real-time score updates | Passed |
| Match status updates | Passed |
| Game number and game win updates | Passed |
| Deuce scoring | Passed |
| Next game transition | Passed |
| Match winner display | Passed |

Both displays worked together as expected.

The seven-segment display shows the current scores,
while the OLED shows the game number, game wins,
and match status.

The following video demonstrates the integrated
scoring system.

**Demo Video**




https://github.com/user-attachments/assets/f7e1f67e-4d1d-4d61-bbdf-cf74e87ce67f




