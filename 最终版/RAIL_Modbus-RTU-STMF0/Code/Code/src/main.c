/*
 * @Descripttion: 主控制程序 - 实现 Modbus 从机 + 4路探物条检测 + 外设管理
 * @version: V2.0
 * @Author: 王福全
 * @Date: 2025-11-26 14:05:23
 */
#include <stm32f0xx_misc.h>
#include <stm32f0xx_tim.h>
#include "stm32f0xx_syscfg.h"
#include "stm32f0xx.h"
#include <stm32f0xx_usart.h>
#include <stm32f0xx_rcc.h>
#include <stm32f0xx_gpio.h>
#include "Modbus.h"
#include "SysConfig.h"
#include "PinSet.h"
#include "Clock.h"
#include "SEGGER_RTT.h"

// ------------------------------------------------------------------------------
// 函数：AddrRefush
// 功能：读取 GPIOA 上的 5 位地址拨码开关（ADDRBIT0~4），返回设备地址
// 硬件连接：ADDRBIT0~4 接在 PA8~PA12
// ------------------------------------------------------------------------------
uint8_t AddrRefush(uint16_t *reg)
{
    uint16_t raw = (GPIOA->IDR >> 8) & 0x1F; // 提取 PA8~PA12 到 bit0~4
    uint16_t addr = (~raw) & 0x1F;           // 取反（低电平有效）并限幅
    *reg = addr;
    return (uint8_t)addr;
}

// ------------------------------------------------------------------------------
// 函数：MakeSureAddr
// 功能：抗抖动读取设备地址（连续 5 次读取一致才确认）
// ------------------------------------------------------------------------------
uint8_t MakeSureAddr(uint16_t *reg)
{
    uint8_t Count = 0;
    static uint8_t LastAddrRead = 0;
    static uint8_t ThisRead = 0;

    LastAddrRead = AddrRefush(reg);

    while (1)
    {
        delay_ms(2);
        ThisRead = AddrRefush(reg);

        if (ThisRead == LastAddrRead)
        {
            Count++;
            if (Count == 5)
            {
                return ThisRead;
            }
        }
        else
        {
            Count = 0;
        }
        LastAddrRead = ThisRead;
    }
}

// ------------------------------------------------------------------------------
// 函数：BeepLink
// 功能：LED 闪烁提示（主控芯片运行指示）
// ------------------------------------------------------------------------------
void BeepLink(uint8_t Times)
{
    while (Times-- != 0)
    {
        for (uint8_t i = 0; i < 8; i++)
        {
            GPIO_WriteBit(LEDRUN_GPIO_Port, LEDRUN_Pin, Bit_RESET);
            HAL_Delay(20);
            GPIO_WriteBit(LEDRUN_GPIO_Port, LEDRUN_Pin, Bit_SET);
            HAL_Delay(20);
        }
    }
}

// ------------------------------------------------------------------------------
// 函数：IWDG_Config
// 功能：配置独立看门狗（IWDG），超时约 0.5 秒
// ------------------------------------------------------------------------------
void IWDG_Config(void)
{
    if (RCC_GetFlagStatus(RCC_FLAG_IWDGRST) != RESET)
    {
        RCC_ClearFlag();
    }
    IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable);
    IWDG_SetPrescaler(IWDG_Prescaler_32);
    IWDG_SetReload(40000 / 64);
    IWDG_ReloadCounter();
    IWDG_Enable();
}

// ------------------------------------------------------------------------------
// 函数：ReadSensor4Channels
// 功能：读取 4 路探物条传感器状态
// 硬件连接：
//   - 传感器1(bit0): PA6（未遮挡=0/灯亮，遮挡=1/灯灭）
//   - 传感器2(bit1): PA7
//   - 传感器3(bit2): PA4
//   - 传感器4(bit3): PA5
// 返回：uint8_t，低4位有效（bit0~3 对应传感器1~4）
// 注意：每个传感器对应一组探物条，遮挡任意一个光电对管都会触发状态变化
// ------------------------------------------------------------------------------
uint8_t ReadSensor4Channels(void)
{
    uint16_t portA = GPIOA->IDR; // 读取 GPIOA 输入寄存器

    // 重新映射：PA6→bit0, PA7→bit1, PA4→bit2, PA5→bit3
    uint8_t sensor = 0;
    sensor |= ((portA >> 6) & 0x01) << 0; // PA6 → bit0
    sensor |= ((portA >> 7) & 0x01) << 1; // PA7 → bit1
    sensor |= ((portA >> 4) & 0x01) << 2; // PA4 → bit2
    sensor |= ((portA >> 5) & 0x01) << 3; // PA5 → bit3

    return sensor; // 返回 4 路状态（0=未遮挡，1=遮挡）
}

// ------------------------------------------------------------------------------
// 主函数
// ------------------------------------------------------------------------------
int main()
{
    // 初始化 Modbus 通信
    Mosbus_Init();

    // 配置系统滴答定时器（48MHz / 48000 = 1kHz → 1ms）
    SysTick_Config(48000);

    // 初始化 GPIO 引脚
    IO_PinConfig();

    // 初始化 TIM3（1ms 中断，用于精确延时）
    TIM3_Int_Init(48, 1000);

    // LED 闪烁提示启动
    BeepLink(1);

    // 延时 1 秒，等待硬件稳定
    HAL_Delay(1000);

    // 初始化独立看门狗
    IWDG_Config();

    // SEGGER_RTT_printf(0, "System Started - 4 Channel Sensor Monitor\n");

    while (1)
    {
        // 喂狗
        IWDG_ReloadCounter();

        // 1. 读取设备地址（带消抖）
        modbus.myadd = MakeSureAddr(&Reg[0]);
        Reg[0] = modbus.myadd; // 寄存器0：设备地址

        // 2. 固定波特率
        Reg[1] = 9600; // 寄存器1：波特率

        // 3. 读取 4 路探物条传感器状态（PA4~PA7）
        //    传感器状态：0=未遮挡（探物板端口灯亮），1=遮挡（探物板端口灯灭）
        uint8_t sensor4 = ReadSensor4Channels();

        // 4. 写入 Modbus 寄存器2：4路传感器状态（bit0~3有效）
        //    bit0: 传感器1状态（PA4）
        //    bit1: 传感器2状态（PA5）
        //    bit2: 传感器3状态（PA6）
        //    bit3: 传感器4状态（PA7）
        Reg[2] = (uint16_t)sensor4; // 寄存器2：4路探物条状态

        // 6. 处理 Modbus 通信（读取或写入寄存器）
        Mosbus_Event();
    }
}
