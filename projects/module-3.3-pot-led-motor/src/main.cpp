/* Pot -> LED brightness + DC motor speed, STM32F411 Black Pill (HAL, HSI 16 MHz)
 * Pot ~10k: 3V3 - pot - GND, wiper -> PA0 (ADC1_IN0)
 * LED:   PA6 (TIM3_CH1, PWM 1 kHz) -> 330R -> LED -> GND
 * Motor: PB6 (TIM4_CH1, PWM 20 kHz) -> 330R -> base 2N2222A,
 *        emitter GND, collector -> motor -> +5V (separate supply),
 *        1N4007 across motor (cathode to +5V), 100uF on motor supply, GNDs common
 * Serial: USART2 TX PA2, 115200
 */
#include "stm32f4xx_hal.h"
#include <stdio.h>

#define ADC_MAX 4095U
#define LED_ARR 999U        /* TIM3: 16 MHz / 16 / 1000 = 1 kHz  */
#define MOTOR_ARR 799U      /* TIM4: 16 MHz / 1 / 800  = 20 kHz  */
#define MOTOR_OFF_BELOW 100 /* raw below this -> motor fully off */
#define SAMPLES 8           /* ADC averaging against motor noise */
#define PERIOD_MS 10U
#define PRINT_EVERY 20U     /* 20 * 10 ms = 200 ms */

ADC_HandleTypeDef hadc1;
UART_HandleTypeDef huart2;
TIM_HandleTypeDef htim3; /* LED   */
TIM_HandleTypeDef htim4; /* motor */

static void GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitTypeDef g = {0};

    g.Pin = GPIO_PIN_0; /* pot wiper */
    g.Mode = GPIO_MODE_ANALOG;
    g.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &g);

    g.Pin = GPIO_PIN_2; /* USART2 TX */
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &g);

    g.Pin = GPIO_PIN_6; /* LED, TIM3_CH1 */
    g.Pull = GPIO_NOPULL;
    g.Speed = GPIO_SPEED_FREQ_LOW;
    g.Alternate = GPIO_AF2_TIM3;
    HAL_GPIO_Init(GPIOA, &g);

    g.Pin = GPIO_PIN_6; /* motor, TIM4_CH1 */
    g.Alternate = GPIO_AF2_TIM4;
    HAL_GPIO_Init(GPIOB, &g);
}

static void UART2_Init(void)
{
    __HAL_RCC_USART2_CLK_ENABLE();
    huart2.Instance = USART2;
    huart2.Init.BaudRate = 115200;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;
    HAL_UART_Init(&huart2);
}

static void ADC_Init(void)
{
    __HAL_RCC_ADC1_CLK_ENABLE();
    hadc1.Instance = ADC1;
    hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode = DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 1;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    HAL_ADC_Init(&hadc1);

    ADC_ChannelConfTypeDef ch = {0};
    ch.Channel = ADC_CHANNEL_0;
    ch.Rank = 1;
    ch.SamplingTime = ADC_SAMPLETIME_480CYCLES;
    HAL_ADC_ConfigChannel(&hadc1, &ch);
}

/* one PWM timer, channel 1; each timer has its own frequency and duty */
static void PWM_Init(TIM_HandleTypeDef *h, TIM_TypeDef *tim, uint32_t psc, uint32_t arr)
{
    h->Instance = tim;
    h->Init.Prescaler = psc;
    h->Init.CounterMode = TIM_COUNTERMODE_UP;
    h->Init.Period = arr;
    h->Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    h->Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_ENABLE;
    HAL_TIM_PWM_Init(h);

    TIM_OC_InitTypeDef oc = {0};
    oc.OCMode = TIM_OCMODE_PWM1;
    oc.Pulse = 0;
    oc.OCPolarity = TIM_OCPOLARITY_HIGH;
    oc.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(h, &oc, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(h, TIM_CHANNEL_1);
}

static uint32_t pot_read(void)
{
    uint32_t sum = 0;
    for (int i = 0; i < SAMPLES; i++)
    {
        HAL_ADC_Start(&hadc1);
        HAL_ADC_PollForConversion(&hadc1, 10);
        sum += HAL_ADC_GetValue(&hadc1);
    }
    HAL_ADC_Stop(&hadc1);
    return sum / SAMPLES;
}

int main(void)
{
    HAL_Init();
    GPIO_Init();
    UART2_Init();
    ADC_Init();

    __HAL_RCC_TIM3_CLK_ENABLE();
    __HAL_RCC_TIM4_CLK_ENABLE();
    PWM_Init(&htim3, TIM3, 15, LED_ARR);  /* LED   1 kHz  */
    PWM_Init(&htim4, TIM4, 0, MOTOR_ARR); /* motor 20 kHz */

    setvbuf(stdout, NULL, _IONBF, 0);
    printf("\r\nraw   led%%   motor%%\r\n");

    uint32_t n = 0;
    while (1)
    {
        uint32_t raw = pot_read();

        uint32_t led = raw * LED_ARR / ADC_MAX;
        uint32_t motor = (raw < MOTOR_OFF_BELOW) ? 0 : raw * MOTOR_ARR / ADC_MAX;

        __HAL_TIM_SET_COMPARE(&htim3, TIM_CHANNEL_1, led);
        __HAL_TIM_SET_COMPARE(&htim4, TIM_CHANNEL_1, motor);

        if (++n % PRINT_EVERY == 0)
        {
            printf("%4lu   %3lu    %3lu\r\n", (unsigned long)raw,
                   (unsigned long)(led * 100 / LED_ARR), (unsigned long)(motor * 100 / MOTOR_ARR));
        }
        HAL_Delay(PERIOD_MS);
    }
}

extern "C"
{
    void SysTick_Handler(void)
    {
        HAL_IncTick();
    }

    int _write(int fd, char *ptr, int len)
    {
        (void)fd;
        HAL_UART_Transmit(&huart2, (uint8_t *)ptr, (uint16_t)len, HAL_MAX_DELAY);
        return len;
    }
}
