#ifndef _XC_SYS_H_
#define _XC_SYS_H_

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief System deep-sleep GPIO wake-up level.
 */
#define SYS_DEEPSLEEP_GPIO_WAKE_LOW_LEVEL 0
#define SYS_DEEPSLEEP_GPIO_WAKE_HIGH_LEVEL 1

  /**
   * @brief System event types.
   */
  enum SYS_EVENT_E
  {
    SYS_EVENT_REBOOT = 0
  };

  /**
   * @brief System event handler definition.
   *
   * @param event_id - system event id.
   * @param param - system event data.
   *
   * @return None.
   */
  typedef int (*sys_event_callback_t)(uint32_t event_id, void *param);

  /**
   * @brief Initialize system.
   *
   * @return XC_SUCCESS if successful.
   */
  int xc_sys_init(void);

  /**
   * @brief Register system callback.
   *
   * @param p_callback - callback function.
   *
   * @return XC_SUCCESS if successful.
   */
  int xc_sys_register_event(sys_event_callback_t p_callback);

  /**
   * @brief Get SDK version.
   *
   * @return SDK version.
   */
  const char *xc_sys_get_sdk_version(void);

  /**
   * @brief Get system time.
   *
   * @return the time from system startup, in milliseconds.
   */
  uint32_t xc_sys_get_time(void);

  /**
   * @brief System reset.
   */
  void xc_sys_reset(void);

  /**
   * @brief Block for a while.
   *
   * @param us - wait time, in microseconds.
   */
  void xc_sys_wait_us(uint32_t us);

  /**
   * @brief Enter deep-sleep and configure wake-up GPIO.
   *
   * @param wake_gpio - wake-up gpio id.
   * @param wake_level - wake-up level.
   */
  void xc_sys_enter_deepsleep(int wake_gpio, int wake_level);

#ifdef __cplusplus
}
#endif

#endif /* _XC_SYS_H_ */
