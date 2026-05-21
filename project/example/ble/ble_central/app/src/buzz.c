#include "buzz.h" 
#include "xc_drv_pwm.h" 
#include "xc_drv_gpio.h" 
#include "xc_drv_clock.h" 
#include "xc_drv_timer.h" 
#include "xc6xxx.h" 
#include "scheduler.h"
#include <stdint.h> 
#include <stdbool.h> 




/*----------------------------------------------
 * 蜂鸣器控制结构体实例（内部使用）
 *---------------------------------------------*/

/*----------------------------------------------
 * 全局变量

 *---------------------------------------------*/
 BuzzerCtrl_t buzzer = {
    .state = BUZZER_STATE_IDLE,
    .start_time = 0,
    .is_enabled = false
};

// tick（单位：10ms）由 scheduler.c 维护
/*----------------------------------------------
 * 蜂鸣器初始化
 *---------------------------------------------*/
void buzzer_init(void) {
    PWM_InitCfg_t pwm_cfg={0};
    
    // 配置PWM参数
    pwm_cfg.Mode = PWM_EN_MODE_EDGE_ALIGNED;
    
    // 重新计算参数以达到约600Hz的频率
    // 根据公式: PWM(HZ) = PWMCLK(16000000)/(DutyCycleAcc*(period+1))/2
    // 计算参数组合以达到600Hz
    pwm_cfg.DutyCycleAcc = 13333;  // 精度值
    pwm_cfg.DutyCycle = 10000;      // 75%占空比
    
    pwm_cfg.Period =0;            // 使PWM频率达到约600Hz
    
    pwm_cfg.InvertDelay = 0;
    pwm_cfg.InvertEnable = false;
    pwm_cfg.OutputPin = BUZZER_OUTPUT_PIN;
    pwm_cfg.SrcClk = PWM_CLK_SRC_32M_DIV;
    pwm_cfg.SrcEnable = PWM_EN_SEL_SELF;
    pwm_cfg.DivClk = PWM_CLK_DIV0;  // 不分频
    
    // 初始化PWM
    xc_pwm_init(BUZZER_PWM_IDX, &pwm_cfg);
    
    // 初始状态为关闭
    xc_pwm_stop(BUZZER_PWM_IDX);
    
    // 初始化蜂鸣器控制结构体
    buzzer.state = BUZZER_STATE_IDLE;
    buzzer.start_time = 0;
    buzzer.is_enabled = true;
}

/*----------------------------------------------
 * 开启蜂鸣器
 *---------------------------------------------*/
static void buzzer_on(void) {
    xc_pwm_start(BUZZER_PWM_IDX);
}

/*----------------------------------------------
 * 关闭蜂鸣器
 *---------------------------------------------*/
static void buzzer_off(void) {
    xc_pwm_stop(BUZZER_PWM_IDX);
}

/*----------------------------------------------
 * 蜂鸣器循环模式更新（嘀嘀嘀，暂停一会，然后循环）
 *---------------------------------------------*/
void buzzer_update(void) {
  
    if (!buzzer.is_enabled) {
        return;
    }
    uint32_t current_time = tick;

    switch (buzzer.state) {
        case BUZZER_STATE_IDLE:
            // 开始第一个蜂鸣     		
            buzzer_on();
            buzzer.start_time = current_time;
            buzzer.state = BUZZER_STATE_BEEP_1;
            break;
            
        case BUZZER_STATE_BEEP_1:
            // 蜂鸣100ms后暂停
            if ((current_time - buzzer.start_time) >= 10) {
                buzzer_off();
                buzzer.start_time = current_time;
                buzzer.state = BUZZER_STATE_PAUSE_1;
            }
            break;
            
        case BUZZER_STATE_PAUSE_1:
            // 暂停100ms后第二次蜂鸣
				  				
            if ((current_time - buzzer.start_time) >= 10) {				
                buzzer_on();
                buzzer.start_time = current_time;
                buzzer.state = BUZZER_STATE_BEEP_2;
            }
            break;
            
        case BUZZER_STATE_BEEP_2:
            // 蜂鸣100ms后暂停
            if ((current_time - buzzer.start_time) >= 10) {
                buzzer_off();
                buzzer.start_time = current_time;
                buzzer.state = BUZZER_STATE_PAUSE_2;
            }
            break;
            
        case BUZZER_STATE_PAUSE_2:
						
            // 暂停100ms后第三次蜂鸣
            if ((current_time - buzzer.start_time) >= 10) {
                buzzer_on();
                buzzer.start_time = current_time;
                buzzer.state = BUZZER_STATE_BEEP_3;
            }
            break;
            
        case BUZZER_STATE_BEEP_3:
            // 蜂鸣100ms后长暂停
            if ((current_time - buzzer.start_time) >= 10) {
                buzzer_off();
                buzzer.start_time = current_time;
                buzzer.state = BUZZER_STATE_LONG_PAUSE;
            }
            break;
            
        case BUZZER_STATE_LONG_PAUSE:
            // 长暂停2000ms后回到空闲状态，开始新的循环
            if ((current_time - buzzer.start_time) >= 200) {
                buzzer.state = BUZZER_STATE_IDLE;
            }
            break;
            
        default:
            buzzer.state = BUZZER_STATE_IDLE;
            break;
    }
}

/*----------------------------------------------
 * 控制蜂鸣器使能状态
 *---------------------------------------------*/
void buzzer_enable(bool enable) {
    buzzer.is_enabled = enable;
    if (!enable) {
        buzzer_off();
        buzzer.state = BUZZER_STATE_IDLE;
    }
}
