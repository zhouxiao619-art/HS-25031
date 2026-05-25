/*
 * battery_voltage.h
 *
 *  Created on: 2025-06-30
 *      Author: Auto-generated
 */

#ifndef __BATTERY_VOLTAGE_H__
#define __BATTERY_VOLTAGE_H__
#include <stdint.h>
#include <stdbool.h>
#include "xc_drv_adc.h"

/*------------------------------------------------------------------------------------
                                        Macros
 -------------------------------------------------------------------------------------*/
// 电池电压检测相关配置
#define BATTERY_CHANNEL       ADC_CH15_PIN7  /* 电量 ADC：GPIO7 */
#define VOLTAGE_R1            1000000.0f               // 分压电阻R1，单位：欧姆 (1MΩ)
#define VOLTAGE_R2            1000000.0f                // 分压电阻R2，单位：欧姆 (1MΩ)
#define VOLTAGE_DIVIDER_RATIO ((VOLTAGE_R1 + VOLTAGE_R2) / VOLTAGE_R2) // 分压比：(R1+R2)/R2
#define ADC_REF_VOLTAGE       2.48f                    // 与 ADC_REF_VOL_2_48V 一致
#define ADC_MAX_VALUE         4095.0f                  // 12位ADC最大值

// 电压校准参数（根据实际测量值调整）
// 测量数据：实际4.1V测得4.23V, 3.9V测得4.04V, 3.7V测得3.83V, 3.5V测得3.63V
//           3.3V测得3.43V, 3.1V测得3.21V, 3.0V测得3.15V
// 平均校准系数 = (4.1/4.23 + 3.9/4.04 + 3.7/3.83 + 3.5/3.63 + 3.3/3.43 + 3.1/3.21 + 3.0/3.15) / 7 ≈ 0.963
#define VOLTAGE_CALIBRATION_FACTOR  0.963f          // 电压校准系数（根据实际测量数据计算）

// 电池电量计算相关参数
#define BATTERY_MAX_VOLTAGE   4.2f                     // 电池满电电压
#define BATTERY_MIN_VOLTAGE   3.0f                     // 电池最低电压
#define BATTERY_NOMINAL_VOLTAGE 3.7f                   // 电池标称电压

/*------------------------------------------------------------------------------------
                                       Data Structures
 -------------------------------------------------------------------------------------*/
/* 注：移除了校准相关结构体，简化了实现 */

/*------------------------------------------------------------------------------------
                                        Global Variables
 -------------------------------------------------------------------------------------*/

extern float g_battery_voltage;       // 全局电池电压值
extern uint8_t g_battery_level;        // 全局电池电量百分比
extern uint16_t g_battery_adc_val;     // 全局ADC值
extern bool g_is_charging;             // 充电状态（BAT=1 && CHE=0）

/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief       battery_adc_init
 * @details     初始化ADC用于电池电压采集
 * @param       void 
 * @retval      void     
 */
void battery_adc_init(void);

/**
 * @brief       battery_voltage_treatment
 * @details     将ADC值转换为电池电压值（伏特）
 * @param       adc_val: ADC原始值
 * @retval      float: 转换后的电池电压值（伏特）
 */
float battery_voltage_treatment(uint16_t adc_val);

/**
 * @brief       battery_level_calculate
 * @details     根据电池电压计算电量百分比
 * @param       voltage: 电池电压值（伏特）
 * @retval      uint8_t: 电池电量百分比（0-100%）
 */
uint8_t battery_level_calculate(float voltage);

/**
 * @brief       read_battery_voltage
 * @details     读取电池电压
 * @param       void
 * @retval      float: 电池电压值（伏特）
 */
float read_battery_voltage(void);

/**
 * @brief       read_battery_level
 * @details     读取电池电量百分比
 * @param       void
 * @retval      uint8_t: 电池电量百分比（0-100%）
 */
uint8_t read_battery_level(void);



#endif
