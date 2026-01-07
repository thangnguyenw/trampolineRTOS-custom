// #include "tpl_os.h"

// #include <Arduino.h>
// #include <avr/io.h>
// #include <util/delay.h>
// #include <stdlib.h>

// /* ================= CONFIG ================= */
// #define F_CPU     16000000UL
// #define I2C_FREQ  100000UL
// #define LCD_ADDR  0x27

// /* ================= I2C (TWI) ================= */
// void I2C_Init(void)
// {
//     TWSR = 0x00;
//     TWBR = ((F_CPU / I2C_FREQ) - 16) / 2;
//     TWCR = (1 << TWEN);
// }

// void I2C_Start(uint8_t addr)
// {
//     TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
//     while (!(TWCR & (1 << TWINT)));

//     TWDR = addr << 1;
//     TWCR = (1 << TWINT) | (1 << TWEN);
//     while (!(TWCR & (1 << TWINT)));
// }

// void I2C_Write(uint8_t data)
// {
//     TWDR = data;
//     TWCR = (1 << TWINT) | (1 << TWEN);
//     while (!(TWCR & (1 << TWINT)));
// }

// void I2C_Stop(void)
// {
//     TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
// }

// /* ================= LCD (PCF8574) ================= */
// /*
//  P0 RS
//  P1 RW
//  P2 EN
//  P3 BACKLIGHT
//  P4 D4
//  P5 D5
//  P6 D6
//  P7 D7
// */
// #define LCD_RS 0x01
// #define LCD_EN 0x04
// #define LCD_BL 0x08

// void lcd_write(uint8_t data)
// {
//     I2C_Start(LCD_ADDR);
//     I2C_Write(data | LCD_BL);
//     I2C_Stop();
// }

// void lcd_pulse(uint8_t data)
// {
//     lcd_write(data | LCD_EN);
//     _delay_us(1);
//     lcd_write(data & ~LCD_EN);
// }

// void lcd_send4(uint8_t data)
// {
//     lcd_pulse(data);
// }

// void lcd_cmd(uint8_t cmd)
// {
//     lcd_send4(cmd & 0xF0);
//     lcd_send4((cmd << 4) & 0xF0);
//     _delay_ms(2);
// }

// void lcd_data(uint8_t data)
// {
//     lcd_send4((data & 0xF0) | LCD_RS);
//     lcd_send4(((data << 4) & 0xF0) | LCD_RS);
// }

// void lcd_init(void)
// {
//     _delay_ms(50);

//     lcd_send4(0x30);
//     _delay_ms(5);
//     lcd_send4(0x30);
//     _delay_ms(5);
//     lcd_send4(0x30);
//     _delay_ms(5);

//     lcd_send4(0x20);   // 4-bit

//     lcd_cmd(0x28);     // 16x2
//     lcd_cmd(0x0C);     // display ON
//     lcd_cmd(0x06);     // entry mode
//     lcd_cmd(0x01);     // clear
// }

// void lcd_clear(void)
// {
//     lcd_cmd(0x01);
// }

// void lcd_setCursor(uint8_t col, uint8_t row)
// {
//     lcd_cmd((row ? 0xC0 : 0x80) + col);
// }

// void lcd_print(const char *s)
// {
//     while (*s)
//         lcd_data(*s++);
// }

// /* ================= SETUP ================= */

// void setup(void)
// {
//     Serial.begin(115200);
//     Serial.println("Setup start");

//     I2C_Init();
//     lcd_init();

//     Serial.println("LCD initialized");
// }

// /* ================= TRAMPOLINE TASK ================= */

// TASK(LCD_Task)
// {
//     static uint8_t initialized = 0;

//     if (!initialized)
//     {
//         setup();
//         initialized = 1;
//     }

//     Serial.println("LCD_Task running");

//     lcd_clear();
//     lcd_setCursor(0, 0);
//     lcd_print("HELLO");

//     lcd_setCursor(0, 1);
//     lcd_print("TRAMPOLINE");

//     Serial.println("LCD updated");

//     _delay_ms(2000);

//     TerminateTask();
// }


#include "tpl_os.h"
#include <Arduino.h>
#include <avr/io.h>
#include <util/delay.h>

/* ================= CONFIG STEP MOTOR ================= */
// #define PUL PB0   // Arduino pin 7
// #define DIR PB1   // Arduino pin 6
// #define ENA PB2   // Arduino pin 5

#define PUL 7   // Arduino pin 7
#define DIR 6   // Arduino pin 6
#define ENA 5

/* ================= CONFIG LCD/I2C ================= */
#define F_CPU     16000000UL
#define I2C_FREQ  100000UL
#define LCD_ADDR  0x27
#define LCD_RS    0x01
#define LCD_EN    0x04
#define LCD_BL    0x08

/* ================= I2C FUNCTIONS ================= */
void I2C_Init(void)
{
    TWSR = 0x00;
    TWBR = ((F_CPU / I2C_FREQ) - 16) / 2;
    TWCR = (1 << TWEN);
}

void I2C_Start(uint8_t addr)
{
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)));

    TWDR = addr << 1;
    TWCR = (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)));
}

void I2C_Write(uint8_t data)
{
    TWDR = data;
    TWCR = (1 << TWINT) | (1 << TWEN);
    while (!(TWCR & (1 << TWINT)));
}

void I2C_Stop(void)
{
    TWCR = (1 << TWINT) | (1 << TWEN) | (1 << TWSTO);
}

