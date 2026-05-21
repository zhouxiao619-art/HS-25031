#include "temperature.h"
#include "xc_drv_adc.h"
#include "xc_drv_systick.h"
#include "math.h"
#include "flash.h"
#include <string.h>
#if (NVDS_SUPPORT)
#include "nvds.h"
#endif

#define TEMP_CALIB_NVDS_TAG 0xA3
#define TEMP_CALIB_NVDS_LEN 9  // offset(4) + slope(4) + is_calibrated(1)
/*------------------------------------------------------------------------------------
                                        Macros
 -------------------------------------------------------------------------------------*/
// 宏定义已移至头文件temperature.h
/*------------------------------------------------------------------------------------
                                     Global Variables
 -------------------------------------------------------------------------------------*/
// 全局变量定义（对应头文件中的extern声明）
uint16_t g_adc_val = 0;        // 全局ADC值
float g_temperature = 0.0f;    // 全局温度值
TemperatureCalibration_t g_temp_calibration = {0.0f, 1.0f, 0}; // 温度校准参数，初始无校准
float g_temp_alarm_high = 37.5f;  // 高温报警阈值，默认37.5°C
float g_temp_alarm_low = 35.0f;   // 低温报警阈值，默认35.0°C

static void temperature_save_calibration_to_nvds(void)
{
#if (NVDS_SUPPORT)
    uint8_t buf[TEMP_CALIB_NVDS_LEN] = {0};
    memcpy(&buf[0], &g_temp_calibration.offset, sizeof(float));
    memcpy(&buf[4], &g_temp_calibration.slope, sizeof(float));
    buf[8] = g_temp_calibration.is_calibrated;
    if (nvds_put(TEMP_CALIB_NVDS_TAG, TEMP_CALIB_NVDS_LEN, buf) != NVDS_OK) {
        printf("temp calib save to NVDS failed\r\n");
    }
#endif
}
/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/
/**
 * @brief       adc_init
 * @details     初始化ADC用于热敏电阻温度采集
 * @param       void 
 * @retval      void     
 */
void adc_init(){

    DEBUG("__ADC_THERMISTOR_INIT__\r\n");
    
    ADC_InitCfg_t adc_cfg;
    
    // 配置ADC参数
    adc_cfg.Freq          = ADC_FREQ_1M;                // ADC采样频率：温度变化缓慢，降低采样频率节省功耗
    adc_cfg.RefVol        = ADC_REF_VOL_3_3V;           // ADC参考电压3.3V：与系统电压匹配
    adc_cfg.SampEdge      = ADC_SAMPEDGE_RISE;          // 采样边沿选择上升沿
    // 内部触发模式下，以下参数应简化
    adc_cfg.ExtDataMode   = ADC_EXT_DATA_MODE_32BIT;    // 32位数据模式足以满足温度检测精度需求
    adc_cfg.ExtEdgeSel    = ADC_EXT_EDGE_SEL_INTER;     // 外部触发源选择内部触发
    adc_cfg.ExtSampleNum  = ADC_EXT_SAMPLE_NUM_8;       // 8个采样点，提高抗干扰能力
    

    // 初始化ADC
    xc_adc_init(&adc_cfg);
    
    // 配置热敏电阻通道的GPIO
    xc_adc_channel_gpio_config(THERMISTOR_CHANNEL);
    
		xc_gpio_direction_config(TEMP_READ_ENABLE_PIN, GPIO_DIR_INPUT);
		
    printf("ADC init，adc channel is %d\n", THERMISTOR_CHANNEL);
}

/**
 * @brief       Temperature_treatment
 * @details     将ADC值转换为温度值（摄氏度）
 * @param       adc_val: ADC原始值
 * @retval      float: 转换后的温度值（摄氏度）
 */
