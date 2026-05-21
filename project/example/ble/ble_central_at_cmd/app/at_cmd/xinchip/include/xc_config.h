#ifndef _XC_CONFIG_H_
#define _XC_CONFIG_H_

#ifdef __cplusplus
extern "C"
{
#endif
#include <stdio.h>
#include <stdint.h>

/**
 * @brief Configuration magic flag.
 */
#define CONFIG_MAGIC_FLAG 0x55

/**
 * @brief Configuration erase and write flag.
 */
#define CONFIG_ERASE_FLAG (0x01)
#define CONFIG_WRITE_FLAG (0x02)

/**
 * @brief Configuration structure.
 */
#pragma pack(push) // 1-byte alignment
#pragma pack(1)
  typedef struct
  {
    uint8_t magicflag;
    uint8_t debug_level;

    // BLE, 33 bytes
    uint8_t mac[6];
    uint8_t ble_name[27];

    // ADV PARAM, 33 bytes
    uint8_t adver_type;
    uint8_t adver_channel;
    uint8_t adver_data_len;
    uint8_t adver_data[26];
    uint16_t adver_min;
    uint16_t adver_max;

    // CONN PARAM, 8 bytes
    uint16_t conn_min;
    uint16_t conn_max;
    uint16_t conn_latency;
    uint16_t supervisionTO;

    // 8 bytes
    uint8_t uuid_server[2];
    uint8_t uuid_read[2];
    uint8_t uuid_write[2];
    uint8_t sleep_info; // enable & pin & lev
    int8_t txpower;

    // slave addr
    uint8_t slave_mac[6];
    uint8_t scan_mac[6];
    uint8_t con_sta;

    // UART
    uint32_t baudrate;
    uint8_t uart_send_delay;
    uint8_t reserved[6];
    uint8_t crc8;

  } XC_CONFIG_DATA;
#pragma pack(pop)

#if CONFIG_SUPPORT_CONFIG_FILE
  extern XC_CONFIG_DATA g_config_file;
#else
extern const XC_CONFIG_DATA g_config_file;
#endif

  /**
   * @brief Initialize configuration.
   *
   * @return XC_SUCCESS if successful.
   */
  int xc_config_init(void);

  /**
   * @brief Erase or write configuration.
   *
   * @param flag - Erase or write flag.
   */
  void xc_config_save(int flag);

  /**
   * @brief Clean configuration.
   */
  void xc_config_clean(void);

  /**
   * @brief Save configuration.
   *
   * @return XC_SUCCESS if successful.
   */
  int xc_config_direct_save(void);

#ifdef __cplusplus
}
#endif

#endif /* _XC_CONFIG_H_ */
