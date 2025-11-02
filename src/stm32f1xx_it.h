#ifndef __STM32F1xx_IT_H
#define __STM32F1xx_IT_H

#ifdef __cplusplus
extern "C"
{
#endif

    void SysTick_Handler(void);
    void USART3_IRQHandler(void);
    void DMA1_Channel1_IRQHandler(void);

#ifdef __cplusplus
}
#endif

#endif /* __STM32F1xx_IT_H */
