#include "seg_display.h"
#include <string.h>
#include <math.h>
#include "scheduler.h"         // 任务调度系统
#include "arch.h"              // GLOBAL_INT_DISABLE / GLOBAL_INT_RESTORE（重建槽位表与 ISR 互斥）
// -----------------------------
// 蓝灯闪烁配置
// -----------------------------
#define BLUE_LED_BLINK_CYCLE_COUNT 3  // 蓝灯闪烁循环次数（每个循环包含3次完整闪烁，间隔3秒）

// -----------------------------
// internal helpers / declarations
// -----------------------------

// LED闪烁状态存储（由LED控制函数更新）
static bool white_led_blink_state = false;
static bool blue_led_blink_state = false;
static bool orange_led_blink_state = false;

// 前向声明
static bool should_light_white_led(void);
static bool should_light_blue_led(void);
static bool should_light_orange_led(void);
static void seg_schedule_rebuild(void);

// 批量更新深度：大于 0 时禁止在中间过程重复重建，统一在 batch_end 时重建一次
static volatile uint8_t seg_batch_depth = 0;

void seg_display_batch_begin(void)
{
    seg_batch_depth++;
}

void seg_display_batch_end(void)
{
    if (seg_batch_depth > 0) {
        seg_batch_depth--;
    }
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}

// LED控制变量定义
BlueLedCtrl_t blue_led = {0};
WhiteLedCtrl_t white_led = {0};
OrangeLedCtrl_t orange_led = {0};
DisplayCtrl_t display_ctrl = {0, 0, false};


// 顺序映射：我们把 6 个 GPIO 按数组索引 0..5 存放
static const uint8_t seg_pins[SEG_PIN_COUNT] = {
    SEG_PIN_1, SEG_PIN_2, SEG_PIN_3, SEG_PIN_4, SEG_PIN_5, SEG_PIN_6
};

// D1..D26 映射到 (row_index, col_index)
// row_index, col_index 范围：0..5，表示 seg_pins 的索引
// 如果 Dn 在表中不存在，则填 {0xFF,0xFF}
typedef struct { uint8_t row; uint8_t col; } DMap_t;
static const DMap_t D_map[27] = {
    /* index 0 unused */ {0xFF,0xFF},
    /* D1  */ {1,2},//{2,3}
    /* D2  */ {1,3},//{2,4}
    /* D3  */ {4,1},//{5,2}
    /* D4  */ {1,5},//{2,6}
    /* D5  */ {1,4},//{2,5}
    /* D6  */ {2,1},//{3,2}
    /* D7  */ {3,1},//{4,2}
    /* D8  */ {4,3},//{5,4}
    /* D9  */ {2,4},//{3,5}
    /* D10 */ {3,4},//{4,5}
    /* D11 */ {2,3}, //{3,4}
    /* D12 */ {5,2},//{6,3}
    /* D13 */ {3,2},//{4,3}
    /* D14 */ {4,2},//{5,3}
    /* D15 */ {0,5},//{1,6}
    /* D16 */ {2,5},//{3,6}
    /* D17 */ {4,5},//{5,6}
    /* D18 */ {5,3},//{6,4}
    /* D19 */ {3,5},//{4,6}
    /* D20 */ {5,4},//{6,5}
    /* D21 */ {0,4},//{1,5}
    /* D22 */ {1,0},//{2,1}
    /* D23 */ {2,0},//{3,1}
    /* D24 */ {3,0},//{4,1}
    /* D25 */ {4,0},//{5,1}
    /* D26 */ {5,0},//{6,1}
};

// 七段字形（bit0->a, bit1->b, bit2->c, bit3->d, bit4->e, bit5->f, bit6->g）
// 编码约定：
//   0..9：数字
//   10：'-'
//   11：'F'
static const uint8_t digit_segments[12] = {
    0b0111111, // 0 - a,b,c,d,e,f 亮
    0b0000110, // 1 - b,c 亮
    0b1011011, // 2 - a,b,d,e,g 亮
    0b1001111, // 3 - a,b,c,d,g 亮
    0b1100110, // 4 - b,c,f,g 亮
    0b1101101, // 5 - a,c,d,f,g 亮
    0b1111101, // 6 - a,c,d,e,f,g 亮
    0b0000111, // 7 - a,b,c 亮
    0b1111111, // 8 - 全部亮
    0b1101111, // 9 - a,b,c,d,f,g 亮
    0b1000000, // 10 (表示'-') - 只有g段亮
    0b1110001  // 11 (表示'F') - a,e,f,g 亮
};

