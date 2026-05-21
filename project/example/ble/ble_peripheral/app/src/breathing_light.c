#include "breathing_light.h"
#include "xc_drv_pwm.h"
#include "xc_drv_gpio.h"
#include "xc_drv_clock.h"
#include "xc_drv_timer.h"
#include "xc6xxx.h"
#include <stdint.h>
#include <stdbool.h>

/*----------------------------------------------
 * 连接状态提示灯（SWD 引脚）
 *---------------------------------------------*/
#define CONN_LED_PIN GPIO_13
static bool s_conn_led_inited = false;

/*----------------------------------------------
 * PWM 配置
 *---------------------------------------------*/
#define PWM_CHANNEL       PWM5_IDX
#define PWM_OUTPUT_PIN    GPIO_1
#define PWM_DUTYCYCLE_ACC 1000

/*----------------------------------------------
 * 内部数据结构
 *---------------------------------------------*/
typedef enum {
    BREATHING_UP,
    BREATHING_DOWN
} breathing_state_t;

typedef struct {
    uint16_t breath_time_ms;
    uint16_t current_duty;
    breathing_state_t state;
    breathing_light_mode_t mode;
    uint32_t last_update_time;
    bool blink_state;
} breathing_light_cfg_t;

static breathing_light_cfg_t breathing_cfg;
static uint8_t s_blink3_count = 0;  // 仅用于 BLINK_3 的已闪次数
static uint8_t s_blink_half_ticks = 10;  // BLINK 半周期（×50ms），默认 0.5s
static bool s_low_battery_lock = false;
static bool s_conn_state_pending_valid = false;
static bool s_conn_state_pending_connected = false;
extern volatile bool s_lights_only_mode;

 uint32_t led_set = 0;

void breathing_light_conn_led_init(void)
{
    GPIO_InitCfg_t gpio_cfg = {0};
    gpio_cfg.Pin    = CONN_LED_PIN;
    // 使用 mux0，将 SWD 管脚复用为普通 GPIO
    gpio_cfg.Mux    = GPIO_Mux1;
    gpio_cfg.Dir    = GPIO_DIR_OUTPUT;
    gpio_cfg.FunSel = GPIO_Dx;
    gpio_cfg.Pull   = GPIO_NOPULL;
    gpio_cfg.Int    = NOT_INT;
    xc_gpio_init(&gpio_cfg);
    xc_gpio_write_pin(CONN_LED_PIN, GPIO_PIN_SET); // 默认常亮
    s_conn_led_inited = true;
}

void breathing_light_conn_led_set(bool on)
{
    if (!s_conn_led_inited)
        breathing_light_conn_led_init();
    xc_gpio_write_pin(CONN_LED_PIN, on ? GPIO_PIN_SET : GPIO_PIN_RESET);
}

void breathing_light_apply_connection_state(bool connected)
{
    if (s_lights_only_mode) {
        s_conn_state_pending_valid = false;
        return;
    }

    // 开机三闪期间不覆盖灯效，先缓存最终连接状态，等待三闪结束后生效
    if (breathing_cfg.mode == BREATHING_MODE_BLINK_3) {
        s_conn_state_pending_valid = true;
        s_conn_state_pending_connected = connected;
        return;
    }

    if (connected) {
        breathing_light_set_mode(BREATHING_MODE_ON);
        breathing_light_conn_led_set(false);
    } else {
        breathing_light_set_mode(BREATHING_MODE_OFF);
        breathing_light_conn_led_set(true);
    }
}

void breathing_light_clear_connection_state_pending(void)
{
    s_conn_state_pending_valid = false;
}

/*----------------------------------------------
 * 呼吸灯初始化
 *---------------------------------------------*/
