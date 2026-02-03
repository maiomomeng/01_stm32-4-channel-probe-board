#ifndef __HC165__
#define __HC165__
#include <stm32f0xx_gpio.h>
#define  HC165_DATA_PORT  	GPIOC
#define  HC165_DATA_CLOCK   RCC_AHBPeriph_GPIOC
#define  HC165_DATA_PIN  		GPIO_Pin_13

#define  HC165_CLK_PORT  	GPIOC
#define  HC165_CLK_CLOCK   RCC_AHBPeriph_GPIOC
#define  HC165_CLK_PIN  		GPIO_Pin_14

#define  HC165_LD_PORT  	GPIOC
#define  HC165_LD_CLOCK   RCC_AHBPeriph_GPIOC
#define  HC165_LD_PIN  		GPIO_Pin_15

#define couple_ld_UP  			GPIO_WriteBit(HC165_LD_PORT, HC165_LD_PIN, Bit_SET)
#define couple_ld_DOWN  		GPIO_WriteBit(HC165_LD_PORT, HC165_LD_PIN, Bit_RESET)

#define couple_clk_UP  			GPIO_WriteBit(HC165_CLK_PORT, HC165_CLK_PIN, Bit_SET)
#define couple_clk_DOWN  		GPIO_WriteBit(HC165_CLK_PORT, HC165_CLK_PIN, Bit_RESET)

#define couple_dat   GPIO_ReadInputDataBit(HC165_DATA_PORT,HC165_DATA_PIN)
uint16_t read_couple(void);
void couple_init(void);
#endif

