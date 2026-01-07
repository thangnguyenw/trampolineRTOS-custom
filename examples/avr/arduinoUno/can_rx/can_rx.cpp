// #include "tpl_os.h"
// #include "Arduino.h"

// /* ------------------- CAN Frame ------------------- */
// typedef struct {
//     uint16_t id;
//     uint8_t  dlc;
//     uint8_t  data[8];
// } CanFrame_t;

// /* ------------------- MCP2515 commands ------------------- */
// #define MCP_RESET        0xC0
// #define MCP_WRITE        0x02
// #define MCP_READ         0x03
// #define MCP_READ_RX0     0x90
// #define MCP_READ_RX1     0x94

// /* MCP2515 registers */
// #define CANCTRL  0x0F
// #define CNF1     0x2A
// #define CNF2     0x29
// #define CNF3     0x28
// #define CANINTF  0x2C
// #define RX0IF    0x01
// #define RX1IF    0x02

// /* ------------------- Chip Select ------------------- */
// #define CS_LOW()   (PORTB &= ~(1 << PB2))
// #define CS_HIGH()  (PORTB |=  (1 << PB2))

// /* ------------------- SPI ------------------- */
// void SPI_Init(void) {
//     DDRB |= (1 << PB2) | (1 << PB3) | (1 << PB5); // MOSI,SCK,SS output
//     DDRB &= ~(1 << PB4);                           // MISO input
//     SPCR = (1 << SPE) | (1 << MSTR) | (1 << SPR0); // SPI Master, clk/16
//     PORTB |= (1 << PB2);                           // CS high
// }

// uint8_t SPI_Transfer(uint8_t data) {
//     SPDR = data;
//     while (!(SPSR & (1 << SPIF)));
//     return SPDR;
// }

// /* ------------------- MCP2515 Basic ------------------- */
// static void MCP_Write(uint8_t addr, uint8_t data) {
//     CS_LOW();
//     SPI_Transfer(MCP_WRITE);
//     SPI_Transfer(addr);
//     SPI_Transfer(data);
//     CS_HIGH();
// }

// static uint8_t MCP_Read(uint8_t addr) {
//     uint8_t val;
//     CS_LOW();
//     SPI_Transfer(MCP_READ);
//     SPI_Transfer(addr);
//     val = SPI_Transfer(0x00);
//     CS_HIGH();
//     return val;
// }

// static void MCP_ClearRXFlag(uint8_t flag) {
//     uint8_t val = MCP_Read(CANINTF);
//     val &= ~flag;
//     MCP_Write(CANINTF, val);
// }

// /* ------------------- MCP2515 Init ------------------- */
// void MCP2515_Init(void) {
//     CS_LOW();
//     SPI_Transfer(MCP_RESET);
//     CS_HIGH();

//     MCP_Write(CANCTRL, 0x80); // Configuration mode

//     // CAN 500 kbps @ 8 MHz
//     MCP_Write(CNF1, 0x00);
//     MCP_Write(CNF2, 0xB1);
//     MCP_Write(CNF3, 0x05);

//     MCP_Write(CANCTRL, 0x00); // Normal mode
// }

// /* ------------------- CAN Receive Safe ------------------- */
// uint8_t CAN_Receive(CanFrame_t *frame) {
//     uint8_t intf = MCP_Read(CANINTF);

//     // RX0 buffer
//     if(intf & RX0IF) {
//         CS_LOW();
//         SPI_Transfer(MCP_READ_RX0);

//         uint8_t idh = SPI_Transfer(0x00);
//         uint8_t idl = SPI_Transfer(0x00);
//         frame->id = (idh << 3) | (idl >> 5);

//         SPI_Transfer(0x00); // EID8
//         SPI_Transfer(0x00); // EID0

//         frame->dlc = SPI_Transfer(0x00) & 0x0F;
//         if(frame->dlc > 8) frame->dlc = 8;

//         for(uint8_t i=0; i<frame->dlc; i++)
//             frame->data[i] = SPI_Transfer(0x00);

//         CS_HIGH();
//         MCP_ClearRXFlag(RX0IF);
//         return 1;
//     }

//     // RX1 buffer
//     if(intf & RX1IF) {
//         CS_LOW();
//         SPI_Transfer(MCP_READ_RX1);

