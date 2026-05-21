#include "battery_voltage.h"
#include <stdio.h>
#include "xc_drv_adc.h"
/*------------------------------------------------------------------------------------
                                        Macros
 -------------------------------------------------------------------------------------*/
// 宏定义已移至头文件battery_voltage.h
/*------------------------------------------------------------------------------------
                                     Global Variables
 -------------------------------------------------------------------------------------*/
// 全局变量定义（对应头文件中的extern声明）
uint16_t g_battery_adc_val = 0;        // 全局ADC值
float g_battery_voltage = 0.0f;        // 全局电池电压值
uint8_t g_battery_level = 0;           // 全局电池电量百分比

// 电压滤波相关变量
#define VOLTAGE_FILTER_SIZE 5          // 滑动平均滤波窗口大小
static float voltage_history[VOLTAGE_FILTER_SIZE] = {0.0f};  // 电压历史记录
static uint8_t voltage_history_index = 0;  // 当前写入位置
static uint8_t voltage_history_count = 0;  // 已采集的次数

// 电量滤波相关变量
#define LEVEL_FILTER_SIZE 5            // 电量滑动平均滤波窗口大小
static uint8_t level_history[LEVEL_FILTER_SIZE] = {0};  // 电量历史记录
static uint8_t level_history_index = 0;  // 当前写入位置
static uint8_t level_history_count = 0;  // 已采集的次数
/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/
/**
 * @brief       battery_adc_init
 * @details     初始化ADC用于电池电压采集
 * @param       void 
 * @retval      void     
 */
void battery_adc_init(){
    printf("__ADC_BATTERY_INIT__\r\n");
    
    ADC_InitCfg_t adc_cfg;
    
    // 配置ADC参数
    adc_cfg.Freq          = ADC_FREQ_1M;                // ADC采样频率：电池电压变化缓慢，降低采样频率节省功耗
    adc_cfg.RefVol        = ADC_REF_VOL_2_48V;         // ADC参考电压2.48V（电池电压检测专用）
    adc_cfg.SampEdge      = ADC_SAMPEDGE_RISE;          // 采样边沿选择上升沿
    // 内部触发模式下，以下参数应简化
    adc_cfg.ExtDataMode   = ADC_EXT_DATA_MODE_32BIT;    // 32位数据模式足以满足电压检测精度需求
    adc_cfg.ExtEdgeSel    = ADC_EXT_EDGE_SEL_INTER;     // 外部触发源选择内部触发
    adc_cfg.ExtSampleNum  = ADC_EXT_SAMPLE_NUM_8;       // 减少采样点到8个，在保证精度的同时减少采样时间
    

    // 初始化ADC
    xc_adc_init(&adc_cfg);
    
    // 配置电池电压通道的GPIO
    xc_adc_channel_gpio_config(BATTERY_CHANNEL);
    
    printf("Battery ADC init，adc channel is %d\n", BATTERY_CHANNEL);
}
/**
 * @brief       battery_voltage_treatmentchong
 * @details     将ADC值转换为电池电压值（伏特）
 * @param       adc_val: ADC原始值
 * @retval      float: 转换后的电池电压值（伏特）
 */
float battery_voltage_treatment(uint16_t adc_val){
    float voltage;         // ADC测得的电压
    float actual_voltage;  // 实际电池电压
    uint16_t integer;      // 电压整数部分
    uint16_t decimal;      // 电压小数部分
    
    // 边界条件检查，避免ADC值异常
    if (adc_val <= 0 || adc_val > 4095) {
        printf("Warning: Invalid ADC value %d detected!\r\n", adc_val);
        return g_battery_voltage; // 返回上一次有效电压值
    }
    
    // 计算ADC测得的电压值（V）
    voltage = (float)adc_val * ADC_REF_VOLTAGE / ADC_MAX_VALUE;
    
    // 根据分压电路计算实际电池电压
    actual_voltage = voltage * VOLTAGE_DIVIDER_RATIO;
    
    // 应用校准系数修正测量误差
    actual_voltage = actual_voltage * VOLTAGE_CALIBRATION_FACTOR;
    
    // 显示电压值
    integer = (uint16_t)(actual_voltage);
    decimal = (uint16_t)((actual_voltage - integer) * 100);
    printf("adc_val=%d, battery_voltage=%d.%02dV\r\n", adc_val, integer, decimal);

    return actual_voltage;
}

/**
 * @brief       battery_level_calculate
 * @details     根据电池电压计算电量百分比（使用非线性算法更准确反映锂电池特性）
 * @param       voltage: 电池电压值（伏特）
 * @retval      uint8_t: 电池电量百分比（0-100%）
 */
