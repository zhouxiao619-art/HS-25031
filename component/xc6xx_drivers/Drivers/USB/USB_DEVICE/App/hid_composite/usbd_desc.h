/*!
 * \file      usbd_desc.h
 *
 * \brief     Target the USB device descriptors implementation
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

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USBD_DESC__C__
#define __USBD_DESC__C__

#ifdef __cplusplus
 extern "C" {
#endif

/*-----------------------------------------------------------------------------------
	                               INCLUDE HEADE FILES
 ------------------------------------------------------------------------------------*/
 #include "usbd_def.h"

/*------------------------------------------------------------------------------------
	                                    Macros
 -------------------------------------------------------------------------------------*/
/** @defgroup USBD_DESC_Exported_Constants USBD_DESC_Exported_Constants
  * @brief Constants.
  * @{
  */
#define  VID_VAL                     0x0483
#define  LANG_ID_STR                 1033
#define  PID_FS_VAL                  0x572a//0x572a //  0xdf11

#define  DEVICE_ID1                  0x20860000
#define  DEVICE_ID2                  0x5330
#define  DEVICE_ID3                  0x6336

#define  DEV_CLASS                   0x00
#define  DEV_SUB_CLASS               0x00
#define  DEV_PROTOCOL                0x00

#define  USB_SIZ_STRING_SERIAL       0x1A
/**
  * @}
  */

/*------------------------------------------------------------------------------------
	                                 Global Variables
 -------------------------------------------------------------------------------------*/
/** Descriptor for the Usb device. */
extern USBD_DescriptorsTypeDef FS_Desc;

/**
  * @}
  */

#ifdef __cplusplus
}
#endif

#endif /* __USBD_DESC__C__ */

