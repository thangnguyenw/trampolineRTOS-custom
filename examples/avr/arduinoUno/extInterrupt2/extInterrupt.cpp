
//Note: The 'ISR' keyword is defined twice in avr targets:
//  * the one of 'tpl_os.h' (OSEK-ISR) or 
//  * the one of 'avr/interrupt.h' (interrupt handler), included by Arduino.h
// As Arduino.h includes 

#include "Arduino.h"
#include <D:\trampoline\machines\avr\arduino\libraries\SPI\src\SPI.h>
#include <D:\trampoline\machines\avr\arduino\libraries\mcp_can\mcp_can.h>
#undef ISR //remove the avr-gcc ISR version
extern "C" {
	#include "tpl_app_config.h"
	#include "tpl_os.h" //set the OSEK ISR version.
}

#define CAN_CS 9   // Chân CS MCP2515
MCP_CAN CANbus(CAN_CS);

//This simple example uses one periodic task (periodicTask), activated by an alarm (periodicAl) and 2 external interrupts.
// -> The periodic task just blink the led (pin13)
// -< The 2 interrupts (rising edge) update the period of the alarm (slower/faster).

//the period of the alarm (non protected global var!)
volatile unsigned int period = 1000; 

ISR(ISRButtonFast)
{
	
	// Serial.println("faster:aaaaaaa");
	ActivateTask(periodicTask);
	// CancelAlarm(periodicAl);
	// SetRelAlarm(periodicAl,period,period);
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


/* ------------------- SPI ------------------- */
void SPI_Init(void) {
    DDRB |= (1 << PB2) | (1 << PB3) | (1 << PB5); // MOSI,SCK,SS output
    DDRB &= ~(1 << PB4);                           // MISO input
    SPCR = (1 << SPE) | (1 << MSTR) | (1 << SPR0); // SPI Master, clk/16
    PORTB |= (1 << PB2);                           // CS high

	if (CANbus.begin(MCP_ANY, CAN_500KBPS, MCP_8MHZ) == CAN_OK) {
		Serial.println("MCP2515 Initialized Successfully");
	} 
	else {
		Serial.println("Error Initializing MCP2515");
		// while (1); // dừng nếu lỗi
	}

	CANbus.setMode(MCP_NORMAL); // chế độ normal
	Serial.println("MCP2515 Normal");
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

    MCP_Write(CANCTRL, 0x80); // config mode

    // 500 kbps @ 8 MHz
    MCP_Write(CNF1, 0x00);
    MCP_Write(CNF2, 0xB1);
    MCP_Write(CNF3, 0x05);

    // Accept all frames
    MCP_Write(0x60, 0x60); // RXB0CTRL
    MCP_Write(0x70, 0x60); // RXB1CTRL

    MCP_Write(CANINTF, 0x00); // clear flags

    MCP_Write(CANCTRL, 0x00); // normal mode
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
    // LED_Init();
    SPI_Init();
    // MCP2515_Init();
	Serial.println("MCP2515 Initialized Successfully");

	

	// CANbus.setMode(MCP_LISTENONLY); // chế độ normal
	// CANbus.setMode(MCP_NORMAL); // chế độ normal
	// Serial.println("MCP2515 Normal");

    Serial.println("CAN MCP2515 ready (ISR mode)");
}

/* ------------------- RX Task ------------------- */
TASK(periodicTask) {
    // CanFrame_t frame;

	Serial.println("k");

    // // đọc tất cả frame hiện có
    // while(CAN_Receive(&frame)) {
	// 	// Lọc ID = 0x100
	// 	// if ((frame.id & 0x7FF) != 0x100) continue;

	// 	// Nháy LED
	// 	// digitalWrite(LED_PIN, HIGH);
	// 	// for(volatile int i=0; i<10000; i++); // delay ngắn
	// 	// digitalWrite(LED_PIN, LOW);

	// 	// In thông tin frame
	// 	Serial.print("ID: 0x"); Serial.print(frame.id, HEX);
	// 	Serial.print(" DLC: "); Serial.print(frame.dlc);
	// 	Serial.print(" Data: ");
	// 	for(uint8_t i=0; i<frame.dlc; i++) {
	// 		Serial.print(frame.data[i], HEX);
	// 		Serial.print(" ");
	// 	}
	// 	Serial.println();
	// }

	long unsigned int rxId;
	unsigned char len = 0;
	unsigned char buf[8];

	// Kiểm tra có frame chưa
	if (CANbus.checkReceive() == CAN_MSGAVAIL) {
		CANbus.readMsgBuf(&rxId, &len, buf); // đọc frame

		// Lọc chỉ ID = 0x100 
		if ((rxId & 0x7FF) != 0x100) return;

		// In ra Serial
		Serial.print("Received ID: 0x");
		Serial.print(rxId & 0x7FF, HEX);
		Serial.print(" DLC: ");
		Serial.print(len);
		Serial.print(" Data: ");

		for (byte i = 0; i < len; i++) {
		if (buf[i] < 0x10) Serial.print("0"); // in 2 chữ số HEX
		Serial.print(buf[i], HEX);
		Serial.print(" ");
		}
		Serial.println();

		// Giải mã 16-bit (big-endian)
		if (len >= 2) {
		for (byte i = 0; i + 1 < len; i += 2) {
			uint16_t val = (buf[i] << 8) | buf[i + 1];
			Serial.print("  -> 16-bit: ");
			Serial.println(val);
		}
		}
	}

    TerminateTask();
}
