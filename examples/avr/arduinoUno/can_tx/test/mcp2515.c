#include <avr/io.h>
#include "spi.h"
#include "mcp2515.h"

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

static void MCP_Write(uint8_t addr, uint8_t data) {
    CS_LOW();
    SPI_Transfer(MCP_WRITE);
    SPI_Transfer(addr);
    SPI_Transfer(data);
    CS_HIGH();
}

void MCP2515_Init(void) {

    /* Reset MCP2515 */
    CS_LOW();
    SPI_Transfer(MCP_RESET);
    CS_HIGH();

    /* Configuration mode */
    MCP_Write(CANCTRL, 0x80);

    /* CAN 500 kbps @ 16 MHz */
    MCP_Write(CNF1, 0x00);
    MCP_Write(CNF2, 0x90);
    MCP_Write(CNF3, 0x02);

    /* Normal mode */
    MCP_Write(CANCTRL, 0x00);
}

void CAN_Send(const CanFrame_t *frame) {

    CS_LOW();
    SPI_Transfer(MCP_LOAD_TX_BUF | 0x00);

    /* Standard ID */
    SPI_Transfer(frame->id >> 3);
    SPI_Transfer((frame->id & 0x07) << 5);

    SPI_Transfer(0x00); /* EID8 */
    SPI_Transfer(0x00); /* EID0 */

    SPI_Transfer(frame->dlc & 0x0F);

    for (uint8_t i = 0; i < frame->dlc; i++) {
        SPI_Transfer(frame->data[i]);
    }

    CS_HIGH();

    /* Request send */
    CS_LOW();
    SPI_Transfer(MCP_RTS_TX0);
    CS_HIGH();
}
