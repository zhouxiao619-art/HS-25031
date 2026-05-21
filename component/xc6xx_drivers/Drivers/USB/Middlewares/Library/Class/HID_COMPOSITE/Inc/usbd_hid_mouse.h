/*!
 * \file      usbd_hid.h
 *
 * \brief     This file provides the HID core functions.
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
 * \author     MCD Application Team
 *
 * \author     ( XinChip ) Alex-J
 *
 */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USB_HID_MOUSE_H
#define __USB_HID_MOUSE_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include  "usbd_ioreq.h"



/** @defgroup USBD_HID
  * @brief This file is the Header file for usbd_hid.c
  * @{
  */


/** @defgroup USBD_HID_Exported_Defines
  * @{
  */
#ifndef HID_MOUSE_EPIN_ADDR
#define HID_MOUSE_EPIN_ADDR                              0x81U
#endif /* HID_EPIN_ADDR */
#define HID_MOUSE_EPIN_SIZE                              0x04U

#define USB_HID_MOUSE_CONFIG_DESC_SIZ                    34U
#define USB_HID_MOUSE_DESC_SIZ                           9U
#define HID_MOUSE_REPORT_DESC_SIZE                       74U

#define HID_MOUSE_DESCRIPTOR_TYPE                        0x21U
#define HID_MOUSE_REPORT_DESC                            0x22U

#ifndef HID_MOUSE_HS_BINTERVAL
#define HID_MOUSE_HS_BINTERVAL                           0x07U
#endif /* HID_HS_BINTERVAL */

#ifndef HID_MOUSE_FS_BINTERVAL
#define HID_MOUSE_FS_BINTERVAL                           0x01U
#endif /* HID_FS_BINTERVAL */

#define HID_MOUSE_REQ_SET_PROTOCOL                       0x0BU
#define HID_MOUSE_REQ_GET_PROTOCOL                       0x03U

#define HID_MOUSE_REQ_SET_IDLE                           0x0AU
#define HID_MOUSE_REQ_GET_IDLE                           0x02U

#define HID_MOUSE_REQ_SET_REPORT                         0x09U
#define HID_MOUSE_REQ_GET_REPORT                         0x01U

#ifndef HID_MOUSE_EP0_SET_REPORT_BUF_SIZE
#define HID_MOUSE_EP0_SET_REPORT_BUF_SIZE                0x10U
#endif /* HID_MOUSE_EP0_SET_REPORT_BUF_SIZE */

#ifndef HID_MOUSE_EP0_GET_REPORT_BUF_SIZE
#define HID_MOUSE_EP0_GET_REPORT_BUF_SIZE                0x10U
#endif /* HID_MOUSE_EP0_GET_REPORT_BUF_SIZE */

/**
  * @}
  */


/** @defgroup USBD_CORE_Exported_TypesDefinitions
  * @{
  */
typedef enum
{
  MOUSE_HID_IDLE = 0,
  MOUSE_HID_BUSY,
} HID_Mouse_StateTypeDef;


typedef struct
{
  uint8_t EP0_ReportBuff[HID_MOUSE_EP0_SET_REPORT_BUF_SIZE];
  uint8_t EP0_ReportLen;
  uint32_t Protocol;
  uint32_t IdleState;
  uint32_t AltSetting;
  HID_Mouse_StateTypeDef state;
} USBD_HID_Mouse_HandleTypeDef;

/*
 * HID Class specification version 1.1
 * 6.2.1 HID Descriptor
 */

typedef struct
{
  uint8_t           bLength;
  uint8_t           bDescriptorType;
  uint16_t          bcdHID;
  uint8_t           bCountryCode;
  uint8_t           bNumDescriptors;
  uint8_t           bHIDDescriptorType;
  uint16_t          wItemLength;
} __PACKED USBD_HID_MouseDescTypeDef;

/**
  * @}
  */



/** @defgroup USBD_CORE_Exported_Macros
  * @{
  */

/**
  * @}
  */

/** @defgroup USBD_CORE_Exported_Variables
  * @{
  */

extern USBD_ClassTypeDef USBD_HID_MOUSE;
#define USBD_HID_MOUSE_CLASS &USBD_HID_MOUSE
/**
  * @}
  */

/** @defgroup USB_CORE_Exported_Functions
  * @{
  */
uint8_t USBD_HID_Mouse_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report, uint16_t len);
uint32_t USBD_HID_GetPollingInterval(USBD_HandleTypeDef *pdev);
uint8_t USBD_HID_Mouse_FirstSendReport(USBD_HandleTypeDef *pdev, uint8_t *report, uint16_t len);
/**
  * @}
  */

#ifdef __cplusplus
}
#endif

#endif  /* __USB_HID_H */
/**
  * @}
  */

/**
  * @}
  */

