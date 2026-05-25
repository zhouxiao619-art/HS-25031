/**
 ****************************************************************************************
 *
 * @file app_business.c
 *
 * @brief 业务任务管理实现
 *
 * 该文件实现了基于scheduler.c的业务任务管理，包括任务定义、初始化和执行
 *
 ****************************************************************************************
 */

/*------------------------------------------------------------------------------------
 * 头文件包含
 *------------------------------------------------------------------------------------*/
#include "app_business.h"
#include "scheduler.h"         // 任务调度系统
#include "usr_server.h"        // 蓝牙服务接口
#include "ble_data_handler.h"  // 蓝牙业务数据打包/解析
#include "battery_voltage.h"
#include "xc_drv_wdt.h"        // 看门狗驱动
#include <stdio.h>             // 标准输入输出函数
#include "sleep.h"
#include "motor_driver.h"
#include "rgb_led.h"
#include "key_interrupt.h"
#include "usr_server.h"
#include "app_task.h"

extern void cpu_enter_deepsleep(void);

#define STANDBY_SHUTDOWN_TIMEOUT_MS     (3U * 60U * 1000U)
#define STANDBY_SHUTDOWN_TASK_PERIOD_MS  1000U

#define CHE_PIN  10    /* GPIO10：充电状态 TP445 */
#define BAT_PIN  6     /* GPIO6：充电线/电源接入 */

volatile bool rf_send_timer_flag    = false;
extern uint32_t led_set;
extern uint8_t adc_read_stats;
volatile bool update_breathing_flag = false;
volatile bool read_temperature_flag = false;
volatile bool charging_check_flag   = false;
volatile uint8_t last_che_state = 1; // 初始状态设为高电平，改为uint8_t类型与current_che_state保持一致
volatile uint8_t last_bat_state = 0; // 初始状态设为低电平，改为uint8_t类型与current_bat_state保持一致
extern uint8_t tx_buff[256], rx_buff[256];
volatile bool wdt_feed_flag=true;
// BAT_PIN状态变化计数简化变量
bool bat_state_window_active = false;   // 时间窗口是否激活
uint16_t bat_state_window_start_tick = 0; // 窗口开始tick
uint8_t bat_state_change_count = 0;     // 状态变化计数
uint8_t bat_last_state = 0;             // 上一次BAT_PIN状态
#define BAT_WINDOW_MS 5000                // 5秒时间窗口
#define BAT_THRESHOLD_3TIMES 5*2            // 配对
#define BAT_THRESHOLD_6TIMES 10*2            // 校准

/** 仅灯光模式：在仓1秒稳定高电平后只保留呼吸灯，关闭RF/温度/充电检测等 */
volatile bool s_lights_only_mode = false;
#define TASK_IDX_BATTERY_CHECK   0
#define TASK_IDX_BLE_UPLOAD      1
#define TASK_IDX_TEMPERATURE     2
#define TASK_IDX_BREATHING_LIGHT 3
#define TASK_IDX_CHARGING_CHECK  4

extern bool is_paired ;

typedef struct {
    motor_mode_t motor;
    rgb_effect_t rgb;
} vibe_profile_t;

/* 单击轮询 4 档：常震+白 -> 1s震+蓝 -> 0.5s震+粉 -> 待机白常亮（与主机一致） */
static const vibe_profile_t s_vibe_click_cycle[] = {
    { MOTOR_MODE_CONTINUOUS,  RGB_EFFECT_WHITE_SOLID },
    { MOTOR_MODE_ALT_1S,      RGB_EFFECT_MOTOR_SYNC_BLUE },
    { MOTOR_MODE_ALT_500MS,   RGB_EFFECT_MOTOR_SYNC_PINK },
    { MOTOR_MODE_STANDBY,     RGB_EFFECT_WHITE_SOLID },
};
#define VIBE_CLICK_CYCLE_CNT  (sizeof(s_vibe_click_cycle) / sizeof(s_vibe_click_cycle[0]))
static uint8_t s_vibe_click_idx;

