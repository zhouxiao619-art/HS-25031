#ifndef _XC_BLE_H_
#define _XC_BLE_H_

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief BLE event types.
 */
enum BLE_EVENT_E
{
	BLE_EVENT_INIT = 0x20,
	BLE_EVENT_ADV_START,
	BLE_EVENT_ADV_STOP,
	BLE_EVENT_CONNECTED,
	BLE_EVENT_DISCONNECTED,
	BLE_EVENT_NTF_ENABLE,
	BLE_EVENT_NTF_DISABLE,
	BLE_EVENT_NTF_DATA
};


/**
 * @brief BLE event handler definition.
 *
 * @param event - BLE event id.
 * @param data - BLE event data.
 * @param len - the length of BLE event data.
 *
 * @return None.
 */
typedef int (*ble_event_callback_t)(uint32_t event, void *data, uint32_t len);


/**
 * @brief Register BLE callback.
 *
 * @param p_callback - callback function.
 *
 * @return XC_SUCCESS if successful.
 */
int xc_ble_register_callback(ble_event_callback_t p_callback);

/**
 * @brief Check if BLE is started.
 *
 * @return TRUE if started.
 */
int xc_ble_is_start(void);

/**
 * @brief Check if BLE is connected.
 *
 * @return TRUE if connected.
 */
int xc_ble_is_connected(void);

/**
 * @brief Send data through BLE.
 *
 * @param data - data to be sent.
 * @param bytes - the length of data.
 *
 * @return the length of data sent.
 */
int xc_ble_data_send(void *data, uint32_t bytes);

/**
 * @brief Get the MTU size of the BLE connection.
 *
 * @return the MTU size.
 */
int xc_ble_get_mtu_size(void);

/**
 * @brief Get BLE mac address.
 *
 * @param mac - buffer to store mac address.
 *
 * @return the mac address.
 */
uint8_t *xc_ble_get_mac(uint8_t *mac);

/**
 * @brief Get Slave mac address.
 *
 * @param mac - buffer to store mac address.
 *
 * @return the mac address.
 */
uint8_t *xc_ble_slave_mac(uint8_t *mac);

/**
 * @brief Get Scan mac address.
 *
 * @param mac - buffer to store mac address.
 *
 * @return the mac address.
 */
uint8_t *xc_ble_scan_mac(uint8_t *mac);
/**
 * @brief Disconnect BLE connection.
 *
 * @return XC_SUCCESS if successful.
 */
int xc_disconnect(void);


#ifdef __cplusplus
}
#endif

#endif/* _XC_BLE_H_ */

