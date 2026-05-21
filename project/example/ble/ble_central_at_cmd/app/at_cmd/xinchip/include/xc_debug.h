#ifndef _XC_DEBUG_H_
#define _XC_DEBUG_H_

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief Print debug information through debug uart.
 */
#define xc_debug printf

/**
 * @brief Print hexadecimal data through debug uart.
 *
 * @param data - hexadecimal data.
 * @param len - the length of hexadecimal data.
 */
void xc_debug_hex(void *data, int len);


#ifdef __cplusplus
}
#endif

#endif/* _XC_DEBUG_H_ */

