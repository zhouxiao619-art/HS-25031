/*
 * temperature.h
 *
 *  Created on: 2025-06-30
 *      Author: Auto-generated
 */

#ifndef __TEMPERATURE_H__
#define __TEMPERATURE_H__
#include <stdint.h>
#include <stdbool.h>

/*------------------------------------------------------------------------------------
                                        Macros
 -------------------------------------------------------------------------------------*/
// 热敏电阻相关配置
#define THERMISTOR_CHANNEL    (ADC_ChannelTypeDef_t) 1  // 热敏电阻连接的ADC通道
#define REFERENCE_RESISTANCE  30000.0f                  // 分压电路参考电阻值，单位：欧姆
#define THERMISTOR_B_VALUE    3953.0f                   // 热敏电阻B值（B30/45:3953K±0.5%）
#define TEMPERATURE_NOMINAL   (37.0f + 273.15f)         // 标称温度37°C，单位：开尔文
#define THERMISTOR_R_NOMINAL  30016.0f                  // 热敏电阻在标称温度（37°C）时的阻值，单位：欧姆（根据规格表：30.016 kΩ）
#define TEMP_READ_ENABLE_PIN    GPIO_21
/*------------------------------------------------------------------------------------
                                       Data Structures
 -------------------------------------------------------------------------------------*/
/**
 * @brief       温度校准参数结构体
 */
typedef struct {
    float offset;       // 温度偏移量（摄氏度）
    float slope;        // 温度斜率校准系数
    uint8_t is_calibrated; // 校准标志
} TemperatureCalibration_t;

/*------------------------------------------------------------------------------------
                                        Global Variables
 -------------------------------------------------------------------------------------*/

extern float g_temperature;       // 全局温度值
extern TemperatureCalibration_t g_temp_calibration; // 温度校准参数


/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief       adc_init
 * @details     初始化ADC用于热敏电阻温度采集
 * @param       void 
 * @retval      void     
 */
void adc_init(void);

/**
 * @brief       Temperature_treatment
 * @details     将ADC值转换为温度值（摄氏度）
 * @param       adc_val: ADC原始值
 * @retval      float: 转换后的温度值（摄氏度）
 */
float Temperature_treatment(uint16_t adc_val);

/**
 * @brief       read_temperature
 * @details     读取热敏电阻温度
 * @param       void
 * @retval      float: 温度值（摄氏度）
 */
float read_temperature(void);

/**
 * @brief       adc_demo
 * @details     热敏电阻温度采集演示函数
 * @param       void
 * @retval      void
 */
void adc_demo(void);

/**
 * @brief       temperature_calibrate
 * @details     温度传感器校准函数
 * @param       actual_temp: 实际温度值（摄氏度）
 * @retval      void
 */
void temperature_calibrate(float actual_temp);

/**
 * @brief       temperature_get_calibration
 * @details     获取当前校准参数
 * @param       void
 * @retval      TemperatureCalibration_t: 当前校准参数
 */
TemperatureCalibration_t temperature_get_calibration(void);

/**
 * @brief       temperature_reset_calibration
 * @details     重置校准参数
 * @param       void
 * @retval      void
 */
void temperature_reset_calibration(void);

/**
 * @brief       temperature_init_nvds_state
 * @details     启动时从NVS加载温度校准参数到全局变量
 */
void temperature_init_nvds_state(void);

#endif
