#include "stm32f1xx_it.h"
#include "stm32f1xx_hal.h"

/**
 * @brief  This function handles SysTick Handler.
 * @param  None
 * @retval None
 */
void SysTick_Handler(void)
{
    HAL_IncTick();
}