//         uint8_t idh = SPI_Transfer(0x00);
//         uint8_t idl = SPI_Transfer(0x00);
//         frame->id = (idh << 3) | (idl >> 5);

//         SPI_Transfer(0x00);
//         SPI_Transfer(0x00);

//         frame->dlc = SPI_Transfer(0x00) & 0x0F;
//         if(frame->dlc > 8) frame->dlc = 8;

//         for(uint8_t i=0; i<frame->dlc; i++)
//             frame->data[i] = SPI_Transfer(0x00);

//         CS_HIGH();
//         MCP_ClearRXFlag(RX1IF);
//         return 1;
//     }

//     return 0; // Không có frame
// }

// /* ------------------- LED ------------------- */
// #define LED_PIN 13
// void LED_Init(void) { pinMode(LED_PIN, OUTPUT); }

// /* ------------------- Setup ------------------- */
// void setup() {
//     Serial.begin(115200);
//     LED_Init();
//     Serial.println("LED init");
//     SPI_Init();
//     Serial.println("SPI init");
//     MCP2515_Init();
//     Serial.println("MCP2515 init");
//     Serial.println("CAN MCP2515 ready (polling, no ISR)");
// }

// /* ------------------- RX Task ------------------- */
// TASK(CAN_RX_Task) {
//     CanFrame_t frame;

//     // Lấy flag RX
//     uint8_t intf = MCP_Read(CANINTF);

//     if(intf & (RX0IF | RX1IF)) { // Chỉ đọc khi có frame
//         if(CAN_Receive(&frame)) {
//             // Xử lý frame
//             digitalWrite(LED_PIN, HIGH);
//             // Thay delay bằng 1 khoảng ngắn không block RTOS
//             for(volatile int i=0;i<10000;i++); 
//             digitalWrite(LED_PIN, LOW);

//             Serial.print("ID: 0x"); Serial.print(frame.id, HEX);
//             Serial.print(" DLC: "); Serial.print(frame.dlc);
//             Serial.print(" Data: ");
//             for(uint8_t i=0; i<frame.dlc; i++) {
//                 Serial.print(frame.data[i], HEX);
//                 Serial.print(" ");
//             }
//             Serial.println();
//         }
//     }

//     TerminateTask();

// }

#include "Arduino.h"
#undef ISR
extern "C" {
	#include "tpl_app_config.h"
	#include "tpl_os.h" //set the OSEK ISR version.
}

/* ------------------- CAN Frame ------------------- */
typedef struct {
    uint16_t id;
    uint8_t  dlc;
    uint8_t  data[8];
} CanFrame_t;

/* ------------------- MCP2515 commands ------------------- */
#define MCP_RESET        0xC0
#define MCP_WRITE        0x02
#define MCP_READ         0x03
#define MCP_READ_RX0     0x90
#define MCP_READ_RX1     0x94

/* MCP2515 registers */
#define CANCTRL  0x0F
#define CNF1     0x2A
#define CNF2     0x29
#define CNF3     0x28
#define CANINTF  0x2C
#define RX0IF    0x01
#define RX1IF    0x02

/* ------------------- Chip Select ------------------- */
#define CS_LOW()   (PORTB &= ~(1 << PB2))
#define CS_HIGH()  (PORTB |=  (1 << PB2))

volatile unsigned int period = 1000; 

ISR(ISR_CAN) {
    Serial.println("aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa");
    CancelAlarm(periodicAl);
	SetRelAlarm(periodicAl,period,period);
    // ActivateTask(CAN_RX_Task); // khi MCP2515 báo frame, task chạy
}

/* ------------------- SPI ------------------- */
void SPI_Init(void) {
    DDRB |= (1 << PB2) | (1 << PB3) | (1 << PB5); // MOSI,SCK,SS output
    DDRB &= ~(1 << PB4);                           // MISO input
    SPCR = (1 << SPE) | (1 << MSTR) | (1 << SPR0); // SPI Master, clk/16
    PORTB |= (1 << PB2);                           // CS high
}

uint8_t SPI_Transfer(uint8_t data) {
    SPDR = data;
    while (!(SPSR & (1 << SPIF)));
    return SPDR;
}

