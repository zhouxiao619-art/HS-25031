#ifndef SDK_ADV_CONFIG_H
#define SDK_ADV_CONFIG_H

// <<< Use Configuration Wizard in Context Menu >>>\n

// Xinc_ADV_config

// <o> XINCX_ADV_MODE  - RF Tx or Rx Mode
// <0=> TX Mode
// <1=> RX Mode
// <2=> TRX Mode
#ifndef XINCX_ADV_MODE
#define XINCX_ADV_MODE 1
#endif

// <o> XINCX_ADV_ADDR_L  - rf Address Set
#ifndef XINCX_ADV_ADDR_L
#define XINCX_ADV_ADDR_L 0x71917d6b//0xe7e7e7a4//0x71917d6b
#endif

// XINCX_ADV_ADDR_H  - rf Address Set
#ifndef XINCX_ADV_ADDR_H
#define XINCX_ADV_ADDR_H 0x00
#endif

// <o> XINCX_ADV_CHANNEL  - ADV Channel Set
// <2402=> ADV_CHANNEL_37
// <2426=> ADV_CHANNEL_38
// <2480=> ADV_CHANNEL_39

#ifndef XINCX_ADV_CHANNEL
#define XINCX_ADV_CHANNEL 2402
#endif

// <o> XINCX_RF_POWER  - rf Power Set
// <1=> -10dbm
// <2=> -9dbm
// <4=> -4dbm
// <6=> 0dbm
// <8=> 3dbm
// <9=> 5dbm
// <12=> 7dbm
// <14=> 8dbm
// <16=> 9dbm
// <19=> 10dbm
// <24=> 11dbm
// <30=> 12dbm
// <36=> 13dbm
#ifndef XINCX_POWER
#define XINCX_POWER 0x00E
#endif

// <o> XINCX_RF_NVIC_MODE - RF NVIC Mode

// <0=> Disable
// <1=> Enable
#ifndef XINCX_RF_ADV_NVIC_MODE
#define XINCX_RF_ADV_NVIC_MODE 1
#endif

// XINCX_RF_TX_ADDR_WIDTH  - RF Tx Addr Width
#ifndef XINCX_RF_TX_ADDR_WIDTH
#define XINCX_RF_TX_ADDR_WIDTH 4
#endif

//  XINCX_RF_TRANS_RATE  - RF Transmission Rate Config
#ifndef XINCX_RF_TRANS_RATE
#define XINCX_RF_TRANS_RATE 0x02
#endif

//  XINCX_RF_CRC_ENABLE  - RF CRC Enable
//==========================================================
#ifndef XINCX_RF_CRC_ENABLE
#define XINCX_RF_CRC_ENABLE 0
#endif

// XINCX_2_4G_CRC_BYTE  - 2.4g CRC Bytes Set
#ifndef XINCX_2_4G_CRC_BYTE
#define XINCX_2_4G_CRC_BYTE 0
#endif

// XINCX_ADV_FEATURE_PARAM  - ADV Feature Parameters
//==========================================================
// XINCX_ADV_LONG_PLD  - ADV Long Payload Feature
#ifndef XINCX_ADV_LONG_PLD
#define XINCX_ADV_LONG_PLD 1
#endif

// XINCX_ADV_FEC  - ADV FEC&Interleave Feature
#ifndef XINCX_ADV_FEC
#define XINCX_ADV_FEC 0
#endif

// XINCX_ADV_WHITEN  - ADV Whiten Feature
#ifndef XINCX_ADV_WHITEN
#define XINCX_ADV_WHITEN 0
#endif

// XINCX_ADV_DPL  - ADV Dynamic Payload Length Feature
#ifndef XINCX_ADV_DPL
#define XINCX_ADV_DPL 0
#endif
// XINCX_ADV_ACK_PAY  - 2.4g  Payload  on ACK
#ifndef XINCX_ADV_ACK_PAY
#define XINCX_ADV_ACK_PAY 0
#endif

// XINCX_ADV_DYN_ACK  - 2.4g  W_TX_PAYLOAD_NOACK Command
#ifndef XINCX_ADV_DYN_ACK
#define XINCX_ADV_DYN_ACK 0
#endif



