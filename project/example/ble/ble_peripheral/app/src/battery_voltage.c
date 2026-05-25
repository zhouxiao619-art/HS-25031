#include "battery_voltage.h"
#include "app_business.h"
#include "xc_drv_adc.h"
#include "xc_drv_gpio.h"
#include "scheduler.h"

#ifndef CHE_PIN
#define CHE_PIN 10
#endif
#ifndef BAT_PIN
#define BAT_PIN 6
#endif

uint16_t g_battery_adc_val = 0;
float g_battery_voltage = 0.0f;
uint8_t g_battery_level = 0;

#define BATTERY_SMOOTH_THRESHOLD 3
#define BATTERY_MAX_DROP_PER_UPDATE 2
static uint8_t g_last_smooth_battery_level = 100;
static int8_t g_battery_trend = 0;
static bool g_first_read = true;
bool g_is_charging = false;

#define BATTERY_CAPACITY_MAH 600
#define CHARGING_CURRENT_MA 500
#define MS_PER_TICK 10
#define TICKS_PER_PERCENT_SIMPLIFIED 4320

void battery_adc_init(void)
{
    ADC_InitCfg_t adc_cfg;

    adc_cfg.Freq          = ADC_FREQ_1M;
    adc_cfg.RefVol        = ADC_REF_VOL_2_48V;
    adc_cfg.SampEdge      = ADC_SAMPEDGE_RISE;
    adc_cfg.ExtDataMode   = ADC_EXT_DATA_MODE_32BIT;
    adc_cfg.ExtEdgeSel    = ADC_EXT_EDGE_SEL_INTER;
    adc_cfg.ExtSampleNum  = ADC_EXT_SAMPLE_NUM_8;
    xc_adc_init(&adc_cfg);
    xc_adc_channel_gpio_config(BATTERY_CHANNEL);
}

float battery_voltage_treatment(uint16_t adc_val)
{
    float voltage;
    float actual_voltage;
    uint16_t integer;
    uint16_t decimal;

    if (adc_val <= 0 || adc_val > 4095) {
        return g_battery_voltage;
    }

    voltage = (float)adc_val * ADC_REF_VOLTAGE / ADC_MAX_VALUE;
    actual_voltage = voltage * VOLTAGE_DIVIDER_RATIO * VOLTAGE_CALIBRATION_FACTOR;

    integer = (uint16_t)(actual_voltage);
    decimal = (uint16_t)((actual_voltage - integer) * 100);
    printf("adc_val=%d, battery_voltage=%d.%02dV\r\n", adc_val, integer, decimal);

    return actual_voltage;
}

uint8_t battery_level_calculate(float voltage)
{
    uint8_t level;

    if (voltage >= BATTERY_MAX_VOLTAGE) {
        level = 100;
    } else if (voltage <= BATTERY_MIN_VOLTAGE) {
        level = 0;
    } else if (voltage >= 4.1f) {
        level = 85 + (uint8_t)(((voltage - 4.1f) / 0.1f) * 15.0f);
    } else if (voltage >= 3.9f) {
        level = 60 + (uint8_t)(((voltage - 3.9f) / 0.2f) * 25.0f);
    } else if (voltage >= 3.7f) {
        level = 30 + (uint8_t)(((voltage - 3.7f) / 0.2f) * 30.0f);
    } else if (voltage >= 3.5f) {
        level = 15 + (uint8_t)(((voltage - 3.5f) / 0.2f) * 15.0f);
    } else {
        level = (uint8_t)(((voltage - BATTERY_MIN_VOLTAGE) / 0.5f) * 15.0f);
    }

    return level;
}

float read_battery_voltage(void)
{
    uint16_t adc_val;
    float voltage;
    uint8_t i;
    uint32_t sum = 0;

    {
        ADC_InitCfg_t adc_cfg;
        adc_cfg.Freq          = ADC_FREQ_1M;
        adc_cfg.RefVol        = ADC_REF_VOL_2_48V;
        adc_cfg.SampEdge      = ADC_SAMPEDGE_RISE;
        adc_cfg.ExtDataMode   = ADC_EXT_DATA_MODE_32BIT;
        adc_cfg.ExtEdgeSel    = ADC_EXT_EDGE_SEL_INTER;
        adc_cfg.ExtSampleNum  = ADC_EXT_SAMPLE_NUM_8;
        xc_adc_init(&adc_cfg);
    }
    xc_adc_channel_gpio_config(BATTERY_CHANNEL);

    for (i = 0; i < 20; i++) {
        uint16_t sample = 0;
        xc_adc_start_get_value(BATTERY_CHANNEL, &sample);
        sum += sample;
    }
    adc_val = (uint16_t)(sum / 20);

    g_battery_adc_val = adc_val;
    voltage = battery_voltage_treatment(adc_val);
    g_battery_voltage = voltage;

    return voltage;
}