/* ------------------- MCP2515 Basic ------------------- */
static void MCP_Write(uint8_t addr, uint8_t data) {
    CS_LOW();
    SPI_Transfer(MCP_WRITE);
    SPI_Transfer(addr);
    SPI_Transfer(data);
    CS_HIGH();
}

static uint8_t MCP_Read(uint8_t addr) {
    uint8_t val;
    CS_LOW();
    SPI_Transfer(MCP_READ);
    SPI_Transfer(addr);
    val = SPI_Transfer(0x00);
    CS_HIGH();
    return val;
}

static void MCP_ClearRXFlag(uint8_t flag) {
    uint8_t val = MCP_Read(CANINTF);
    val &= ~flag;
    MCP_Write(CANINTF, val);
}

/* ------------------- MCP2515 Init ------------------- */
void MCP2515_Init(void) {
    CS_LOW();
    SPI_Transfer(MCP_RESET);
    CS_HIGH();

    MCP_Write(CANCTRL, 0x80); // Configuration mode

    // CAN 500 kbps @ 8 MHz
    MCP_Write(CNF1, 0x00);
    MCP_Write(CNF2, 0xB1);
    MCP_Write(CNF3, 0x05);

    MCP_Write(CANCTRL, 0x00); // Normal mode
}

/* ------------------- CAN Receive ------------------- */
uint8_t CAN_Receive(CanFrame_t *frame) {
    uint8_t intf = MCP_Read(CANINTF);

    // RX0 buffer
    if(intf & RX0IF) {
        CS_LOW();
        SPI_Transfer(MCP_READ_RX0);

        uint8_t idh = SPI_Transfer(0x00);
        uint8_t idl = SPI_Transfer(0x00);
        frame->id = (idh << 3) | (idl >> 5);

        SPI_Transfer(0x00); // EID8
        SPI_Transfer(0x00); // EID0

        frame->dlc = SPI_Transfer(0x00) & 0x0F;
        if(frame->dlc > 8) frame->dlc = 8;

        for(uint8_t i=0; i<frame->dlc; i++)
            frame->data[i] = SPI_Transfer(0x00);

        CS_HIGH();
        MCP_ClearRXFlag(RX0IF);
        return 1;
    }

    // RX1 buffer
    if(intf & RX1IF) {
        CS_LOW();
        SPI_Transfer(MCP_READ_RX1);

        uint8_t idh = SPI_Transfer(0x00);
        uint8_t idl = SPI_Transfer(0x00);
        frame->id = (idh << 3) | (idl >> 5);

        SPI_Transfer(0x00);
        SPI_Transfer(0x00);

        frame->dlc = SPI_Transfer(0x00) & 0x0F;
        if(frame->dlc > 8) frame->dlc = 8;

        for(uint8_t i=0; i<frame->dlc; i++)
            frame->data[i] = SPI_Transfer(0x00);

        CS_HIGH();
        MCP_ClearRXFlag(RX1IF);
        return 1;
    }

    return 0; // Không có frame
}

/* ------------------- LED ------------------- */
#define LED_PIN 13
void LED_Init(void) { pinMode(LED_PIN, OUTPUT); }

/* ------------------- Setup ------------------- */
void setup() {
    Serial.begin(115200);
    LED_Init();
    SPI_Init();
    MCP2515_Init();

    Serial.println("CAN MCP2515 ready (ISR mode)");
}

/* ------------------- RX Task ------------------- */
TASK(periodicTask) {
    CanFrame_t frame;

    // đọc tất cả frame hiện có
    // while(CAN_Receive(&frame)) {
    //     digitalWrite(LED_PIN, HIGH);
    //     for(volatile int i=0;i<10000;i++); // delay ngắn
    //     digitalWrite(LED_PIN, LOW);

    //     Serial.print("ID: 0x"); Serial.print(frame.id, HEX);
    //     Serial.print(" DLC: "); Serial.print(frame.dlc);
    //     Serial.print(" Data: ");
    //     for(uint8_t i=0; i<frame.dlc; i++) {
    //         Serial.print(frame.data[i], HEX);
    //         Serial.print(" ");
    //     }
    //     Serial.println();
    // }

    TerminateTask();
}
