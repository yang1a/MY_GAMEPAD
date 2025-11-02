#include "led.h"
#include "sys.h"

// 初始化GPIO函数
void led_init(void)
{
    GPIO_InitTypeDef gpio_initstruct;
    // 打开时钟
    __HAL_RCC_GPIOB_CLK_ENABLE(); // 使能GPIOB时钟

    // 调用GPIO初始化函数
    gpio_initstruct.Pin = GPIO_PIN_8 | GPIO_PIN_9 | GPIO_PIN_5; // 三个LED对应的引脚
    gpio_initstruct.Mode = GPIO_MODE_OUTPUT_PP;    // 推挽输出
    gpio_initstruct.Pull = GPIO_PULLUP;            // 上拉
    gpio_initstruct.Speed = GPIO_SPEED_FREQ_HIGH;  // 高速
    HAL_GPIO_Init(GPIOB, &gpio_initstruct);
    // 关闭LED
    
}


// 翻转LED1状态的函数
void led1_toggle(void)
{
    HAL_GPIO_WritePin   (GPIOB, GPIO_PIN_8, GPIO_PIN_RESET);
    HAL_GPIO_TogglePin(GPIOB, GPIO_PIN_5);
}
