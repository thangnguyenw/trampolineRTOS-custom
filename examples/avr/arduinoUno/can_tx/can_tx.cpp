#include "tpl_os.h"
#include "Arduino.h"

/* ------------------- CAN Frame ------------------- */
typedef struct {
    uint16_t id;
    uint8_t  dlc;
    uint8_t  data[8];
} CanFrame_t;

/* MCP2515 commands */
#define MCP_RESET        0xC0
#define MCP_WRITE        0x02
#define MCP_RTS_TX0      0x81
#define MCP_LOAD_TX_BUF  0x40

/* MCP2515 registers */
#define CANCTRL  0x0F
#define CNF1     0x2A
#define CNF2     0x29
#define CNF3     0x28

/* CS control */
#define CS_LOW()   (PORTB &= ~(1 << PB2))
#define CS_HIGH()  (PORTB |=  (1 << PB2))

/* ------------------- SPI ------------------- */
void SPI_Init(void) {
    DDRB |= (1 << PB2) | (1 << PB3) | (1 << PB5); // MOSI,SCK,SS output
    DDRB &= ~(1 << PB4);                           // MISO input
    SPCR = (1 << SPE) | (1 << MSTR) | (1 << SPR0); // Enable SPI, Master, clk/16
    PORTB |= (1 << PB2);                           // CS high
}

uint8_t SPI_Transfer(uint8_t data) {
    SPDR = data;
    while (!(SPSR & (1 << SPIF)));
    return SPDR;
}

static void MCP_Write(uint8_t addr, uint8_t data) {
    CS_LOW();
    SPI_Transfer(MCP_WRITE);
    SPI_Transfer(addr);
    SPI_Transfer(data);
    CS_HIGH();
}

void MCP2515_Init(void) {
    CS_LOW();
    SPI_Transfer(MCP_RESET); // Reset MCP2515
    CS_HIGH();

    MCP_Write(CANCTRL, 0x80); // Configuration mode

    // CAN 500 kbps @ 16 MHz
    MCP_Write(CNF1, 0x00);
    MCP_Write(CNF2, 0xB1);
    MCP_Write(CNF3, 0x05);

    MCP_Write(CANCTRL, 0x00); // Normal mode
}

void CAN_Send(const CanFrame_t *frame) {
    CS_LOW();
    SPI_Transfer(MCP_LOAD_TX_BUF | 0x00);

    // Standard ID
    SPI_Transfer(frame->id >> 3);
    SPI_Transfer((frame->id & 0x07) << 5);

    SPI_Transfer(0x00); // EID8
    SPI_Transfer(0x00); // EID0

    SPI_Transfer(frame->dlc & 0x0F);

    for (uint8_t i = 0; i < frame->dlc; i++) {
        SPI_Transfer(frame->data[i]);
    }

    CS_HIGH();

    // Request send
    CS_LOW();
    SPI_Transfer(MCP_RTS_TX0);
    CS_HIGH();
}

/* ------------------- LED ------------------- */
#define LED_PIN 12

void LED_Init(void) {
    
    pinMode(LED_PIN, OUTPUT);
}

/* ------------------- Setup ------------------- */
void setup() {
    Serial.begin(115200);
    LED_Init();
    Serial.println("LED init");
    SPI_Init();
    Serial.println("SPI init");
    MCP2515_Init();
    Serial.println("MCP2515 init");
}

/* ------------------- Tasks ------------------- */

/* Task gửi CAN frame */
TASK(CAN_TX_Task) {
    static uint8_t cnt = 0;
    CanFrame_t frame;

    frame.id  = 0x123;
    frame.dlc = 2;
    frame.data[0] = 0xAB;
    frame.data[1] = cnt++;

    CAN_Send(&frame);

    static unsigned int nb = 0;
	nb++;
    Serial.print(nb);
	Serial.println(" done");
	if(nb & 1) digitalWrite(13, HIGH); //odd
	else digitalWrite(13, LOW);        //even
    TerminateTask();
    
}