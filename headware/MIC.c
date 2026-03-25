#include "stm32f10x.h"

/* ====================== 1. 初始化（与 GitHub 项目一致） ====================== */
void MIC_Init(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);

    GPIO_InitTypeDef GPIO_InitStructure;
    // PB12(WS)、PB13(SCK)、PB15(SD) 全部复用推挽
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF_PP;
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_12 | GPIO_Pin_13 | GPIO_Pin_15;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    I2S_InitTypeDef I2S_InitStructure;
    I2S_InitStructure.I2S_Mode       = I2S_Mode_MasterRx;
    I2S_InitStructure.I2S_Standard   = I2S_Standard_Phillips;
    I2S_InitStructure.I2S_DataFormat = I2S_DataFormat_32b;     // 必须 32b
    I2S_InitStructure.I2S_MCLKOutput = I2S_MCLKOutput_Disable;
    I2S_InitStructure.I2S_AudioFreq  = I2S_AudioFreq_16k;      // 可改 32k 测试
    I2S_InitStructure.I2S_CPOL       = I2S_CPOL_Low;

    I2S_Init(SPI2, &I2S_InitStructure);
    I2S_Cmd(SPI2, ENABLE);
}

/* ====================== 2. 读取单帧 24bit 有符号值（关键修复在这里） ====================== */
static int32_t MIC_ReadRaw(void)
{
    uint16_t high, low;
    uint32_t timeout = 10000;

    // 清 OVR（防止锁死）
    if (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_OVR) != RESET) {
        (void)SPI_I2S_ReceiveData(SPI2);
        (void)SPI2->SR;
    }

    // 读左声道（32bit frame）
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_RXNE) == RESET) {
        if (--timeout == 0) return 0;
    }
    high = SPI_I2S_ReceiveData(SPI2);

    timeout = 10000;
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_RXNE) == RESET) {
        if (--timeout == 0) return 0;
    }
    low = SPI_I2S_ReceiveData(SPI2);

    // 丢弃右声道
    timeout = 10000;
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_RXNE) == RESET) if (--timeout == 0) return 0;
    (void)SPI_I2S_ReceiveData(SPI2);
    timeout = 10000;
    while (SPI_I2S_GetFlagStatus(SPI2, SPI_I2S_FLAG_RXNE) == RESET) if (--timeout == 0) return 0;
    (void)SPI_I2S_ReceiveData(SPI2);

    // 拼接 32bit
    uint32_t raw = ((uint32_t)high << 16) | low;

    // ==================== 关键修复 ====================
    // 先转为有符号，再算术右移，保留符号位
    int32_t sample = (int32_t)raw >> 8;     // ← 这里是修复点！

    return sample;
}

/* ====================== 3. 对外接口：返回振幅（直接给跌倒状态机用） ====================== */
uint16_t MIC_GetValue(void)
{
    int32_t max_val = 0;
    int32_t raw;

    for (uint8_t i = 0; i < 32; i++) {      // 32个样本取峰值
        raw = MIC_ReadRaw();
        if (raw < 0) raw = -raw;
        if (raw > max_val) max_val = raw;
    }

    return (uint16_t)(max_val >> 8);        // 缩放后安静时通常 < 300，大声 > 3000
}