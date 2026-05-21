
/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __USB_HID_KEYBOARD_H
#define __USB_HID_KEYBOARD_H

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
#ifndef HID_KEYBOARD_EPIN_ADDR
#define HID_KEYBOARD_EPIN_ADDR                     0x82U
#endif /* HID_EPIN_ADDR */
#define HID_KEYBOARD_EPIN_SIZE                     0x08U

#ifndef HID_KEYBOARD_EPOUT_ADDR
#define HID_KEYBOARD_EPOUT_ADDR                    0x02U
#endif /* HID_EPIN_ADDR */
#define HID_KEYBOARD_EPOUT_SIZE                    0x01U

#define USB_HID_KEYBOARD_CONFIG_DESC_SIZ           41U
#define USB_HID_KEYBOARD_DESC_SIZ                  9U
#define HID_KEYBOARD_REPORT_DESC_SIZE              63U

#define HID_KEYBOARD_DESCRIPTOR_TYPE               0x21U
#define HID_KEYBOARD_REPORT_DESC                   0x22U

#ifndef HID_KEYBOARD_HS_BINTERVAL
#define HID_KEYBOARD_HS_BINTERVAL                  0x07U
#endif /* HID_HS_BINTERVAL */

#ifndef HID_KEYBOARD_FS_BINTERVAL
#define HID_KEYBOARD_FS_BINTERVAL                  0x0AU
#endif /* HID_FS_BINTERVAL */

#ifndef USBD_KEYBOARD_OUTREPORT_BUF_SIZE
#define USBD_KEYBOARD_OUTREPORT_BUF_SIZE           0x02U
#endif /* USBD_KEYBOARD_OUTREPORT_BUF_SIZE */

#define HID_KEYBOARD_REQ_SET_PROTOCOL              0x0BU
#define HID_KEYBOARD_REQ_GET_PROTOCOL              0x03U

#define HID_KEYBOARD_REQ_SET_IDLE                  0x0AU
#define HID_KEYBOARD_REQ_GET_IDLE                  0x02U

#define HID_KEYBOARD_REQ_SET_REPORT                0x09U
#define HID_KEYBOARD_REQ_GET_REPORT                0x01U

#ifndef HID_KEYBOARD_EP0_SET_REPORT_BUF_SIZE
#define HID_KEYBOARD_EP0_SET_REPORT_BUF_SIZE       0x10U
#endif /* HID_KEYBOARD_EP0_SET_REPORT_BUF_SIZE */

#ifndef HID_KEYBOARD_EP0_GET_REPORT_BUF_SIZE
#define HID_KEYBOARD_EP0_GET_REPORT_BUF_SIZE       0x10U
#endif /* HID_KEYBOARD_EP0_GET_REPORT_BUF_SIZE */

/**
  * @}
  */


/** @defgroup USBD_CORE_Exported_TypesDefinitions
  * @{
  */
typedef enum
{
  KEYBOARD_HID_IDLE = 0,
  KEYBOARD_HID_BUSY,
} HID_Keyboard_StateTypeDef;


typedef struct
{
  uint8_t EP0_ReportBuff[HID_KEYBOARD_EP0_SET_REPORT_BUF_SIZE];
  uint8_t EP0_ReportLen;
  uint8_t Report_buf[USBD_KEYBOARD_OUTREPORT_BUF_SIZE];
  uint32_t Protocol;
  uint32_t IdleState;
  uint32_t AltSetting;
  HID_Keyboard_StateTypeDef state;
} USBD_HID_Keyboard_HandleTypeDef;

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
} __PACKED USBD_HID_KeyboardDescTypeDef;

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

extern USBD_ClassTypeDef USBD_HID_KEYBOARD;
#define USBD_HID_KEYBOARD_CLASS &USBD_HID_KEYBOARD
/**
  * @}
  */

/** @defgroup USB_CORE_Exported_Functions
  * @{
  */
uint8_t USBD_HID_Keyboard_SendReport(USBD_HandleTypeDef *pdev, uint8_t *report, uint16_t len);
uint32_t USBD_HID_GetPollingInterval(USBD_HandleTypeDef *pdev);
uint8_t USBD_HID_Keyboard_FirstSendReport(USBD_HandleTypeDef *pdev, uint8_t *report, uint16_t len);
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

