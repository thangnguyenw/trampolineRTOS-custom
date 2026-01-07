#include <avr/io.h>
#include "spi.h"

/*
 * SPI pins Arduino Uno
 * MOSI = PB3
 * MISO = PB4
 * SCK  = PB5
 * SS   = PB2 (CS MCP2515)
 */

void SPI_Init(void) {

    /* MOSI, SCK, SS output */
    DDRB |= (1 << PB2) | (1 << PB3) | (1 << PB5);

    /* MISO input */
    DDRB &= ~(1 << PB4);

    /* Enable SPI, Master, clk/16 */
    SPCR = (1 << SPE) | (1 << MSTR) | (1 << SPR0);

    /* CS high */
    PORTB |= (1 << PB2);
}

uint8_t SPI_Transfer(uint8_t data) {
    SPDR = data;
    while (!(SPSR & (1 << SPIF)));
    return SPDR;
}
