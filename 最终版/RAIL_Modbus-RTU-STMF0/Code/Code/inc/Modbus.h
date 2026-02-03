#include <stm32f0xx_misc.h>
#include <stm32f0xx_misc.h>
#include <stm32f0xx_tim.h>
#include <stm32f0xx_usart.h>
#include <stm32f0xx_rcc.h>
#include <stm32f0xx_gpio.h>
#include "CRC16.h"
#include "Clock.h"

typedef enum __bool
{
	false,
	true,
} bool;

typedef struct
{
	uint8_t myadd;		  // 本设备的地址
	uint8_t rcbuf[100];	  // MODBUS接收缓冲区
	uint16_t timout;	  // MODbus的数据断续时间
	uint8_t recount;	  // MODbus端口已经收到的数据个数
	uint8_t timrun;		  // MODbus定时器是否计时的标志
	uint8_t reflag;		  // 收到一帧数据的标志
	uint8_t Sendbuf[100]; // MODbus发送缓冲区

} MODBUS;

#define MX485CTR_Pin GPIO_Pin_1
#define MX485CTR_GPIO_Port GPIOA
#define MX485_TX_EN GPIO_WriteBit(MX485CTR_GPIO_Port, MX485CTR_Pin, Bit_SET)
#define MX485_TX_DISEN GPIO_WriteBit(MX485CTR_GPIO_Port, MX485CTR_Pin, Bit_RESET)
extern MODBUS modbus;
extern uint16_t Reg[];
extern volatile bool ComInstructions; // 指示通信
extern volatile uint32_t rx_irq_count;
void Mosbus_Init(void);
void Modbud_fun3(void); // 3号功能码处理  ---主机要读取本从机的寄存器
void Modbud_fun6(void); // 6号功能码处理
void Mosbus_Event(void);
void USART_Configuration(uint32_t bsp);
void delay_ms_tim3(uint32_t ms);
void TIM3_Int_Init(uint32_t period, uint16_t prescaler);
void Uart_SendByte(uint8_t byte);