void breathing_light_init(uint16_t breath_time_ms)
{
    PWM_InitCfg_t pwm_cfg;
    // 使用边沿对齐模式，更适合简单LED驱动
    pwm_cfg.Mode            = PWM_EN_MODE_EDGE_ALIGNED;

    // 占空比分辨率：1000 表示占空比范围为 [0, 1000] 的整数档位。
    // 越大越平滑，但计算步进也需匹配（呼吸时的 step 计算基于该精度）。
    pwm_cfg.DutyCycleAcc    = 1000;
    pwm_cfg.DutyCycle       = 0;// 初始占空比：0（LED关闭）。
    // PWM 周期：设为 0 表示使用驱动默认/最快周期（由底层根据时钟与分频确定）。
    // 通常更高的 PWM 频率在 LED 应用中能减少闪烁与纹波可见性。
    pwm_cfg.Period          = 0;  // 时钟周期
    pwm_cfg.InvertDelay     = 0;   // 反向输出延迟：未使用，设为 0。
    pwm_cfg.InvertEnable    = false;// 反向输出通道：不启用。
    pwm_cfg.OutputInvertPin = GPIO_NONE;  // 反向输出引脚：未配置。
    pwm_cfg.OutputPin       = PWM_OUTPUT_PIN;   // 直接配置输出到 GPIO1
    pwm_cfg.SrcClk          = PWM_CLK_SRC_32M_DIV;// PWM 源时钟：选择 32MHz 分频源。    
    pwm_cfg.SrcEnable       = PWM_EN_SEL_SELF;// 源使能：自驱动模式（内部时钟），无需外部时钟使能。
    pwm_cfg.DivClk          = PWM_CLK_DIV0;// 分频系数：0 表示不分频，获得最高 PWM 时钟频率。
    xc_pwm_init(PWM5_IDX, &pwm_cfg);
    xc_pwm_start(PWM5_IDX);

    // 初始化运行参数
    // 单次“渐亮或渐暗”的时间(即由亮到暗或由暗到亮的时间)；完整亮灭一来回约为 2 * breath_time_ms。
    breathing_cfg.breath_time_ms = breath_time_ms;
    // 当前占空比：初始为 0（熄灭）。
    breathing_cfg.current_duty   = 0;
    // 呼吸方向：初始为渐亮。
    breathing_cfg.state          = BREATHING_UP;
    // 开机模式：闪烁三次后熄灭
    breathing_cfg.mode           = BREATHING_MODE_BLINK_3;
    breathing_cfg.blink_state    = false;
    s_blink3_count               = 0;
    // 上次更新时间戳：清零以便下一次 update 立即执行步进。
    breathing_cfg.last_update_time = 0;
    breathing_light_conn_led_init();
    printf("Breathing light initialized: pin=GPIO_1, time=%dms, mode=BLINK_3\n", breath_time_ms);
}

/*----------------------------------------------
 * 模式与周期接口
 *---------------------------------------------*/
void breathing_light_set_mode(breathing_light_mode_t mode)
{
    if (s_low_battery_lock && mode != BREATHING_MODE_BLINK) {
        return;
    }
    breathing_cfg.mode = mode;
    if (mode == BREATHING_MODE_BLINK_3) {
        breathing_cfg.blink_state = false;
        s_blink3_count = 0;
    }
}

void breathing_light_set_low_battery_lock(bool enable)
{
    s_low_battery_lock = enable;
}

void breathing_light_set_period(uint16_t breath_time_ms)
{
    breathing_cfg.breath_time_ms = breath_time_ms;
}

void breathing_light_set_blink_half_period_ticks(uint8_t half_period_ticks)
{
    if (half_period_ticks == 0) {
        half_period_ticks = 1;
    }
    s_blink_half_ticks = half_period_ticks;
}

breathing_light_mode_t breathing_light_get_mode(void)
{
    return breathing_cfg.mode;
}

/*----------------------------------------------
 * 主状态更新函数
 *---------------------------------------------*/
