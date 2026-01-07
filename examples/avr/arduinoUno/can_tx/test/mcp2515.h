#ifndef MCP2515_H
#define MCP2515_H

#include <stdint.h>

typedef struct {
    uint16_t id;
    uint8_t  dlc;
    uint8_t  data[8];
} CanFrame_t;

void MCP2515_Init(void);
void CAN_Send(const CanFrame_t *frame);

#endif