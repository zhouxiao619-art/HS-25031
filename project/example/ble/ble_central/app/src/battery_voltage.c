#include "battery_voltage.h"
#include "app_business.h"
#include "xc_drv_adc.h"
#include "xc_drv_gpio.h"
#include "scheduler.h"         // 任务调度系统
/*------------------------------------------------------------------------------------
                                        Macros
 -------------------------------------------------------------------------------------*/
// 宏定义已移至头文件battery_voltage.h

// 充电状态检测引脚（与 app_business.c 保持一致）
#ifndef CHE_PIN
#define CHE_PIN 10
#endif
#ifndef BAT_PIN
#define BAT_PIN 6
#endif
/*------------------------------------------------------------------------------------
                                     Global Variables
 -------------------------------------------------------------------------------------*/
// 全局变量定义（对应头文件中的extern声明）
uint16_t g_battery_adc_val = 0;        // 全局ADC值
float g_battery_voltage = 0.0f;        // 全局电池电压值
uint8_t g_battery_level = 0;           // 全局电池电量百分比

// 电量平滑处理相关变量
#define BATTERY_SMOOTH_THRESHOLD 3     // 电量变化阈值（%），超过此值才允许反向变化（如充电时上升）
#define BATTERY_MAX_DROP_PER_UPDATE 2  // 每次更新允许的最大下降幅度（%），防止突然大幅下降
static uint8_t g_last_smooth_battery_level = 100;  // 上次平滑后的电量值
static int8_t g_battery_trend = 0;     // 电量变化趋势：>0表示上升，<0表示下降，=0表示稳定
static bool g_first_read = true;        // 首次读取标志，首次读取时直接使用计算值，不进行平滑
bool g_is_charging = false;            // RX充电状态标志（全局变量，供mqtt_manager.c使用）

// 充电时间计算相关参数
// RX电池：600mAh 3.7V
// 假设充电电流：500mA（0.5A）
// 1%电量 = 600mAh * 1% = 6mAh
// 充电时间 = 6mAh / 500mA = 0.012小时 = 43.2秒 = 4320个tick（每个tick为10ms）
#define BATTERY_CAPACITY_MAH 600       // 电池容量（mAh）
#define CHARGING_CURRENT_MA 500        // 充电电流（mA），根据实际充电器调整
#define TICKS_PER_MS 1                 // 每个tick的毫秒数（10ms）
#define MS_PER_TICK 10                 // 每个tick的毫秒数
// 计算1%电量需要的tick数：6mAh / 500mA * 3600秒/小时 * 1000ms/秒 / 10ms/tick = 4320 ticks
#define TICKS_PER_PERCENT ((BATTERY_CAPACITY_MAH * 1) / (CHARGING_CURRENT_MA * MS_PER_TICK / 1000.0f) * 3600.0f / MS_PER_TICK)
// 简化计算：6mAh / 500mA = 0.012小时 = 43.2秒 = 4320 ticks
#define TICKS_PER_PERCENT_SIMPLIFIED 4320  // 1%电量需要的tick数（约43秒）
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

    // LOGI("__ADC_BATTERY_INIT__\r\n");
    
    ADC_InitCfg_t adc_cfg;
    
    // 配置ADC参数
    adc_cfg.Freq          = ADC_FREQ_1M;                // ADC采样频率：电池电压变化缓慢，降低采样频率节省功耗
    adc_cfg.RefVol        = ADC_REF_VOL_2_48V;          // 与从机一致，电池档专用参考
    adc_cfg.SampEdge      = ADC_SAMPEDGE_RISE;          // 采样边沿选择上升沿
    // 内部触发模式下，以下参数应简化
    adc_cfg.ExtDataMode   = ADC_EXT_DATA_MODE_32BIT;    // 32位数据模式足以满足电压检测精度需求
    adc_cfg.ExtEdgeSel    = ADC_EXT_EDGE_SEL_INTER;     // 外部触发源选择内部触发
    adc_cfg.ExtSampleNum  = ADC_EXT_SAMPLE_NUM_8;       // 减少采样点到8个，在保证精度的同时减少采样时间
    

    // 初始化ADC
    xc_adc_init(&adc_cfg);
    
    // 配置电池电压通道的GPIO
    xc_adc_channel_gpio_config(BATTERY_CHANNEL);
    
    // LOGI("Battery ADC init，adc channel is %d\n", BATTERY_CHANNEL);
}

/**
 * @brief       battery_voltage_treatment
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
        // LOGI("Warning: Invalid ADC value %d detected!\n", adc_val);
        return g_battery_voltage; // 返回上一次有效电压值
    }
    
    // 计算ADC测得的电压值（V）
    voltage = (float)adc_val * ADC_REF_VOLTAGE / ADC_MAX_VALUE;
    
    // 根据分压电路计算实际电池电压并应用校准系数
    actual_voltage = voltage * VOLTAGE_DIVIDER_RATIO * VOLTAGE_CALIBRATION_FACTOR;
    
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
            // 中低电压区域 (3.5V-3.7V) - 电量从约10%到30%
            level = 15 + (uint8_t)(((voltage - 3.5f) / 0.2f) * 15.0f);
        } else {
            // 低电压区域 (3.0V-3.5V) - 电量从约0%到15%（与 TX 一致）
            level = (uint8_t)(((voltage - BATTERY_MIN_VOLTAGE) / 0.5f) * 15.0f);
        }
    }
    
 //  LOGI("battery_level=%d%%\r\n", level);
    
    return level;
}

/**
 * @brief       read_battery_voltage
 * @details     读取电池电压
 * @param       void
 * @retval      float: 电池电压值（伏特）
 */