// 当前显示内容（按照位）：每位存储 0..9 的数字
static uint8_t disp_digits[SEG_DIGIT_COUNT] = {0,0,0};
// 小数点位置，-1 表示无，或者 0..2 表示在哪一位后显示小数点（例如 1 表示在第2位后显示）
static int8_t disp_dot_pos = 2;

// 扫描节拍：固定步数，避免 seg_count 因数字变化导致占空比跳变
// 每个数字位扫描：7 段(a~g) + 小数点两交点(D22/D23) => 9 步
#define DIGIT_SCAN_STEPS 9

// 逻辑槽位编码（与原先固定 30 步一致）：digit_idx*9+step ∈ [0,26]，LED phase ∈ [27,29]
#define SEG_SLOT_LED_BASE 27u
// 仅调度会点亮的步：最多 3*7 段 + 2 个小数点交点 + 3 个指示灯
#define SEG_MAX_LIT_SLOTS 32u
static volatile uint8_t active_slots[SEG_MAX_LIT_SLOTS];
static volatile uint8_t active_slot_count = 0;

// 在 active_slots[] 中的索引（ISR 与重建逻辑共享）
static volatile uint8_t scan_slot_idx = 0;

// 只清除上一次点亮的两个交点引脚，避免每步都切全量方向导致占用时间抖动
static uint8_t last_row_pin = 0xFF;
static uint8_t last_col_pin = 0xFF;
static bool last_slot_on = false;

// 扫描“驻留”(dwell)：同一个槽位保持若干次中断
// 每个中断刷一次：保持较高的整体刷新率，减轻“整体闪烁”
#define SEG_SCAN_DWELL_TICKS 1
static uint8_t scan_dwell_cnt = 0;

// -----------------------------
// small busy-wait microsecond delay
// 这是一个粗略的延时循环；在不同编译器/频率上可能不同，
// 如果你有准确的 microsecond 延时函数，请替换掉下面实现。
// -----------------------------
static void seg_delay_us(volatile uint32_t us)
{
   delay_us(us);
}

// -----------------------------
// set pin to input (high-Z)
static void pin_set_input(uint8_t pin)
{
    xc_gpio_direction_config(pin, GPIO_DIR_INPUT);
}

// set pin to output and set level
static void pin_set_output(uint8_t pin, GPIO_PinState level)
{
    xc_gpio_direction_config(pin, GPIO_DIR_OUTPUT);
    xc_gpio_write_pin(pin, level);
}

// set all 6 pins to input (high-Z)
static void all_pins_input(void)
{
    for (int i = 0; i < SEG_PIN_COUNT; i++) {
        pin_set_input(seg_pins[i]);
    }
}

// -----------------------------
// API实现
// -----------------------------

void seg_display_init(void)
{
    // 初始化这 6 个 pin 为输出并置低（安全起始态），随后驱动时会切换为输入/输出
    GPIO_InitCfg_t cfg;
    memset(&cfg, 0, sizeof(cfg));
    cfg.Mux = GPIO_Mux0;
    cfg.FunSel = GPIO_Dx;
    cfg.Pull = GPIO_NOPULL;
    cfg.Int = NOT_INT;
    cfg.Dir = GPIO_DIR_OUTPUT;

    for (int i = 0; i < SEG_PIN_COUNT; i++) {
        cfg.Pin = seg_pins[i];
        xc_gpio_init(&cfg);
        // 先写一个确定的电平（不重要，后面会切换）
        xc_gpio_write_pin(seg_pins[i], GPIO_PIN_RESET);
    }

    // 初始化显示内容为"- - -"
    disp_digits[0] = disp_digits[1] = disp_digits[2] = 10;  // 10表示'-'
    disp_dot_pos = -1;  // 不显示小数点
    scan_slot_idx = 0;
    // 初始化显示控制
    display_ctrl.active = false;
    display_ctrl.start_time = 0;
    display_ctrl.touch_triggered = false;
    // 把所有引脚设为输入，初始高阻（防止上电闪烁）
    all_pins_input();
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}