#define APP_PAIRING_IND_MS           8000U
#define APP_PAIRING_IND_TASK_PERIOD  10U

static bool s_pairing_ind_active;
static bool s_pairing_restore_vibe_key;
static rgb_effect_t s_pairing_restore_rgb;
static uint32_t s_pairing_remain_ms;

/** 本机按键上行 CMD1 后，短时忽略主机旧模式下行（10ms tick） */
static uint8_t s_local_cmd1_guard_mode;
static uint16_t s_local_cmd1_guard_ticks;

static void app_apply_vibe_profile_local(const vibe_profile_t *profile);

static bool app_ble_is_paired(void)
{
    return ble_is_mac_paired();
}

static bool app_ble_link_connected(void)
{
    struct app_env_tag *env = get_app_env();
    return env->slave_connected;
}

static uint8_t motor_mode_to_ble_cmd1(motor_mode_t mode)
{
    switch (mode) {
    case MOTOR_MODE_CONTINUOUS:
        return 0;
    case MOTOR_MODE_ALT_1S:
        return 1;
    case MOTOR_MODE_ALT_500MS:
        return 2;
    case MOTOR_MODE_STANDBY:
    default:
        return 3;
    }
}

static int8_t ble_cmd1_to_cycle_idx(uint8_t mode)
{
    if (mode <= 3) {
        return (int8_t)mode;
    }
    return -1;
}

volatile bool g_app_standby_mode = false;
volatile bool g_app_vibe_key_enabled = false;

static void app_rgb_sync_to_current_motor(void)
{
    motor_mode_t m = motor_get_mode();

    for (uint8_t i = 0; i < VIBE_CLICK_CYCLE_CNT; i++) {
        if (s_vibe_click_cycle[i].motor == m) {
            rgb_led_set_effect(s_vibe_click_cycle[i].rgb);
            return;
        }
    }
}

static void app_ble_pairing_indication_end(bool restore_rgb)
{
    if (!s_pairing_ind_active) {
        return;
    }
    s_pairing_ind_active = false;
    s_pairing_remain_ms = 0;
    if (!restore_rgb) {
        return;
    }
    g_app_vibe_key_enabled = s_pairing_restore_vibe_key;
    if (g_app_vibe_key_enabled) {
        app_rgb_sync_to_current_motor();
    } else {
        rgb_led_set_effect(s_pairing_restore_rgb);
    }
}

void app_ble_pairing_indication_start(void)
{
    if (s_lights_only_mode) {
        return;
    }
    if (!s_pairing_ind_active) {
        s_pairing_restore_rgb = rgb_led_get_effect();
        s_pairing_restore_vibe_key = g_app_vibe_key_enabled;
        g_app_vibe_key_enabled = false;
    }
    s_pairing_ind_active = true;
    s_pairing_remain_ms = APP_PAIRING_IND_MS;
    rgb_led_set_effect(RGB_EFFECT_ORANGE_BLINK);
    printf("[PAIR] indication start (orange blink)\r\n");
}

void app_ble_pairing_indication_stop(void)
{
    if (!s_pairing_ind_active) {
        return;
    }
    app_ble_pairing_indication_end(true);
    printf("[PAIR] indication stop, restore rgb\r\n");
}

bool app_ble_pairing_indication_active(void)
{
    return s_pairing_ind_active;
}

static void app_ble_pairing_indication_tick(void)
{
    if (!s_pairing_ind_active) {
        return;
    }
    if (s_pairing_remain_ms <= APP_PAIRING_IND_TASK_PERIOD) {
        printf("[PAIR] indication timeout\r\n");
        app_ble_pairing_indication_stop();
        return;
    }
    s_pairing_remain_ms -= APP_PAIRING_IND_TASK_PERIOD;
}