/* ================= LCD FUNCTIONS ================= */
void lcd_write(uint8_t data)
{
    I2C_Start(LCD_ADDR);
    I2C_Write(data | LCD_BL);
    I2C_Stop();
}

void lcd_pulse(uint8_t data)
{
    lcd_write(data | LCD_EN);
    _delay_us(1);
    lcd_write(data & ~LCD_EN);
}

void lcd_send4(uint8_t data)
{
    lcd_pulse(data);
}

void lcd_cmd(uint8_t cmd)
{
    lcd_send4(cmd & 0xF0);
    lcd_send4((cmd << 4) & 0xF0);
    _delay_ms(2);
}

void lcd_data(uint8_t data)
{
    lcd_send4((data & 0xF0) | LCD_RS);
    lcd_send4(((data << 4) & 0xF0) | LCD_RS);
}

void lcd_init(void)
{
    _delay_ms(50);

    lcd_send4(0x30);
    _delay_ms(5);
    lcd_send4(0x30);
    _delay_ms(5);
    lcd_send4(0x30);
    _delay_ms(5);

    lcd_send4(0x20); // 4-bit mode

    lcd_cmd(0x28);   // 16x2
    lcd_cmd(0x0C);   // Display ON
    lcd_cmd(0x06);   // Entry mode
    lcd_cmd(0x01);   // Clear
}

void lcd_clear(void)
{
    lcd_cmd(0x01);
}

void lcd_setCursor(uint8_t col, uint8_t row)
{
    lcd_cmd((row ? 0xC0 : 0x80) + col);
}

void lcd_print(const char *s)
{
    while (*s)
        lcd_data(*s++);
}

/* ================= INIT MOTOR ================= */
// void initMotor(void)
// {
//     pinMode(PUL, OUTPUT);
//     pinMode(DIR, OUTPUT);
//     pinMode(ENA, OUTPUT);

//     digitalWrite(ENA, HIGH); 
// }

void initMotor(void)
{
    // Set stepper pins as output
    DDRB |= (1 << PUL) | (1 << DIR) | (1 << ENA);

    // Enable driver (LOW = ON)
    PORTB |= (1 << ENA);
}

void timerInit()
{
  TCCR2A = 0;
  TCNT2 = 0;
  // clkio = 16MHz => clk = 250KHz
  TCCR2B = (1 << CS22); // CTC and clk = Clkio/64
                                       // interrupt each 1ms
  OCR2A = 50 - 1;
  TIMSK2 |= (1 << TOIE2);
  interrupts();
}

/* ================= SETUP ================= */
void setup(void)
{
    // Serial + LCD init
    Serial.begin(115200);
    timerInit();
    // I2C_Init();
    // lcd_init();
    // Serial.println("Setup complete");

    // Init motor
    initMotor();
    Serial.println("Setup complete");

}

/* ================= TASK LCD ================= */


/* ================= TASK STEPPER ================= */
// TASK(Stepper_Task)
// {
//     // --- Quay chiều thuận ---
//     Serial.println("a");
//     digitalWrite(DIR, HIGH);  // chọn hướng
//     for(int i = 0; i < 2000; i++) {   // số step tăng để thấy quay
//         digitalWrite(PUL, HIGH);
//         delayMicroseconds(300);  // HIGH đủ lâu để motor kịp lực
//         digitalWrite(PUL, LOW);
//         delayMicroseconds(300);  // LOW đủ lâu
//     }

//     delay(1000); // nghỉ 1s

//     // --- Quay chiều ngược ---
//     Serial.println("b");
//     digitalWrite(DIR, LOW);  // đổi hướng
//     for(int i = 0; i < 2000; i++) {
//         digitalWrite(PUL, HIGH);
//         delayMicroseconds(300);
//         digitalWrite(PUL, LOW);
//         delayMicroseconds(300);
//     }

//     delay(1000); // nghỉ 1s

//     TerminateTask();
// }

// TASK(Stepper_Task)
// {
//     uint16_t i;

//     // --- Quay chiều thuận ---
//     PORTB |= (1 << DIR);
//     Serial.println("a");
//     for (i = 0; i < 2000; i++)
//     {
//         PORTB |= (1 << PUL);
//         _delay_us(300);
//         PORTB &= ~(1 << PUL);
//         _delay_us(300);
//     }

//     _delay_ms(1000);

//     // --- Quay chiều ngược ---
//     PORTB &= ~(1 << DIR);
//     Serial.println("b");
//     for (i = 0; i < 2000; i++)
//     {
//         PORTB |= (1 << PUL);
//         _delay_us(1000);
//         PORTB &= ~(1 << PUL);
//         _delay_us(1000);
//     }

//     _delay_ms(1000);

//     TerminateTask();
// }  

TASK(Stepper_Task)
{
    static uint16_t step_count = 0;
    static bool dir = true;   // true = thuận, false = ngược
    static bool phase = true; // true = HIGH, false = LOW

    // --- set hướng ---
    if (dir) {
        PORTB |= (1 << PUL);
    } else {
        PORTB &= ~(1 << PUL);
    }

    // --- tạo xung ---
    if (phase) {
        PORTB |= (1 << PUL); // bật PUL
    } else {
        PORTB &= ~(1 << PUL);   // tắt PUL
        step_count++;             // hoàn thành 1 step
    }

    phase = !phase;  // đổi phase cho lần Alarm sau

    // --- đổi chiều nếu đạt 2000 step ---
    if (step_count >= 2000) {
        Serial.println("direct change");
        step_count = 0;
        dir = !dir;
    }

    TerminateTask();  // kết thúc task, Alarm gọi lại lần sau
}