// 清屏
void seg_display_clear(void)
{
    disp_digits[0] = disp_digits[1] = disp_digits[2] = 0;
    disp_dot_pos = -1;
    // 将所有输出设为高阻
    all_pins_input();
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}

// 显示"- - -"
void seg_display_show_dash(void)
{
    disp_digits[0] = disp_digits[1] = disp_digits[2] = 10;  // 10表示'-'
    disp_dot_pos = -1;  // 不显示小数点
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}

// 显示"FFF"
void seg_display_show_fff(void)
{
    disp_digits[0] = disp_digits[1] = disp_digits[2] = 11; // 11表示'F'
    disp_dot_pos = -1;  // 不显示小数点
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}

// 设置要显示的浮点值，格式：最多 3 位（1位小数）
// 例如 value=36.3 -> 显示 [3][6][3], dot after index 1
void seg_display_set_value(float value)
{
    // clamp
    if (value > 999.9f) value = 999.9f;
    if (value < -99.9f) value = -99.9f;

    // 处理负数（简单处理：如果负则显示绝对值并可在需要时扩展为显示 '-'）
    int iv = (int) value;
    int frac = (int)(fabsf(value - iv) * 10 + 0.5f);

    // 如果 absolute integer > 99 显示三位整数 (e.g., 123)
    if (abs(iv) >= 100) {
        int v = iv;
        disp_digits[0] = (v / 100) % 10;
        disp_digits[1] = (v / 10) % 10;
        disp_digits[2] = v % 10;
        disp_dot_pos = -1;
    } else {
        // 普通情况 xx.x -> [tens][ones][frac]
        int tens = (iv / 10) % 10;
        if (iv < 10 && iv >= 0) tens = 0; // leading zero allowed
        int ones = iv % 10;
        if (iv < 0 && ones != 0) ones = (ones + 10) % 10; // negative adjust

        disp_digits[0] = abs(tens);
        disp_digits[1] = abs(ones);
        disp_digits[2] = abs(frac % 10);
        // 小数点在第二位后（即显示为 "xx.x"）
        disp_dot_pos = 2;
    }
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}

// 内部：点亮给定 digit（0..2）对应的所有需要的段（通过位内逐段扫描）
// 为了安全，逐段单独点亮，避免交叉点导通造成串扰。
// 显示触摸触发函数
void seg_display_touch_trigger(void)
{
    display_ctrl.active = true;
    display_ctrl.start_time = tick;
    display_ctrl.touch_triggered = true;
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}

// 显示触摸关闭函数
void seg_display_touch_off(void)
{
    display_ctrl.active = false;
    display_ctrl.touch_triggered = false;
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}

static void seg_display_update_active_timeout(void)
{
    // 检查是否超过自动关闭时间（60秒）
    if (!display_ctrl.touch_triggered) {
        return;
    }

    uint16_t current_tick = tick;
    uint16_t time_since_start;

    // 处理 tick 溢出情况
    if (current_tick >= display_ctrl.start_time) {
        time_since_start = current_tick - display_ctrl.start_time;
    } else {
        // tick溢出：60000 - start_time + current_tick + 1
        time_since_start = 60000 - display_ctrl.start_time + current_tick + 1;
    }

    if (time_since_start >= (60000 / 10)) { // 60秒 / 10ms per tick
        display_ctrl.active = false;
        display_ctrl.touch_triggered = false;
    }
}

