/*
 * check_port_voltage.h
 *
 *  Created on: 2025-06-30
 *      Author: Auto-generated
 */

#ifndef __CHECK_PORT_VOLTAGE_H__
#define __CHECK_PORT_VOLTAGE_H__
#include <stdint.h>
#include <stdbool.h>

/*------------------------------------------------------------------------------------
                                        Macros
 -------------------------------------------------------------------------------------*/
// GPIO0 电压检测相关配置（由原 GPIO4 改为 GPIO0）
// GPIO0 对应 ADC 通道：ADC_CH4_PIN0
#define GPIO0_ADC_CHANNEL     ADC_CH4_PIN0
// 兼容旧命名（内部仍使用 GPIO4_ADC_CHANNEL 宏）
#define GPIO4_ADC_CHANNEL     GPIO0_ADC_CHANNEL
#define ADC_REF_VOLTAGE       3.0f                     // ADC参考电压
#define ADC_MAX_VALUE         4095.0f                  // 12位ADC最大值

/*------------------------------------------------------------------------------------
                                       Data Structures
 -------------------------------------------------------------------------------------*/

/*------------------------------------------------------------------------------------
                                        Global Variables
 -------------------------------------------------------------------------------------*/

extern float g_gpio0_voltage;         // 全局GPIO0电压值
extern uint16_t g_gpio0_adc_val;      // 全局ADC值

/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief       gpio0_adc_init
 * @details     初始化ADC用于 GPIO0 电压采集
 * @param       void 
 * @retval      void     
 */
void gpio0_adc_init(void);

/**
 * @brief       gpio0_voltage_treatment
 * @details     将ADC值转换为 GPIO0 电压值（伏特）
 * @param       adc_val: ADC原始值
 * @retval      float: 转换后的GPIO0 电压值（伏特）
 */
float gpio0_voltage_treatment(uint16_t adc_val);

/**
 * @brief       read_gpio0_voltage
 * @details     读取 GPIO0 电压
 * @param       void
 * @retval      float: GPIO0 电压值（伏特）
 */
float read_gpio0_voltage(void);


#endif
