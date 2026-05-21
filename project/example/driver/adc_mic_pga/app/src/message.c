/*!
 * \file      key.c
 *
 * \brief     Target key implementation
 *
 * \copyright Revised BSD License, see section \ref LICENSE.
 *
 * \code
 *
 *            _  __ _       ________    _     
 *           | |/ /(_)___  / ____/ /_  (_)___ 
 *           |   // / __ \/ /   / __ \/ / __ \
 *          /   |/ / / / / /___/ / / / / /_/ /
 *         /_/|_/_/_/ /_/\____/_/ /_/_/ .___/ 
 *                                   /_/      
 *           (C) 2022-2025 XinChip
 *
 * \endcode
 *
 * \author     ( XinChip ) Alex-J
 *
 * \author     ( XinChip )
 */

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
#include "message.h"
#include "xc6xxx.h"

/*------------------------------------------------------------------------------------
	                                    Macros
 -------------------------------------------------------------------------------------*/
#define MESSAGE_MAX		40


#define MSG_ADD_MAX(msg)		(msg >= MESSAGE_MAX) ? (MESSAGE_MAX) : (msg+1)
#define MSG_REDUCE_MIN(msg)		(msg) ? (msg - 1) : 0
#define MSG_LOOP_MAX_MIN(msg)	(msg >= MESSAGE_MAX) ? (0) : (msg)


/*------------------------------------------------------------------------------------
	                                 Global Variables
 -------------------------------------------------------------------------------------*/
uint16_t message_buff[MESSAGE_MAX] = {0};
volatile uint16_t message_in_count = 0;
volatile uint16_t message_out_index = 0;
/*------------------------------------------------------------------------------------
	                                  Func Prototype
 -------------------------------------------------------------------------------------*/
 
/*------------------------------------------------------------------------------------
	                                    Functions
 -------------------------------------------------------------------------------------*/
/**
 * @brief       app_key_message_send
 * @details     key msg send 
 * @param       void 
 * @retval      void 	
 */
void app_key_message_send(uint16_t msg)
{
	if (message_in_count >= MESSAGE_MAX )
	{
		return;
	}
		
	for(uint8_t i = 0; i < MESSAGE_MAX ; i++)
	{
		if (message_buff[i] == 0)
		{
			message_buff[i] = msg;
			message_in_count++;
			break;
		}
	}
}

/**
 * @brief       app_key_message_get
 * @details     get key msg  
 * @param       void 
 * @retval      void 	
 */
uint16_t app_key_message_get(void)
{
	uint16_t msg = 0;
	
	if (!message_in_count)
	{
		message_out_index = 0;
		return msg;
	}
	
	for(uint8_t i = 0; i < MESSAGE_MAX ; i++)
	{
		if (message_buff[message_out_index])
		{
			msg = message_buff[message_out_index];
			message_buff[message_out_index] = 0;
			message_out_index = MSG_ADD_MAX(message_out_index);
			message_out_index = MSG_LOOP_MAX_MIN(message_out_index);
			message_in_count = MSG_REDUCE_MIN(message_in_count);
			break;
		}
		message_out_index = MSG_ADD_MAX(message_out_index);
		message_out_index = MSG_LOOP_MAX_MIN(message_out_index);
	}

	return msg;
}

/**
 * @brief       app_key_message_clr
 * @details     clear key msg 
 * @param       void 
 * @retval      void 	
 */
void app_key_message_clr(void)
{
	memset(message_buff,0x00,MESSAGE_MAX);
	message_in_count = 0;
}