float read_battery_voltage(void){
    uint16_t adc_val;
    float voltage;
    uint8_t i;
    uint32_t sum = 0;

    /* 与从机一致：读前恢复 2.48V 参考 + GPIO7 通道（check_port_voltage 等会切走 ADC） */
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

/**
 * @brief       battery_level_smooth
 * @details     电量平滑处理，防止闪烁（智能趋势限制算法，支持充电状态）
 * @param       current_level: 当前计算出的电量百分比
 * @param       is_charging: 是否正在充电
 * @retval      uint8_t: 平滑后的电量百分比（0-100%）
 * 
 * 算法说明：
 * - 充电时：允许电量实时上升，反映真实充电进度
 *   - 只允许上升或保持不变，不允许下降（充电时电量应该上升）
 *   - 允许小幅上升，反映充电进度
 * - 放电时：
 *   - 只允许逐渐下降，不允许突然上升（防止测量波动）
 *   - 限制每次下降的最大幅度，防止突然大幅下降
 *   - 忽略小范围上升（防止闪烁）
 */
static uint8_t battery_level_smooth(uint8_t current_level, bool is_charging)
{
    // 首次读取：直接使用计算值，不进行平滑处理
    if (g_first_read) {
        g_last_smooth_battery_level = current_level;
        g_first_read = false;
        return current_level;
    }
    
    // 充电状态变化检测
    static bool last_charging_state = false;
    static uint8_t charging_start_level = 0;  // 充电开始时的真实电量（在电压被提升前记录）
    static bool charging_start_level_set = false;  // 是否已设置充电开始电量
    static uint16_t charging_start_tick = 0;  // 充电开始时的tick值（用于时间计算）
     uint16_t tick_now = tick; // tick(10ms) 来自 scheduler.c
    
    // 检测充电状态变化
    if (is_charging && !last_charging_state) {
        // 刚进入充电：以平滑历史为起点；若当前 ADC 电量更高（入仓后电压抬升），同步起点
        charging_start_level = g_last_smooth_battery_level;
        if (current_level > charging_start_level) {
            charging_start_level = current_level;
        }
        charging_start_tick = tick_now;
        charging_start_level_set = true;
        g_battery_trend = 1;  // 设置为上升趋势（充电时电量上升）
        // LOGI("RX充电开始，起始电量: %d%%, tick: %d\n", charging_start_level, charging_start_tick);
    } else if (!is_charging && last_charging_state) {
        // 刚退出充电状态：允许电量更新，重置充电开始标志
        charging_start_level_set = false;
        charging_start_tick = 0;
        g_battery_trend = -1;  // 设置为下降趋势
        // LOGI("RX充电结束，恢复电量更新\n");
    }
    last_charging_state = is_charging;
    
    // 充电时：基于时间计算电量上升，避免直接跳到满电
    if (is_charging) {
        // 如果充电开始电量未设置（异常情况），使用当前计算值
        if (!charging_start_level_set) {
            charging_start_level = current_level;
            charging_start_tick = tick_now;
            charging_start_level_set = true;
        }
        
        // 基于时间计算应该上升的电量
        // 计算从充电开始到现在经过的tick数
        uint16_t elapsed_ticks;
        if (tick_now >= charging_start_tick) {
            elapsed_ticks = tick_now - charging_start_tick;
        } else {
            // 处理tick溢出（tick是uint16_t，最大60000）
            elapsed_ticks = 60000 - charging_start_tick + tick_now + 1;
        }
        
        // 计算基于时间应该达到的电量
        // 每TICKS_PER_PERCENT_SIMPLIFIED个tick上升1%
        uint8_t time_based_level = charging_start_level + (elapsed_ticks / TICKS_PER_PERCENT_SIMPLIFIED);
        if (time_based_level > 100) {
            time_based_level = 100;  // 限制最大100%
        }
        
        // 使用基于时间的电量和当前计算电量的较小值，确保不会超过实际可能达到的电量
        // 但主要基于时间来计算，避免电压提升导致的误判
        uint8_t target_level = time_based_level;
        
        // 如果当前计算电量明显高于基于时间的电量（可能是充电电压提升），使用基于时间的电量
        // 如果当前计算电量在合理范围内，可以稍微参考，但主要使用基于时间的电量
        if (current_level > time_based_level + 10) {
            /* 电压换算电量明显高于时间轴：逐步向真实值靠拢，避免长期卡在 0% */
            target_level = (g_last_smooth_battery_level + 2 < current_level)
                ? (uint8_t)(g_last_smooth_battery_level + 2)
                : current_level;
        } else if (current_level > time_based_level) {
            // 计算电量略高于基于时间的电量，允许小幅参考，但不超过计算值
            target_level = current_level;
            if (target_level > time_based_level + 2) {
                target_level = time_based_level + 2;  // 最多允许比基于时间的电量高2%
            }
        } else {
            // 计算电量低于或等于基于时间的电量，使用基于时间的电量
            target_level = time_based_level;
        }
        
        // 平滑更新到目标电量，每次最多上升1%，避免突然跳跃
        if (target_level > g_last_smooth_battery_level) {
            uint8_t increase = target_level - g_last_smooth_battery_level;
            if (increase > 1) {
                // 每次最多上升1%
                g_last_smooth_battery_level += 1;
            } else {
                g_last_smooth_battery_level = target_level;
            }
        } else if (target_level < g_last_smooth_battery_level) {
            // 目标电量低于当前电量（不应该发生，但处理异常情况）
            // 保持当前电量不变，或允许小幅下降
            if (g_last_smooth_battery_level - target_level < BATTERY_SMOOTH_THRESHOLD) {
                g_last_smooth_battery_level = target_level;
            }
        }
        
        g_battery_trend = 1;  // 更新为上升趋势
        return g_last_smooth_battery_level;
    }
    
    // 放电时：智能平滑处理
    int8_t diff = (int8_t)current_level - (int8_t)g_last_smooth_battery_level;
    int8_t abs_diff = (diff < 0) ? -diff : diff;  // 计算绝对值
    
    // 放电时：默认不允许上升；若电压换算明显高于平滑值则允许追赶（避免卡在 0%）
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
    
    // 处理下降情况
    if (abs_diff < BATTERY_SMOOTH_THRESHOLD) {
        // 小范围下降：允许更新
        if (diff < 0) {
            g_last_smooth_battery_level = current_level;
            g_battery_trend = -1;  // 更新为下降趋势
        }
    } else {
        // 大范围变化：限制下降幅度，防止突然大幅下降
        if (diff < 0) {
            int8_t max_drop = -BATTERY_MAX_DROP_PER_UPDATE;
            if (diff < max_drop) {
                // 下降幅度过大，限制为最大允许下降值
                g_last_smooth_battery_level = g_last_smooth_battery_level + max_drop;
                // LOGI("RX电量下降幅度过大，限制为: %d%% -> %d%%\n", 
                     // g_last_smooth_battery_level - max_drop, g_last_smooth_battery_level);
            } else {
                // 下降幅度在允许范围内，正常更新
                g_last_smooth_battery_level = current_level;
            }
            g_battery_trend = -1;  // 更新为下降趋势
        }
    }
    
    return g_last_smooth_battery_level;
}

/**
 * @brief       获取RX充电状态
 * @details     从main.c获取充电状态
 * @retval      bool: true=正在充电，false=未充电
 */
// extern volatile bool charging_stable; // 这里采用直接读取引脚判定，避免时序不一致
// extern volatile bool last_bat_state;  // 修正类型为volatile bool
static bool battery_get_rx_charging_status(void)
{
    // CHE_PIN 上拉：低=充电中，低→高=充满
    // BAT_PIN=1：电源/充电仓接入
    uint8_t bat = xc_gpio_read_pin(BAT_PIN);
    uint8_t che = xc_gpio_read_pin(CHE_PIN);
    return (bat == 1 && che == 0);
}

/**
 * @brief       read_battery_level
 * @details     读取电池电量百分比（带平滑处理，支持充电状态）
 * @param       void
 * @retval      uint8_t: 电池电量百分比（0-100%）
 */
uint8_t read_battery_level(void){
    float voltage;
    uint8_t level;
    uint8_t smooth_level;
    bool is_charging;
    static bool last_charging_state_for_record = false;
    
    // 获取充电状态（在读取电压之前，以便在充电开始前记录真实电量）
    is_charging = battery_get_rx_charging_status();
    g_is_charging = is_charging;
    
    // 检测充电状态变化：从非充电变为充电
    // 在电压被充电器提升之前，记录最后一次非充电状态下的真实电量
    if (is_charging && !last_charging_state_for_record) {
        // 充电刚开始，在读取电压之前，先读取一次电压（此时可能还未被提升）
        // 但更可靠的方法是：使用上次非充电状态下的平滑电量值
        // 这个值已经在battery_level_smooth中处理了
    }
    last_charging_state_for_record = is_charging;
    
    // 读取电池电压
    voltage = read_battery_voltage();
    
    // 计算电量百分比
    level = battery_level_calculate(voltage);
    
    /* 仅灯光/入仓展示：直接用电压换算电量，不走充电时间轴（BAT=1 时 is_charging 常为 1） */
    if (s_lights_only_mode) {
        smooth_level = level;
        g_last_smooth_battery_level = level;
    } else {
        smooth_level = battery_level_smooth(level, is_charging);
    }
    printf("level=%d, smooth_level=%d, is_charging=%d\r\n",
           (int)level, (int)smooth_level, (int)is_charging);
    
    // 更新全局变量（使用平滑后的电量）
    g_battery_level = smooth_level;
    
    return smooth_level;
}

