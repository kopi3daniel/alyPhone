#include "stm32f1xx_hal.h"

void SystemClock_Config(void);

int main(void)
{
    // Initialisation HAL
    HAL_Init();

    // Configuration horloge
    SystemClock_Config();

    // Activer horloge GPIOC
    __HAL_RCC_GPIOC_CLK_ENABLE();

    GPIO_InitTypeDef GPIO_InitStruct = {0};

    // Configuration PC13 en sortie
    GPIO_InitStruct.Pin = GPIO_PIN_13;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;

    HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

    while (1)
    {
        // LED ON
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_RESET);

        HAL_Delay(1000);

        // LED OFF
        HAL_GPIO_WritePin(GPIOC, GPIO_PIN_13, GPIO_PIN_SET);

        HAL_Delay(1000);
    }
}

// Configuration horloge minimale
void SystemClock_Config(void)
{
}