void app_ble_refresh_service_state(void)
{
    if (s_lights_only_mode || s_pairing_ind_active) {
        return;
    }

    if (!app_ble_is_paired()) {
        g_app_vibe_key_enabled = false;
        g_app_standby_mode = false;
        motor_set_mode(MOTOR_MODE_STANDBY);
        if (app_ble_link_connected()) {
            rgb_led_set_effect(RGB_EFFECT_GREEN_SOLID);
        } else {
            rgb_led_set_effect(RGB_EFFECT_GREEN_BLINK);
        }
        return;
    }

    /* 已配对：未收到主机 CMD1 前保持白闪、马达待机 */
    g_app_vibe_key_enabled = false;
    g_app_standby_mode = false;
    motor_set_mode(MOTOR_MODE_STANDBY);
    rgb_led_set_effect(RGB_EFFECT_WHITE_BLINK);
    (void)usr_server_link_ready();
}

void app_ble_vibe_on_waiting(void)
{
    if (s_lights_only_mode) {
        return;
    }
    app_ble_pairing_indication_end(false);
    app_ble_refresh_service_state();
}

void app_ble_vibe_on_link_ready(void)
{
    if (s_lights_only_mode) {
        return;
    }
    if (!app_ble_is_paired()) {
        app_ble_refresh_service_state();
        return;
    }
    /* Notify 已开，仍白灯闪烁，等主机下发 CMD1 后再切模式（与主机同步） */
    g_app_vibe_key_enabled = false;
    motor_set_mode(MOTOR_MODE_STANDBY);
    rgb_led_set_effect(RGB_EFFECT_WHITE_BLINK);
    printf("[VIBE] BLE notify ready, wait host CMD1\r\n");
}

static uint32_t s_standby_shutdown_remain_ms = STANDBY_SHUTDOWN_TIMEOUT_MS;

static void standby_shutdown_task(void)
{
    static bool timer_started = false;

    if (!g_app_standby_mode) {
        timer_started = false;
        s_standby_shutdown_remain_ms = STANDBY_SHUTDOWN_TIMEOUT_MS;
        return;
    }

    if (!timer_started) {
        timer_started = true;
        s_standby_shutdown_remain_ms = STANDBY_SHUTDOWN_TIMEOUT_MS;
        printf("[STANDBY] shutdown timer start 3min\r\n");
    }

    if (s_standby_shutdown_remain_ms <= STANDBY_SHUTDOWN_TASK_PERIOD_MS) {
        printf("[STANDBY] 3min timeout, shutdown\r\n");
        cpu_enter_deepsleep();
        return;
    }
    s_standby_shutdown_remain_ms -= STANDBY_SHUTDOWN_TASK_PERIOD_MS;
}

static void app_apply_vibe_profile_local(const vibe_profile_t *profile)
{
    if (profile == NULL || s_pairing_ind_active || !app_ble_is_paired()) {
        return;
    }
    motor_set_mode(profile->motor);
    rgb_led_set_effect(profile->rgb);
    g_app_standby_mode = !s_lights_only_mode && (motor_get_mode() == MOTOR_MODE_STANDBY);
}

static void app_report_mode_to_host(motor_mode_t motor)
{
    uint8_t ble_mode = motor_mode_to_ble_cmd1(motor);
    if (ble_mode_report_uplink(ble_mode) == 0) {
        printf("[VIBE] CMD1 uplink ok mode=%d\r\n", ble_mode);
    } else {
        printf("[VIBE] CMD1 uplink fail mode=%d conn_notify=%d\r\n", ble_mode,
               usr_server_link_ready() ? 1 : 0);
    }
}

