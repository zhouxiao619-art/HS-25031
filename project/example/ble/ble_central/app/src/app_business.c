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
#include "battery_voltage.h"
#include "xc_drv_wdt.h"        // 看门狗驱动
#include <stdio.h>             // 标准输入输出函数
#include "seg_display.h"
#include "sleep.h"
#include "key_interrupt.h"
#include "buzz.h"
#include "motor_driver.h"
#include "rgb_led.h"
#include "check_port_voltage.h"
#include "uart_driver.h"
#include "mqtt_config.h"
#include "4g_manager.h"
#include "mqtt_manager.h"
#include "mqtt_cmd_handler.h"
#include "ble_central_data_handler.h"
#include "app_task.h"
#if (NVDS_SUPPORT)
#include "nvds.h"
#endif

extern void cpu_enter_deepsleep(void);

#define STANDBY_SHUTDOWN_TIMEOUT_MS     (3U * 60U * 1000U)
#define STANDBY_SHUTDOWN_TASK_PERIOD_MS  1000U

#define LIGHTS_ONLY_BAT_STABLE_MS       300U
#define LIGHTS_ONLY_DURATION_MS         (3U * 60U * 1000U)
#define LIGHTS_ONLY_TICK_MS             100U   /* 与 TASK_IDX_CHARGING_DETECT 周期一致 */
#define LIGHTS_ONLY_LEVEL_REFRESH_MS    1000U

#define TASK_IDX_BATTERY_CHECK      0
#define TASK_IDX_KEY_INT            1
#define TASK_IDX_MOTOR_RGB          2
#define TASK_IDX_CHARGING_DETECT    3
#define TASK_IDX_STANDBY_SHUTDOWN   4

#define CHECK_PIN 4
#define CHE_PIN  10    /* GPIO10：充电状态 TP445，低=充电中，低→高=充满 */
#define BAT_PIN  6     /* GPIO6：充电线/电源接入 */

// 设备名称（用于 NVDS_TAG_DEVICE_NAME=0x02，和 app_task.c/app_load_target_name() 对齐）
#if (NVDS_SUPPORT)
#define THERM_NVDS_TAG_DEVICE_NAME 0x02
#endif

 float g_temperature = 0.0f;    // 全局温度值
 float g_last_valid_temperature=0.0f; // 有效温度记录值（32~50°C 时更新），睡眠时写入 Flash
 volatile bool last_che_state = 1; // 初始状态设为高电平
volatile bool last_bat_state = 0; // 初始状态设为低电平
volatile bool s_lights_only_mode = false;
static uint32_t s_lights_only_remain_ms;
static uint16_t s_lights_only_level_div;

volatile uint32_t che_high_time = 0; // CHE_PIN保持高电平的时间计数
volatile bool charging_stable = false; // 充电状态是否稳定
volatile bool charging_full = false; // 充满标志（BAT=1 且 CHE=1）
// 非阻塞延时：在 BAT=1 && gpio0_voltage<0.01 的场景下，延后 500ms 再采样 GPIO_4
static bool gpio4_sample_pending = false;
static uint16_t gpio4_sample_start_tick = 0;
// 4G禁用标志：当checkd>=1.0触发时，关闭4G并禁用重启（只触发一次）
static bool g4_disabled = false;
// checkd>=1.0触发后，持续检测CHE_PIN低电平：用于检测持续1秒后进入睡眠
static bool che_low_detecting = false;  // 是否正在检测CHE_PIN低电平
static uint16_t che_low_start_tick = 0;  // CHE_PIN低电平开始时间

extern bool     s_deep_timer_active;
#if (NVDS_SUPPORT)
// 启动时是否已从 NVS 读取到设备 SN
static bool g_sn_loaded_from_nvds = false;
#endif
typedef struct {
    motor_mode_t motor;
    rgb_effect_t rgb;
} vibe_profile_t;

/* 单击轮询 4 档：常震+白 -> 1s震+蓝 -> 0.5s震+粉 -> 待机白常亮 */
static const vibe_profile_t s_vibe_click_cycle[] = {
    { MOTOR_MODE_CONTINUOUS,  RGB_EFFECT_WHITE_SOLID },
    { MOTOR_MODE_ALT_1S,      RGB_EFFECT_MOTOR_SYNC_BLUE },
    { MOTOR_MODE_ALT_500MS,   RGB_EFFECT_MOTOR_SYNC_PINK },
    { MOTOR_MODE_STANDBY,     RGB_EFFECT_WHITE_SOLID },
};
#define VIBE_CLICK_CYCLE_CNT  (sizeof(s_vibe_click_cycle) / sizeof(s_vibe_click_cycle[0]))
static uint8_t s_vibe_click_idx;
static bool s_ble_link_mode_applied = false;

