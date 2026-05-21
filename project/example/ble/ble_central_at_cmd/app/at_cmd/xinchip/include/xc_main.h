#ifndef _XC_MAIN_H_
#define _XC_MAIN_H_

#ifdef __cplusplus
extern "C"
{
#endif

/**
 * @brief SDK feature definition.
 */
#define CONFIG_SUPPORT_FLASH 1
#define CONFIG_SUPPORT_CONFIG_FILE 1
#define CONFIG_SUPPORT_SECUKEY 1
#define CONFIG_SUPPORT_GPIO 1
#define CONFIG_SUPPORT_POWERSAVE 1
#define CONFIG_SUPPORT_DEEPSLEEP 1

  /**
   * @brief SDK Initialize.
   */
  void xc_main_init(void);

  /**
   * @brief SDK entrance.
   */
  void xc_main_start(void);

  /**
   * @brief SDK main task, need call continuously.
   */
  void xc_main_run(void);

#ifdef __cplusplus
}
#endif

#endif /* _XC_MAIN_H_ */
