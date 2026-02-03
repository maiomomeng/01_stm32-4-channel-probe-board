#ifndef __74HC595_H__
#define __74HC595_H__
#include "stm32f0xx_gpio.h"
#include <stm32f0xx_misc.h>
#include <stm32f0xx_tim.h>
#include <stm32f0xx_usart.h>
#include <stm32f0xx_rcc.h>
#include <stm32f0xx_gpio.h>
#include "Clock.h"

#define SHCP_GPIO_PORT      GPIOA			              
#define SHCP_GPIO_CLK 	    RCC_AHBPeriph_GPIOA	
#define SHCP_GPIO_PIN	      GPIO_Pin_5		       
 
#define STCP_GPIO_PORT      GPIOA		              
#define STCP_GPIO_CLK 	    RCC_AHBPeriph_GPIOA
#define STCP_GPIO_PIN	   	  GPIO_Pin_4		        
 
#define DS_GPIO_PORT        GPIOA			              
#define DS_GPIO_CLK 	    	RCC_AHBPeriph_GPIOA	
#define DS_GPIO_PIN	    		GPIO_Pin_3	
  /*SI\DS\TATA   数据输入 PA3

SCK\SHCP\CLK   上升沿 移位寄存器移位  PA5

RCK\STCP\DS      上升沿 将移位寄存器中数据输出到8个口 PA4*/  
//#define HC595_SHCP_Low()      GPIO_ResetBits( SHCP_GPIO_PORT, SHCP_GPIO_PIN )
//#define HC595_SHCP_High()     GPIO_SetBits( SHCP_GPIO_PORT, SHCP_GPIO_PIN )
//#define HC595_STCP_Low()      GPIO_ResetBits( STCP_GPIO_PORT, STCP_GPIO_PIN )
//#define HC595_STCP_High()     GPIO_SetBits( STCP_GPIO_PORT, STCP_GPIO_PIN )
//#define HC595_Data_Low()      GPIO_ResetBits( DS_GPIO_PORT, DS_GPIO_PIN )
//#define HC595_Data_High()     GPIO_SetBits( DS_GPIO_PORT, DS_GPIO_PIN )
 
 #define HC595_SHCP_Low()     	GPIO_WriteBit(SHCP_GPIO_PORT, SHCP_GPIO_PIN, Bit_RESET)
#define HC595_SHCP_High()     GPIO_WriteBit(SHCP_GPIO_PORT, SHCP_GPIO_PIN, Bit_SET)
#define HC595_STCP_Low()      GPIO_WriteBit(STCP_GPIO_PORT, STCP_GPIO_PIN, Bit_RESET)
#define HC595_STCP_High()     GPIO_WriteBit(STCP_GPIO_PORT, STCP_GPIO_PIN, Bit_SET)
#define HC595_Data_Low()      GPIO_WriteBit(DS_GPIO_PORT, DS_GPIO_PIN , Bit_RESET)
#define HC595_Data_High()     GPIO_WriteBit(DS_GPIO_PORT, DS_GPIO_PIN , Bit_SET)
void HC595_GPIO_Config(void);
void HC595_Send_Byte(uint8_t byte);
void HC595_CS(void);
void HC595_Send_Multi_Byte(uint8_t *data, uint16_t len);
 
 
#endif