#define APP_PAIRING_IND_MS           8000U
#define APP_PAIRING_IND_TASK_PERIOD  10U

static bool s_pairing_ind_active;
static bool s_pairing_restore_vibe_key;
static rgb_effect_t s_pairing_restore_rgb;
static uint32_t s_pairing_remain_ms;

/** 从机上行切档后抑制主机震相同步 CMD1 的时长（10ms tick，80=800ms） */
static uint16_t s_peer_phase_sync_suppress_ticks;

static void app_apply_vibe_profile_local(const vibe_profile_t *profile);
static void app_apply_vibe_profile(const vibe_profile_t *profile);

static bool app_ble_is_paired(void)
{
    return app_peer_mac_is_saved();
}

static bool app_ble_link_connected(void)
{
    return app_env.master_connected;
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

void app_ble_suppress_peer_phase_sync(void)
{
    s_peer_phase_sync_suppress_ticks = 80;
}

/** 主机交替模式进入震相：下发 CMD1 让从机复位到停相（反相） */
static void motor_on_vibe_start_sync_peer(void)
{
    motor_mode_t motor = motor_get_mode();
    uint8_t ble_mode;

    if (s_peer_phase_sync_suppress_ticks > 0) {
        return;
    }
    if (!s_ble_link_mode_applied || !g_app_vibe_key_enabled) {
        return;
    }
    if (motor != MOTOR_MODE_ALT_1S && motor != MOTOR_MODE_ALT_500MS) {
        return;
    }
    if (app_env.master_conidx == INVALID_DATA) {
        return;
    }
    ble_mode = motor_mode_to_ble_cmd1(motor);
    (void)ble_central_send_mode_set(app_env.master_conidx, ble_mode);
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

static void app_charging_lights_apply_by_level(void)
{
    uint8_t lvl = g_battery_level;

    if (lvl < 10) {
        rgb_led_set_solid_color(RGB_COLOR_RED);
        rgb_led_set_effect(RGB_EFFECT_SOLID_COLOR);
    } else if (lvl < 60) {
        rgb_led_set_solid_color(RGB_COLOR_YELLOW);
        rgb_led_set_effect(RGB_EFFECT_SOLID_COLOR);
    } else {
        rgb_led_set_effect(RGB_EFFECT_WHITE_SOLID);
    }
}

static void app_lights_only_tasks_suspend(void)
{
    (void)scheduler_task_suspend(TASK_IDX_BATTERY_CHECK);
    (void)scheduler_task_suspend(TASK_IDX_KEY_INT);
    (void)scheduler_task_suspend(TASK_IDX_MOTOR_RGB);
    (void)scheduler_task_suspend(TASK_IDX_STANDBY_SHUTDOWN);
}

static void app_lights_only_tasks_resume(void)
{
    (void)scheduler_task_resume(TASK_IDX_BATTERY_CHECK);
    (void)scheduler_task_resume(TASK_IDX_KEY_INT);
    (void)scheduler_task_resume(TASK_IDX_MOTOR_RGB);
    (void)scheduler_task_resume(TASK_IDX_STANDBY_SHUTDOWN);
}

static void app_lights_only_exit(bool refresh_ble_state)
{
    if (!s_lights_only_mode) {
        return;
    }
    s_lights_only_mode = false;
    s_lights_only_remain_ms = 0;
    s_lights_only_level_div = 0;
    rgb_led_set_effect(RGB_EFFECT_OFF);
    app_lights_only_tasks_resume();
    if (refresh_ble_state) {
        app_ble_refresh_service_state();
    }
}

static void app_lights_only_enter(void)
{
    s_lights_only_mode = true;
    g_app_vibe_key_enabled = false;
    g_app_standby_mode = false;
    s_ble_link_mode_applied = false;
    motor_set_mode(MOTOR_MODE_STANDBY);
    s_lights_only_remain_ms = LIGHTS_ONLY_DURATION_MS;
    s_lights_only_level_div = 0;
    (void)read_battery_level();
    app_charging_lights_apply_by_level();
    app_lights_only_tasks_suspend();
    printf("[LIGHTS] charging dock -> lights only, bat=%d%%\r\n",
           (int)g_battery_level);
    // 主动关闭 2.4G RF 模块电源（数字前端 + 调制解调）
    xc_pwr_rfdigital_off();
    xc_pwr_modem_off();
}

static void app_lights_only_process(void)
{
    if (!s_lights_only_mode) {
        return;
    }

    if (s_lights_only_remain_ms <= LIGHTS_ONLY_TICK_MS) {
        printf("[LIGHTS] 3min timeout, lights off -> cpu_enter_deepsleep\r\n");
        app_lights_only_exit(false);
        cpu_enter_deepsleep();
        return;
    }
    s_lights_only_remain_ms -= LIGHTS_ONLY_TICK_MS;

    if (s_lights_only_level_div < (LIGHTS_ONLY_LEVEL_REFRESH_MS / LIGHTS_ONLY_TICK_MS)) {
        s_lights_only_level_div++;
        return;
    }
    s_lights_only_level_div = 0;
    (void)read_battery_level();
    app_charging_lights_apply_by_level();
}

void app_ble_refresh_service_state(void)
{
    if (s_lights_only_mode || s_pairing_ind_active) {
        return;
    }

    if (!app_ble_is_paired()) {
        g_app_vibe_key_enabled = false;
        g_app_standby_mode = false;
        s_ble_link_mode_applied = false;
        motor_set_mode(MOTOR_MODE_STANDBY);
        if (app_ble_link_connected()) {
            rgb_led_set_effect(RGB_EFFECT_GREEN_SOLID);
        } else {
            rgb_led_set_effect(RGB_EFFECT_GREEN_BLINK);
        }
        return;
    }

    if (!s_ble_link_mode_applied) {
        g_app_vibe_key_enabled = false;
        g_app_standby_mode = false;
        motor_set_mode(MOTOR_MODE_STANDBY);
        rgb_led_set_effect(RGB_EFFECT_WHITE_BLINK);
    }
}

void app_ble_vibe_on_waiting(void)
{
    app_ble_pairing_indication_end(false);
    app_ble_refresh_service_state();
}

void app_ble_vibe_on_link_ready(void)
{
    if (s_ble_link_mode_applied) {
        return;
    }
    if (!app_ble_is_paired()) {
        app_ble_refresh_service_state();
        return;
    }
    s_ble_link_mode_applied = true;
    g_app_vibe_key_enabled = true;
    s_vibe_click_idx = 1;
    app_apply_vibe_profile(&s_vibe_click_cycle[0]);
    printf("[VIBE] BLE link ready -> mode0 (continuous+white)\r\n");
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
    if (profile == NULL || s_lights_only_mode || s_pairing_ind_active ||
        !app_ble_is_paired()) {
        return;
    }
    motor_set_mode(profile->motor);
    rgb_led_set_effect(profile->rgb);
    g_app_standby_mode = (motor_get_mode() == MOTOR_MODE_STANDBY);
}

static void app_apply_vibe_profile(const vibe_profile_t *profile)
{
    if (profile == NULL) {
        return;
    }
    app_apply_vibe_profile_local(profile);

    if (app_env.master_conidx == INVALID_DATA) {
        printf("[VIBE] motor=%d rgb=%d, BLE not connected\r\n",
               (int)profile->motor, (int)profile->rgb);
        return;
    }
    uint8_t ble_mode = motor_mode_to_ble_cmd1(profile->motor);
    if (ble_central_send_mode_set(app_env.master_conidx, ble_mode) == 0) {
        printf("[VIBE] motor=%d rgb=%d -> CMD1 %d\r\n", (int)profile->motor,
               (int)profile->rgb, ble_mode);
    } else {
        printf("[VIBE] motor=%d rgb=%d, CMD1 failed\r\n", (int)profile->motor,
               (int)profile->rgb);
    }
}

void app_vibe_sync_from_ble_mode(uint8_t mode)
{
    int8_t idx = ble_cmd1_to_cycle_idx(mode);

    if (idx < 0 || s_lights_only_mode || s_pairing_ind_active || !app_ble_is_paired()) {
        return;
    }
    s_vibe_click_idx = (uint8_t)((idx + 1) % VIBE_CLICK_CYCLE_CNT);
    printf("[VIBE] click_idx sync from peer CMD1=%d -> next=%d\r\n", mode,
           (int)s_vibe_click_idx);
}

void callback(KeyIntEventType_t event) {
    if (event == KEY_INT_EVENT_FIRST_CLICK) {
        if (s_lights_only_mode || !g_app_vibe_key_enabled) {
            return;
        }
        const vibe_profile_t *profile = &s_vibe_click_cycle[s_vibe_click_idx];
        s_vibe_click_idx = (uint8_t)((s_vibe_click_idx + 1) % VIBE_CLICK_CYCLE_CNT);
        app_apply_vibe_profile(profile);
    } else if (event == KEY_INT_EVENT_LONG_PRESS) {
        printf("KEY_INT_EVENT_LONG_PRESS -> clear pairing + CMD2 MAC req\r\n");
        (void)ble_central_request_mac_pair(app_env.master_conidx);
    }
}
/**
 * @brief BLE 连接/断开状态变更
 * @note BLE 连接后暂停周期上报；断开后恢复周期上报
 */
void app_ble_connection_update(bool connected)
{
    if (!connected) {
        s_ble_link_mode_applied = false;
        app_ble_vibe_on_waiting();
    } else {
        app_ble_refresh_service_state();
    }
}
 void key_int_process()
 {
    Key_Int_Check_Memory();
    Key_Int_Process();
 }

static void motor_rgb_task_process(void)
{
    app_ble_pairing_indication_tick();
    if (s_peer_phase_sync_suppress_ticks > 0) {
        s_peer_phase_sync_suppress_ticks--;
    }
    motor_update();
    rgb_led_update();
}
 static uint8_t current_bat_state=0;
 //充电状态检查
 void charging_Status_detection()
 {
    uint8_t current_che_state = xc_gpio_read_pin(CHE_PIN);   //tp445
     current_bat_state = xc_gpio_read_pin(BAT_PIN);   //电源接入检查
    uint16_t tick_now = scheduler_get_tick() / 10;
    //printf("current_che_state=%d, current_bat_state=%d\n", current_che_state, current_bat_state);
    g_is_charging = (current_bat_state == 1 && current_che_state == 0);

    /* BAT 稳定高电平 300ms：进入仅灯光模式（与从机入仓逻辑一致） */
    {
        static uint8_t bat_last_for_lights = 0xFF;
        static bool bat_waiting_lights = false;
        static bool bat_lights_entered = false;
        static uint16_t bat_true_start_tick = 0;

        if (bat_last_for_lights == 0xFF) {
            bat_last_for_lights = current_bat_state;
        }
        if (current_bat_state != bat_last_for_lights) {
            bat_last_for_lights = current_bat_state;
            if (current_bat_state) {
                bat_waiting_lights = true;
                bat_lights_entered = false;
                bat_true_start_tick = tick_now;
            } else {
                bat_waiting_lights = false;
                bat_lights_entered = false;
                if (s_lights_only_mode) {
                    printf("[LIGHTS] bat out, exit lights only\r\n");
                    app_lights_only_exit(true);
                }
            }
        }
        if (bat_waiting_lights && !bat_lights_entered && current_bat_state) {
            uint16_t elapsed = (tick_now >= bat_true_start_tick)
                ? (tick_now - bat_true_start_tick)
                : (uint16_t)(60000U - bat_true_start_tick + tick_now);
            if ((uint32_t)elapsed * 10U >= LIGHTS_ONLY_BAT_STABLE_MS) {
                bat_lights_entered = true;
                app_lights_only_enter();
            }
        }
    }

//    uint8_t current_check_state = xc_gpio_read_pin(CHECK_PIN);  //错放检测引脚
//	  printf("current_check_state=%d\n",current_check_state);
	   //检查体温计、充电仓接触点状态
//	   check_input_stable(current_check_state);
 //   LOGI("current_che_state=%d,current_bat_state=%d\n", current_che_state,current_bat_state);
    
    // 1. 电源接入检测
    if (current_bat_state == 1 && last_bat_state == 0) {
        // 电源刚接入，开始检测充电状态
       LOGI("bat_in\n");
        che_high_time = 0; // 清除高电平计时器
        charging_stable = false;

    }
    
    // 2. 只有在电源接入状态下才检测充电状态（CHE_PIN 上拉：低=充电中，低→高=充满）
    if (current_bat_state == 1) {
			/*
        // 充电仓有电时，强制关闭蓝灯（无论之前是否在低电闪烁）
        if (blue_led.state != LED_OFF) {
            blue_led.state = LED_OFF;
            blue_led.continuous_blink = false;
            blue_led.cycle_count = 0;
            blue_led.blink_count = 0;
        }
        // 由低变为高：充满，关闭充电灯
        if (current_che_state == 1 && last_che_state == 0) {
            white_led.state = LED_OFF;
            white_led.touch_triggered = false;
            white_led.charging_triggered = true;
            charging_stable = true;
            charging_full = true;
        }
        // 持续低：充电中，充电灯闪烁
        else if (current_che_state == 0) {
            white_led.state = LED_BLINK;
            white_led.touch_triggered = false;
            white_led.charging_triggered = true;
            charging_stable = false;
            charging_full = false;
        }
        // 持续高：已充满，保持关灯
        else {
            white_led.state = LED_ON;
            charging_stable = true;
            charging_full = true;
        }
        */
   }
    
    // 3. 电源断开检测
    if (current_bat_state == 0 && last_bat_state == 1) {
        LOGI("bat out\n");
       
            // ???? CPR ????:??? mask,??? 1?0 ????
            cpr_rstctl_m0rst_mask__m0_sysresetn_mask__setf(0);  // ????????
            cpr_rstctl_m0rst_sw__m0_sysresetn__setf(1);          // ???
            for (volatile uint32_t d = 0; d < 1000; d++) { }
            cpr_rstctl_m0rst_sw__m0_sysresetn__setf(0);          // ???????
            // ?????,????????????,??????? HardFault
            while (1) { __NOP(); }
            printf("soft reset----------------------------------------------------------\n");  
    }
    
    if (s_lights_only_mode) {
        app_lights_only_process();
        rgb_led_update();
    }

    // 更新上一次状态
    last_che_state = current_che_state;
    last_bat_state = current_bat_state;
 }


/**
 * @brief 执行业务任务调度
 */
void app_business_task_exec(void)
{
    // 调用调度器执行任务
    scheduler_task_exec();
}

void battery_check_task()
{
  //  printf("test_task++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++\n");
    read_battery_level();
          
    // 状态机：根据电量等级触发不同的闪烁模式
    // 电量<=5%：持续闪烁
    // 电量>5%且<=30%：只触发一次3个循环闪烁后停止
    static uint8_t last_battery_level = 100;  // 记录上次电量，初始化为100（正常）
    static bool low_battery_blink_triggered = false;  // 30%低电闪烁已触发标志
    
    // 检测充电状态：如果正在充电，关闭蓝灯
    if (last_bat_state == 1) {  // BAT_PIN=1表示电源接入（充电状态）
    /*    if (blue_led.state == LED_BLINK) {
            blue_led.state = LED_OFF;
            blue_led.continuous_blink = false;
            blue_led.cycle_count = 0;
            blue_led.blink_count = 0;
            low_battery_blink_triggered = false;  // 重置触发标志，允许充电后重新触发
        }*/
    } else {
        /* 未入仓：电量 0% 且电压确已触底 → 关机深睡（入仓/仅灯光由 charging 任务处理） */
        if (!s_lights_only_mode && g_battery_level ) {
            printf("[BATT] 0%%, enter deepsleep\r\n");
            rgb_led_set_effect(RGB_EFFECT_OFF);
            motor_set_mode(MOTOR_MODE_STANDBY);
            cpu_enter_deepsleep();
            return;
        }

        // 未充电状态下的电量检测
        // 检测电量状态变化
        bool is_critical_low = (g_battery_level <= 5);      // 严重低电（<=5%）
        bool is_low_battery = (g_battery_level <= 30);      // 低电（<=30%）
        bool was_critical_low = (last_battery_level <= 5);  // 上次是否严重低电
        bool was_low_battery = (last_battery_level <= 30);  // 上次是否低电
        (void)is_critical_low;
        (void)is_low_battery;
        (void)was_critical_low;
        (void)was_low_battery;
        (void)low_battery_blink_triggered;
        /*
        if (is_critical_low) {
            // 严重低电（<=5%）：持续闪烁
            if (!was_critical_low) {
                // 从正常或低电变为严重低电：触发持续闪烁
                blue_led.state = LED_BLINK;
                blue_led.continuous_blink = true;  // 设置持续闪烁标志
                // 重置闪烁相关状态变量，确保从新开始闪烁
                blue_led.cycle_count = 0;
                blue_led.blink_count = 0;
                blue_led.last_blink_time = 0;
                blue_led.cycle_start_time = 0;
                low_battery_blink_triggered = false;  // 重置30%触发标志
            }
        } else if (is_low_battery) {
           if (was_critical_low && !is_critical_low) {
                // 从严重低电恢复到低电：不触发闪烁，保持熄灭状态
                blue_led.state = LED_OFF;
                blue_led.continuous_blink = false;
                blue_led.cycle_count = 0;
                blue_led.blink_count = 0;
                low_battery_blink_triggered = false;  // 重置触发标志
            }
        } else {
            // 正常电量（>30%）：停止闪烁，重置触发标志
            if (was_low_battery) {
                blue_led.state = LED_OFF;
                blue_led.continuous_blink = false;
                blue_led.cycle_count = 0;
                blue_led.blink_count = 0;
                low_battery_blink_triggered = false;  // 重置触发标志，允许下次低电时重新触发
            }
        }*/
        last_battery_level = g_battery_level;
    }
}
/*------------------------------------------------------------------------------------
 * 业务任务定义
 *------------------------------------------------------------------------------------*/

// g_business_tasks[] 数组下标：最后一个任务是 status_upload_task
#define STATUS_UPLOAD_TASK_INDEX   8


// 业务任务数组
static scheduler_task_t g_business_tasks[] = {
// 计数器   周期        任务函数
  //  {0,        10,       task},    // 每5秒执行一次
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
   //ADC初始化----电池电量读取
   battery_adc_init();
    // 上电后立即读取一次正确电量，避免从100缓慢下降
   delay_ms(50);  // 等待ADC稳定
  
    // 初始化充电状态检测引脚（CHE_PIN和BAT_PIN）
 {
     GPIO_InitCfg_t gpio_cfg = {0};
     // 配置 CHE (GPIO10) 为上拉输入：低=充电中，低→高=充满
     gpio_cfg.Pin = CHE_PIN;
     gpio_cfg.Mux = GPIO_Mux0;
     gpio_cfg.FunSel = GPIO_Dx;
     gpio_cfg.Pull = GPIO_PULLUP;
     gpio_cfg.Dir = GPIO_DIR_INPUT;
     gpio_cfg.Int = NOT_INT;
     xc_gpio_init(&gpio_cfg);
     
     // 配置 BAT (GPIO6) 为输入，下拉
     GPIO_InitCfg_t bat_cfg = {0};
     bat_cfg.Pin    = BAT_PIN;
     bat_cfg.Mux    = GPIO_Mux0;
     bat_cfg.FunSel = GPIO_Dx;
     bat_cfg.Dir    = GPIO_DIR_INPUT;
     bat_cfg.Int    = NOT_INT;
     bat_cfg.Pull   = GPIO_NOPULL;   /* 优先：只靠板载上/下拉 */
     xc_gpio_init(&bat_cfg);

    
 }                 
 //中断按键
	 Key_Int_Init(KEY_INT_PIN);
	 Key_Int_SetCallback(callback);
     motor_init();
     motor_set_vibe_on_cb(motor_on_vibe_start_sync_peer);
     rgb_led_init();
     s_vibe_click_idx = 0;
     app_ble_vibe_on_waiting();
      // 初始化任务调度器
 ret = scheduler_init(g_business_tasks, task_size);
	if (ret != 0) {
        printf("app_business_init faild, ret=%d\r\n", ret);
        return -1;
    }
    g_app_standby_mode = false;
    read_battery_level();  // 首次读取，直接获取正确电量
    // 初始化任务调度定时器（TIMER1 1ms 周期中断）
    ret = scheduler_timer_init();
    if (ret != 0) {
        printf("scheduler_timer_init faild, ret=%d\r\n", ret);
        return -1;
    }
     
 if (ret != 0) {
     printf("app_business_init faild, ret=%d\r\n", ret);
     return -1;
 }
    printf("app_business_init successsed，has %d task\r\n", task_size);
    
    return 0;
}


