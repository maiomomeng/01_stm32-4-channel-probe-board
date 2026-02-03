/*
 * @Descripttion: GPIO 引脚配置与锁控接口实现
 * @version: 1.0
 * @Author: wangkai
 * @Date: 2020-06-29 16:20:52
 * @LastEditors: error: error: git config user.name & please set dead value or install git && error: git config user.email & please set dead value or install git & please set dead value or install git
 * @LastEditTime: 2025-11-26 14:06:28
 */
#include "PinSet.h" // 引脚定义头文件（包含 LED、锁控、地址、按键等宏定义）
#include "Modbus.h" // Modbus 通信协议相关定义

/*******************************************************************************
** 函数名称: IO_PinConfig
** 功能描述: 初始化所有使用的 GPIO 引脚，包括：
**          - GPIOA: LED 指示灯（PA15）、地址拨码输入（PA0/4/5/6/7）
** 创建人员: 王福全
** 创建日期: 2025-11-26
** 注意事项:
**   - PA15 需要通过 SYSCFG 解除 JTAG 复用功能
**   - 所有输入引脚配置为上拉，防止浮空干扰
**   - GPIO_ResetBits 用于确保初始状态为低电平
*******************************************************************************/
void IO_PinConfig(void)
{
    GPIO_InitTypeDef GPIO_InitStruct;
    uint32_t led_pins;

    /*************************** GPIOA 配置 ***************************/
    // 使能 SYSCFG 时钟（用于 PA15 引脚重映射）
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGCOMPEN;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

    // 解除 PA15 的 JTAG 功能，使其可作为普通 GPIO
    SYSCFG->CFGR1 |= GPIO_Pin_15;

    // 使能 GPIOA 时钟
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);

    // 配置 PA15 为推挽输出（主控芯片 LED 指示灯）
    led_pins = GPIO_Pin_15;
    GPIO_InitStruct.GPIO_Pin = led_pins;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;  // 输出模式
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP; // 推挽输出
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
    GPIO_ResetBits(GPIOA, led_pins); // 初始化为低电平（LED 熄灭）

    // 配置 PA4/5/6/7 为上拉输入（传感器获取输入信号）
    led_pins = GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitStruct.GPIO_Pin = led_pins;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN; // 输入模式
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP; // 上拉电阻
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
    GPIO_ResetBits(GPIOA, led_pins); // 确保初始状态稳定

    // 配置 ADDRBIT1~5（地址位输入，支持 0~31 设备地址）
    GPIO_InitStruct.GPIO_Pin = ADDRBIT5_Pin | ADDRBIT4_Pin | ADDRBIT3_Pin |
                               ADDRBIT2_Pin | ADDRBIT1_Pin;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IN;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/*******************************End of File************************************/
