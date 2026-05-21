#ifndef __RF_COMPATIBLE_NORMAL__
#define __RF_COMPATIBLE_NORMAL__
#include "rf_config.h"
#include "xc6xxx_rf_2_4g.h"
#include "xc_software_crc.h"
#include <stdint.h>

#define RF_ADDR_LEN             XINCX_RF_TX_ADDR_WIDTH // 5U
#define RF_RECV_EXTEN_LEN       3U
#define RF_MAX_RECV_LEN         60U
#define RF_CRC_INIT_VALUE       0xFFFF
#define PANCHIP_WHITEN_INIT_VAL (0x7F)

extern uint16_t rf_addr_crc;
extern uint8_t panchip_addr_whiten;
extern uint8_t addr_buff[5];

void rf_addr_map(uint8_t *addr_buff);
uint16_t rf_get_addr_crc(void);
uint8_t rf_recv_addr(void);
void rf_compatible_config(void);
uint32_t rf_rx_normal_manage(void);
uint32_t rf_tx_normal_manage(uint8_t *buff, uint8_t length);

#endif //__RF_COMPATIBLE_NORMAL__