float Temperature_treatment(uint16_t adc_val){
    float voltage;         // ADC测得的电压
    float resistance;      // 热敏电阻的阻值
    float steinhart;       // Steinhart-Hart方程中间变量
    float temperature;     // 最终温度值
    uint16_t integer;      // 电压整数部分
    uint16_t decimal;      // 电压小数部分
    
    // 边界条件检查，避免ADC值异常
    if (adc_val <= 0 || adc_val > 4095) {
        printf("Warning: Invalid ADC value %d detected!\n", adc_val);
        return g_temperature; // 返回上一次有效温度值
    }
    
    // 计算电压值（V）
    voltage = (float)adc_val * 3.3f / 4095.0f;
    
    // 显示电压值
    integer = (uint16_t)(voltage);
    decimal = (uint16_t)((voltage - integer) * 100);
//-    LOGI("adc_val=%d, voltage=%d.%02dV\r\n", adc_val, integer, decimal);

    // 计算热敏电阻阻值
    // 连接方式：热敏电阻连接GND，参考电阻连接3.3V，ADC测量的是热敏电阻两端的电压
    // 公式：Rt = Rref * Vadc / (Vref - Vadc)
    // 检查分母是否接近零，避免除零错误
    if ((3.3f - voltage) < 0.001f) {
        printf("Warning: Voltage too close to reference voltage!\n");
        return g_temperature; // 返回上一次有效温度值
    }
    resistance = REFERENCE_RESISTANCE *  voltage/ (3.3f - voltage);
 //   LOGI("resistance=%.2f\r\n", resistance);
    
    // 使用Steinhart-Hart方程计算温度
    // 温度计算公式：T = 1 / (1/T0 + (1/B) * ln(R/R0))
    // 注意：R0是热敏电阻在标称温度（37°C）下的阻值，不是分压电阻REFERENCE_RESISTANCE
    // 根据规格表，热敏电阻在37°C时的标称阻值是30.016 kΩ
    float ln_r = logf(resistance / THERMISTOR_R_NOMINAL);
    steinhart = (1.0f / TEMPERATURE_NOMINAL) + (1.0f / THERMISTOR_B_VALUE) * ln_r;
    temperature = (1.0f / steinhart) - 273.15f+1.5;//补偿两度温差
    
    // 应用校准参数
    if (g_temp_calibration.is_calibrated) {
        temperature = (temperature * g_temp_calibration.slope) + g_temp_calibration.offset;
    }
    
//   LOGI("temperature=%.1f°C\r\n", temperature);
    
    return temperature;
}
/**
 * @brief       temperature_calibrate
 * @details     温度传感器校准函数
 * @param       actual_temp: 实际温度值（摄氏度）
 * @retval      void
 */
void temperature_calibrate(float actual_temp) {
    float measured_temp; // 测量温度
    
    // 读取当前测量温度（在校准前的原始测量值）
    measured_temp = g_temperature;
    
    // 如果是首次校准，使用简单的偏移校准
    if (!g_temp_calibration.is_calibrated) {
        // 计算温度偏移量
        g_temp_calibration.offset = actual_temp - measured_temp;
        g_temp_calibration.slope = 1.0f;
        g_temp_calibration.is_calibrated = 1;
    } 
    // 如果是二次校准，使用斜率和偏移的双参数校准
    else {      
        // 线性校准：计算新的偏移量和斜率
        float old_temp = measured_temp;
        float new_offset = actual_temp - old_temp;
        
        // 计算理论上的温度值（基于当前校准参数）
        float theoretical_temp = (old_temp * g_temp_calibration.slope) + g_temp_calibration.offset;
        
        // 如果理论值与实际值有差异，调整斜率
        if (fabs(old_temp) > 0.1f) { // 避免除以接近零的值
            g_temp_calibration.slope = (actual_temp - g_temp_calibration.offset) / old_temp;
        }
        
        // 平滑过渡到新的校准值
        g_temp_calibration.offset = (g_temp_calibration.offset * 0.5f) + (new_offset * 0.5f);
    }
    
  //  LOGI("Temperature calibration completed - Offset: %.2f°C, Slope: %.2f\r\n", 
  //        g_temp_calibration.offset, g_temp_calibration.slope);
    
    // 将校准参数写入NVS保存
    temperature_save_calibration_to_nvds();
}