static uint8_t battery_level_smooth(uint8_t current_level, bool is_charging)
{
    if (g_first_read) {
        g_last_smooth_battery_level = current_level;
        g_first_read = false;
        return current_level;
    }

    static bool last_charging_state = false;
    static uint8_t charging_start_level = 0;
    static bool charging_start_level_set = false;
    static uint16_t charging_start_tick = 0;
    uint16_t tick_now = tick;

    if (is_charging && !last_charging_state) {
        charging_start_level = g_last_smooth_battery_level;
        if (current_level > charging_start_level) {
            charging_start_level = current_level;
        }
        charging_start_tick = tick_now;
        charging_start_level_set = true;
        g_battery_trend = 1;
    } else if (!is_charging && last_charging_state) {
        charging_start_level_set = false;
        charging_start_tick = 0;
        g_battery_trend = -1;
    }
    last_charging_state = is_charging;

    if (is_charging) {
        if (!charging_start_level_set) {
            charging_start_level = current_level;
            charging_start_tick = tick_now;
            charging_start_level_set = true;
        }

        uint16_t elapsed_ticks;
        if (tick_now >= charging_start_tick) {
            elapsed_ticks = tick_now - charging_start_tick;
        } else {
            elapsed_ticks = 60000 - charging_start_tick + tick_now + 1;
        }

        uint8_t time_based_level = charging_start_level + (elapsed_ticks / TICKS_PER_PERCENT_SIMPLIFIED);
        if (time_based_level > 100) {
            time_based_level = 100;
        }

        uint8_t target_level = time_based_level;

        if (current_level > time_based_level + 10) {
            target_level = (g_last_smooth_battery_level + 2 < current_level)
                ? (uint8_t)(g_last_smooth_battery_level + 2)
                : current_level;
        } else if (current_level > time_based_level) {
            target_level = current_level;
            if (target_level > time_based_level + 2) {
                target_level = time_based_level + 2;
            }
        } else {
            target_level = time_based_level;
        }

        if (target_level > g_last_smooth_battery_level) {
            uint8_t increase = target_level - g_last_smooth_battery_level;
            if (increase > 1) {
                g_last_smooth_battery_level += 1;
            } else {
                g_last_smooth_battery_level = target_level;
            }
        } else if (target_level < g_last_smooth_battery_level) {
            if (g_last_smooth_battery_level - target_level < BATTERY_SMOOTH_THRESHOLD) {
                g_last_smooth_battery_level = target_level;
            }
        }

        g_battery_trend = 1;
        return g_last_smooth_battery_level;
    }

    int8_t diff = (int8_t)current_level - (int8_t)g_last_smooth_battery_level;
    int8_t abs_diff = (diff < 0) ? -diff : diff;

    if (diff > 0) {
        if (current_level >= g_last_smooth_battery_level + 5) {
            uint8_t step = (uint8_t)(current_level - g_last_smooth_battery_level);
            if (step > BATTERY_MAX_DROP_PER_UPDATE) {
                step = BATTERY_MAX_DROP_PER_UPDATE;
            }
            g_last_smooth_battery_level += step;
            g_battery_trend = 1;
        }
        return g_last_smooth_battery_level;
    }

    if (abs_diff < BATTERY_SMOOTH_THRESHOLD) {
        if (diff < 0) {
            g_last_smooth_battery_level = current_level;
            g_battery_trend = -1;
        }
    } else if (diff < 0) {
        int8_t max_drop = -BATTERY_MAX_DROP_PER_UPDATE;
        if (diff < max_drop) {
            g_last_smooth_battery_level = g_last_smooth_battery_level + max_drop;
        } else {
            g_last_smooth_battery_level = current_level;
        }
        g_battery_trend = -1;
    }

    return g_last_smooth_battery_level;
}

static bool battery_get_rx_charging_status(void)
{
    uint8_t bat = xc_gpio_read_pin(BAT_PIN);
    uint8_t che = xc_gpio_read_pin(CHE_PIN);
    return (bat == 1 && che == 0);
}

uint8_t read_battery_level(void)
{
    float voltage;
    uint8_t level;
    uint8_t smooth_level;
    bool is_charging;
    static bool last_charging_state_for_record = false;

    is_charging = battery_get_rx_charging_status();
    g_is_charging = is_charging;
    last_charging_state_for_record = is_charging;

    voltage = read_battery_voltage();
    level = battery_level_calculate(voltage);

    if (s_lights_only_mode) {
        smooth_level = level;
        g_last_smooth_battery_level = level;
    } else {
        smooth_level = battery_level_smooth(level, is_charging);
    }
    printf("level=%d, smooth_level=%d, is_charging=%d\r\n",
           (int)level, (int)smooth_level, (int)is_charging);

    g_battery_level = smooth_level;
    return smooth_level;
}
