/*!
 * \file      4g_manager.c
 *
 * \brief     4G模块管理实现文件
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 * \author     ( XinChip ) Alex-J
 */

/*-----------------------------------------------------------------------------------
                                   INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "4g_manager.h"
#include "uart_driver.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

extern volatile uint16_t tick;  // scheduler.c：TIMER1 每 10ms +1

/*------------------------------------------------------------------------------------
                                 Global Variables
 -------------------------------------------------------------------------------------*/
g4_manager_t g_g4_manager = {0};
static g4_event_callback_t g_event_callback = NULL;

/*------------------------------------------------------------------------------------
                                 Private Variables
 -------------------------------------------------------------------------------------*/
static char g_at_cmd_buffer[AT_CMD_BUFFER_SIZE];
static uint32_t g_at_timeout_start = 0;
static int g_at_response_result = 0;  // 0=无响应, 1=OK, -1=ERROR
static uint32_t g_error_time = 0;      // 错误发生时间
static g4_state_t g_last_error_state = G4_STATE_IDLE;  // 发生错误前的状态
static bool g_max_retry_reached = false;  // 是否已达到最大重试次数

// 电源管理状态机（非阻塞）
typedef enum {
    POWER_STATE_IDLE = 0,           // 空闲，电源已开启
    POWER_STATE_ENABLE_POWER,       // 步骤1：使能4G模块供电电源（GPIO_20）
    POWER_STATE_WAIT_POWER_STABLE,  // 等待电源稳定（28ms）
    POWER_STATE_BOOST_KEY_PRESS,    // 步骤2：升压按键按下（SWCK(GPIO_12)拉低）
    POWER_STATE_BOOST_KEY_HOLD,     // 升压按键保持（28ms）
    POWER_STATE_BOOST_KEY_RELEASE,  // 升压按键释放（SWCK(GPIO_12)拉高）
    POWER_STATE_WAIT_BOOST_STABLE,  // 等待升压稳定（200ms）
    POWER_STATE_POWER_KEY_PRESS,    // 步骤3：开机按键按下（GPIO_5拉低）
    POWER_STATE_POWER_KEY_HOLD,     // 开机按键保持（2000ms）
    POWER_STATE_POWER_KEY_RELEASE,  // 开机按键释放（GPIO_5拉高）
    POWER_STATE_WAIT_POWER_ON,      // 等待4G模块开机完成（200ms）
    POWER_STATE_WAIT_STARTUP_MSG,   // 等待并清空4G模块启动信息（1500ms）
    POWER_STATE_COMPLETE             // 电源开启完成
} g4_power_state_t;

static g4_power_state_t g_power_state = POWER_STATE_IDLE;
static uint32_t g_power_state_start_tick = 0;  // 当前电源状态开始时间
static bool g_power_sequence_requested = false; // 是否请求执行电源开启序列

/*------------------------------------------------------------------------------------
                                 Private Functions
 -------------------------------------------------------------------------------------*/

/**
 * @brief 发送AT指令并等待响应（异步方式）
 * @param cmd AT指令字符串
 * @param timeout_ms 超时时间（毫秒）
 * @param response 响应缓冲区（可为NULL）
 * @param response_size 缓冲区大小
 * @return void
 */
static void g4_send_at_cmd_async(const char *cmd, uint32_t timeout_ms, 
                                  char *response, uint16_t response_size)
{
    if (cmd == NULL) {
        return;
    }
    
    // 清空接收缓冲区，确保没有残留数据
    uart_driver_flush_rx();
    
    // 清空响应缓冲区
    if (response && response_size > 0) {
        memset(response, 0, response_size);
    }
    
    // 发送AT指令
    // printf("Sending AT command: %s\r\n", cmd);
    uart_driver_send_string(cmd);
    uart_driver_send_string("\r\n");
    
    // 记录发送时间
    g_at_timeout_start = tick * 10;  // tick单位是10ms，转换为ms
    g_at_response_result = 0;
    g_g4_manager.waiting_response = true;
    g_g4_manager.last_at_time = tick;
}

/**
 * @brief 检查AT指令响应
 * @param response 响应缓冲区
 * @param response_size 缓冲区大小
 * @return 0: 未收到响应, 1: 收到OK, -1: 收到ERROR
 */
