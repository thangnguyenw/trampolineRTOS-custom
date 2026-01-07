#include <avr/io.h>
#include <avr/interrupt.h>

#define PUL PB0
#define DIR PB1
#define ENA PB2

volatile uint16_t step_count = 0;
volatile uint16_t step_target = 0;

// Cài đặt Timer1 tạo ISR 100us
void timerInit()
{
  TCCR2A = 0;
  TCNT2 = 0;
  // clkio = 16MHz => clk = 250KHz
  TCCR2B = (1 << WGM22) | (1 << CS22); // CTC and clk = Clkio/64
                                       // interrupt each 1ms
  OCR2A = 250 - 1;
  TIMSK2 |= (1 << TOIE2);
  interrupts();
}

ISR(TIMER1_COMPA_vect) {
    static uint8_t pul_state = 0;

    if (step_count >= step_target) {
        // Dừng timer nếu đủ step
        TIMSK1 &= ~(1 << OCIE1A);
        PORTB &= ~(1 << PUL); // đảm bảo PUL LOW
        return;
    }

    if (pul_state == 0) {
        PORTB |= (1 << PUL);   // PUL HIGH
        pul_state = 1;
    } else {
        PORTB &= ~(1 << PUL);  // PUL LOW
        pul_state = 0;
        step_count++;          // tăng step khi vừa hoàn thành 1 xung
    }
}

void startStepper(uint16_t steps, uint8_t dir) {
    // Chọn chiều
    if (dir) PORTB |= (1 << DIR);
    else    PORTB &= ~(1 << DIR);

    step_count = 0;
    step_target = steps;

    // Bật timer
    TCNT1 = 0;
    TIMSK1 |= (1 << OCIE1A);
}

void setup()
{

}

TASK(Stepper_Task)
{
    // Bật stepper 2000 bước, chiều thuận
    startStepper(2000, 1);

    // terminate ngay, ISR vẫn tạo xung
    TerminateTask();
}
