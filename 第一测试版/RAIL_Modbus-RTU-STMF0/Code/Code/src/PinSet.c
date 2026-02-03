/*
 * @Descripttion: GPIO 引脚配置与锁控接口实现
 * @version: 1.0
 * @Author: wangkai
 * @Date: 2020-06-29 16:20:52
 * @LastEditors: wangkai
 * @LastEditTime: 2020-06-29 16:46:36
 */
// #include <stm32f0xx_gpio.h>   // STM32F0 GPIO 外设驱动头文件
#include "PinSet.h" // 引脚定义头文件（包含 LED、锁控、地址、按键等宏定义）
#include "Modbus.h" // 可能用于通信协议（此处未直接使用，但 LOCKPRO 枚举可能来自此）
// #include "Clock.h"            // 时钟配置（此处未直接使用）

/*******************************************************************************
** 函数名称: IO_PinConfig
** 功能描述: 初始化所有使用的 GPIO 引脚，包括：
**          - 指示灯（LED）
**          - 12 路锁控输出（LOCKCONTROL1~12）
**          - 风扇/O3 输出
**          - 设备地址拨码输入（ADDRBIT0~5）
**          - 按键输入（KEY）
** 注意事项:
**   - 所有输出引脚配置为推挽输出（PP），上拉（部分），50MHz 速度
**   - 输入引脚配置为上拉输入（防止浮空）
*******************************************************************************/
void IO_PinConfig(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    /*************************** 第一组：LED 指示灯（GPIOA） ***************************/
    // RCC_APB2PeriphClockCmd(, ENABLE);
    GPIO_InitStructure.GPIO_Pin = LEDMCU_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;     // 输出模式
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;    // 推挽输出
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;      // 上拉（防止悬空，但输出时影响小）
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; // 最高输出速度
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // /*************************** 第一组：LED 指示灯（GPIOB） ***************************/
    // RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOB, ENABLE);  // 使能 GPIOB 时钟

    // GPIO_InitStructure.GPIO_Pin   = LEDCOM_Pin | LEDRUN_Pin | FLASHLAMP_Pin;  // 选择引脚
    // GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;        // 输出模式
    // GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;        // 推挽输出
    // GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;         // 上拉（防止悬空，但输出时影响小）
    // GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;     // 最高输出速度
    // GPIO_Init(GPIOB, &GPIO_InitStructure);

    // // 初始状态：点亮 LED（假设低电平有效？但这里写的是 Bit_SET → 高电平）
    // // 注意：若 LED 是共阳极，则 Bit_SET 会熄灭；需根据硬件确认
    // GPIO_WriteBit(GPIOB, LEDCOM_Pin | LEDRUN_Pin, Bit_SET);

    // /********************** 第二组：锁控输出 1~6（GPIOA） **********************/
    // RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);  // 使能 GPIOA 时钟

    // GPIO_InitStructure.GPIO_Pin   = LOCKCONTROL1_Pin | LOCKCONTROL2_Pin |
    //                                LOCKCONTROL3_Pin | LOCKCONTROL4_Pin |
    //                                LOCKCONTROL5_Pin | LOCKCONTROL6_Pin;
    // GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    // GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    // GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    // // 注意：此处未设置 PuPd（默认浮空），但输出模式下通常可接受
    // GPIO_Init(GPIOA, &GPIO_InitStructure);

    // // 初始状态：所有锁关闭（输出低电平）
    // GPIO_WriteBit(GPIOA, LOCKCONTROL1_Pin | LOCKCONTROL2_Pin |
    //                      LOCKCONTROL3_Pin | LOCKCONTROL4_Pin |
    //                      LOCKCONTROL5_Pin | LOCKCONTROL6_Pin, Bit_RESET);

    // /********************** 第三组：锁控输出 7~12（GPIOB） **********************/
    // RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOB, ENABLE);  // GPIOB 时钟已使能，重复无害

    // GPIO_InitStructure.GPIO_Pin   = LOCKCONTROL7_Pin | LOCKCONTROL8_Pin |
    //                                LOCKCONTROL9_Pin | LOCKCONTROL10_Pin |
    //                                LOCKCONTROL11_Pin | LOCKCONTROL12_Pin;
    // GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    // GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    // GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    // GPIO_Init(GPIOB, &GPIO_InitStructure);

    // // 初始状态：所有锁关闭（输出低电平）
    // GPIO_WriteBit(GPIOB, LOCKCONTROL7_Pin | LOCKCONTROL8_Pin |
    //                      LOCKCONTROL9_Pin | LOCKCONTROL10_Pin |
    //                      LOCKCONTROL11_Pin | LOCKCONTROL12_Pin, Bit_RESET);

    // /********************** 第四组：风扇与臭氧输出（GPIOA） **********************/
    // RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);

    // GPIO_InitStructure.GPIO_Pin   = FANS_Pin | O3OUT_Pin;
    // GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
    // GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    // GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    // GPIO_Init(GPIOA, &GPIO_InitStructure);

    // // 初始关闭风扇和臭氧
    // GPIO_WriteBit(GPIOA, FANS_Pin | O3OUT_Pin, Bit_RESET);

    /********************** 第五组：设备地址拨码开关（GPIOB，输入） **********************/
    // 地址位 ADDRBIT0 ~ ADDRBIT5（共 6 位，支持 0~63 设备地址）
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);

    GPIO_InitStructure.GPIO_Pin = ADDRBIT5_Pin | ADDRBIT4_Pin | ADDRBIT3_Pin |
                                  ADDRBIT2_Pin | ADDRBIT1_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;      // 输入模式
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;      // 上拉（拨码开关闭合到 GND 时读低）
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; // 输入时此参数无效，但保留无妨
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    // /********************** 第六组：按键输入（GPIOF） **********************/
    // RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOF, ENABLE);  // 使能 GPIOF 时钟

    // GPIO_InitStructure.GPIO_Pin   = KEY_Pin;
    // GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;
    // GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;        // 上拉，按键按下时接地 → 读低电平
    // GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    // GPIO_Init(GPIOF, &GPIO_InitStructure);
}