uint8_t battery_level_calculate(float voltage){
    uint8_t level;
    
    // 边界条件处理
    if (voltage >= BATTERY_MAX_VOLTAGE) {
        level = 100; // 满电
    } else if (voltage <= BATTERY_MIN_VOLTAGE) {
        level = 0;   // 低电
    } else {
        // 非线性计算电量百分比 - 使用分段线性近似更准确反映锂电池放电曲线
        // 锂电池放电曲线特性：高电压区域和低电压区域电量下降较快，中间区域相对平缓
        // 优化：在中间电压区间使用更平滑的曲线，减少对电压波动的敏感度
        if (voltage >= 4.1f) {
            // 高电压区域 (4.1V-4.2V) - 电量从约85%到100%
            level = 85 + (uint8_t)(((voltage - 4.1f) / 0.1f) * 15.0f);
        } else if (voltage >= 3.9f) {
            // 中高电压区域 (3.9V-4.1V) - 电量从约60%到85%
            level = 60 + (uint8_t)(((voltage - 3.9f) / 0.2f) * 25.0f);
        } else if (voltage >= 3.7f) {
            // 中电压区域 (3.7V-3.9V) - 电量从约30%到60%
            level = 30 + (uint8_t)(((voltage - 3.7f) / 0.2f) * 30.0f);
        } else if (voltage >= 3.5f) {
            // 中低电压区域 (3.5V-3.7V) - 电量从约15%到30%（优化：提高起始电量，减少斜率）
            // 原来：10 + ((v-3.5)/0.2)*20 = 10 + (v-3.5)*100
            // 优化：15 + ((v-3.5)/0.2)*15 = 15 + (v-3.5)*75，斜率从100降到75
            level = 15 + (uint8_t)(((voltage - 3.5f) / 0.2f) * 15.0f);
        } else {
            // 低电压区域 (3.0V-3.5V) - 电量从约0%到15%
            level = (uint8_t)(((voltage - BATTERY_MIN_VOLTAGE) / 0.5f) * 15.0f);
        }
    }
    
  printf("battery_level=%d%%\r\n", level);
    
    return level;
}

/**
 * @brief       read_battery_voltage
 * @details     读取电池电压（带滑动平均滤波）
 * @param       void
 * @retval      float: 电池电压值（伏特）
 */
float read_battery_voltage(void){
    uint16_t adc_val;
    float voltage;
    float filtered_voltage = 0.0f;
    uint8_t i;
    uint32_t sum = 0;
    
    // 重新配置ADC参考电压为2.48V（确保使用正确的参考电压）
    ADC_InitCfg_t adc_cfg;
    adc_cfg.Freq          = ADC_FREQ_1M;
    adc_cfg.RefVol        = ADC_REF_VOL_2_48V;  // 电池电压检测使用2.48V参考电压
    adc_cfg.SampEdge      = ADC_SAMPEDGE_RISE;
    adc_cfg.ExtDataMode   = ADC_EXT_DATA_MODE_32BIT;
    adc_cfg.ExtEdgeSel    = ADC_EXT_EDGE_SEL_INTER;
    adc_cfg.ExtSampleNum  = ADC_EXT_SAMPLE_NUM_8;
    xc_adc_init(&adc_cfg);
    /* 与温度等模块共用 ADC：read_temperature 会 xc_adc_init(3.3V) 并占用通道1，
     * 此处必须重新切回电池通道 GPIO/模拟开关，否则仍采样热敏通道导致电压异常 */
    xc_adc_channel_gpio_config(BATTERY_CHANNEL);

    // 多次采样取平均值，提高精度（增加到20次采样）
    for(i = 0; i < 20; i++) {
        xc_adc_start_get_value(BATTERY_CHANNEL, &adc_val);       
        sum += adc_val;
    }
    adc_val = sum / 20;
    
    // 更新全局变量
    g_battery_adc_val = adc_val;
    
    // 转换为电池电压
    voltage = battery_voltage_treatment(adc_val);
    
    // 滑动平均滤波处理
    voltage_history[voltage_history_index] = voltage;
    voltage_history_index = (voltage_history_index + 1) % VOLTAGE_FILTER_SIZE;
    if (voltage_history_count < VOLTAGE_FILTER_SIZE) {
        voltage_history_count++;
    }
    
    // 计算平均值
    float sum_voltage = 0.0f;
    for (i = 0; i < voltage_history_count; i++) {
        sum_voltage += voltage_history[i];
    }
    filtered_voltage = sum_voltage / voltage_history_count;
    
    // 更新全局变量（使用滤波后的电压）
    g_battery_voltage = filtered_voltage;
    
    return filtered_voltage;
}

/**
 * @brief       read_battery_level
 * @details     读取电池电量百分比（带滑动平均滤波）
 * @param       void
 * @retval      uint8_t: 电池电量百分比（0-100%）
 */
uint8_t read_battery_level(void){
    float voltage;
    uint8_t level;
    uint8_t filtered_level = 0;
    uint8_t i;
    uint32_t sum_level = 0;
    
    // 读取电池电压（已带滤波）
    voltage = read_battery_voltage();
    
    // 计算电量百分比
    level = battery_level_calculate(voltage);
    
    // 对电量百分比进行滑动平均滤波
    level_history[level_history_index] = level;
    level_history_index = (level_history_index + 1) % LEVEL_FILTER_SIZE;
    if (level_history_count < LEVEL_FILTER_SIZE) {
        level_history_count++;
    }
    
    // 计算平均值
    for (i = 0; i < level_history_count; i++) {
        sum_level += level_history[i];
    }
    filtered_level = (uint8_t)(sum_level / level_history_count);
    
    // 更新全局变量（使用滤波后的电量）
    g_battery_level = filtered_level;
    
    return filtered_level;
}

