/*
 * @Descripttion: 主控制程序 - 实现 Modbus 从机 + 锁控 + 外设管理
 * @version: V1.2
 * @Author: wangkai
 * @Date: 2020-06-11 12:37:56
 * @LastEditors: wangkai
 * @LastEditTime: 2020-06-29 16:47:25
 */
#include <stm32f0xx_misc.h>  // 中断管理
#include <stm32f0xx_tim.h>   // 定时器
#include <stm32f0xx_usart.h> // 串口（用于 Modbus）
#include <stm32f0xx_rcc.h>   // 时钟控制
#include <stm32f0xx_gpio.h>  // GPIO
#include "Modbus.h"          // Modbus 协议栈
#include "SysConfig.h"       // 系统配置（如 Reg[] 定义）
#include "PinSet.h"          // 引脚宏定义（如 O3OUT_Pin）
#include "Clock.h"           // 时钟初始化
// #include "hc595.h"           // 74HC595 移位寄存器驱动（扩展输出）
// #include "hc165.h"           // 74HC165 移位寄存器驱动（扩展输入）

// -----------------------------------------------------------------------------
// 函数：AddrRefush
// 功能：读取 GPIOB 上的 6 位地址拨码开关（ADDRBIT0~5），返回设备地址
// 参数：reg - 指向 uint16_t 的指针，用于回写地址值
// 返回：uint8_t 地址（0~63）
// 硬件连接：ADDRBIT0~5 接在 PB4~PB9（即 IDR[9:4]）
// ------------------------------------------------------------------------------
uint8_t AddrRefush(uint16_t *reg)
{
    uint16_t temp = 0;
    // temp = (GPIOA->IDR & 0x03F0);
    // 读取 PA8~PA12（0x1F00 = 0b0001_1111_0000_0000）
    temp = (GPIOA->IDR & 0x1F00);

    // 取反：因为拨码开关接地表示“0”，上拉为“1”，所以低电平=有效=0 → 需取反
    temp = ~(temp >> 8); // 右移 8 位对齐到 bit0~4

    *reg = temp; // 回写到寄存器
    return (uint8_t)temp;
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

    LastAddrRead = AddrRefush(reg); // 初次读取

    while (1)
    {
        delay_ms(2);                // 延时 2ms 消抖
        ThisRead = AddrRefush(reg); // 再次读取

        if (ThisRead == LastAddrRead)
        {
            Count++;
            if (Count == 5) // 连续 5 次相同，确认地址
            {
                return ThisRead;
            }
        }
        else
        {
            Count = 0; // 不一致，重新计数
        }
        LastAddrRead = ThisRead;
    }
}

// ------------------------------------------------------------------------------
// 枚举：ON/OFF 状态
// ------------------------------------------------------------------------------
typedef enum __ONOFF
{
    off,
    on,
} S_STATUS;

// ------------------------------------------------------------------------------
// 函数：BeepLink
// 功能：蜂鸣器提示音（ LED 闪烁提示）
// 注意：这里操作的是 LEDRUN_Pin，可能是 LED 闪烁代替蜂鸣
// ------------------------------------------------------------------------------
void BeepLink(uint8_t Times)
{
    while (Times-- != 0)
    {
        // 快速闪烁 8 次（每次亮 20ms，灭 20ms）
        for (int i = 0; i < 8; i++)
        {
            GPIO_WriteBit(LEDRUN_GPIO_Port, LEDRUN_Pin, Bit_SET);
            delay_ms(20);
            GPIO_WriteBit(LEDRUN_GPIO_Port, LEDRUN_Pin, Bit_RESET);
            delay_ms(20);
        }
    }
}

// ------------------------------------------------------------------------------
// 函数：IWDG_Config
// 功能：配置独立看门狗（IWDG），超时约 0.5 秒
// LSI ≈ 40kHz, Prescaler=32 → 计数频率 ≈ 1.25kHz
// Reload = 40000/64 ≈ 625 → 625 / 1250 ≈ 0.5s
// ------------------------------------------------------------------------------
void IWDG_Config(void)
{

    // 检查是否因看门狗复位
    if (RCC_GetFlagStatus(RCC_FLAG_IWDGRST) != RESET)
    {
        RCC_ClearFlag(); // 清除复位标志
    }
    // HAL_Delay(1000);
    IWDG_WriteAccessCmd(IWDG_WriteAccess_Enable); // 允许写 PR 和 RLR
    IWDG_SetPrescaler(IWDG_Prescaler_32);         // 分频 32
    IWDG_SetReload(40000 / 64);                   // 重装载值 ≈ 625
    IWDG_ReloadCounter();                         // 首次喂狗
    IWDG_Enable();                                // 启用看门狗
}

