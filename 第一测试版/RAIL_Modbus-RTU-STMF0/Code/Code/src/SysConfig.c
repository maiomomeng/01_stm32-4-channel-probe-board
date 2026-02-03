#include "SysConfig.h"

// =============================================================================
// 被注释掉的系统时钟初始化函数（可选）
// 功能：配置系统主频为 48MHz（通过 PLL）
// 支持两种时钟源：
//   - 外部高速晶振（HSE，如 8MHz）
//   - 内部高速振荡器（HSI，默认 8MHz）
// 注意：此函数当前被注释，实际时钟配置可能在 startup 或其他初始化中完成
// =============================================================================
/*
void SetSysClock(void)
{
    __IO uint32_t StartUpCounter = 0, HSEStatus = 0;

    // 启用内部高速振荡器（HSI）——注意：此处应为 RCC_CR_HSEON 才是启用 HSE！
    // ⚠️ BUG: 原代码写的是 RCC_CR_HSION（启用 HSI），但意图是检测 HSE
    // 正确应为：RCC->CR |= RCC_CR_HSEON;
    RCC->CR |= ((uint32_t)RCC_CR_HSION);  // ❌ 错误：这里启用了 HSI，而非 HSE

    // 等待 HSE 就绪（但上面启的是 HSI，逻辑矛盾）
    do
    {
        HSEStatus = RCC->CR & RCC_CR_HSERDY;
        StartUpCounter++;
    } while ((HSEStatus == 0) && (StartUpCounter != HSE_STARTUP_TIMEOUT));

    // 判断 HSE 是否成功启动
    if ((RCC->CR & RCC_CR_HSERDY) != RESET)
    {
        HSEStatus = (uint32_t)0x01;
    }
    else
    {
        HSEStatus = (uint32_t)0x00;
    }

    if (HSEStatus == (uint32_t)0x01)
    {
        // 使用 HSE 作为 PLL 输入源
        // 配置 Flash 预取缓冲和等待周期（48MHz 需 1 个等待周期）
        FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY;

        // AHB 分频 = 1（HCLK = SYSCLK）
        RCC->CFGR |= (uint32_t)RCC_CFGR_HPRE_DIV1;

        // APB 分频 = 1（PCLK = HCLK）
        RCC->CFGR |= (uint32_t)RCC_CFGR_PPRE_DIV1;

        // PLL 配置：HSE → PREDIV1（通常为 /1）→ ×6 → 48MHz（假设 HSE=8MHz）
        RCC->CFGR &= ~(RCC_CFGR_PLLSRC | RCC_CFGR_PLLXTPRE | RCC_CFGR_PLLMULL);
        RCC->CFGR |= (RCC_CFGR_PLLSRC_PREDIV1 | RCC_CFGR_PLLXTPRE_PREDIV1 | RCC_CFGR_PLLMULL6);

        // 启用 PLL
        RCC->CR |= RCC_CR_PLLON;
        while ((RCC->CR & RCC_CR_PLLRDY) == 0) { }  // 等待 PLL 锁定

        // 切换系统时钟源为 PLL
        RCC->CFGR &= ~RCC_CFGR_SW;
        RCC->CFGR |= RCC_CFGR_SW_PLL;
        while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) { }  // 等待切换完成
    }
    else
    {
        // HSE 启动失败，回退到 HSI
        FLASH->ACR = FLASH_ACR_PRFTBE | FLASH_ACR_LATENCY;
        RCC->CFGR |= RCC_CFGR_HPRE_DIV1;
        RCC->CFGR |= RCC_CFGR_PPRE_DIV1;

        // 使用 HSI/2 * 12 = 48MHz（HSI=8MHz → 4MHz * 12 = 48MHz）
        RCC_PLLConfig(RCC_PLLSource_HSI_Div2, RCC_PLLMul_12);

        RCC->CR |= RCC_CR_PLLON;
        while ((RCC->CR & RCC_CR_PLLRDY) == 0) { }

        RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
        while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) { }
    }
}
*/

// =============================================================================
// 函数：delay_ms
// 功能：实现精确的毫秒级软件延时（基于 SysTick 定时器）
// 参数：nms - 延时毫秒数（最大受 uint16_t 限制，约 65535 ms）
// 依赖：SystemCoreClock 已正确设置（单位：Hz）
// 原理：
//   - SysTick 使用内核时钟（通常为 HCLK）
//   - LOAD 寄存器加载计数值 = nms × (SystemCoreClock / 8) / 1000
//     （因为 SysTick 默认使用 HCLK/8 作为时钟源？需确认！）
// 注意：此实现假设 SysTick 使用 **HCLK/8** 作为时钟源（见 fac_ms 计算）
// =============================================================================
void delay_ms(uint16_t nms)
{
    uint32_t temp;

    // 计算每毫秒对应的 SysTick 计数值
    // 假设 SysTick 时钟源 = SystemCoreClock / 8
    // 则：1ms 计数值 = (SystemCoreClock / 8) / 1000 = SystemCoreClock / 8000
    // 但此处写为 SystemCoreClock / 8000000 * 1000 → 等价于 SystemCoreClock / 8000
    const uint32_t fac_ms = SystemCoreClock / 8000000 * 1000; // = SystemCoreClock / 8000

    // 设置重装载值：nms 毫秒对应的计数值
    SysTick->LOAD = (uint32_t)nms * fac_ms;

    // 清空当前计数值
    SysTick->VAL = 0x00;

    // 使能 SysTick（使用处理器时钟 HCLK 作为时钟源，并启用中断和计数）
    // 注意：此处未指定 CLKSOURCE，可能使用默认（通常是 HCLK/8？）
    // 实际上，STM32F0 的 SysTick 控制寄存器：
    //   BIT2 (CLKSOURCE): 1 = HCLK, 0 = HCLK/8
    // 但本代码未设置该位，依赖复位默认值（通常为 1 = HCLK）
    // ⚠️ 因此 fac_ms 的计算可能有误！
    SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;

    // 等待计数结束：
    //   - 检查 ENABLE 位仍为 1（防止异常关闭）
    //   - 检查 COUNTFLAG（第 16 位）是否置 1（表示计数到 0）
    do
    {
        temp = SysTick->CTRL;
    } while ((temp & 0x01) && !(temp & (1 << 16)));

    // 关闭 SysTick
    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;

    // 清零 VAL（良好习惯）
    SysTick->VAL = 0x00;
}
