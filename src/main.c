#include "sys.h"
#include "delay.h"
#include "led.h"
#include "uart1.h"
#include "adc.h"

/* ADC DMA 缓冲区（存放 2 个通道的采样值） */
#define ADC_CHANNEL_NUM 2
uint16_t adc_buffer[ADC_CHANNEL_NUM];

int main(void)
{
    /* 系统初始化 */
    HAL_Init();
    stm32_clock_init(RCC_PLL_MUL9); /* 72MHz */
    led_init();
    uart1_init(115200);
    adc_init();

    /* 启动 ADC+DMA 连续采样（只需调用一次） */
    if (adc_dma_start(ADC_CHANNEL_0, adc_buffer, ADC_CHANNEL_NUM) != HAL_OK)
    {
        printf("ERROR: ADC DMA start failed!\r\n");
        while (1)
            ; // 启动失败，停止运行
    }
    else
    {
        printf("ADC DMA started successfully!\r\n");
    }

    /* 主循环：定期读取并打印 DMA 缓冲区的值 */
    while (1)
    {
        printf("CH0(PA0):%4d | CH1(PA1):%4d\r\n", adc_buffer[0], adc_buffer[1]);
        HAL_Delay(1000);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_RESET);
        HAL_Delay(1000);
        HAL_GPIO_WritePin(GPIOB, GPIO_PIN_5, GPIO_PIN_SET);
    }
}