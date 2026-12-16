#include "ldr.h"

#include <esp_adc/adc_oneshot.h>
#include <esp_adc/adc_cali.h>
#include <esp_adc/adc_cali_scheme.h>

#define LDR_ADC_UNIT        ADC_UNIT_1
#define LDR_ADC_CHANNEL     ADC_CHANNEL_8       // GPIO9 (PIN_LDR у config.h)
#define LDR_ADC_ATTEN       ADC_ATTEN_DB_12
#define LDR_ADC_BITWIDTH    ADC_BITWIDTH_12

static adc_oneshot_unit_handle_t s_adc;
static adc_cali_handle_t s_cali;

void ldr_init(void)
{
    adc_oneshot_unit_init_cfg_t unit_cfg = { .unit_id = LDR_ADC_UNIT };
    ESP_ERROR_CHECK(adc_oneshot_new_unit(&unit_cfg, &s_adc));

    adc_oneshot_chan_cfg_t chan_cfg = { .atten = LDR_ADC_ATTEN, .bitwidth = LDR_ADC_BITWIDTH };
    ESP_ERROR_CHECK(adc_oneshot_config_channel(s_adc, LDR_ADC_CHANNEL, &chan_cfg));

    adc_cali_curve_fitting_config_t cali_cfg = {
        .unit_id  = LDR_ADC_UNIT,
        .chan     = LDR_ADC_CHANNEL,
        .atten    = LDR_ADC_ATTEN,
        .bitwidth = LDR_ADC_BITWIDTH,
    };
    ESP_ERROR_CHECK(adc_cali_create_scheme_curve_fitting(&cali_cfg, &s_cali));
}

int ldr_read_mv(void)
{
    int raw = 0;
    int mv = 0;
    ESP_ERROR_CHECK(adc_oneshot_read(s_adc, LDR_ADC_CHANNEL, &raw));
    ESP_ERROR_CHECK(adc_cali_raw_to_voltage(s_cali, raw, &mv));
    return mv;
}