static int g4_check_at_response(char *response, uint16_t response_size)
{
    if (!g_g4_manager.waiting_response) {
        return 0;
    }
    
    // 检查超时（处理tick溢出情况，tick是uint16_t，最大60000）
    uint32_t current_ms = (uint32_t)tick * 10;  // tick单位是10ms，转换为ms
    uint32_t elapsed_ms;
    
    if (current_ms >= g_at_timeout_start) {
        elapsed_ms = current_ms - g_at_timeout_start;
    } else {
        // tick溢出回绕，计算实际经过的时间
        // tick最大60000，所以最大ms是600000
        elapsed_ms = (600000 - g_at_timeout_start) + current_ms;
    }
    
    if (elapsed_ms > 10000) {  // 10秒超时
        // printf("AT command timeout after %d ms\r\n", elapsed_ms);
        g_g4_manager.waiting_response = false;
        return -1;
    }
    
    // 检查是否有数据接收完成
    if (uart_driver_is_receive_complete()) {
        uint8_t rx_data[256];
        uint16_t len = uart_driver_receive_data(rx_data, sizeof(rx_data));
        
        if (len > 0) {
            // 确保字符串以\0结尾
            if (len >= sizeof(rx_data)) {
                len = sizeof(rx_data) - 1;
            }
            rx_data[len] = '\0';
            
            // 打印原始数据（显示不可打印字符，只打印前64字节）
 /*            printf("receive_data[%d]: ", len);
            uint16_t print_len = (len > 64) ? 64 : len;  // 最多打印64字节
           for (uint16_t i = 0; i < print_len; i++) {
                if (rx_data[i] >= 32 && rx_data[i] < 127) {
                     printf("%c", rx_data[i]);
                } else if (rx_data[i] == '\r') {
                     printf("\\r");
                } else if (rx_data[i] == '\n') {
                     printf("\\n");
                } else {
                     printf("[0x%02X]", rx_data[i]);
                }
            }
 */           if (len > 64) {
                // printf("...");
            }
           // printf("\r\n");
            
            // 复制响应数据（跳过前面的0x00字节，确保字符串函数能正常工作）
            if (response && response_size > 0) {
                // 找到第一个非0x00字节的位置
                uint16_t start_idx = 0;
                for (uint16_t i = 0; i < len; i++) {
                    if (rx_data[i] != 0x00) {
                        start_idx = i;
                        break;
                    }
                }
                
                // 计算实际可复制的长度
                uint16_t valid_len = len - start_idx;
                uint16_t copy_len = (valid_len < response_size - 1) ? valid_len : response_size - 1;
                
                // 复制有效数据（跳过0x00）
                memcpy(response, &rx_data[start_idx], copy_len);
                response[copy_len] = '\0';
            }
            
            // 检查数据是否有效（不全为0x00）
            bool has_valid_data = false;
            for (uint16_t i = 0; i < len; i++) {
                if (rx_data[i] != 0x00) {
                    has_valid_data = true;
                    break;
                }
            }
            
            if (!has_valid_data) {
                // 数据全为0x00，可能是缓冲区未清空或串口问题
                // printf("Invalid response: all zeros, len=%d, ignoring\r\n", len);
                uart_driver_flush_rx();
                return 0;  // 继续等待有效响应
            }
            
            // 检查响应内容（在原始数据中搜索，包含不可打印字符）
            // 直接在整个数据缓冲区中搜索，不依赖字符串函数
            bool found_ok = false;
            bool found_error = false;
            
            for (uint16_t i = 0; i < len - 1; i++) {
                // 跳过0x00字节
                if (rx_data[i] == 0x00) {
                    continue;
                }
                
                // 检查 "OK"（可能前后有换行符）
                if ((rx_data[i] == 'O' || rx_data[i] == 'o') && 
                    (rx_data[i+1] == 'K' || rx_data[i+1] == 'k')) {
                    found_ok = true;
                    break;
                }
                // 检查 "ERROR"（可能前后有换行符）
                if (i < len - 4) {
                    if ((rx_data[i] == 'E' || rx_data[i] == 'e') &&
                        (rx_data[i+1] == 'R' || rx_data[i+1] == 'r') &&
                        (rx_data[i+2] == 'R' || rx_data[i+2] == 'r') &&
                        (rx_data[i+3] == 'O' || rx_data[i+3] == 'o') &&
                        (rx_data[i+4] == 'R' || rx_data[i+4] == 'r')) {
                        found_error = true;
                        break;
                    }
                }
            }
            
            if (found_ok) {
                g_g4_manager.waiting_response = false;
                g_at_response_result = 1;
                uart_driver_flush_rx();
                // printf("Found OK in response\r\n");
                return 1;
            } else if (found_error) {
                g_g4_manager.waiting_response = false;
                g_at_response_result = -1;
                uart_driver_flush_rx();
                // printf("Found ERROR in response\r\n");
                return -1;
            }
            
            // 收到数据但没有OK或ERROR，可能是中间数据，清空缓冲区继续等待
            // printf("Response received but no OK/ERROR, len=%d\r\n", len);
            uart_driver_flush_rx();
        } else {
            // 接收完成但缓冲区为空，可能是超时或噪声
            // printf("receive_complete but len=0, flushing\r\n");
            uart_driver_flush_rx();
        }
    }
    
    return 0;
}

/**
 * @brief 非阻塞电源开启序列处理（在g4_manager_process中调用）
 * @return true: 电源开启完成, false: 还在进行中
 */
static bool g4_power_sequence_process(void)
{
    if (g_power_state == POWER_STATE_IDLE) {
        if (g_power_sequence_requested) {
            // 开始电源开启序列
            g_power_state = POWER_STATE_ENABLE_POWER;
            g_power_state_start_tick = tick;
            g_power_sequence_requested = false;
            // printf("4G: Starting power sequence...\r\n");
        } else {
            return true;  // 电源已开启，无需处理
        }
    }
    
    uint32_t elapsed_ticks = 0;
    if (tick >= g_power_state_start_tick) {
        elapsed_ticks = tick - g_power_state_start_tick;
    } else {
        // tick溢出处理
        elapsed_ticks = (65535 - g_power_state_start_tick) + tick + 1;
    }
    
    switch (g_power_state) {
        case POWER_STATE_ENABLE_POWER:
            // 步骤1：使能4G模块供电电源（GPIO_20）
            xc_gpio_direction_config(GPIO_20, GPIO_DIR_OUTPUT);
            xc_gpio_write_pin(GPIO_20, GPIO_PIN_SET);
            // printf("4G: Power enable (GPIO_20) set\r\n");
            g_power_state = POWER_STATE_WAIT_POWER_STABLE;
            g_power_state_start_tick = tick;
            break;
            
        case POWER_STATE_WAIT_POWER_STABLE:
            // 等待电源稳定（28ms = 3个tick）
            if (elapsed_ticks >= 3) {
                g_power_state = POWER_STATE_BOOST_KEY_PRESS;
                g_power_state_start_tick = tick;
            }
            break;
            
        case POWER_STATE_BOOST_KEY_PRESS:
            // 步骤2：升压按键按下（SWCK(GPIO_12)拉低）
            xc_gpio_direction_config(GPIO_12, GPIO_DIR_OUTPUT);
            xc_gpio_write_pin(GPIO_12, GPIO_PIN_RESET);
            // printf("4G: Boost key pressed (SWCK / GPIO_12)\r\n");
            g_power_state = POWER_STATE_BOOST_KEY_HOLD;
            g_power_state_start_tick = tick;
            break;
            
        case POWER_STATE_BOOST_KEY_HOLD:
            // 升压按键保持（28ms = 3个tick）
            if (elapsed_ticks >= 3) {
                g_power_state = POWER_STATE_BOOST_KEY_RELEASE;
                g_power_state_start_tick = tick;
            }
            break;
            
        case POWER_STATE_BOOST_KEY_RELEASE:
            // 升压按键释放（SWCK(GPIO_12)拉高）
            xc_gpio_write_pin(GPIO_12, GPIO_PIN_SET);
            // printf("4G: Boost key released\r\n");
            g_power_state = POWER_STATE_WAIT_BOOST_STABLE;
            g_power_state_start_tick = tick;
            break;
            
        case POWER_STATE_WAIT_BOOST_STABLE:
            // 等待升压稳定（200ms = 20个tick）
            if (elapsed_ticks >= 20) {
                g_power_state = POWER_STATE_POWER_KEY_PRESS;
                g_power_state_start_tick = tick;
            }
            break;
            
        case POWER_STATE_POWER_KEY_PRESS:
            // 步骤3：开机按键按下（GPIO_5拉低）
            xc_gpio_direction_config(GPIO_5, GPIO_DIR_OUTPUT);
            xc_gpio_write_pin(GPIO_5, GPIO_PIN_RESET);
            // printf("4G: Power key pressed (GPIO_5)\r\n");
            g_power_state = POWER_STATE_POWER_KEY_HOLD;
            g_power_state_start_tick = tick;
            break;
            
        case POWER_STATE_POWER_KEY_HOLD:
            // 开机按键保持（2000ms = 200个tick）
            if (elapsed_ticks >= 200) {
                g_power_state = POWER_STATE_POWER_KEY_RELEASE;
                g_power_state_start_tick = tick;
            }
            break;
            
        case POWER_STATE_POWER_KEY_RELEASE:
            // 开机按键释放（GPIO_5拉高）
            xc_gpio_write_pin(GPIO_5, GPIO_PIN_SET);
            // printf("4G: Power key released\r\n");
            g_power_state = POWER_STATE_WAIT_POWER_ON;
            g_power_state_start_tick = tick;
            break;
            
        case POWER_STATE_WAIT_POWER_ON:
            // 等待4G模块开机完成（200ms = 20个tick）
            if (elapsed_ticks >= 20) {
                // 进入等待启动信息状态
                g_power_state = POWER_STATE_WAIT_STARTUP_MSG;
                g_power_state_start_tick = tick;
                // printf("4G: Power on completed, waiting for startup messages...\r\n");
            }
            break;
            
        case POWER_STATE_WAIT_STARTUP_MSG:
            {
               
                if (elapsed_ticks >= 400) {          
                    // 等待完成，最后清空一次缓冲区
                    uart_driver_flush_rx();
                    // printf("4G: Startup messages flushed, ready for AT commands\r\n");
                    g_power_state = POWER_STATE_COMPLETE;
                    g_power_state_start_tick = tick;
                }
            }
            break;
            
        case POWER_STATE_COMPLETE:
            // 电源开启完成
            g_power_state = POWER_STATE_IDLE;
            // printf("4G: Power sequence completed\r\n");
            return true;
            
        default:
            g_power_state = POWER_STATE_IDLE;
            return true;
    }
    
    return false;  // 还在进行中
}

