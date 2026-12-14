/* ADC calibration homework, STM32F411 Black Pill
 * Pot ~10k: 3V3 - pot - GND, wiper -> PA0 (ADC1_IN0)
 * Serial: USART2 TX PA2, 115200
 * U_manual = raw * 3300 / 4095 (nominal VDDA = 3.3 V)
 * U_cali   = raw * VDDA_real / 4095, VDDA_real from VREFINT + factory VREFINT_CAL
 */
#include "stm32f4xx_hal.h"
#include <stdio.h>

#define VREFINT_CAL_ADDR ((const uint16_t *)0x1FFF7A2AU) /* VREFINT raw at VDDA = 3.3 V */
#define VDDA_NOMINAL_MV 3300U
#define ADC_MAX 4095U
#define PERIOD_MS 100U
#define HEADER_EVERY 20U

ADC_HandleTypeDef hadc1;
UART_HandleTypeDef huart2;

static void GPIO_Init(void)
{
    __HAL_RCC_GPIOA_CLK_ENABLE();

    GPIO_InitTypeDef g = {0};

    g.Pin = GPIO_PIN_2; /* USART2 TX */
    g.Mode = GPIO_MODE_AF_PP;
    g.Pull = GPIO_PULLUP;
    g.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
    g.Alternate = GPIO_AF7_USART2;
    HAL_GPIO_Init(GPIOA, &g);

    g.Pin = GPIO_PIN_0; /* pot wiper */
    g.Mode = GPIO_MODE_ANALOG;
    g.Pull = GPIO_NOPULL;
    g.Alternate = 0;
    HAL_GPIO_Init(GPIOA, &g);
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
    hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4; /* 16 MHz / 4 = 4 MHz */
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode = DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE; /* software start */
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 1;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    HAL_ADC_Init(&hadc1);
}

/* one software conversion of one channel */
static uint16_t adc_read(uint32_t channel)
{
    ADC_ChannelConfTypeDef ch = {0};
    ch.Channel = channel;
    ch.Rank = 1;
    ch.SamplingTime = ADC_SAMPLETIME_480CYCLES; /* ~120 us at 4 MHz, VREFINT needs >= 10 us */
    HAL_ADC_ConfigChannel(&hadc1, &ch); /* for VREFINT HAL also sets TSVREFE */

    HAL_ADC_Start(&hadc1);
    HAL_ADC_PollForConversion(&hadc1, 10);
    uint16_t v = (uint16_t)HAL_ADC_GetValue(&hadc1);
    HAL_ADC_Stop(&hadc1);
    return v;
}

static void print_header(void)
{
    printf("\r\nVref(nominal)=%u mV  VREFINT_CAL=%u  res=12 bit (0..%u)  sampling=480 cycles  attenuation: none (0..VDDA)\r\n",
           (unsigned)VDDA_NOMINAL_MV, (unsigned)*VREFINT_CAL_ADDR, (unsigned)ADC_MAX);
    printf("RAW   U_manual(mV)   U_cali(mV)   Error(%%)   VDDA(mV)\r\n");
    printf("-------------------------------------------------------\r\n");
}

int main(void)
{
    HAL_Init();
    GPIO_Init();
    UART2_Init();
    ADC_Init();

    setvbuf(stdout, NULL, _IONBF, 0);

    uint32_t line = 0;

    while (1)
    {
        if (line % HEADER_EVERY == 0)
        {
            print_header();
        }

        uint32_t raw = adc_read(ADC_CHANNEL_0);
        uint32_t vref_raw = adc_read(ADC_CHANNEL_VREFINT);
        uint32_t cal = *VREFINT_CAL_ADDR;

        uint32_t vdda_mv = (vref_raw != 0) ? VDDA_NOMINAL_MV * cal / vref_raw : VDDA_NOMINAL_MV;

        /* integers only (no %f): U_manual in 0.1 mV, error in 0.01 % */
        uint32_t u_man_x10 = raw * VDDA_NOMINAL_MV * 10U / ADC_MAX;
        uint32_t u_cali = raw * vdda_mv / ADC_MAX;

        int32_t err_x100 = 0;
        if (u_cali != 0)
        {
            /* (U_manual - U_cali) / U_cali * 100 %, in 0.01 % */
            err_x100 = ((int32_t)u_man_x10 - (int32_t)u_cali * 10) * 1000 / (int32_t)u_cali;
        }
        int32_t e = (err_x100 < 0) ? -err_x100 : err_x100;

        printf("%4lu   %7lu.%lu   %10lu   %c%3ld.%02ld   %6lu\r\n",
               (unsigned long)raw,
               (unsigned long)(u_man_x10 / 10), (unsigned long)(u_man_x10 % 10),
               (unsigned long)u_cali,
               (err_x100 < 0) ? '-' : ' ', (long)(e / 100), (long)(e % 100),
               (unsigned long)vdda_mv);

        line++;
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
