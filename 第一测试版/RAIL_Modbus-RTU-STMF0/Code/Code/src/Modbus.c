#include "Modbus.h"
volatile bool ComInstructions = false; // 指示通信
volatile uint32_t rx_irq_count = 0;
void USART_Configuration(uint32_t bsp)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    // RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART2, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART2, ENABLE);  
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);

    // GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;

    // GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    // GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    // GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    // GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    // GPIO_Init(GPIOA, &GPIO_InitStructure);   MX485CTR_Pin
    /* Connect GPIOs to USART2 RX&TX ?*/

    GPIO_PinAFConfig(GPIOA, GPIO_PinSource2, GPIO_AF_1);   // Tx
    GPIO_PinAFConfig(GPIOA, GPIO_PinSource3, GPIO_AF_1);   // Rx
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2 | GPIO_Pin_3; // USART2_TX | USART2_RX
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP; // 上拉电阻使能：
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_Level_1;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    USART_InitTypeDef USART_InitStructure;
    USART_InitStructure.USART_BaudRate = bsp;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;                             // 无校验位
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None; // 无硬件流控
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;                 // 启用发送和接收模式
                                                                                    // 初始化 USART2
    USART_Init(USART2, &USART_InitStructure);
    // 启用接收中断
    USART_ITConfig(USART2, USART_IT_RXNE, ENABLE);
    // 启用 USART2
    USART_Cmd(USART2, ENABLE);

    NVIC_InitTypeDef NVIC_InitStructure;
    /*****USART2 interrupt Config****/
    NVIC_InitStructure.NVIC_IRQChannel = USART2_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);
}

void MX485_IOConfig()
{
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOA, ENABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = MX485CTR_Pin;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(MX485CTR_GPIO_Port, &GPIO_InitStructure);
    GPIO_WriteBit(MX485CTR_GPIO_Port, MX485CTR_Pin, Bit_RESET);
}
void Uart_SendByte(uint8_t byte)
{
    MX485_TX_EN;
    USART2->TDR = (byte & (uint16_t)0x01FF);
    while (USART_GetFlagStatus(USART2, USART_FLAG_TC) == RESET)
        ;
    USART_ClearFlag(USART2, USART_FLAG_TC);
    MX485_TX_DISEN;
}

uint8_t Uart_ReceiveByte(void)
{
    static uint8_t ch = 0;
    ch = (USART2->RDR);
    return ch;
}

void USART2_IRQHandler(void)
{

    uint8_t sbuf;
    if (USART_GetFlagStatus(USART2, USART_FLAG_ORE) != RESET)
    {
        Uart_ReceiveByte();
        USART_ClearITPendingBit(USART2, USART_IT_RXNE);
    }
    if (USART_GetITStatus(USART2, USART_IT_RXNE) != RESET)
    {
        sbuf = USART2->RDR;
        if (modbus.reflag == 1)
        {
            return;
        }
        modbus.rcbuf[modbus.recount++] = sbuf;
        modbus.timout = 0;
        if (modbus.recount == 1)
        {
            modbus.timrun = 1;
        }
    }
}

uint16_t Reg[20] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};
MODBUS modbus;
/*******************************************************************************
** 函数名称: Mosbus_Init
** 功能描述: MOdbus初始化设置
** 参数说明: None
** 返回说明: None
** 创建人员: 王凯
** 创建日期: 2019-07-31
********************************************************************************/

void Mosbus_Init(void)
{
    USART_Configuration(9600);
    MX485_IOConfig();

    modbus.myadd = 1;  // 本从设备的地址
    modbus.timrun = 0; // MODbus定时器停止计时
}
/*******************************************************************************
** 函数名称: Modbud_fun3
** 功能描述: 3号功能码，读取寄存器的值
** 参数说明: None
** 返回说明: None
** 创建人员: 王凯
** 创建日期: 2019-07-31
********************************************************************************/
void Modbud_fun3(void) // 3号功能码处理  ---主机要读取本从机的寄存器
{
    uint16_t Regadd;
    uint16_t Reglen;
    uint16_t byte;
    uint16_t i, j;
    uint16_t crc;
    Regadd = modbus.rcbuf[2] * 256 + modbus.rcbuf[3]; // 得到要读取的寄存器的首地址
    Reglen = modbus.rcbuf[4] * 256 + modbus.rcbuf[5]; // 得到要读取的寄存器的数量
    if (Regadd > 19 || Regadd + Reglen > 19)
    {
        return;
    }
    i = 0;

    modbus.Sendbuf[i++] = modbus.myadd; // 本设备地址
    modbus.Sendbuf[i++] = 0x03;         // 功能码
    byte = Reglen * 2;                  // 要返回的数据字节数
    // modbus.Sendbuf[i++]=byte/256;  //
    modbus.Sendbuf[i++] = byte % 256;

    for (j = 0; j < Reglen; j++)
    {
        modbus.Sendbuf[i++] = Reg[Regadd + j] / 256;
        modbus.Sendbuf[i++] = Reg[Regadd + j] % 256;
    }
    crc = crc16(modbus.Sendbuf, i);
    modbus.Sendbuf[i++] = crc / 256; //
    modbus.Sendbuf[i++] = crc % 256;

    for (j = 0; j < i; j++)
    {
        Uart_SendByte(modbus.Sendbuf[j]);
    }
}