void breathing_light_update(void)
{
    static uint8_t count = 0;
    static uint8_t count_down = 0;  // BREATH 模式约 3 秒后自动灭
    uint32_t step = PWM_DUTYCYCLE_ACC * 50 / breathing_cfg.breath_time_ms;//每次步长 = PWM_DUTYCYCLE_ACC / 总更新次数
                                                                        // step=PWM_DUTYCYCLE_ACC / (breath_time_ms / 50)    
    if (step == 0) step = 1;

    switch (breathing_cfg.mode)
    {
        case BREATHING_MODE_OFF://熄灭
            xc_pwm_dutycycle_set(PWM_CHANNEL, PWM_EN_MODE_EDGE_ALIGNED,
                                 PWM_DUTYCYCLE_ACC, 0);
            break;
    
        case BREATHING_MODE_ON://常亮
            xc_pwm_dutycycle_set(PWM_CHANNEL, PWM_EN_MODE_EDGE_ALIGNED,
                                 PWM_DUTYCYCLE_ACC, PWM_DUTYCYCLE_ACC);
				    //printf("常亮duty=%d",PWM_DUTYCYCLE_ACC);
            break;

        case BREATHING_MODE_BREATH://呼吸（约3秒后自动灭）
            count_down++;
            if (count_down >= 60) {
                breathing_cfg.mode = BREATHING_MODE_OFF;
                count_down = 0;
                xc_pwm_dutycycle_set(PWM_CHANNEL, PWM_EN_MODE_EDGE_ALIGNED, PWM_DUTYCYCLE_ACC, 0);
                break;
            }
            if (breathing_cfg.state == BREATHING_UP) {
                breathing_cfg.current_duty += step;
                if (breathing_cfg.current_duty >= PWM_DUTYCYCLE_ACC) {
                    breathing_cfg.current_duty = PWM_DUTYCYCLE_ACC;
                    breathing_cfg.state = BREATHING_DOWN;
                }
            } else {
                if (breathing_cfg.current_duty <= step) {
                    breathing_cfg.current_duty = 0;
                    breathing_cfg.state = BREATHING_UP;
                } else {
                    breathing_cfg.current_duty -= step;
                }
            }
            xc_pwm_dutycycle_set(PWM_CHANNEL, PWM_EN_MODE_EDGE_ALIGNED,
                                PWM_DUTYCYCLE_ACC, breathing_cfg.current_duty);
            break;

        case BREATHING_MODE_BREATH_FOREVER://一直呼吸
            if (breathing_cfg.state == BREATHING_UP) {
                breathing_cfg.current_duty += step;
                if (breathing_cfg.current_duty >= PWM_DUTYCYCLE_ACC) {
                    breathing_cfg.current_duty = PWM_DUTYCYCLE_ACC;
                    breathing_cfg.state = BREATHING_DOWN;
                }
            } else {
                if (breathing_cfg.current_duty <= step) {
                    breathing_cfg.current_duty = 0;
                    breathing_cfg.state = BREATHING_UP;
                } else {
                    breathing_cfg.current_duty -= step;
                }
            }
            xc_pwm_dutycycle_set(PWM_CHANNEL, PWM_EN_MODE_EDGE_ALIGNED,
                                PWM_DUTYCYCLE_ACC, breathing_cfg.current_duty);
            break;

        case BREATHING_MODE_BLINK://闪烁（持续）
            count++;
            if (count > s_blink_half_ticks) {
                breathing_cfg.blink_state = !breathing_cfg.blink_state;
                xc_pwm_dutycycle_set(PWM_CHANNEL, PWM_EN_MODE_EDGE_ALIGNED,
                                     PWM_DUTYCYCLE_ACC,
                                     breathing_cfg.blink_state ? PWM_DUTYCYCLE_ACC : 0);
                count = 0;
            }
            break;

        case BREATHING_MODE_BLINK_3://只闪3次后熄灭（按“亮→灭”完整一次算一闪）
            count++;
            if (count > 10) {
                breathing_cfg.blink_state = !breathing_cfg.blink_state;
                // 刚变为灭时算完成一次闪烁，这样第3次亮会完整显示后再灭
                if (!breathing_cfg.blink_state) {
                    s_blink3_count++;
                    if (s_blink3_count >= 3) {
                        s_blink3_count = 0;
                        breathing_cfg.mode = BREATHING_MODE_OFF;
                    }
                }
                if (breathing_cfg.mode == BREATHING_MODE_BLINK_3)
                    xc_pwm_dutycycle_set(PWM_CHANNEL, PWM_EN_MODE_EDGE_ALIGNED,
                                         PWM_DUTYCYCLE_ACC,
                                         breathing_cfg.blink_state ? PWM_DUTYCYCLE_ACC : 0);
                else
                    xc_pwm_dutycycle_set(PWM_CHANNEL, PWM_EN_MODE_EDGE_ALIGNED, PWM_DUTYCYCLE_ACC, 0);
                count = 0;
            }
            break;

        default:
            break;
    }

    // 三闪结束后，应用期间缓存的连接状态（只应用最新一次）
    if (s_conn_state_pending_valid && breathing_cfg.mode != BREATHING_MODE_BLINK_3) {
        if (s_lights_only_mode) {
            s_conn_state_pending_valid = false;
            return;
        }
        bool connected = s_conn_state_pending_connected;
        s_conn_state_pending_valid = false;
        if (connected) {
            breathing_light_set_mode(BREATHING_MODE_ON);
            breathing_light_conn_led_set(false);
        } else {
            breathing_light_set_mode(BREATHING_MODE_OFF);
            breathing_light_conn_led_set(true);
        }
    }
}