// 固定步数扫描：step=0..6 -> a..g，step=7/8 -> dp 的两个交点（D22/D23）
static void light_digit_step(uint8_t digit_idx, uint8_t step)
{
    if (!display_ctrl.active) {
        return;
    }

    if (digit_idx >= SEG_DIGIT_COUNT) {
        return;
    }

    uint8_t num = disp_digits[digit_idx];
    uint8_t segmask = 0;
    if (num <= 11) {
        segmask = digit_segments[num];
    }

    if (step < 7) {
        if (((segmask >> step) & 0x01) == 0) {
            return;
        }

        uint8_t D = 0;
        if (digit_idx == 0) D = 1 + step;
        else if (digit_idx == 1) D = 8 + step;
        else D = 15 + step;

        DMap_t m = D_map[D];
        if (m.row == 0xFF || m.col == 0xFF) {
            return;
        }
        last_row_pin = seg_pins[m.row];
        last_col_pin = seg_pins[m.col];
        last_slot_on = true;
        pin_set_output(last_row_pin, GPIO_PIN_SET);
        pin_set_output(last_col_pin, GPIO_PIN_RESET);
        return;
    }

    // dp 的两个交点
    if (step == 7 || step == 8) {
        int8_t dot_digit_idx = disp_dot_pos - 1; // disp_dot_pos=0..2 -> digit_idx=-1..1
        bool dot_on = (disp_dot_pos >= 0) &&
                      (dot_digit_idx >= 0) &&
                      (dot_digit_idx < SEG_DIGIT_COUNT) &&
                      (digit_idx == (uint8_t)dot_digit_idx);
        if (!dot_on) {
            return;
        }

        uint8_t D = (step == 7) ? 22 : 23;
        DMap_t m = D_map[D];
        if (m.row == 0xFF || m.col == 0xFF) {
            return;
        }
        last_row_pin = seg_pins[m.row];
        last_col_pin = seg_pins[m.col];
        last_slot_on = true;
        pin_set_output(last_row_pin, GPIO_PIN_SET);
        pin_set_output(last_col_pin, GPIO_PIN_RESET);
        return;
    }
}

// 逐个扫描指示灯：phase=0/1/2 分别对应 白/蓝/橙
static void light_led_phase(uint8_t phase)
{
    uint8_t map = 0;
    bool on = false;

    if (phase == 0) {
        map = WHITE_LED;
        on = should_light_white_led();
    } else if (phase == 1) {
        map = BLUE_LED;
        on = should_light_blue_led();
    } else if (phase == 2) {
        map = ORANGE_LED;
        on = should_light_orange_led();
    } else {
        return;
    }

    if (!on) {
        return;
    }

    DMap_t m = D_map[map];
    if (m.row == 0xFF || m.col == 0xFF) {
        return;
    }
    last_row_pin = seg_pins[m.row];
    last_col_pin = seg_pins[m.col];
    last_slot_on = true;
    pin_set_output(last_row_pin, GPIO_PIN_SET);
    pin_set_output(last_col_pin, GPIO_PIN_RESET);
}

//点亮单个灯
static void one_led(int  map){
	          DMap_t m = D_map[map];
            uint8_t row_pin = seg_pins[m.row];
            uint8_t col_pin = seg_pins[m.col];
            // 将所有引脚先设为高阻
            all_pins_input();          
            // 设置 row 输出低，col 输出高 (点亮交点)
            pin_set_output(row_pin, GPIO_PIN_SET);
            pin_set_output(col_pin, GPIO_PIN_RESET);
            // 保持时间由外部扫描节拍决定；此函数当前作为辅助/备用逻辑未被调用
	
            // 关闭这两个引脚回高阻
            pin_set_input(row_pin);
            pin_set_input(col_pin);
}

// 判断白色LED是否应该点亮（只检查状态，不更新）
static bool should_light_white_led(void)
{
    if (white_led.state == LED_OFF) {
        return false;
    }
    if (white_led.state == LED_ON) {
        return true;
    }
    if (white_led.state == LED_BLINK) {
        return white_led_blink_state;
    }
    return false;
}

// 判断蓝色LED是否应该点亮（只检查状态，不更新）
static bool should_light_blue_led(void)
{
    if (blue_led.state == LED_OFF) {
        return false;
    }
    if (blue_led.state == LED_ON) {
        return true;
    }
    if (blue_led.state == LED_BLINK) {
        return blue_led_blink_state;
    }
    return false;
}

// 判断橙色LED是否应该点亮（只检查状态，不更新）
static bool should_light_orange_led(void)
{
    if (orange_led.state == LED_OFF) {
        return false;
    }
    if (orange_led.state == LED_ON) {
        return true;
    }
    if (orange_led.state == LED_BLINK) {
        return orange_led_blink_state;
    }
    return false;
}