/*******************************************************************************
** 函数名称: Modbud_fun6
** 功能描述: 6号功能码，修改寄存器的值
** 参数说明: None
** 返回说明: None
** 创建人员: 王凯
** 创建日期: 2019-07-31
********************************************************************************/
void Modbud_fun6(void) // 6号功能码处理
{
    uint16_t Regadd;
    uint16_t val;
    uint16_t i, crc, j;
    i = 0;
    Regadd = modbus.rcbuf[2] * 256 + modbus.rcbuf[3]; // 得到要修改的地址
    val = modbus.rcbuf[4] * 256 + modbus.rcbuf[5];    // 修改后的值
    Reg[Regadd] = val;                                // 修改本设备相应的寄存器
    // 以下为回应主机
    modbus.Sendbuf[i++] = modbus.myadd; // 本设备地址
    modbus.Sendbuf[i++] = 0x06;         // 功能码
    modbus.Sendbuf[i++] = Regadd / 256;
    modbus.Sendbuf[i++] = Regadd % 256;
    modbus.Sendbuf[i++] = val / 256;
    modbus.Sendbuf[i++] = val % 256;
    crc = crc16(modbus.Sendbuf, i);
    modbus.Sendbuf[i++] = crc / 256;
    modbus.Sendbuf[i++] = crc % 256;

    for (j = 0; j < i; j++)
    {
        Uart_SendByte(modbus.Sendbuf[j]);
    }
}

/*******************************************************************************
** 函数名称: Mosbus_Event
** 功能描述: ModBus处理函数
** 参数说明: None
** 返回说明: None
** 创建人员: 王凯
** 创建日期: 2019-07-31
********************************************************************************/
void Mosbus_Event(void)
{
    uint16_t crc;
    uint16_t rccrc;
    if (modbus.reflag == 0) // 尚未收到完整帧
    {
        return;
    }

    crc = crc16(&modbus.rcbuf[0], modbus.recount - 2);                                 // 计算校验码
    rccrc = modbus.rcbuf[modbus.recount - 2] * 256 + modbus.rcbuf[modbus.recount - 1]; // 收到的校验码
    if (crc == rccrc)                                                                  // 数据包符号CRC校验规则
    {
        if (modbus.rcbuf[0] == modbus.myadd) // 确认数据包是否是发给本设备的
        {
            ComInstructions = true;
            switch (modbus.rcbuf[1]) // 分析功能码
            {
            case 0:
                break;
            case 1:
                break;
            case 2:
                break;
            case 3:
                Modbud_fun3();
                break; // 3号功能码处理
            case 4:
                break;
            case 5:
                break;
            case 6:
                Modbud_fun6();
                break; // 6号功能码处理
            case 7:
                break;
            case 10:
                break;
                //....
            }
        }
        else if (modbus.rcbuf[0] == 0) // 广播地址
        {
        }
    }
    modbus.recount = 0; //
    modbus.reflag = 0;
}

void TIM3_Int_Init(uint32_t period, uint16_t prescaler)
{
    TIM_TimeBaseInitTypeDef TIM_TimeBaseStructure;
    NVIC_InitTypeDef NVIC_InitStructure;

    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);

    TIM_TimeBaseStructure.TIM_Period = period - 1;
    TIM_TimeBaseStructure.TIM_Prescaler = prescaler - 1;    // 时钟再分频，会影响TIM_Period的效果
    TIM_TimeBaseStructure.TIM_ClockDivision = TIM_CKD_DIV1; // 时钟分频，会影响PWM的计数个数
    TIM_TimeBaseStructure.TIM_CounterMode = TIM_CounterMode_Up;
    TIM_TimeBaseInit(TIM3, &TIM_TimeBaseStructure);

    TIM_ITConfig(TIM3, TIM_IT_Update, ENABLE); // 使能指定的TIM3中断,允许更新中断

    NVIC_InitStructure.NVIC_IRQChannel = TIM3_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_InitStructure.NVIC_IRQChannelPriority = 2;
    NVIC_Init(&NVIC_InitStructure);

    TIM_Cmd(TIM3, ENABLE);
}

void TIM3_IRQHandler() // 定时器3的中断服务子函数  1ms一次中断
{
    uint8_t st;
    st = TIM_GetFlagStatus(TIM3, TIM_FLAG_Update);
    if (st == SET)
    {
        TIM_ClearFlag(TIM3, TIM_FLAG_Update);
        if (modbus.timrun != 0)
        {
            modbus.timout++;
            if (modbus.timout >= 4) // 间隔时间达到了时间
            {
                modbus.timrun = 0; // 关闭定时器--停止定时
                modbus.reflag = 1; // 收到一帧数据
            }
        }
    }
}
