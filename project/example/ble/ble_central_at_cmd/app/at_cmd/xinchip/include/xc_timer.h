#ifndef _XC_TIMER_H_
#define _XC_TIMER_H_

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief Timer definition.
 */
#define TIMER_ID_0 0
#define TIMER_ID_1 1
#define TIMER_ID_2 2

  /**
   * @brief Timer callback function definition.
   */
  typedef void (*timer_callback_t)(void);

  /**
   * @brief Create a hardware timer.
   *
   * @param timer_id - timer is, such as: TIMER_ID_xx.
   * @param period_us - the period of timer, in microseconds.
   * @param p_callback - timer callback function pointer.
   *
   * @return XC_SUCCESS if successful.
   */
  int xc_timer_create(uint32_t timer_id, uint32_t period_us, timer_callback_t p_callback);

  /**
   * @brief Delete timer.
   *
   * @param timer_id - timer is, such as: TIMER_ID_xx.
   */
  void xc_timer_delete(uint32_t timer_id);

#ifdef __cplusplus
}
#endif

#endif /* _XC_TIMER_H_ */