// 根据当前显示内容与指示灯状态，重建「仅会点亮」的扫描队列（与 TIMER1 ISR 互斥更新）
static void seg_schedule_rebuild(void)
{
    uint8_t tmp[SEG_MAX_LIT_SLOTS];
    uint8_t n = 0;

    if (display_ctrl.active) {
        for (uint8_t digit_idx = 0; digit_idx < SEG_DIGIT_COUNT; digit_idx++) {
            uint8_t num       = disp_digits[digit_idx];
            uint8_t segmask   = 0;
            if (num <= 11) {
                segmask = digit_segments[num];
            }
            for (uint8_t step = 0; step < 7; step++) {
                if (((segmask >> step) & 1u) == 0) {
                    continue;
                }
                if (n < SEG_MAX_LIT_SLOTS) {
                    tmp[n++] = (uint8_t)(digit_idx * DIGIT_SCAN_STEPS + step);
                }
            }
            int8_t dot_digit_idx = (int8_t)(disp_dot_pos - 1);
            bool dot_digit       = (disp_dot_pos >= 0) && (dot_digit_idx >= 0) &&
                             (dot_digit_idx < (int8_t)SEG_DIGIT_COUNT) &&
                             (digit_idx == (uint8_t)dot_digit_idx);
            if (dot_digit) {
                if (n < SEG_MAX_LIT_SLOTS) {
                    tmp[n++] = (uint8_t)(digit_idx * DIGIT_SCAN_STEPS + 7);
                }
                if (n < SEG_MAX_LIT_SLOTS) {
                    tmp[n++] = (uint8_t)(digit_idx * DIGIT_SCAN_STEPS + 8);
                }
            }
        }
    }

    if (should_light_white_led() && n < SEG_MAX_LIT_SLOTS) {
        tmp[n++] = (uint8_t)SEG_SLOT_LED_BASE;
    }
    if (should_light_blue_led() && n < SEG_MAX_LIT_SLOTS) {
        tmp[n++] = (uint8_t)(SEG_SLOT_LED_BASE + 1u);
    }
    if (should_light_orange_led() && n < SEG_MAX_LIT_SLOTS) {
        tmp[n++] = (uint8_t)(SEG_SLOT_LED_BASE + 2u);
    }

    GLOBAL_INT_DISABLE();
    for (uint8_t i = 0; i < n; i++) {
        active_slots[i] = tmp[i];
    }
    active_slot_count = n;
    if (n == 0u) {
        scan_slot_idx = 0;
    } else if (scan_slot_idx >= n) {
        scan_slot_idx = 0;
    }
    GLOBAL_INT_RESTORE();
}

void seg_display_scan_slots_rebuild(void)
{
    seg_schedule_rebuild();
}

// 蓝色指示灯  （低电指示  闪烁三次 间隔三秒 循环三次）

// 橙色指示灯轻触触发函数
void orange_led_touch_trigger(void)
{
    orange_led.state = LED_ON;
    orange_led.start_time = tick;
    orange_led.touch_triggered = true;
    orange_led.temp_triggered = false;
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}

// 橙色指示灯高低温触发函数
void orange_led_temp_trigger(void)
{
    orange_led.state = LED_BLINK;
    orange_led.start_time = tick;
    orange_led.last_blink_time = tick;
    orange_led.touch_triggered = false;
    orange_led.temp_triggered = true;
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}

// 橙色指示灯触摸关闭函数
void orange_led_touch_off(void)
{
    orange_led.state = LED_OFF;
    orange_led.touch_triggered = false;
    orange_led.temp_triggered = false;
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}

// 白色指示灯触摸触发函数
void white_led_touch_trigger(void)
{
    // 保存充电状态标志，避免在充电时被清除
    bool was_charging = white_led.charging_triggered;
    
    white_led.state = LED_ON;
    white_led.start_time = tick;
    white_led.touch_triggered = true;
    
    // 如果之前是充电状态，保持充电标志，避免60秒后自动关闭
    // 充电状态下的白灯不应该被其他逻辑影响
    white_led.charging_triggered = was_charging;
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}