/**
 * @brief 请求执行电源开启序列（非阻塞）
 */
static void g4_request_power_sequence(void)
{
    g_power_sequence_requested = true;
    uart_driver_flush_rx();
    // printf("4G: Power sequence requested\r\n");
}

/**
 * @brief 解析信号强度
 * @param response 响应字符串
 * @return uint8_t 信号强度（0-31，99表示未知）
 */
static uint8_t g4_parse_signal_strength(const char *response)
{
    if (response == NULL) {
        return 99;
    }
    
    // 安全查找 "+CSQ:"
    const char *pos = strstr(response, "+CSQ:");
    if (pos == NULL) {
        return 99;
    }
    
    // 跳过 "+CSQ:"
    pos += 5;  // strlen("+CSQ:")
    
    // 跳过空格和不可打印字符
    while (*pos != '\0' && (*pos == ' ' || *pos == '\r' || *pos == '\n' || *pos < 32)) {
        pos++;
    }
    
    // 检查是否到达字符串末尾
    if (*pos == '\0') {
        return 99;
    }
    
    // 安全解析数字（只解析第一个数字，遇到逗号或非数字字符停止）
    int csq = 0;
    while (*pos >= '0' && *pos <= '9') {
        csq = csq * 10 + (*pos - '0');
        pos++;
        // 防止溢出
        if (csq > 99) {
            break;
        }
    }
    
    return (csq >= 0 && csq <= 31) ? (uint8_t)csq : 99;
}

/**
 * @brief 解析网络注册状态
 * @param response 响应字符串
 * @return uint8_t 注册状态（0=未注册，1=已注册，5=漫游）
 */
static uint8_t g4_parse_network_status(const char *response)
{
    if (response == NULL) {
        return 0;
    }
    
    // 安全查找 "+CGREG:"
    const char *pos = strstr(response, "+CGREG:");
    if (pos == NULL) {
        return 0;
    }
    
    // 跳过 "+CGREG:"
    pos += 7;  // strlen("+CGREG:")
    
    // 跳过空格和冒号后的空格（如果有）
    while (*pos == ' ' || *pos == '\t') {
        pos++;
    }
    
    // 跳过第一个数字（通常是0，表示网络类型）
    while (*pos != '\0' && (*pos >= '0' && *pos <= '9')) {
        pos++;
    }
    
    // 跳过逗号前的空格和不可打印字符（\r, \n等）
    while (*pos != '\0' && (*pos == ' ' || *pos == '\r' || *pos == '\n' || *pos == '\t')) {
        pos++;
    }
    
    // 跳过逗号
    if (*pos == ',') {
        pos++;
    } else {
        // 没有逗号，说明格式不对
        // printf("Parse error: comma not found, pos='%c' (0x%02X)\r\n",
//               (*pos >= 32 && *pos < 127) ? *pos : '?', (unsigned char)*pos);
        return 0;
    }
    
    // 跳过逗号后的空格和不可打印字符
    while (*pos != '\0' && (*pos == ' ' || *pos == '\r' || *pos == '\n' || *pos == '\t')) {
        pos++;
    }
    
    // 跳过逗号后的空格（如果有）
    while (*pos == ' ') {
        pos++;
    }
    
    // 检查是否到达字符串末尾或遇到换行符
    if (*pos == '\0' || *pos == '\r' || *pos == '\n') {
        return 0;
    }
    
    // 安全解析第二个数字（注册状态）
    int status = 0;
    while (*pos >= '0' && *pos <= '9') {
        status = status * 10 + (*pos - '0');
        pos++;
        // 防止溢出
        if (status > 255) {
            break;
        }
    }
    
    return (uint8_t)status;
}

/**
 * @brief 解析IP地址
 * @param response 响应字符串
 * @param ip 输出的IP地址缓冲区
 * @param ip_size 缓冲区大小
 * @return true: 解析成功, false: 解析失败
 */
