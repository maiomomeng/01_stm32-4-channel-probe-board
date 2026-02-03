
#include <stm32f0xx_misc.h>    // 包含 NVIC、SysTick 等配置（但此处未直接使用）
#include <stm32f0xx_gpio.h>    // GPIO 操作函数（如 GPIO_WriteBit）
#include "Clock.h"             // 系统时钟配置（确保 SystemCoreClock 正确）
#include "stdint.h"            // 标准整型定义
#include "PinSet.h"            // 引脚宏定义（如 LEDCOM_GPIO_Port, READ_KEY_VALUE 等）
#include "Modbus.h"            // 可能定义了 ComInstructions、LOCKPRO 等

// =============================================================================
// 全局变量：系统滴答计数器（模仿 STM32 HAL 库的 uwTick）
// =============================================================================
__IO uint32_t uwTick;           // volatile 保证中断中修改对主循环可见

// 最大延时值（防止溢出）
#define HAL_MAX_DELAY      0xFFFFFFFFU

// =============================================================================
// 函数：HAL_IncTick
// 功能：每 1ms 被 SysTick 中断调用一次，递增系统滴答计数
// __weak 表示可被用户重定义
// =============================================================================
__weak void HAL_IncTick(void)
{
    uwTick += 1;  // 每次加 1，代表 1ms（假设 SysTick 配置为 1ms 中断）
}

// =============================================================================
// 函数：HAL_GetTick
// 功能：获取自系统启动以来的毫秒数
// =============================================================================
__weak uint32_t HAL_GetTick(void)
{
    return uwTick;
}

// =============================================================================
// 函数：HAL_Delay
// 功能：阻塞式毫秒延时（基于 HAL_GetTick）
// 注意：此为软件轮询延时，期间不能进入低功耗，且依赖 SysTick 正常工作
// =============================================================================
__weak void HAL_Delay(uint32_t Delay)
{
    uint32_t tickstart = HAL_GetTick();  // 记录起始时间
    uint32_t wait = Delay;

    // 防止 wait 为 0 时立即退出（加 1 确保至少等待 1ms）
    if (wait < HAL_MAX_DELAY)
    {
        wait += (uint32_t)(1);
    }

    // 循环等待直到经过指定毫秒数
    while ((HAL_GetTick() - tickstart) < wait)
    {
        // 空循环（可加入 __WFI() 进入睡眠以省电，但需确保 SysTick 能唤醒）
    }
}

// =============================================================================
// 外部变量声明（定义在其他文件）
// =============================================================================
extern volatile bool keyread;         // 按键检测使能标志（true 表示开始检测）
extern volatile bool NeedAllOpen;     // 全开请求标志（由按键长按触发）

// =============================================================================
// 外部函数声明
// =============================================================================
void KeyAllOpen(uint16_t * status);   // 全开锁操作函数（此处未使用，可能冗余）

// =============================================================================
// 全局状态变量（用于按键和 LED 控制）
// =============================================================================
uint16_t One = 1;                     // 未使用（可能是遗留代码）
uint16_t BlinkTimeCount = 0;          // RUN 指示灯闪烁计数器
uint16_t KeyReadPushCount = 0;        // 按键按下（低电平）持续计数
uint16_t KeyReadNotPushCount = 0;     // 按键未按下（高电平）持续计数

// =============================================================================
// 函数：SysTick_Handler
// 功能：SysTick 中断服务函数（每 1ms 触发一次）
// 实现：
//   1. 通信指令期间 COM LED 快速闪烁（5 次）
//   2. RUN LED 每 500ms 翻转（慢闪，表示系统运行）
//   3. 按键长按检测（约 3 秒触发“全开”）
//   4. 更新系统滴答计数（uwTick）
// =============================================================================
void SysTick_Handler(void)
{
    // 静态变量：仅在函数内保持值（初始化一次）
    static uint16_t FlashTimeCount = 12;  // COM LED 闪烁阶段计数器
    static uint16_t TimeCount = 19;       // 通信闪烁节拍计数器（初始值使第一次进中断即满足 ==20）

    // ---------------------------------------------------------------------
    // 1. 通信指令响应：当 ComInstructions 为 true 时，控制 COM LED 闪烁 5 次
    // ---------------------------------------------------------------------
    if (ComInstructions == true && TimeCount++ == 20)
    {
        FlashTimeCount++;  // 每 20ms（TimeCount 从 0 到 20）递增一次

        // 闪烁阶段：第 13~16 次（共 4 次翻转 → 2 次完整闪烁）
        if (FlashTimeCount > 12 && FlashTimeCount < 17)
        {
            HAL_GPIO_TogglePin(LEDCOM_GPIO_Port, LEDCOM_Pin);  // 翻转 COM LED
        }
        // 结束阶段：第 20 次后恢复常亮并清除标志
        else if (FlashTimeCount >= 20)
        {
            GPIO_WriteBit(LEDCOM_GPIO_Port, LEDCOM_Pin, Bit_SET);  // 设为高电平（假设高=常亮）
            ComInstructions = false;  // 清除通信指令标志
            FlashTimeCount = 0;       // 重置计数器
        }
        TimeCount = 0;  // 重置节拍计数器（下次 20ms 后再进）
    }

    // ---------------------------------------------------------------------
    // 2. RUN LED 慢闪：每 500ms 翻转一次（表示系统正常运行）
    // 注意：BlinkTimeCount 每 1ms 加 1，%500 == 0 即每 500ms 触发
    // ---------------------------------------------------------------------
    if (BlinkTimeCount++ % 500 == 0)
    {
        HAL_GPIO_TogglePin(LEDRUN_GPIO_Port, LEDRUN_Pin);
        // 注意：此处未重置 BlinkTimeCount，依靠 uint16_t 溢出（65535ms ≈ 65s 后回绕）
        // 若需精确周期，建议：if (++BlinkTimeCount >= 500) { BlinkTimeCount = 0; ... }
    }

    // ---------------------------------------------------------------------
    // 3. 按键检测：当 keyread == true 时进行消抖与长按判断
    // 假设：READ_KEY_VALUE == 0 表示按键按下（低电平有效）
    // ---------------------------------------------------------------------
    if (keyread == true)
    {
        // 按下计数：若当前为按下状态（0），则递增
        KeyReadPushCount = (READ_KEY_VALUE == 0) ? KeyReadPushCount + 1 : KeyReadPushCount;
        // 未按下计数：若当前为释放状态（1），则递增
        KeyReadNotPushCount = (READ_KEY_VALUE == 1) ? KeyReadNotPushCount + 1 : KeyReadNotPushCount;

        // 判断是否满足触发条件
        if (KeyReadPushCount >= 3000 || KeyReadNotPushCount > 300)
        {
            // 长按 3000ms（3秒）触发“全开”请求
            if (KeyReadPushCount >= 3000)
            {
                NeedAllOpen = true;  // 设置全开标志
                keyread = false;     // 停止检测
            }
            // 若按键释放超过 300ms，也停止检测（防误触发）
            keyread = false;
            // 重置计数器
            KeyReadPushCount = 0;
            KeyReadNotPushCount = 0;
        }
    }

    // ---------------------------------------------------------------------
    // 4. 更新系统滴答计数（供 HAL_Delay 和 HAL_GetTick 使用）
    // ---------------------------------------------------------------------
    HAL_IncTick();  // uwTick += 1（每 1ms）
}