// 白色指示灯触摸关闭函数
void white_led_touch_off(void)
{
    white_led.state = LED_OFF;
    white_led.touch_triggered = false;
    if (seg_batch_depth == 0) {
        seg_schedule_rebuild();
    }
}
// 橙色指示灯功能说明：
// - 轻触触发：指示灯常亮，1分钟后自动熄灭
// - 高低温触发：指示灯闪烁（200ms亮/200ms灭），可通过触摸关闭，未触摸则60秒后自动关闭
// 橙色指示灯控制函数（只更新状态，不实际点亮LED）
static void orange_led_control(void)
{
    uint16_t current_tick = tick;
    uint16_t time_since_start;
    
    // 处理tick溢出情况
    if (current_tick >= orange_led.start_time) {
        time_since_start = current_tick - orange_led.start_time;
    } else {
        // tick溢出：60000 - start_time + current_tick + 1
        time_since_start = 60000 - orange_led.start_time + current_tick + 1;
    }
    
    // 检查是否超过自动关闭时间
    // 轻触触发：1分钟(60000ms)后自动熄灭
    // 高低温触发：60秒(60000ms)后自动熄灭
    if ((orange_led.touch_triggered || orange_led.temp_triggered) && 
        time_since_start >= (60000 / 10)) { // 60秒 / 10ms per tick
        orange_led.state = LED_OFF;
        orange_led.touch_triggered = false;
        orange_led.temp_triggered = false;
    }
    
    // 更新闪烁状态
    if (orange_led.state == LED_BLINK) {
        // 初始化时间戳
        if (orange_led.last_blink_time == 0) {
            orange_led.last_blink_time = current_tick;
            orange_led_blink_state = false;
        }
        
        // 闪烁周期：200ms亮，200ms灭
        uint16_t half_blink_interval = 20; // 200ms / 10ms per tick
        uint16_t time_since_last = current_tick - orange_led.last_blink_time;
        
        // 检查是否需要切换亮灭状态
        if (time_since_last >= half_blink_interval) {
            orange_led_blink_state = !orange_led_blink_state; // 切换亮灭状态
            orange_led.last_blink_time = current_tick;
        }
    }
}
// 蓝色指示灯控制（低电指示）（只更新状态，不实际点亮LED）
 void blue_led_control(void)
{
    // 使用tick直接作为时间基准，避免uint16_t乘以10可能导致的溢出问题
    uint16_t current_tick = tick;
    
    // 只更新状态，不实际点亮LED（点亮在light_digit_once中完成）
    if (blue_led.state == LED_BLINK) {
            // 第一次进入时初始化时间戳
            if (blue_led.last_blink_time == 0) {
                blue_led.last_blink_time = current_tick;
                blue_led.cycle_start_time = current_tick;
                blue_led_blink_state = false;
            }
            
        // 持续闪烁模式（电量<=5%）：持续闪烁，不停止
        if (blue_led.continuous_blink) {
            // 闪烁逻辑：使用500ms的闪烁周期（250ms亮，250ms灭）
            uint16_t time_since_last = current_tick - blue_led.last_blink_time;
            uint16_t half_blink_interval = 20; // 250ms / 10ms per tick
            
            // 检查是否需要切换亮灭状态
            if (time_since_last >= half_blink_interval) {
                blue_led_blink_state = !blue_led_blink_state; // 切换亮灭状态
                blue_led.last_blink_time = current_tick;
            }
        } else {
            // 循环闪烁模式（电量<=30%但>5%）：闪烁三次，间隔三秒，循环BLUE_LED_BLINK_CYCLE_COUNT次
            if (blue_led.cycle_count < BLUE_LED_BLINK_CYCLE_COUNT) {
            // 检查是否需要进入下一个循环（完成一次3次闪烁）
            if (blue_led.blink_count >= 6) { // 6次状态切换 = 3次完整闪烁（亮-灭为一次）
                // 等待3秒进入下一个循环
                if (current_tick - blue_led.cycle_start_time >= (3000 / 10)) {
                    blue_led.cycle_count++;
                    blue_led.blink_count = 0;
                    blue_led.cycle_start_time = current_tick;
                    blue_led.last_blink_time = current_tick;
                    blue_led_blink_state = false; // 重置闪烁状态，确保下一个循环从熄灭开始
                }
            } else {
                // 闪烁逻辑：使用500ms的闪烁周期（250ms亮，250ms灭）
                uint16_t time_since_last = current_tick - blue_led.last_blink_time;
                uint16_t half_blink_interval = 20; // 250ms / 10ms per tick
                
                // 检查是否需要切换亮灭状态
                if (time_since_last >= half_blink_interval) {
                    blue_led_blink_state = !blue_led_blink_state; // 切换亮灭状态
                    blue_led.blink_count++;
                    blue_led.last_blink_time = current_tick;
                }
            }
        } else {
            // 完成所有循环，停止闪烁
            blue_led.state = LED_OFF;
            blue_led.cycle_count = 0;
            blue_led.blink_count = 0;
                blue_led.continuous_blink = false;
            blue_led_blink_state = false;
            }
        }
    }
}
// 白色指示灯控制（灯光模式由外部直接设置state）（只更新状态，不实际点亮LED）
 void white_led_control(void)
{
    // 使用tick直接作为时间基准
    uint16_t current_tick = tick;
    uint16_t time_since_start;
    
    // 检查是否超过自动关闭时间（仅对触摸触发的情况且不在充电状态）
    if (white_led.touch_triggered && !white_led.charging_triggered) {
        // 处理tick溢出情况
        if (current_tick >= white_led.start_time) {
            time_since_start = current_tick - white_led.start_time;
        } else {
            // tick溢出：60000 - start_time + current_tick + 1
            time_since_start = 60000 - white_led.start_time + current_tick + 1;
        }
        
        // 检查是否超过60秒自动关闭时间
        if (time_since_start >= (60000 / 10)) { // 60秒 / 10ms per tick
            white_led.state = LED_OFF;
            white_led.touch_triggered = false;
        }
    }
    
    // 更新闪烁状态
    if (white_led.state == LED_BLINK) {
        // 初始化时间戳
        if (white_led.last_blink_time == 0) {
            white_led.last_blink_time = current_tick;
            white_led_blink_state = false;
        }
        
        // 闪烁周期：200ms亮，200ms灭
        uint16_t half_blink_interval = 20; // 200ms / 10ms per tick
        uint16_t time_since_last = current_tick - white_led.last_blink_time;
        
        // 检查是否需要切换亮灭状态
        if (time_since_last >= half_blink_interval) {
            white_led_blink_state = !white_led_blink_state; // 切换亮灭状态
            white_led.last_blink_time = current_tick;
        }
    }
}

