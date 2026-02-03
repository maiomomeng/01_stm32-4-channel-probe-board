/*
 * 文件：hc165.c
 * 功能：驱动 74HC165 并行输入、串行输出移位寄存器
 * 说明：
 *   - 使用两片级联的 74HC165 实现 16 位并行输入采集（如 16 个按键）
 *   - 通过 GPIO 模拟时序控制 LD（Load）、CLK（Clock）和 DATA（QH 输出）
 *   - 采用标准外设库（STM32F0xx）
 */

#include "hc165.h"  // 包含引脚定义、宏操作（如 couple_ld_UP 等）

/*******************************************************************************
** 函数名称: couple_init
** 功能描述: 初始化 74HC165 控制引脚
** 引脚分配（假设）:
**   - HC165_CLK_PIN / HC165_LD_PIN → GPIOC（输出）
**   - HC165_DATA_PIN             → 某 GPIO（输入，带上拉）
*******************************************************************************/
void couple_init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    // 1. 使能所有相关 GPIO 端口的时钟（AHB 总线）
    // 注意：HC165_DATA_CLOCK、HC165_CLK_CLOCK、HC165_LD_CLOCK 应为 RCC_AHBPeriph_GPIOx 的组合
    RCC_AHBPeriphClockCmd(HC165_DATA_CLOCK | HC165_CLK_CLOCK | HC165_LD_CLOCK, ENABLE);

    // 2. 配置 CLK 和 LD 引脚为推挽输出（高速）
    GPIO_InitStructure.GPIO_Pin   = HC165_CLK_PIN | HC165_LD_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;      // 输出模式
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;      // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;   // 最高频率（满足 HC165 时序）
    GPIO_Init(GPIOC, &GPIO_InitStructure);              // 假设 CLK/LD 接在 GPIOC

    // 初始状态：CLK 和 LD 拉高（空闲状态）
    // - LD 高电平：禁止并行加载（保持移位模式）
    // - CLK 高电平：符合 HC165 上升沿移位要求
    GPIO_WriteBit(GPIOC, HC165_CLK_PIN | HC165_LD_PIN, Bit_SET);

    // 3. 配置 DATA 引脚为上拉输入（防止浮空）
    GPIO_InitStructure.GPIO_Pin   = HC165_DATA_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IN;       // 输入模式
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;       // 内部上拉（若外部无上拉电阻）
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;   // 输入时此参数无效，但保留无妨
    GPIO_Init(HC165_DATA_PORT, &GPIO_InitStructure);    // DATA 可能在其他端口（如 GPIOA）
}


/*******************************************************************************
** 函数名称: couple_delay
** 功能描述: 简单软件延时（用于满足 HC165 时序要求）
** 参数说明:
**   - i: 延时循环次数（粗略控制，依赖系统主频）
** 注意事项:
**   - 此延时非精确，仅用于产生 CLK 高/低电平的最小脉宽
**   - 若系统主频高（如 48MHz），10 次循环约几百纳秒，通常足够
*******************************************************************************/
void couple_delay(uint8_t i)
{
    while (i--);
}


// 全局变量：存储最近一次读取的 16 位数据（可选，方便调试）
uint16_t tempData = 0;


/*******************************************************************************
** 函数名称: read_couple
** 功能描述: 从级联的 74HC165 读取 16 位并行输入数据
** 返回值:
**   - uint16_t: 16 位输入状态（bit0 ~ bit15 对应 D0 ~ D15）
** 时序说明:
**   1. LD 拉低 → 锁存当前并行输入（D0~D15）
**   2. LD 拉高 → 进入移位模式
**   3. 产生 16 个 CLK 上升沿，依次将 QH（串行输出）数据移入 tempData
** 数据顺序:
**   - 先读最高位（D15），最后读最低位（D0）
**   - 因此 tempData 的 bit15 = D15, bit0 = D0
*******************************************************************************/
uint16_t read_couple(void)
{
    uint8_t i;
    tempData = 0;  // 清零缓存

    // Step 1: LD 拉低 → 锁存当前并行输入（关键！）
    couple_ld_DOWN;  // 宏定义：例如 GPIO_ResetBits(GPIOC, HC165_LD_PIN)

    // Step 2: LD 拉高 → 开始串行移位输出
    couple_ld_UP;    // 宏定义：例如 GPIO_SetBits(GPIOC, HC165_LD_PIN)

    // Step 3: 读取第一个 bit（对应 D15，即最高位）
    // 注意：HC165 在 LD 上升沿后，QH 立即输出 D15（无需 CLK）
    if (couple_dat == 1) {
        tempData |= 0x01;  // 将 D15 存入 bit0（后续会左移至 bit15）
    }

    // Step 4: 产生 15 个 CLK 上升沿，读取剩余 15 位（D14 ~ D0）
    for (i = 0; i < 15; i++) {
        // 左移一位，为新数据腾出最低位
        tempData = tempData << 1;

        // 产生 CLK 上升沿（HC165 在上升沿将下一位移至 QH）
        couple_clk_DOWN;   // CLK = 0
        couple_delay(10);  // 确保低电平持续时间（> t_W，典型 25ns）
        couple_clk_UP;     // CLK = 1 → 上升沿触发移位

        // 读取当前 QH（即下一个数据位）
        if (couple_dat == 1) {
            tempData |= 0x01;  // 设置最低位
        }
    }

    // 此时 tempData 的 bit15 = D15, bit14 = D14, ..., bit0 = D0
    return tempData;
}
