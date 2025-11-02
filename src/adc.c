#include "adc.h"

    /*==============================================================================
     * 私有变量定义
     *============================================================================*/
    static DMA_HandleTypeDef hdma_adc1; /* DMA1 通道1句柄（ADC1 专用） */

/*==============================================================================
 * 公共变量定义
 *============================================================================*/
ADC_HandleTypeDef adc_handle = {0}; /* ADC1 句柄 */

/*==============================================================================
 * 私有函数声明
 *============================================================================*/
static HAL_StatusTypeDef adc_config_channel(ADC_HandleTypeDef *hadc,
                                            uint32_t ch,
                                            uint32_t rank,
                                            uint32_t stime);

/*==============================================================================
 * 函数实现
 *============================================================================*/

/**
 * @brief  配置 ADC 通道到指定的转换序列位置
 * @param  hadc: ADC 句柄指针
 * @param  ch: 通道号（ADC_CHANNEL_0 ~ ADC_CHANNEL_17）
 * @param  rank: 转换序列位置（ADC_REGULAR_RANK_1 ~ ADC_REGULAR_RANK_16）
 * @param  stime: 采样时间（ADC_SAMPLETIME_1CYCLES_5 ~ ADC_SAMPLETIME_239CYCLES_5）
 * @retval HAL 状态码
 */
static HAL_StatusTypeDef adc_config_channel(ADC_HandleTypeDef *hadc,
                                            uint32_t ch,
                                            uint32_t rank,
                                            uint32_t stime)
{
    ADC_ChannelConfTypeDef sConfig = {0};

    sConfig.Channel = ch;
    sConfig.Rank = rank;
    sConfig.SamplingTime = stime;

    return HAL_ADC_ConfigChannel(hadc, &sConfig);
}

/**
 * @brief  初始化 ADC1（扫描模式 + 连续转换 + 4 通道）
 * @note   配置为扫描 PA0-PA3 四个通道，适配 DMA 传输
 * @retval None
 */
void adc_init(void)
{
    /* 配置 ADC1 基本参数 */
    adc_handle.Instance = ADC1;
    adc_handle.Init.DataAlign = ADC_DATAALIGN_RIGHT;       /* 数据右对齐 */
    adc_handle.Init.ScanConvMode = ADC_SCAN_ENABLE;        /* 扫描模式（多通道） */
    adc_handle.Init.ContinuousConvMode = ENABLE;           /* 连续转换模式 */
    adc_handle.Init.NbrOfConversion = 2;                   /* 扫描 2 个通道：PA0, PA1 */
    adc_handle.Init.ExternalTrigConv = ADC_SOFTWARE_START; /* 软件触发 */

    HAL_ADC_Init(&adc_handle);

    /* ADC 校准（提高精度） */
    HAL_ADCEx_Calibration_Start(&adc_handle);
}

/**
 * @brief  HAL 库回调：ADC MSP 初始化（时钟、GPIO、DMA）
 * @param  hadc: ADC 句柄指针
 * @retval None
 */
void HAL_ADC_MspInit(ADC_HandleTypeDef *hadc)
{
    if (hadc->Instance == ADC1)
    {
        /* 1. 使能时钟 */
        __HAL_RCC_ADC1_CLK_ENABLE();
        __HAL_RCC_GPIOA_CLK_ENABLE();
        __HAL_RCC_DMA1_CLK_ENABLE();
        __HAL_RCC_GPIOB_CLK_ENABLE();

        /* 2. 配置 GPIO（PA0-PA1 为模拟输入） */
        GPIO_InitTypeDef gpio_init = {0};
        gpio_init.Pin = GPIO_PIN_0 | GPIO_PIN_1;
        gpio_init.Mode = GPIO_MODE_ANALOG;
        HAL_GPIO_Init(GPIOA, &gpio_init);

        GPIO_InitTypeDef GPIO_InitStruct = {0};

        GPIO_InitStruct.Pin = GPIO_PIN_9;
        GPIO_InitStruct.Mode = GPIO_MODE_INPUT; // 输入模式
        GPIO_InitStruct.Pull = GPIO_PULLDOWN;   // 下拉电阻
        GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
        HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

        /* 3. 配置 ADC 时钟：PCLK2=72MHz / 6 = 12MHz（需 ≤14MHz） */
        RCC_PeriphCLKInitTypeDef adc_clk = {0};
        adc_clk.PeriphClockSelection = RCC_PERIPHCLK_ADC;
        adc_clk.AdcClockSelection = RCC_ADCPCLK2_DIV6;
        HAL_RCCEx_PeriphCLKConfig(&adc_clk);

        /* 4. 配置 DMA1 通道1（ADC1 数据传输） */
        hdma_adc1.Instance = DMA1_Channel1;
        hdma_adc1.Init.Direction = DMA_PERIPH_TO_MEMORY;              /* 外设到内存 */
        hdma_adc1.Init.PeriphInc = DMA_PINC_DISABLE;                  /* 外设地址固定 */
        hdma_adc1.Init.MemInc = DMA_MINC_ENABLE;                      /* 内存地址递增 */
        hdma_adc1.Init.PeriphDataAlignment = DMA_PDATAALIGN_HALFWORD; /* 外设 16 位 */
        hdma_adc1.Init.MemDataAlignment = DMA_MDATAALIGN_HALFWORD;    /* 内存 16 位 */
        hdma_adc1.Init.Mode = DMA_CIRCULAR;                           /* 循环模式 */
        hdma_adc1.Init.Priority = DMA_PRIORITY_LOW;                   /* 低优先级 */
        HAL_DMA_Init(&hdma_adc1);

        /* 5. 关联 DMA 到 ADC */
        __HAL_LINKDMA(hadc, DMA_Handle, hdma_adc1);

        /* 注：未使能 DMA 中断，采用轮询模式读取 */
    }
}

/**
 * @brief  启动 ADC+DMA 多通道连续采样
 * @param  ch: 通道号（本函数忽略此参数，固定采集 PA0-PA3）
 * @param  buf: 目标缓冲区指针（至少 4 个 uint16_t 元素）
 * @param  len: 缓冲区长度（必须 ≥4）
 * @retval HAL_OK: 成功 | HAL_ERROR: 失败
 * @note   DMA 循环模式：ADC 按 CH0→CH1→CH2→CH3 顺序转换，
 *         DMA 自动填充到 buf[0]~buf[3]，持续更新
 */
HAL_StatusTypeDef adc_dma_start(uint32_t ch, uint16_t *buf, uint32_t len)
{

    /* 配置 4 个通道的采样参数 */
    const uint32_t sample_time = ADC_SAMPLETIME_55CYCLES_5; /* 约 5.5μs/通道 */

    if (adc_config_channel(&adc_handle, ADC_CHANNEL_0, ADC_REGULAR_RANK_1, sample_time) != HAL_OK)
        return HAL_ERROR;
    if (adc_config_channel(&adc_handle, ADC_CHANNEL_1, ADC_REGULAR_RANK_2, sample_time) != HAL_OK)
        return HAL_ERROR;

    /* 重新初始化 ADC（使通道配置生效） */
    if (HAL_ADC_Init(&adc_handle) != HAL_OK)
    {
        return HAL_ERROR;
    }

    /* 启动 ADC+DMA 传输（固定 2 个通道） */
    return HAL_ADC_Start_DMA(&adc_handle, (uint32_t *)buf, 2);
}

/**
 * @brief  停止 ADC+DMA 采样
 * @retval None
 */
void adc_dma_stop(void)
{
    HAL_ADC_Stop_DMA(&adc_handle);
}