// ------------------------------------------------------------------------------
// 全局变量
// ------------------------------------------------------------------------------
volatile bool keyread = false;     // 按键按下标志
uint16_t temp22 = 0;               // 临时变量，用于 AddrRefush
volatile bool NeedAllOpen = false; // “一键全开”触发标志

// ------------------------------------------------------------------------------
// 主函数(标准库)
// ------------------------------------------------------------------------------
int main()
{
    Mosbus_Init();
    SysTick_Config(48000);
    // 初始化 TIM3（1ms 中断，用于精确延时）
    TIM3_Int_Init(1000, 48);

    // ===== 初始化 GPIOA 所有 LED 引脚为输出 =====
    RCC->AHBENR |= RCC_AHBENR_GPIOAEN; // 使能 GPIOA 时钟

    // 配置 PA0, PA4, PA5, PA6, PA7 为推挽输出（用于地址显示）
    uint32_t led_pins = GPIO_Pin_0 | GPIO_Pin_4 | GPIO_Pin_5 | GPIO_Pin_6 | GPIO_Pin_7;
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.GPIO_Pin = led_pins;
    GPIO_InitStruct.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStruct.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStruct.GPIO_PuPd = GPIO_PuPd_NOPULL;
    GPIO_InitStruct.GPIO_Speed = GPIO_Speed_Level_1;
    GPIO_Init(GPIOA, &GPIO_InitStruct);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = ADDRBIT5_Pin | ADDRBIT4_Pin | ADDRBIT3_Pin |
                                  ADDRBIT2_Pin | ADDRBIT1_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;      // 输入模式
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;      // 上拉（拨码开关闭合到 GND 时读低）
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz; // 输入时此参数无效，但保留无妨
    GPIO_Init(GPIOA, &GPIO_InitStructure);
    // 可选：初始化其他外设（如串口、HC595等）

    // 延时 1 秒，等待硬件稳定
    delay_ms(1000);

    // 读取设备地址（带消抖）
    // modbus.myadd = MakeSureAddr(&Reg[0]);
    modbus.myadd = 1;

    uint16_t addr_reg = 0;
    uint8_t current_addr = 0;
    // int i = 10, j;
    // uint8_t test_frame[] = {0x01, 0x03, 0x02, 0x12, 0x34, 0xCA, 0x45};
    // for (int i = 0; i < sizeof(test_frame); i++)
    // {
    //     Uart_SendByte(test_frame[i]);
    //     // 可加微小延时防 FIFO 冲突（通常不需要）
    // }
    Reg[0] = 12;

    while (1)
    {
        // IWDG_ReloadCounter();
        // 1. 读取拨码地址（带消抖）
        current_addr = MakeSureAddr(&addr_reg); // 或直接 AddrRefush(&addr_reg)
        Reg[1] = 9600;
        // 2. 将地址的低5位映射到 LED
        // 注意：STM32 标准库中 Bit_SET=1 表示高电平（灯亮需看电路！）
        // 假设 LED 是“低电平点亮”（共阳极），则需取反；否则直接写

        // 方式 A：假设 LED 高电平点亮（PAx=1 → 灯亮）
        GPIO_WriteBit(GPIOA, GPIO_Pin_0, (current_addr & 0x01) ? Bit_SET : Bit_RESET);
        GPIO_WriteBit(GPIOA, GPIO_Pin_4, (current_addr & 0x02) ? Bit_SET : Bit_RESET);
        GPIO_WriteBit(GPIOA, GPIO_Pin_5, (current_addr & 0x04) ? Bit_SET : Bit_RESET);
        GPIO_WriteBit(GPIOA, GPIO_Pin_6, (current_addr & 0x08) ? Bit_SET : Bit_RESET);
        GPIO_WriteBit(GPIOA, GPIO_Pin_7, (current_addr & 0x10) ? Bit_SET : Bit_RESET);
        // if (rx_irq_count < 0)
        // {
        //     GPIOA->ODR ^= GPIO_ODR_15;
        // }

        // 方式 B：如果 LED 是低电平点亮（常见于共阳极），则取反
        /*
        GPIO_WriteBit(GPIOA, GPIO_Pin_0, (current_addr & 0x01) ? Bit_RESET : Bit_SET);
        GPIO_WriteBit(GPIOA, GPIO_Pin_4, (current_addr & 0x02) ? Bit_RESET : Bit_SET);
        ... 同理
        */

        // 处理 Modbus 通信（接收命令、响应数据）
        Mosbus_Event();

        // for (j = 0; j < i; j++)
        // {
        //     Uart_SendByte(modbus.Sendbuf[j]);
        // }
        // 3. 延时 100ms 防闪烁 + 节省 CPU
        // delay_ms(100);
    }
    /*
    // 解锁 Flash 选项字节
    FLASH_OB_Unlock();

    // 初始化 Modbus（包括 UART、缓冲区等）
    Mosbus_Init();

    // 配置 SysTick 为 1ms 中断（48MHz / 48000 = 1kHz）
    SysTick_Config(48000);

    // 初始化所有 GPIO（LED、锁控、输入等）
    IO_PinConfig();

    // 上电提示音（1 次）
    BeepLink(1);

    // 初始化 HC165（锁状态反馈输入扩展）
    couple_init();

    // 初始化 TIM3（1ms 中断，用于精确延时）
    TIM3_Int_Init(48, 1000);

    // 延时 1 秒，等待硬件稳定
    // HAL_Delay(1000);

    // 读取设备地址（带消抖）
    modbus.myadd = MakeSureAddr(&Reg[0]);

    // 启用看门狗（0.5s 超时）
    IWDG_Config();


    // 主循环
    for (;;)
    {
        // 定期喂狗，防止复位
        IWDG_ReloadCounter();

        // printf("Device Started\r\n");
        // printf("Device Address: %d\r\n", modbus.myadd);

        // 固定波特率寄存器（只读）
        Reg[1] = 9600;

        // 处理 Modbus 通信（接收命令、响应数据）
        Mosbus_Event();

        // -------------------------------
        // 单锁控制：Reg[3] = 1~12 表示开对应锁
        // -------------------------------
        if (Reg[3] > 0 && Reg[3] < 13)
        {
            // 通电开锁（调用 HC595 驱动）
            LockControlSet(Reg[3], POWERON);
            HAL_Delay(OPEN_DOOR_TIME);  // 保持开启

            // 断电关锁
            LockControlSet(Reg[3], POWEROFF);
            HAL_Delay(OPEN_DOOR_TIME);  // 等待释放

            Reg[3] = 0;  // 清除命令
        }
        else
        {
            Reg[3] = 0;
        }

        // -------------------------------
        // 读取锁状态反馈（Reg[4]）
        // 格式：高8位 = HC165 高字节，低4位 = 直接 GPIOA 输入
        // -------------------------------
        Reg[4] = ((uint16_t)(LockBackStatusRefush() >> 8)) |
                 ((LockBackStatusRefush() & 0x000F) << 8);

        // -------------------------------
        // 一键全开：Reg[2] = 1 触发
        // -------------------------------
        if (Reg[2] == 1)
        {
            NeedAllOpen = true;
            Reg[2] = 0;  // 清除命令
        }
        else
        {
            Reg[2] = 0;
        }

        // 通过循环依次开 0~12 号锁，实现“全开”
        static uint8_t AllOpenTemp = 0;
        if (NeedAllOpen == true && AllOpenTemp < 13)
        {
            Reg[3] = AllOpenTemp++;  // 逐个触发单锁开
        }
        else
        {
            NeedAllOpen = false;
            AllOpenTemp = 0;
        }

        // -------------------------------
        // 外设控制
        // -------------------------------
        O3ONOFF(&Reg[6]);
        FansONOFF(&Reg[7]);

        // -------------------------------
        // 开门时间设置（密码保护）
        // -------------------------------
        if (Reg[8] == PASSWORD)
        {
            if (Reg[9] > 50 && Reg[9] < 500)
            {
                OPEN_DOOR_TIME = Reg[9];
            }
            else if (Reg[9] <= 50)
            {
                OPEN_DOOR_TIME = 50;
            }
            else if (Reg[9] >= 500)
            {
                OPEN_DOOR_TIME = 500;
            }
        }
        Reg[9] = OPEN_DOOR_TIME;  // 回读当前值

        // -------------------------------
        // 固件版本信息（只读）
        // Reg[10] = 'Pr', Reg[11] = '01', Reg[12] = 版本号
        // -------------------------------
        Reg[10] = ('P' << 8) | ('r');
        Reg[11] = ('0' << 8) | ('1');
        Reg[12] = 12;  // V12

        // -------------------------------
        // 刷新设备地址到 Reg[15]
        // -------------------------------
        Reg[15] = AddrRefush(&temp22);

        // -------------------------------
        // 检测物理按键（低电平有效）
        // -------------------------------
        if (READ_KEY_VALUE == 0)
        {
            keyread = true;  // 设置标志，可能在别处处理
        }
    }
        */
}