static bool g4_parse_ip_address(const char *response, char *ip, uint16_t ip_size)
{
    if (response == NULL || ip == NULL) {
        return false;
    }
    
    char *pos = strstr(response, "+MIPCALL:");
    if (pos == NULL) {
        return false;
    }
    
    pos += strlen("+MIPCALL:");
    // 跳过空格和换行
    while (*pos == ' ' || *pos == '\r' || *pos == '\n') pos++;
    
    // 提取IP地址
    uint16_t i = 0;
    while (*pos != '\r' && *pos != '\n' && *pos != '\0' && i < ip_size - 1) {
        ip[i++] = *pos++;
    }
    ip[i] = '\0';
    
    return (i > 0);
}

/**
 * @brief 解析4G模块SN序列号
 * @param response 响应字符串
 * @param sn 输出的SN缓冲区
 * @param sn_size 缓冲区大小
 * @return true: 解析成功, false: 解析失败
 */
static bool g4_parse_sn(const char *response, char *sn, uint16_t sn_size)
{
    if (response == NULL || sn == NULL) {
        return false;
    }
    
    // 查找 "+CFSN:" 或 "+CGSN:" 或 "+GSN:" 响应
    const char *pos = strstr(response, "+CFSN:");
    if (pos == NULL) {
        pos = strstr(response, "+CGSN:");
        if (pos == NULL) {
            pos = strstr(response, "+GSN:");
            if (pos == NULL) {
                return false;
            }
            pos += strlen("+GSN:");
        } else {
            pos += strlen("+CGSN:");
        }
    } else {
        pos += strlen("+CFSN:");
    }
    
    // 跳过空格和换行符
    while (*pos == ' ' || *pos == '\r' || *pos == '\n' || *pos == '\t') {
        pos++;
    }
    
    // 检查是否有双引号（某些模块返回格式为 +CFSN: "SN"）
    if (*pos == '"') {
        pos++;  // 跳过开始双引号
    }
    
    // 提取SN序列号（直到双引号、换行符或字符串结束）
    uint16_t i = 0;
    while (*pos != '\0' && i < sn_size - 1) {
        if (*pos == '"') {
            // 遇到结束双引号，停止提取
            break;
        }
        if (*pos == '\r' || *pos == '\n') {
            // 遇到换行符，停止提取
            break;
        }
        sn[i++] = *pos++;
    }
    sn[i] = '\0';
    
    return (i > 0);
}

/*------------------------------------------------------------------------------------
                                Exported Functions
 -------------------------------------------------------------------------------------*/

void g4_manager_init(g4_event_callback_t callback)
{
    // 初始化与4G模块相关的GPIO（如SWCK(GPIO_12)按键脚）
    {
        GPIO_InitCfg_t gpio_cfg = {0};
        gpio_cfg.Pin    = GPIO_12;
        gpio_cfg.Mux    = GPIO_Mux1;      // 使用默认MUX1组
        gpio_cfg.FunSel = GPIO_Dx;        // 配置为普通GPIO功能
        gpio_cfg.Pull   = GPIO_NOPULL;
        gpio_cfg.Int    = NOT_INT;
        gpio_cfg.Dir    = GPIO_DIR_OUTPUT;
        xc_gpio_init(&gpio_cfg);

    }

    // 初始化电源管理状态
    g_power_state = POWER_STATE_IDLE;
    g_power_state_start_tick = 0;
    g_power_sequence_requested = false;
    
    // 请求执行电源开启序列（非阻塞，在g4_manager_process中执行）
    g4_request_power_sequence();
    
    g_event_callback = callback;
}