void app_vibe_sync_from_ble_mode(uint8_t mode)
{
    int8_t idx = ble_cmd1_to_cycle_idx(mode);

    if (idx < 0 || s_pairing_ind_active || !app_ble_is_paired()) {
        return;
    }
    if (s_local_cmd1_guard_ticks > 0 && mode != s_local_cmd1_guard_mode) {
        printf("[VIBE] ignore stale host CMD1=%d, local expect %d\r\n", mode,
               (int)s_local_cmd1_guard_mode);
        return;
    }
    if (s_local_cmd1_guard_ticks > 0 && mode == s_local_cmd1_guard_mode) {
        s_local_cmd1_guard_ticks = 0;
    }
    s_vibe_click_idx = (uint8_t)((idx + 1) % VIBE_CLICK_CYCLE_CNT);
    motor_set_mode_force(s_vibe_click_cycle[idx].motor);
    rgb_led_set_effect(s_vibe_click_cycle[idx].rgb);
    g_app_standby_mode = !s_lights_only_mode && (motor_get_mode() == MOTOR_MODE_STANDBY);
    g_app_vibe_key_enabled = true;
    printf("[VIBE] sync from host CMD1=%d -> motor=%d rgb=%d\r\n", mode,
           (int)s_vibe_click_cycle[idx].motor, (int)s_vibe_click_cycle[idx].rgb);
}

static void key_int_process(void)
{
    Key_Int_Check_Memory();
    Key_Int_Process();
}

void callback(KeyIntEventType_t event)
{
    if (event == KEY_INT_EVENT_FIRST_CLICK) {
        if (!g_app_vibe_key_enabled) {
            return;
        }
        const vibe_profile_t *profile = &s_vibe_click_cycle[s_vibe_click_idx];
        s_vibe_click_idx = (uint8_t)((s_vibe_click_idx + 1) % VIBE_CLICK_CYCLE_CNT);
        app_apply_vibe_profile_local(profile);
        s_local_cmd1_guard_mode = motor_mode_to_ble_cmd1(profile->motor);
        s_local_cmd1_guard_ticks = 80;
        printf("[VIBE] motor=%d rgb=%d\r\n", (int)profile->motor, (int)profile->rgb);
        app_report_mode_to_host(profile->motor);
    } else if (event == KEY_INT_EVENT_LONG_PRESS) {
        printf("KEY_INT_EVENT_LONG_PRESS -> CMD2 MAC uplink direct\r\n");
        app_ble_pairing_indication_start();
        (void)ble_mac_pair_uplink_direct();
    }
}



