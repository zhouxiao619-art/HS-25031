#ifndef _XC_ATCMD_H_
#define _XC_ATCMD_H_

#ifdef __cplusplus
extern "C" {
#endif


/**
 * @brief AT command result.
 */
#define AT_RESULT_ERROR         (-1)
#define AT_RESULT_WRONG         (-2)
#define AT_RESULT_DENY          (-3)
#define AT_RESULT_OK            (0)
#define AT_RESULT_NONE	        (1)

/**
 * @brief AT command response.
 */
#define AT_RESPONSE_OK	        "+ok"
#define AT_RESPONSE_ERROR       "+ok=error"
#define AT_RESPONSE_WRONG	    "+ok=wrong"
#define AT_RESPONSE_DENY        "+ok=unsupport"
#define AT_RESPONSE_EOF         "\r\n\r\n"


/**
 * @brief AT command structure.
 */
typedef struct
{
	const char * name;
	int	(*func)(char *, int, char *, int);
	const char * doc;
} at_cmd_t;

/**
 * @brief AT command response function definition.
 *
 * @param data - AT command response data.
 * @param len - the length of AT command response data.
 *
 * @return None.
 */
typedef int (*at_rsp_func_t)(uint8_t *data, int len);


/**
 * @brief AT command process.
 *
 * @param data - AT command data.
 * @param len - the length of AT command data.
 * @param rsp - buffer to store AT command response.
 * @param rsp_buf_len - the size of buffer to store AT command response.
 *
 * @return AT command result.
 */
int xc_at_process_cmd(uint8_t *data, int len, char *rsp, int rsp_buf_len);

/**
 * @brief AT command execute.
 *
 * @param data - AT command data.
 * @param len - the length of AT command data.
 * @param rsp_func - response function.
 *
 * @return XC_SUCCESS if successful.
 */
int xc_at_data_handle(uint8_t *data, int len, at_rsp_func_t rsp_func);


#ifdef __cplusplus
}
#endif

#endif/* _XC_ATCMD_H_ */