void g4_manager_process(void)
{
    static uint32_t state_timeout = 0;
    char response[AT_RESPONSE_BUFFER_SIZE];
    int at_result;
    
    // 首先处理电源管理序列（非阻塞）
    bool power_ready = g4_power_sequence_process();
    
    // 如果电源还未准备好，不处理4G状态机（除非已经在运行中）
    if (!power_ready && g_g4_manager.state == G4_STATE_INITIALIZING) {
        // 电源还在开启中，等待完成
        return;
    }
    
    // 检查AT指令响应
    if (g_g4_manager.waiting_response) {
        at_result = g4_check_at_response(response, sizeof(response));
    } else {
        at_result = g_at_response_result;
        g_at_response_result = 0;
    }
    
    // 状态机处理
    switch (g_g4_manager.state) {
        case G4_STATE_IDLE:
            // printf("G4_STATE_IDLE/n");
            // 空闲状态，等待启动请求
            break;
            
        case G4_STATE_INITIALIZING:
            // 先检查响应结果，因为g4_check_at_response会设置waiting_response=false
            if (at_result == 1) {
                // AT指令响应正常，检查SIM卡
                // printf("AT OK received, going to CHECKING_SIM\n");
                g_g4_manager.state = G4_STATE_CHECKING_SIM;
                state_timeout = tick;
                // 清除响应结果，确保下一状态使用新的响应
                g_at_response_result = 0;
                memset(response, 0, sizeof(response));
            } else if (at_result == -1) {
                // AT指令响应错误
                // printf("AT ERROR received\n");
                g_last_error_state = G4_STATE_INITIALIZING;
                g_g4_manager.state = G4_STATE_ERROR;
                if (g_event_callback) {
                    g_event_callback(G4_EVENT_INIT_FAILED, NULL);
                }
            } else if (!g_g4_manager.waiting_response) {
                // 没有在等待响应，发送AT测试指令
                 printf("send_at\r\n");
                g4_send_at_cmd_async("AT", AT_TIMEOUT_MS, response, sizeof(response));
                state_timeout = tick;
            } else {
                // 正在等待响应，检查超时
                uint32_t elapsed_ticks = (tick >= state_timeout) ? (tick - state_timeout) : (65535 - state_timeout + tick);
                if (elapsed_ticks > 1000) {  // 10秒超时
                    // printf("AT timeout\n");
                    g_g4_manager.waiting_response = false;
                    g_last_error_state = G4_STATE_INITIALIZING;
                    g_g4_manager.state = G4_STATE_ERROR;
                    if (g_event_callback) {
                        g_event_callback(G4_EVENT_INIT_FAILED, NULL);
                    }
                }
            }
            break;
            
        case G4_STATE_CHECKING_SIM:
            // 先检查响应结果
            if (at_result == 1) {
                // 确保这是AT+CPIN?的响应，而不是上一个状态的响应
                if (strstr(response, "READY") != NULL) {
                    // SIM卡就绪，检查信号强度
                    // printf("SIM READY, going to CHECKING_SIGNAL\n");
                    g_g4_manager.state = G4_STATE_CHECKING_SIGNAL;
                    state_timeout = tick;
                    // 清除响应结果，确保下一状态使用新的响应
                    g_at_response_result = 0;
                    memset(response, 0, sizeof(response));
                } else {
                    // SIM卡未就绪
                    // printf("SIM not ready\n");
                    g_last_error_state = G4_STATE_CHECKING_SIM;
                    g_g4_manager.state = G4_STATE_ERROR;
                }
            } else if (at_result == -1) {
                // printf("AT+CPIN? ERROR\n");
                g_last_error_state = G4_STATE_CHECKING_SIM;
                g_g4_manager.state = G4_STATE_ERROR;
            } else if (!g_g4_manager.waiting_response) {
                // 检查SIM卡状态
                g4_send_at_cmd_async("AT+CPIN?", AT_TIMEOUT_MS, response, sizeof(response));
                state_timeout = tick;
            } else {
                // 正在等待响应，检查超时
                uint32_t elapsed_ticks = (tick >= state_timeout) ? (tick - state_timeout) : (65535 - state_timeout + tick);
                if (elapsed_ticks > 1000) {  // 10秒超时
                    // printf("AT+CPIN? timeout\n");
                    g_g4_manager.waiting_response = false;
                    g_last_error_state = G4_STATE_CHECKING_SIM;
                    g_g4_manager.state = G4_STATE_ERROR;
                }
            }
            break;
            
        case G4_STATE_CHECKING_SIGNAL:
            // 先检查响应结果
            if (at_result == 1) {
                g_g4_manager.network_info.signal_strength = g4_parse_signal_strength(response);
                // printf("Signal strength: %d, going to CHECKING_NETWORK\n", g_g4_manager.network_info.signal_strength);
                // 检查网络注册状态
                g_g4_manager.state = G4_STATE_CHECKING_NETWORK;
                state_timeout = tick;
                // 清除响应结果，确保下一状态使用新的响应
                g_at_response_result = 0;
                memset(response, 0, sizeof(response));
            } else if (at_result == -1) {
                // printf("AT+CSQ? ERROR\n");
                g_last_error_state = G4_STATE_CHECKING_SIGNAL;
                g_g4_manager.state = G4_STATE_ERROR;
            } else if (!g_g4_manager.waiting_response) {
                // 查询信号强度
                g4_send_at_cmd_async("AT+CSQ?", AT_TIMEOUT_MS, response, sizeof(response));
                state_timeout = tick;
            } else {
                // 正在等待响应，检查超时
                uint32_t elapsed_ticks = (tick >= state_timeout) ? (tick - state_timeout) : (65535 - state_timeout + tick);
                if (elapsed_ticks > 1000) {  // 10秒超时
                    // printf("AT+CSQ? timeout\n");
                    g_g4_manager.waiting_response = false;
                    g_last_error_state = G4_STATE_CHECKING_SIGNAL;
                    g_g4_manager.state = G4_STATE_ERROR;
                }
            }
            break;
            
        case G4_STATE_CHECKING_NETWORK:
            // printf("G4_STATE_CHECKING_NETWORK/n");
            // 先检查响应结果
            if (at_result == 1) {
                uint8_t reg_status = g4_parse_network_status(response);
                g_g4_manager.network_info.network_registered = reg_status;
                // printf("Network status: %d\n", reg_status);  // 调试信息已移除
                
                if (reg_status == 1 || reg_status == 5) {
                    // 网络已注册，获取模块SN
                    g_g4_manager.state = G4_STATE_GETTING_SN;
                    state_timeout = tick;
                    // 清除响应结果，确保下一状态使用新的响应
                    g_at_response_result = 0;
                    memset(response, 0, sizeof(response));
                } else {
                    // 网络未注册，等待或重试
                    // printf("Network not registered (status=%d)\n", reg_status);
                    g_last_error_state = G4_STATE_CHECKING_NETWORK;
                    g_g4_manager.state = G4_STATE_ERROR;
                }
            } else if (at_result == -1) {
                // printf("AT+CGREG? ERROR\n");
                g_last_error_state = G4_STATE_CHECKING_NETWORK;
                g_g4_manager.state = G4_STATE_ERROR;
            } else if (!g_g4_manager.waiting_response) {
                // 查询网络注册状态
                g4_send_at_cmd_async("AT+CGREG?", AT_TIMEOUT_MS, response, sizeof(response));
                state_timeout = tick;
            } else {
                // 正在等待响应，检查超时
                uint32_t elapsed_ticks = (tick >= state_timeout) ? (tick - state_timeout) : (65535 - state_timeout + tick);
                if (elapsed_ticks > 1000) {  // 10秒超时
                    // printf("AT+CGREG? timeout\n");
                    g_g4_manager.waiting_response = false;
                    g_last_error_state = G4_STATE_CHECKING_NETWORK;
                    g_g4_manager.state = G4_STATE_ERROR;
                }
            }
            break;
            
        case G4_STATE_GETTING_SN:
            {
                // SN获取重试计数（静态变量，只在GETTING_SN状态内有效）
                static uint8_t sn_retry_count = 0;
                static g4_state_t last_state_before_sn = G4_STATE_IDLE;
                
                // 检测状态变化，如果刚刚进入GETTING_SN状态，重置重试计数
                if (last_state_before_sn != G4_STATE_GETTING_SN) {
                    sn_retry_count = 0;
                }
                last_state_before_sn = G4_STATE_GETTING_SN;
                
                // 先检查响应结果
                if (at_result == 1) {
                    // 解析SN序列号
                    if (g4_parse_sn(response, g_g4_manager.sn, sizeof(g_g4_manager.sn))) {
                        // printf("4G Module SN: %s\r\n", g_g4_manager.sn);
                        // SN获取成功，重置重试计数，进入IDLE状态
                        sn_retry_count = 0;
                        g_g4_manager.retry_count = 0;
                        g_max_retry_reached = false;
                        g_g4_manager.state = G4_STATE_IDLE;
                        if (g_event_callback) {
                            g_event_callback(G4_EVENT_INIT_SUCCESS, NULL);
                        }
                    } else {
                        // SN解析失败，重试
                        sn_retry_count++;
                        // printf("4G Module SN parse failed, retry %d/3\r\n", sn_retry_count);
                        if (sn_retry_count >= 3) {
                            // 达到最大重试次数，放弃获取SN，进入IDLE状态
                            // printf("4G Module SN: Max retry reached, giving up\r\n");
                            memset(g_g4_manager.sn, 0, sizeof(g_g4_manager.sn));
                            sn_retry_count = 0;
                            g_g4_manager.retry_count = 0;
                            g_max_retry_reached = false;
                            g_g4_manager.state = G4_STATE_IDLE;
                            if (g_event_callback) {
                                g_event_callback(G4_EVENT_INIT_SUCCESS, NULL);
                            }
                        } else {
                            // 清除响应结果，重新尝试获取SN
                            g_at_response_result = 0;
                            memset(response, 0, sizeof(response));
                            g_g4_manager.waiting_response = false;
                        }
                    }
                } else if (at_result == -1) {
                    // AT命令错误，重试
                    sn_retry_count++;
                    // printf("AT+CFSN ERROR, retry %d/3\r\n", sn_retry_count);
                    if (sn_retry_count >= 3) {
                        // 达到最大重试次数，放弃获取SN，进入IDLE状态
                        // printf("4G Module SN: Max retry reached, giving up\r\n");
                        memset(g_g4_manager.sn, 0, sizeof(g_g4_manager.sn));
                        sn_retry_count = 0;
                        g_g4_manager.retry_count = 0;
                        g_max_retry_reached = false;
                        g_g4_manager.state = G4_STATE_IDLE;
                        if (g_event_callback) {
                            g_event_callback(G4_EVENT_INIT_SUCCESS, NULL);
                        }
                    } else {
                        // 清除响应结果，重新尝试获取SN
                        g_at_response_result = 0;
                        memset(response, 0, sizeof(response));
                        g_g4_manager.waiting_response = false;
                    }
                } else if (!g_g4_manager.waiting_response) {
                    // 查询模块SN序列号
                    g4_send_at_cmd_async("AT+CFSN", AT_TIMEOUT_MS, response, sizeof(response));
                    state_timeout = tick;
                } else {
                    // 正在等待响应，检查超时
                    uint32_t elapsed_ticks = (tick >= state_timeout) ? (tick - state_timeout) : (65535 - state_timeout + tick);
                    if (elapsed_ticks > 1000) {  // 10秒超时
                        sn_retry_count++;
                        // printf("AT+CFSN timeout, retry %d/3\r\n", sn_retry_count);
                        g_g4_manager.waiting_response = false;
                        if (sn_retry_count >= 3) {
                            // 达到最大重试次数，放弃获取SN，进入IDLE状态
                            // printf("4G Module SN: Max retry reached, giving up\r\n");
                            memset(g_g4_manager.sn, 0, sizeof(g_g4_manager.sn));
                            sn_retry_count = 0;
                            g_g4_manager.retry_count = 0;
                            g_max_retry_reached = false;
                            g_g4_manager.state = G4_STATE_IDLE;
                            if (g_event_callback) {
                                g_event_callback(G4_EVENT_INIT_SUCCESS, NULL);
                            }
                        } else {
                            // 清除响应结果，重新尝试获取SN
                            g_at_response_result = 0;
                            memset(response, 0, sizeof(response));
                        }
                    }
                }
            }
            break;
            
        case G4_STATE_CLOSING_BEFORE_DIAL:
            // 拨号前关闭已存在的连接
            if (at_result == 1) {
                // 关闭成功，开始拨号
                // printf("4G: Existing connection closed, starting dial...\r\n");
                // 清除响应结果，准备拨号
                g_at_response_result = 0;
                memset(response, 0, sizeof(response));
                // 发送拨号指令
                snprintf(g_at_cmd_buffer, sizeof(g_at_cmd_buffer), 
                         "AT+MIPCALL=1");
                g4_send_at_cmd_async(g_at_cmd_buffer, 30000, response, sizeof(response));
                g_g4_manager.state = G4_STATE_DIALING;
                state_timeout = tick;
            } else if (at_result == -1) {
                // 关闭失败，但继续尝试拨号（可能没有已存在的连接）
                // printf("4G: Close command failed (may be no existing connection), continuing dial...\r\n");
                // 清除响应结果，准备拨号
                g_at_response_result = 0;
                memset(response, 0, sizeof(response));
                // 发送拨号指令
                snprintf(g_at_cmd_buffer, sizeof(g_at_cmd_buffer), 
                         "AT+MIPCALL=1");
                g4_send_at_cmd_async(g_at_cmd_buffer, 30000, response, sizeof(response));
                g_g4_manager.state = G4_STATE_DIALING;
                state_timeout = tick;
            } else if (!g_g4_manager.waiting_response) {
                // 没有在等待响应，发送关闭命令
                char response[AT_RESPONSE_BUFFER_SIZE];
                g4_send_at_cmd_async("AT+MIPCALL=0", AT_TIMEOUT_MS, response, sizeof(response));
                state_timeout = tick;
            } else {
                // 正在等待响应，检查超时（10秒 = 1000个tick）
                uint32_t elapsed_ticks = (tick >= state_timeout) ? (tick - state_timeout) : (65535 - state_timeout + tick);
                if (elapsed_ticks > 1000) {  // 10秒超时
                    // printf("4G: Close command timeout, continuing dial anyway...\r\n");
                    g_g4_manager.waiting_response = false;
                    // 超时也继续拨号（可能没有已存在的连接）
                    g_at_response_result = 0;
                    memset(response, 0, sizeof(response));
                    // 发送拨号指令
                    snprintf(g_at_cmd_buffer, sizeof(g_at_cmd_buffer), 
                             "AT+MIPCALL=1");
                    g4_send_at_cmd_async(g_at_cmd_buffer, 30000, response, sizeof(response));
                    g_g4_manager.state = G4_STATE_DIALING;
                    state_timeout = tick;
                }
            }
            break;
            
        case G4_STATE_DIALING:
            // printf("G4_STATE_DIALING/n");
            if (at_result == 1) {
                // 打印响应内容用于调试
                // printf("AT+MIPCALL response: %s\r\n", response);
                
                // 检查是否获得IP地址
                if (g4_parse_ip_address(response, g_g4_manager.network_info.ip_address, 
                                       sizeof(g_g4_manager.network_info.ip_address))) {
                    // 拨号成功，获得IP
     //               printf("IP Address parsed: %s\r\n", g_g4_manager.network_info.ip_address);
                    g_g4_manager.network_info.is_connected = true;
                    g_g4_manager.state = G4_STATE_CONNECTED;
                    if (g_event_callback) {
                        g_event_callback(G4_EVENT_IP_ASSIGNED, g_g4_manager.network_info.ip_address);
                        g_event_callback(G4_EVENT_NETWORK_CONNECTED, NULL);
                    }
                } else {
                    // 收到OK但没有IP地址，检查响应中是否有 "+MIPCALL:" 指示连接成功
                    if (strstr(response, "+MIPCALL:") != NULL) {
                        // 有MIPCALL响应，但解析失败，打印调试信息
                        // printf("Found +MIPCALL: but IP parse failed, response: %s\r\n", response);
                    } else {
                        // 没有+MIPCALL响应，可能还在连接中
                        // printf("No +MIPCALL: in response, may still be connecting...\r\n");
                    }
                }
            } else if (at_result == -1) {
                // 拨号失败
                // printf("AT+MIPCALL ERROR\n");
                g_last_error_state = G4_STATE_DIALING;
                g_g4_manager.state = G4_STATE_ERROR;
                if (g_event_callback) {
                    g_event_callback(G4_EVENT_ERROR, NULL);
                }
            } else {
                // 正在等待响应，检查超时（30秒 = 3000个tick）
                uint32_t elapsed_ticks = (tick >= state_timeout) ? (tick - state_timeout) : (65535 - state_timeout + tick);
                if (elapsed_ticks > 3000) {  // 30秒超时
                    // printf("AT+MIPCALL timeout\n");
                    g_g4_manager.waiting_response = false;
                    g_last_error_state = G4_STATE_DIALING;
                    g_g4_manager.state = G4_STATE_ERROR;
                    if (g_event_callback) {
                        g_event_callback(G4_EVENT_ERROR, NULL);
                    }
                }
            }
            break;
            
        case G4_STATE_CONNECTED:
            // printf("G4_STATE_CONNECTED/n");
            // 已连接状态，保持连接
            break;
            
        case G4_STATE_DISCONNECTING:
            // printf("G4_STATE_DISCONNECTING/n");
            if (at_result == 1) {
                // 断开成功
                g_g4_manager.network_info.is_connected = false;
                memset(g_g4_manager.network_info.ip_address, 0, 
                      sizeof(g_g4_manager.network_info.ip_address));
                g_g4_manager.state = G4_STATE_IDLE;
                if (g_event_callback) {
                    g_event_callback(G4_EVENT_NETWORK_DISCONNECTED, NULL);
                }
            }
            break;
            
        case G4_STATE_ERROR:
            {
                // 错误状态，实现错误恢复逻辑
                static uint32_t error_retry_delay = 0;
                static bool error_retry_init = false;
                
                // 如果已达到最大重试次数，停止重试
                if (g_max_retry_reached) {
                    // 保持在ERROR状态，等待外部调用g4_manager_start()重新启动
                    // 不执行任何操作，避免无限循环
                    break;
                }
                
                // 初始化错误重试
                if (!error_retry_init) {
                    g_error_time = tick;
                    error_retry_delay = 0;
                    error_retry_init = true;
                    g_g4_manager.retry_count++;
                    // printf("4G Error occurred, retry count: %d\r\n", g_g4_manager.retry_count);
                    
                    // 检查是否达到最大重试次数（最多重试3次）
                    if (g_g4_manager.retry_count > 3) {
                        // printf("4G Error: Max retry count reached (%d), will restart after 60s\r\n", g_g4_manager.retry_count);
                        g_max_retry_reached = true;
                        error_retry_init = false;
                        if (g_event_callback) {
                            g_event_callback(G4_EVENT_ERROR, NULL);
                        }
                        // 保持在ERROR状态，MQTT模块会在60秒后重启4G
                        // 这里不直接重启，而是让MQTT模块统一处理重启逻辑
                        break;
                    }
                    
                    // 根据错误类型决定恢复策略
                    if (g_last_error_state == G4_STATE_INITIALIZING || 
                        g_last_error_state == G4_STATE_CHECKING_SIM) {
                        // 初始化或SIM卡检查失败，延迟5秒后重试
                        error_retry_delay = 300;  // 5秒 = 500个tick
                        // printf("4G Init/SIM error, will retry after 5s\r\n");
                    } else if (g_last_error_state == G4_STATE_CHECKING_SIGNAL ||
                               g_last_error_state == G4_STATE_CHECKING_NETWORK) {
                        // 信号或网络检查失败，延迟10秒后重试
                        error_retry_delay = 500;  // 10秒 = 1000个tick
                        // printf("4G Signal/Network error, will retry after 10s\r\n");
                    } else if (g_last_error_state == G4_STATE_GETTING_SN) {
                        // SN获取失败，延迟3秒后重试
                        error_retry_delay = 300;  // 3秒 = 300个tick
                        // printf("4G SN error, will retry after 3s\r\n");
                    } else if (g_last_error_state == G4_STATE_CLOSING_BEFORE_DIAL ||
                               g_last_error_state == G4_STATE_DIALING) {
                        // 关闭或拨号失败，延迟15秒后重试
                        error_retry_delay = 1000;  // 15秒 = 1000个tick
                        // printf("4G Close/Dial error, will retry after 15s\r\n");
                    } else {
                        // 未知错误，延迟10秒后重试
                        error_retry_delay =500;
                        // printf("4G Unknown error, will retry after 10s\r\n");
                    }
                }
                
                // 检查延迟时间是否到达
                uint32_t elapsed_ticks = (tick >= g_error_time) ? (tick - g_error_time) : (65535 - g_error_time + tick);
                if (elapsed_ticks >= error_retry_delay) {
                    // printf("4G Error: Retrying initialization... (retry %d/3)\r\n", g_g4_manager.retry_count);
                    // 重置错误重试标志
                    error_retry_init = false;
                    g_error_time = 0;
                    
                    // 根据错误前的状态决定恢复策略，从失败的状态重试
                    if (g_last_error_state == G4_STATE_INITIALIZING) {
                        // AT命令错误，从头开始（重新发送AT）
                        g_g4_manager.state = G4_STATE_INITIALIZING;
                        g_g4_manager.waiting_response = false;
                        // 清空网络信息
                        memset(&g_g4_manager.network_info, 0, sizeof(g4_network_info_t));
                    } else if (g_last_error_state == G4_STATE_CHECKING_SIM) {
                        // SIM卡检查错误，从SIM检查重试（AT+CPIN?）
                        g_g4_manager.state = G4_STATE_CHECKING_SIM;
                        g_g4_manager.waiting_response = false;
                        // 清空网络信息
                        memset(&g_g4_manager.network_info, 0, sizeof(g4_network_info_t));
                    } else if (g_last_error_state == G4_STATE_CHECKING_SIGNAL) {
                        // 信号检查错误，从信号检查重试（AT+CSQ?）
                        // SIM卡已经检查通过，不需要重新检查
                        g_g4_manager.state = G4_STATE_CHECKING_SIGNAL;
                        g_g4_manager.waiting_response = false;
                    } else if (g_last_error_state == G4_STATE_CHECKING_NETWORK) {
                        // 网络检查错误，从网络检查重试（AT+CGREG?）
                        // SIM卡和信号已经检查通过，不需要重新检查
                        g_g4_manager.state = G4_STATE_CHECKING_NETWORK;
                        g_g4_manager.waiting_response = false;
                    } else if (g_last_error_state == G4_STATE_GETTING_SN) {
                        // SN获取错误，从SN获取重试（AT+CFSN）
                        // 前面的检查已经通过，只需要重新获取SN
                        g_g4_manager.state = G4_STATE_GETTING_SN;
                        g_g4_manager.waiting_response = false;
                    } else if (g_last_error_state == G4_STATE_CLOSING_BEFORE_DIAL ||
                               g_last_error_state == G4_STATE_DIALING) {
                        // 关闭或拨号失败，重新检查网络后重试拨号
                        // 网络状态可能已变化，先检查网络状态
                        g_g4_manager.state = G4_STATE_CHECKING_NETWORK;
                        g_g4_manager.waiting_response = false;
                    } else {
                        // 未知错误，回到初始化状态
                        g_g4_manager.state = G4_STATE_INITIALIZING;
                        g_g4_manager.waiting_response = false;
                        // 清空网络信息
                        memset(&g_g4_manager.network_info, 0, sizeof(g4_network_info_t));
                    }
                }
            }
            break;
            
        default:
            break;
    }
}

