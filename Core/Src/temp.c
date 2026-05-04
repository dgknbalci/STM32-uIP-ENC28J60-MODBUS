#include "temp.h"
#include "main.h"

float Read_Temperature(void)
{
    uint16_t adc_ts   = 0;
    uint16_t adc_vref = 0;

extern ADC_HandleTypeDef hadc;

    HAL_ADC_Start(&hadc);
    HAL_ADC_PollForConversion(&hadc, HAL_MAX_DELAY);
    adc_ts = HAL_ADC_GetValue(&hadc);
    HAL_ADC_Stop(&hadc);


    HAL_ADC_Start(&hadc);
    HAL_ADC_PollForConversion(&hadc, HAL_MAX_DELAY);
    adc_vref = HAL_ADC_GetValue(&hadc);
    HAL_ADC_Stop(&hadc);

    // Calibration değerleri
    uint16_t vref_cal = *((uint16_t*)0x1FF80078); // VREFINT_CAL
    uint16_t ts_cal1  = *((uint16_t*)0x1FF8007A); // @30°C
    uint16_t ts_cal2  = *((uint16_t*)0x1FF8007E); // @130°C

    // Normalize TS
    float adc_ts_norm = ((float)adc_ts * (float)vref_cal) / (float)adc_vref;

    // Hesaplama (lineer interpolasyon)
    float temperature = ((adc_ts_norm - ts_cal1) * (130.0f - 30.0f)) /
                        (ts_cal2 - ts_cal1) + 30.0f;

    return temperature;
}