/**
 * @brief 蓝牙发送通知接口
 * @note 该函数用于发送定时上传的数据到手机APP
 *       后期在此函数中填充具体的数据内容：
 *       - 电量状态（满电提示、低电提示）
 *       - 使用状态（富氧状态、工作时长）
 *       - 血氧数据（血氧数值、脉搏数值、测量日期等）
 * @return 0 成功，非0 失败
 */
 int ble_periodic_upload_send(void)
 {
    /* 指令1 为模式设置，由主机下发；周期任务仅处理 MAC 配对 */
    return 0;
 }
 //充电状态检查
 void charging_Status_detection()
 {
    uint16_t tick = scheduler_get_tick()/10;
     uint8_t current_che_state = xc_gpio_read_pin(CHE_PIN);   //tp445
   uint8_t current_bat_state = xc_gpio_read_pin(BAT_PIN);   //电源接入检查
 
  //-    printf("current_che_state=%d\n",current_che_state);
 
     // 1秒持续为真 → 进入深度睡眠（GPIO唤醒）
     // 使用 tick（10ms 基准）做时间消抖与持续检测，仅在稳定为真达到1秒时触发一次
     static uint8_t  bat_last_for_deep = 0;
     static bool     bat_waiting_for_deep = false;
     static bool     bat_deep_triggered_once = false;
     static uint16_t bat_true_start_tick = 0; // 记录开始 tick
 
     // 边沿检测：状态变化时更新等待/重置触发
     if (current_bat_state != bat_last_for_deep) {
         bat_last_for_deep = current_bat_state;
         if (current_bat_state) {
             // 进入高电平：开始等待持续为真
             bat_waiting_for_deep = true;
             bat_deep_triggered_once = false;
             bat_true_start_tick = tick;
         } else {
             // 变为低电平：停止等待，退出仅灯光模式，恢复正常功能
  //           bat_waiting_for_deep = false;
   //          bat_deep_triggered_once = false;
   //          s_lights_only_mode = false;
         }
     }
 
     // 持续真并未触发过 → 计算是否达到300ms
     if (bat_waiting_for_deep && !bat_deep_triggered_once) {
         uint16_t elapsed_ticks;
         if (tick >= bat_true_start_tick) {
             elapsed_ticks = tick - bat_true_start_tick;
         } else {
             elapsed_ticks = (uint16_t)(SCHEDULER_TICK_WRAP_10MS - bat_true_start_tick + tick);
         }
 
         if ((uint32_t)elapsed_ticks * 10 >= 300) {
             // 达到1秒稳定高电平：只关闭所有功能，仅保留灯光显示（不进入深度睡眠）
                     printf("s_lights_only_mode start");
                    
             s_lights_only_mode = true;
             g_app_standby_mode = false;
             // 进入仅灯光模式后立即挂起非灯光任务
             (void)scheduler_task_suspend(TASK_IDX_BATTERY_CHECK);
            (void)scheduler_task_suspend(TASK_IDX_BLE_UPLOAD);
            (void)scheduler_task_suspend(TASK_IDX_TEMPERATURE);
             bat_deep_triggered_once = true; // 防止重复触发
                                  // 主动关闭 2.4G RF 模块电源（数字前端 + 调制解调）
              xc_pwr_rfdigital_off();
              xc_pwr_modem_off();
         }
     }
 
     // 仅灯光模式下：GPIO10(CHE) 持续高电平 1s 则进入深度睡眠
     if (s_lights_only_mode) {
         static uint16_t che_high_start_tick = 0xFFFE;
         static bool     che_sleep_triggered = false;
         if (current_che_state) {
             if (che_high_start_tick > 0xFFFD)
                 che_high_start_tick = tick;
             if (!che_sleep_triggered) {
                 uint16_t elapsed = (tick >= che_high_start_tick)
                     ? (tick - che_high_start_tick)
                     : (60000 - che_high_start_tick + tick + 1);
                 if ((uint32_t)elapsed * 10 >= 1000) {
                                     printf("s_lights_only_mode end,sleeping");
 //                    s_deep_timer_active = true;
         
                     che_sleep_triggered = true;
                     cpu_enter_deepsleep();
                 }
             }
         } else {
             che_high_start_tick = 0xFFFE;
             che_sleep_triggered = false;
         }
     }
 
     // 无论是否仅灯光模式：GPIO12(swck) 由低变高时进入睡眠（BAT=0 时也会检查）
     {
         static uint8_t last_gpio12_state = 2; // 2=未初始化
         uint8_t gpio12 = xc_gpio_read_pin(GPIO_12);
 //       printf("gpio12=%d\n",gpio12);
         if (last_gpio12_state == 2)
             last_gpio12_state = gpio12;
         else {
             if (last_gpio12_state == 0 && gpio12 == 1 ) {
                 // 使用芯片 CPR 软件复位：先解除 mask，再产生 1→0 复位脉冲
                 cpr_rstctl_m0rst_mask__m0_sysresetn_mask__setf(0);  // 允许软件复位生效
                 cpr_rstctl_m0rst_sw__m0_sysresetn__setf(1);          // 先释放
                 for (volatile uint32_t d = 0; d < 1000; d++) { }
                 cpr_rstctl_m0rst_sw__m0_sysresetn__setf(0);          // 再拉低触发复位
             }
             last_gpio12_state = gpio12;
         }
     }
 
         // 更新上一次状态
         last_che_state = current_che_state;
         last_bat_state = current_bat_state;
         
         // 清除充电检查标志，避免重复检测
         charging_check_flag = false;
 }
/**
 * @brief 蓝牙定时上传数据任务
 * @note 定时上传电量、使用状态、血氧等数据（蓝牙连接状态除外）
 *       富氧相关内容需要双向处理，此处仅负责定时上传
 */
 void business_task_ble_periodic_upload(void)
 {
 }