/*******************************************************************************
** 函数名称: LockControlSet
** 功能描述: 统一控制 1~12 号锁的电源通断
** 参数说明:
**   - Num: 锁编号（1 ~ 12）
**   - Pro: 控制命令（POWERON / POWEROFF，类型 LOCKPRO 应在 Modbus.h 或 PinSet.h 中定义）
** 实现方式:
**   - 通过宏（如 LOCK1_POWERON）操作对应 GPIO 引脚
**   - 宏定义应在 "PinSet.h" 中，例如：
**         #define LOCK1_POWERON   GPIO_SetBits(GPIOA, LOCKCONTROL1_Pin)
**         #define LOCK1_POWEROFF  GPIO_ResetBits(GPIOA, LOCKCONTROL1_Pin)
** 注意事项:
**   - 使用 switch-case 支持 12 路独立控制
**   - 默认分支防止非法编号
*******************************************************************************/
void LockControlSet(uint8_t Num, LOCKPRO Pro)
{
    switch (Num)
    {
    case 1:
        if (Pro == POWERON)
        {
            LOCK1_POWERON;
        }
        else if (Pro == POWEROFF)
        {
            LOCK1_POWEROFF;
        }
        break;

    case 2:
        if (Pro == POWERON)
        {
            LOCK2_POWERON;
        }
        else if (Pro == POWEROFF)
        {
            LOCK2_POWEROFF;
        }
        break;

    case 3:
        if (Pro == POWERON)
        {
            LOCK3_POWERON;
        }
        else if (Pro == POWEROFF)
        {
            LOCK3_POWEROFF;
        }
        break;

    case 4:
        if (Pro == POWERON)
        {
            LOCK4_POWERON;
        }
        else if (Pro == POWEROFF)
        {
            LOCK4_POWEROFF;
        }
        break;

    case 5:
        if (Pro == POWERON)
        {
            LOCK5_POWERON;
        }
        else if (Pro == POWEROFF)
        {
            LOCK5_POWEROFF;
        }
        break;

    case 6:
        if (Pro == POWERON)
        {
            LOCK6_POWERON;
        }
        else if (Pro == POWEROFF)
        {
            LOCK6_POWEROFF;
        }
        break;

    case 7:
        if (Pro == POWERON)
        {
            LOCK7_POWERON;
        }
        else if (Pro == POWEROFF)
        {
            LOCK7_POWEROFF;
        }
        break;

    case 8:
        if (Pro == POWERON)
        {
            LOCK8_POWERON;
        }
        else if (Pro == POWEROFF)
        {
            LOCK8_POWEROFF;
        }
        break;

    case 9:
        if (Pro == POWERON)
        {
            LOCK9_POWERON;
        }
        else if (Pro == POWEROFF)
        {
            LOCK9_POWEROFF;
        }
        break;

    case 10:
        if (Pro == POWERON)
        {
            LOCK10_POWERON;
        }
        else if (Pro == POWEROFF)
        {
            LOCK10_POWEROFF;
        }
        break;

    case 11:
        if (Pro == POWERON)
        {
            LOCK11_POWERON;
        }
        else if (Pro == POWEROFF)
        {
            LOCK11_POWEROFF;
        }
        break;

    case 12:
        if (Pro == POWERON)
        {
            LOCK12_POWERON;
        }
        else if (Pro == POWEROFF)
        {
            LOCK12_POWEROFF;
        }
        break;

    default:
        // 无效锁号，静默忽略
        break;
    }
}
