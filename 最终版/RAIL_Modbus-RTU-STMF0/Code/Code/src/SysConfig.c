/*
 * @Descripttion: 系统配置模块 - 时钟与延时函数
 * @version: V2.0
 * @LastEditors: 王福全
 * @LastEditTime: 2025-11-26 14:07:27
 */

#include "SysConfig.h"

// =============================================================================
// 函数：delay_ms
// 功能：毫秒级精确延时（基于 SysTick）
// 参数：nms - 延时毫秒数
// 依赖：SystemCoreClock 已正确初始化
// =============================================================================
void delay_ms(uint16_t nms)
{
    uint32_t temp;
    const uint32_t fac_ms = SystemCoreClock / 8000; // SysTick 计数因子

    SysTick->LOAD = (uint32_t)nms * fac_ms;   // 设置重装载值
    SysTick->VAL = 0x00;                      // 清空计数器
    SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk; // 启动 SysTick

    // 等待计数完成
    do
    {
        temp = SysTick->CTRL;
    } while ((temp & 0x01) && !(temp & (1 << 16)));

    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk; // 关闭 SysTick
    SysTick->VAL = 0x00;                       // 清零计数器
}

/*
void SetSysClock(void)
{
    __IO uint32_t StartUpCounter = 0, HSEStatus = 0;

    // 启用内部高速振荡器（HSI）——注意：此处应为 RCC_CR_HSEON 才是启用 HSE！
    // ⚠️ BUG: 原代码写的是 RCC_CR_HSION（启用 HSI），但意图是检测 HSE
    // 正确应为：RCC->CR |= RCC_CR_HSEON;
    RCC->CR |= ((uint32_t)RCC_CR_HSION); // ❌ 错误：这里启用了 HSI，而非 HSE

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
        while ((RCC->CR & RCC_CR_PLLRDY) == 0)
        {
        } // 等待 PLL 锁定

        // 切换系统时钟源为 PLL
        RCC->CFGR &= ~RCC_CFGR_SW;
        RCC->CFGR |= RCC_CFGR_SW_PLL;
        while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL)
        {
        } // 等待切换完成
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
        while ((RCC->CR & RCC_CR_PLLRDY) == 0)
        {
        }

        RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
        while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL)
        {
        }
    }
}
*/