bool g4_manager_start(void)
{
    if (g_g4_manager.state != G4_STATE_IDLE && 
        g_g4_manager.state != G4_STATE_ERROR) {
        return false;
    }
    
    // 请求执行电源开启序列（非阻塞，在g4_manager_process中执行）
    g4_request_power_sequence();
    
    // 重置错误状态和重试标志
    g_error_time = 0;
    g_last_error_state = G4_STATE_IDLE;
    g_max_retry_reached = false;  // 重置最大重试标志
    
    g_g4_manager.state = G4_STATE_INITIALIZING;
    g_g4_manager.retry_count = 0;  // 重置重试计数
    
    // printf("4G Manager: Starting initialization (retry count reset, power sequence requested)\r\n");
    
    return true;
}

bool g4_manager_connect()
{

    
    if (g_g4_manager.state != G4_STATE_IDLE) {
        return false;
    }
    
    // 先关闭已存在的连接，防止拨号失败
    // 即使没有已存在的连接，发送AT+MIPCALL=0也不会出错
    // printf("4G: Closing existing connection before dial...\r\n");
    char response[AT_RESPONSE_BUFFER_SIZE];
    g4_send_at_cmd_async("AT+MIPCALL=0", AT_TIMEOUT_MS, response, sizeof(response));
    
    // 进入关闭状态，等待关闭完成后再拨号
    g_g4_manager.state = G4_STATE_CLOSING_BEFORE_DIAL;
    
    return true;
}