/**
 * @brief 执行业务任务调度
 */
void app_business_task_exec(void)
{
    // 调用调度器执行任务
    scheduler_task_exec();
}

static void motor_rgb_task_process(void)
{
    app_ble_pairing_indication_tick();
    if (s_local_cmd1_guard_ticks > 0) {
        s_local_cmd1_guard_ticks--;
    }
    motor_update();
    rgb_led_update();
}

void battery_check_task()
{
    read_battery_level();
    // 电量低于5%时开启闪烁提示
    if (g_battery_level <= 5) {
//        breathing_light_set_low_battery_lock(true);
//        breathing_light_set_mode(BREATHING_MODE_BLINK);
    } else {
 //       breathing_light_set_low_battery_lock(false);
    }
}
/*------------------------------------------------------------------------------------
 * 业务任务定义
 *------------------------------------------------------------------------------------*/

// 业务任务数组
static scheduler_task_t g_business_tasks[] = {
    {0,       5000,       battery_check_task},
    {0,         10,       key_int_process},
    {0,         10,       motor_rgb_task_process},
    {0,        100,       charging_Status_detection},
    {0,       STANDBY_SHUTDOWN_TASK_PERIOD_MS, standby_shutdown_task},
};

// 业务任务数量
static const uint16_t task_size = sizeof(g_business_tasks) / sizeof(scheduler_task_t);
/*------------------------------------------------------------------------------------
 * 业务任务初始化函数
 *------------------------------------------------------------------------------------*/

/**
 * @brief 初始化业务任务系统
 * @return 0 成功，-1 失败
 */
int app_business_init(void)
{
    int ret = 0;
    /* GPIO12 与 RGB 蓝灯(PWM2) 共用：上电检测在 power_on_check_s1s2 内短暂配输入，检测后由 rgb_led_init 切回 PWM */
    power_on_check_s1s2();
    battery_adc_init();
    
    // 统一在初始化阶段读取一次NVDS状态（后续仅使用全局变量）
    ble_data_handler_init_nvds_state();

    {
        GPIO_InitCfg_t chg_cfg = {0};
        chg_cfg.Mux     = GPIO_Mux0;
        chg_cfg.FunSel  = GPIO_Dx;
        chg_cfg.Int     = NOT_INT;
        chg_cfg.Pin     = CHE_PIN;
        chg_cfg.Pull    = GPIO_PULLUP;
        chg_cfg.Dir     = GPIO_DIR_INPUT;
        xc_gpio_init(&chg_cfg);
        chg_cfg.Pin  = BAT_PIN;
        chg_cfg.Pull = GPIO_PULLDOWN;
        xc_gpio_init(&chg_cfg);
    }

    Key_Int_Init(KEY_INT_PIN);
    Key_Int_SetCallback(callback);

    motor_init();
    rgb_led_init();
    rgb_led_set_effect(RGB_EFFECT_OFF);
    s_vibe_click_idx = 0;
    app_ble_vibe_on_waiting();

 // 初始化任务调度器
 ret = scheduler_init(g_business_tasks, task_size);
	if (ret != 0) {
        printf("app_business_init faild, ret=%d\r\n", ret);
        return -1;
    }
    g_app_standby_mode = false;

    // 初始化任务调度定时器（TIMER1 1ms 周期中断）
    ret = scheduler_timer_init();
    if (ret != 0) {
        printf("scheduler_timer_init faild, ret=%d\r\n", ret);
        return -1;
    }
     bat_last_state = xc_gpio_read_pin(BAT_PIN);
    last_bat_state = bat_last_state;  // 同步更新
    printf("bat_start_state=%d",bat_last_state);

 if (ret != 0) {
     printf("app_business_init faild, ret=%d\r\n", ret);
     return -1;
 }
    printf("app_business_init successsed，has %d task\r\n", task_size);
    
    return 0;
}


