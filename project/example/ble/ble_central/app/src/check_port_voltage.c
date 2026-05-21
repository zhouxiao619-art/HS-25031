#include "xc_drv_adc.h"
#include "check_port_voltage.h"

/*------------------------------------------------------------------------------------
                                     Global Variables
 -------------------------------------------------------------------------------------*/
uint16_t g_gpio0_adc_val = 0;           // 全局ADC值
float g_gpio0_voltage = 0.0f;           // 全局GPIO0电压值
/*------------------------------------------------------------------------------------
                                        Functions
 -------------------------------------------------------------------------------------*/
/**
 * @brief       gpio0_adc_init
 * @details     初始化ADC用于 GPIO0 电压采集
 * @param       void 
 * @retval      void     
 */
void gpio0_adc_init(){

    printf("__ADC_GPIO0_INIT__\r\n");
    
    ADC_InitCfg_t adc_cfg;
    
    // 配置ADC参数
    adc_cfg.Freq          = ADC_FREQ_1M;                // ADC采样频率：电压变化缓慢，降低采样频率节省功耗
    adc_cfg.RefVol        = ADC_REF_VOL_3_3V;           // ADC参考电压3.3V：与系统电压匹配
    adc_cfg.SampEdge      = ADC_SAMPEDGE_RISE;          // 采样边沿选择上升沿
    // 内部触发模式下，以下参数应简化
    adc_cfg.ExtDataMode   = ADC_EXT_DATA_MODE_32BIT;    // 32位数据模式足以满足电压检测精度需求
    adc_cfg.ExtEdgeSel    = ADC_EXT_EDGE_SEL_INTER;     // 外部触发源选择内部触发
    adc_cfg.ExtSampleNum  = ADC_EXT_SAMPLE_NUM_8;       // 减少采样点到8个，在保证精度的同时减少采样时间
    

    // 初始化ADC
    xc_adc_init(&adc_cfg);
    
    // 配置 GPIO0 对应的 ADC 通道
    xc_adc_channel_gpio_config(GPIO4_ADC_CHANNEL);
    
//-    DEBUG("GPIO4 ADC init，adc channel is %d\n", GPIO4_ADC_CHANNEL);
}

/**
 * @brief       gpio0_voltage_treatment
 * @details     将 ADC 值转换为 GPIO0 电压值（伏特）
 * @param       adc_val: ADC原始值
 * @retval      float: 转换后的GPIO4电压值（伏特）
 */
float gpio0_voltage_treatment(uint16_t adc_val){
    float voltage;         // GPIO0 电压值
    uint16_t integer=0;      // 电压整数部分
    uint16_t decimal=0;      // 电压小数部分
    
    // 边界条件检查，避免ADC值异常
    if (adc_val < 0 || adc_val > ADC_MAX_VALUE) {
        printf("Warning: Invalid ADC value %d detected!\n", adc_val);
        return g_gpio0_voltage; // 返回上一次有效电压值
    }
    
    // 计算 GPIO0 电压值（V）
    voltage = (float)adc_val * ADC_REF_VOLTAGE / ADC_MAX_VALUE;
    
    // 显示电压值
    integer = (uint16_t)(voltage);
    decimal = (uint16_t)((voltage - integer) * 100);
//  DEBUG("adc_val=%d, gpio0_voltage=%d.%02dV\r\n", adc_val, integer, decimal);
  
    return voltage;
}

/**
 * @brief       read_gpio0_voltage
 * @details     读取 GPIO0 电压
 * @param       void
 * @retval      float: GPIO0 电压值（伏特）
 */
float read_gpio0_voltage(void){
    uint16_t adc_val;
    float voltage;
    uint8_t i;
    uint32_t sum = 0;
     
    // 多次采样取平均值，提高精度
    for(i = 0; i < 3; i++) {
        xc_adc_start_get_value(GPIO4_ADC_CHANNEL, &adc_val);           
        sum += adc_val;
    }
    adc_val = sum / 3;
    
    // 更新全局变量
    g_gpio0_adc_val = adc_val;
    
    // 转换为 GPIO0 电压
    voltage = gpio0_voltage_treatment(adc_val);
    
    // 更新全局变量
    g_gpio0_voltage = voltage;
    
    return voltage;
}