void g4_manager_disconnect(void)
{
    if (g_g4_manager.state != G4_STATE_CONNECTED) {
        return;
    }
    
    char response[AT_RESPONSE_BUFFER_SIZE];
    g4_send_at_cmd_async("AT+MIPCALL=0", AT_TIMEOUT_MS, response, sizeof(response));
    
    g_g4_manager.state = G4_STATE_DISCONNECTING;
}

bool g4_manager_is_connected(void)
{
    return g_g4_manager.network_info.is_connected && 
           g_g4_manager.state == G4_STATE_CONNECTED;
}

void g4_manager_get_network_info(g4_network_info_t *info)
{
    if (info != NULL) {
        memcpy(info, &g_g4_manager.network_info, sizeof(g4_network_info_t));
    }
}

g4_state_t g4_manager_get_state(void)
{
    return g_g4_manager.state;
}

bool g4_manager_check_sim(void)
{
    char response[AT_RESPONSE_BUFFER_SIZE];
    if (g4_manager_send_at_cmd("AT+CPIN?", AT_TIMEOUT_MS, response, sizeof(response))) {
        return (strstr(response, "READY") != NULL);
    }
    return false;
}

uint8_t g4_manager_get_signal_strength(void)
{
    char response[AT_RESPONSE_BUFFER_SIZE];
    if (g4_manager_send_at_cmd("AT+CSQ?", AT_TIMEOUT_MS, response, sizeof(response))) {
        return g4_parse_signal_strength(response);
    }
    return 99;
}