// XINCX_PIPE_PIPE_RX_PAYLEN  - ADV Pipe Rx Payload Len
//==========================================================
// <o> XINCX_ADV_PIPE0_LEN  - ADV Pipe0 Rx Payload Len
#ifndef XINCX_ADV_PIPE0_LEN
#define XINCX_ADV_PIPE0_LEN 42
#endif

// XINCX_ADV_PIPE1_LEN  - ADV Pipe1 Rx Payload Len
#ifndef XINCX_ADV_PIPE1_LEN
#define XINCX_ADV_PIPE1_LEN 0
#endif

// XINCX_ADV_PIPE2_LEN  - ADV Pipe2 Rx Payload Len
#ifndef XINCX_ADV_PIPE2_LEN
#define XINCX_ADV_PIPE2_LEN 0
#endif

// XINCX_ADV_PIPE3_LEN  - ADV Pipe3 Rx Payload Len
#ifndef XINCX_ADV_PIPE3_LEN
#define XINCX_ADV_PIPE3_LEN 0
#endif

// XINCX_ADV_PIPE4_LEN  - ADV Pipe4 Rx Payload Len
#ifndef XINCX_ADV_PIPE4_LEN
#define XINCX_ADV_PIPE4_LEN 0
#endif

// XINCX_ADV_PIPE5_LEN  - ADV Pipe5 Rx Payload Len
#ifndef XINCX_ADV_PIPE5_LEN
#define XINCX_ADV_PIPE5_LEN 0
#endif

// XINC_ADV_MAC_ADDR
// <o> XINC_ADV_MAC_ADDR_0
#ifndef XINC_ADV_MAC_ADDR_0
#define XINC_ADV_MAC_ADDR_0 0xA8
#endif

// <o> XINC_ADV_MAC_ADDR_1
#ifndef XINC_ADV_MAC_ADDR_1
#define XINC_ADV_MAC_ADDR_1 0xa5
#endif

// <o> XINC_ADV_MAC_ADDR_2
#ifndef XINC_ADV_MAC_ADDR_2
#define XINC_ADV_MAC_ADDR_2 0xa4
#endif

// <o> XINC_ADV_MAC_ADDR_3
#ifndef XINC_ADV_MAC_ADDR_3
#define XINC_ADV_MAC_ADDR_3 0xa3
#endif

// <o> XINC_ADV_MAC_ADDR_4
#ifndef XINC_ADV_MAC_ADDR_4
#define XINC_ADV_MAC_ADDR_4 0xa2
#endif

// <o> XINC_ADV_MAC_ADDR_5
#ifndef XINC_ADV_MAC_ADDR_5
#define XINC_ADV_MAC_ADDR_5 0xc1
#endif

// <o>XIMCX_2_4G_HANDLER_NUMBER -Bluetooth handler bytes
// <0=> 1 bytes
// <1=> 2 bytes
// <2=> 3 bytes
#ifndef XOMCX_2_4G_PBT_HANDLER_NUMBER
#define XOMCX_2_4G_PBT_HANDLER_NUMBER 1
#endif

// <o> XINCX_2_4G_WHITEN_VALUE - Bluetooth whitening initial value
#ifndef XINCX_2_4G_PBT_WHITEN_VALUE
// <0x53=> ADV_CHANNEL_37
// <0x33=> ADV_CHANNEL_38
// <0x73=> ADV_CHANNEL_39
#define XINCX_2_4G_PBT_WHITEN_VALUE 0x53
#endif

// <o> XINCX_2_4G_CRC_INIT_VALUE - Initial Bluetooth CRC value
#ifndef XINCX_2_4G_PBT_CRC_INIT_VALUE
#define XINCX_2_4G_PBT_CRC_INIT_VALUE 0x555555
#endif

// <o> XINCX_2_4G_PBT_HL_OFFSET
// <0=>  0 bit
// <1=>  1 bit
// <2=>  2 bits
// <3=>  3 bits
// <4=>  4 bits
// <5=>  5 bits
// <6=>  6 bits
// <7=>  7 bits
// <8=>  8 bits
// <9=>  9 bits
// <10=> 10bits
// <11=> 11bits
// <12=> 12bits
// <13=> 13bits
// <14=> 14bits
// <15=> 15bits
// <16=> 16bits

#ifndef XINCX_2_4G_PBT_HL_OFFSET
#define XINCX_2_4G_PBT_HL_OFFSET 8
#endif  


// <<< end of configuration section >>>

#endif