/**
 * @brief       temperature_get_calibration
 * @details     获取当前校准参数
 * @param       void
 * @retval      TemperatureCalibration_t: 当前校准参数
 */
TemperatureCalibration_t temperature_get_calibration(void) {
    return g_temp_calibration;
}

/**
 * @brief       temperature_reset_calibration
 * @details     重置校准参数
 * @param       void
 * @retval      void
 */
void temperature_reset_calibration(void) {
    g_temp_calibration.offset = 0.0f;
    g_temp_calibration.slope = 1.0f;
    g_temp_calibration.is_calibrated = 0;
    temperature_save_calibration_to_nvds();
    
    printf("温度校准参数已重置！\n");
}

void temperature_init_nvds_state(void)
{
#if (NVDS_SUPPORT)
    uint8_t buf[TEMP_CALIB_NVDS_LEN] = {0};
    uint8_t len = TEMP_CALIB_NVDS_LEN;
    if (nvds_get(TEMP_CALIB_NVDS_TAG, &len, buf) == NVDS_OK && len == TEMP_CALIB_NVDS_LEN) {
        memcpy(&g_temp_calibration.offset, &buf[0], sizeof(float));
        memcpy(&g_temp_calibration.slope, &buf[4], sizeof(float));
        g_temp_calibration.is_calibrated = buf[8];
        printf("temp calib load ok, offset=%.3f slope=%.3f cal=%d\r\n",
               g_temp_calibration.offset, g_temp_calibration.slope,
               g_temp_calibration.is_calibrated);
    } else {
        g_temp_calibration.offset = 0.0f;
        g_temp_calibration.slope = 1.0f;
        g_temp_calibration.is_calibrated = 0;
        printf("temp calib not found, use default\r\n");
    }
#else
    g_temp_calibration.offset = 0.0f;
    g_temp_calibration.slope = 1.0f;
    g_temp_calibration.is_calibrated = 0;
#endif
}

/**
 * @brief       read_temperature
 * @details     读取热敏电阻温度
 * @param       void
 * @retval      float: 温度值（摄氏度）
 */
uint8_t adc_read_stats=0;
float read_temperature(void){	
    uint16_t adc_val;
    float temperature;
    uint8_t i;
    uint32_t sum = 0;
    
    // 重新配置ADC参考电压为3.3V（确保使用正确的参考电压）
    ADC_InitCfg_t adc_cfg;
    adc_cfg.Freq          = ADC_FREQ_1M;
    adc_cfg.RefVol        = ADC_REF_VOL_3_3V;  // 温度检测使用3.3V参考电压
    adc_cfg.SampEdge      = ADC_SAMPEDGE_RISE;
    adc_cfg.ExtDataMode   = ADC_EXT_DATA_MODE_32BIT;
    adc_cfg.ExtEdgeSel    = ADC_EXT_EDGE_SEL_INTER;
    adc_cfg.ExtSampleNum  = ADC_EXT_SAMPLE_NUM_8;
    xc_adc_init(&adc_cfg);
    /* 与电池共用 ADC：read_battery_voltage 会切到 BATTERY_CHANNEL，需显式切回热敏通道 */
    xc_adc_channel_gpio_config(THERMISTOR_CHANNEL);

    xc_gpio_direction_config(TEMP_READ_ENABLE_PIN, GPIO_DIR_OUTPUT);
    xc_gpio_write_pin(TEMP_READ_ENABLE_PIN, GPIO_PIN_RESET);
    // 多次采样取平均值，提高精度
    for(i = 0; i < 30; i++) {
        xc_adc_start_get_value(THERMISTOR_CHANNEL, &adc_val);
        sum += adc_val;
        delay_ms(1);
    }
    adc_val = sum / 30;
    
    // 更新全局变量
    g_adc_val = adc_val;
    
    // 转换为温度
    temperature = Temperature_treatment(adc_val);
    
    // 更新全局变量
    g_temperature = temperature;
   xc_gpio_direction_config(TEMP_READ_ENABLE_PIN, GPIO_DIR_INPUT);
    return temperature;
}