uint8_t g4_manager_get_network_status(void)
{
    char response[AT_RESPONSE_BUFFER_SIZE];
    if (g4_manager_send_at_cmd("AT+CGREG?", AT_TIMEOUT_MS, response, sizeof(response))) {
        return g4_parse_network_status(response);
    }
    return 0;
}

bool g4_manager_send_at_cmd(const char *cmd, uint32_t timeout_ms, 
                            char *response, uint16_t response_size)
{
    if (cmd == NULL) {
        return false;
    }
    
    // 发送AT指令
    g4_send_at_cmd_async(cmd, timeout_ms, response, response_size);
    
    // 等待响应（简化版同步等待）
    uint32_t start_time = tick;
    while (g_g4_manager.waiting_response) {
        g4_manager_process();
        if ((tick - start_time) * 10 > timeout_ms) {
            break;
        }
    }
    
    return (g_at_response_result == 1);
}

bool g4_manager_get_sn(char *sn, uint16_t sn_size)
{
    if (sn == NULL || sn_size == 0) {
        return false;
    }
    
    // 检查SN是否已获取
    if (g_g4_manager.sn[0] == '\0') {
        return false;
    }
    
    // 复制SN
    strncpy(sn, g_g4_manager.sn, sn_size - 1);
    sn[sn_size - 1] = '\0';
    
    return true;
}