// 非中断：更新显示超时/闪烁状态（由业务 10ms 任务调用）
void seg_display_state_update(void)
{
    seg_display_update_active_timeout();
    white_led_control();
    blue_led_control();
    orange_led_control();
    seg_schedule_rebuild();
}

// 扫描刷新：只调度当前会点亮的槽位，提高有效占空比；TIMER1 高频调用
void seg_display_update(void)
{
    // 只有在“槽位切换时”才清除上一次并重新点亮
    if (scan_dwell_cnt == 0) {
        // 清除上一次点亮的交点，避免上一步的驱动残留影响本步
        if (last_slot_on) {
            pin_set_input(last_row_pin);
            pin_set_input(last_col_pin);
            last_slot_on = false;
            last_row_pin = 0xFF;
            last_col_pin = 0xFF;
        }

        const uint8_t n = active_slot_count;
        if (n > 0u) {
            uint8_t logical = active_slots[scan_slot_idx];
            const uint8_t digit_cycle_len =
                (uint8_t)(SEG_DIGIT_COUNT * DIGIT_SCAN_STEPS); // 27
            if (logical < digit_cycle_len) {
                uint8_t digit_idx = (uint8_t)(logical / DIGIT_SCAN_STEPS);
                uint8_t step      = (uint8_t)(logical % DIGIT_SCAN_STEPS);
                light_digit_step(digit_idx, step);
            } else {
                uint8_t phase = (uint8_t)(logical - digit_cycle_len);
                light_led_phase(phase);
            }
        }
    }

    scan_dwell_cnt++;
    if (scan_dwell_cnt >= SEG_SCAN_DWELL_TICKS) {
        scan_dwell_cnt = 0;
        const uint8_t n = active_slot_count;
        if (n > 0u) {
            scan_slot_idx++;
            if (scan_slot_idx >= n) {
                scan_slot_idx = 0;
            }
        }
    }
}
