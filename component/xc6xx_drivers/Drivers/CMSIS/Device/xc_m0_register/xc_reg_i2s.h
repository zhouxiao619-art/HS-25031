#ifndef _XC_REG_I2S_H_
#define _XC_REG_I2S_H_

#include <stdint.h>

#define XC_REG_I2S_BASE_ADDR 0x40011800

#define XC_REG_I2S_DECODING_MASK 0x0000003F

/**
 * @brief I2S_TRANS_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     00           I2S_ENABLE   0
 * </pre>
 */
#define I2S_TRANS_EN_REG    (*(volatile uint32_t *)(0x40011800))
#define I2S_TRANS_EN_ADDR   0x40011800
#define I2S_TRANS_EN_OFFSET 0x00000000
#define I2S_TRANS_EN_INDEX  0x00000000

__INLINE uint32_t i2s_trans_en_get(void)
{
    return I2S_TRANS_EN_REG;
}

__INLINE void i2s_trans_en_set(uint32_t value)
{
    I2S_TRANS_EN_REG = value;
}

// field definitions
#define I2S_ENABLE_BIT    0x00000001
#define I2S_ENABLE_POS    0

#define I2S_ENABLE_RST    0x0

__INLINE uint8_t i2s_trans_en_i2s_enable_getf(void)
{
    uint32_t localVal = I2S_TRANS_EN_REG;
    ASSERT_ERR((localVal & ~0x00000001) == 0);
    return (localVal >> 0);
}

__INLINE void i2s_trans_en_i2s_enable_setf(uint8_t i2senable)
{
    ASSERT_ERR(((i2senable << 0) & ~0x00000001) == 0);
    I2S_TRANS_EN_REG = i2senable << 0;
}

/**
 * @brief I2S_CONFIG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     25        EDGE_TRANSFER   0
 *     24       DATA_EXTENTION   0
 *     21          I2S_CH1TXRX   0
 *     20          I2S_CH0TXRX   0
 *     17            I2S_CH1EN   0
 *     16            I2S_CH0EN   0
 *  14:12      SLOT_RESOLUTION   0x0
 *  06:04           SLOT_WIDTH   0x0
 * </pre>
 */
#define I2S_CONFIG_REG    (*(volatile uint32_t *)(0x40011804))
#define I2S_CONFIG_ADDR   0x40011804
#define I2S_CONFIG_OFFSET 0x00000004
#define I2S_CONFIG_INDEX  0x00000001

__INLINE uint32_t i2s_config_get(void)
{
    return I2S_CONFIG_REG;
}

__INLINE void i2s_config_set(uint32_t value)
{
    I2S_CONFIG_REG = value;
}

// field definitions
#define EDGE_TRANSFER_BIT      0x02000000
#define EDGE_TRANSFER_POS      25
#define DATA_EXTENTION_BIT     0x01000000
#define DATA_EXTENTION_POS     24
#define I2S_CH1TXRX_BIT        0x00200000
#define I2S_CH1TXRX_POS        21
#define I2S_CH0TXRX_BIT        0x00100000
#define I2S_CH0TXRX_POS        20
#define I2S_CH1EN_BIT          0x00020000
#define I2S_CH1EN_POS          17
#define I2S_CH0EN_BIT          0x00010000
#define I2S_CH0EN_POS          16
#define SLOT_RESOLUTION_MASK   0x00007000
#define SLOT_RESOLUTION_LSB    12
#define SLOT_RESOLUTION_WIDTH  0x00000003
#define SLOT_WIDTH_MASK        0x00000070
#define SLOT_WIDTH_LSB         4
#define SLOT_WIDTH_WIDTH       0x00000003

#define EDGE_TRANSFER_RST      0x0
#define DATA_EXTENTION_RST     0x0
#define I2S_CH1TXRX_RST        0x0
#define I2S_CH0TXRX_RST        0x0
#define I2S_CH1EN_RST          0x0
#define I2S_CH0EN_RST          0x0
#define SLOT_RESOLUTION_RST    0x0
#define SLOT_WIDTH_RST         0x0

__INLINE void i2s_config_pack(uint8_t edgetransfer, uint8_t dataextention, uint8_t i2sch1txrx, uint8_t i2sch0txrx, uint8_t i2sch1en, uint8_t i2sch0en, uint8_t slotresolution, uint8_t slotwidth)
{
    ASSERT_ERR(((edgetransfer << 25) & ~0x02000000) == 0);
    ASSERT_ERR(((dataextention << 24) & ~0x01000000) == 0);
    ASSERT_ERR(((i2sch1txrx << 21) & ~0x00200000) == 0);
    ASSERT_ERR(((i2sch0txrx << 20) & ~0x00100000) == 0);
    ASSERT_ERR(((i2sch1en << 17) & ~0x00020000) == 0);
    ASSERT_ERR(((i2sch0en << 16) & ~0x00010000) == 0);
    ASSERT_ERR(((slotresolution << 12) & ~0x00007000) == 0);
    ASSERT_ERR(((slotwidth << 4) & ~0x00000070) == 0);
    I2S_CONFIG_REG =  (edgetransfer << 25) | (dataextention << 24) | (i2sch1txrx << 21) | (i2sch0txrx << 20) | (i2sch1en << 17) | (i2sch0en << 16) | (slotresolution << 12) | (slotwidth << 4);
}

__INLINE void i2s_config_unpack(uint8_t* edgetransfer, uint8_t* dataextention, uint8_t* i2sch1txrx, uint8_t* i2sch0txrx, uint8_t* i2sch1en, uint8_t* i2sch0en, uint8_t* slotresolution, uint8_t* slotwidth)
{
    uint32_t localVal = I2S_CONFIG_REG;

    *edgetransfer = (localVal & 0x02000000) >> 25;
    *dataextention = (localVal & 0x01000000) >> 24;
    *i2sch1txrx = (localVal & 0x00200000) >> 21;
    *i2sch0txrx = (localVal & 0x00100000) >> 20;
    *i2sch1en = (localVal & 0x00020000) >> 17;
    *i2sch0en = (localVal & 0x00010000) >> 16;
    *slotresolution = (localVal & 0x00007000) >> 12;
    *slotwidth = (localVal & 0x00000070) >> 4;
}

__INLINE uint8_t i2s_config_edge_transfer_getf(void)
{
    uint32_t localVal = I2S_CONFIG_REG;
    return ((localVal & 0x02000000) >> 25);
}

__INLINE void i2s_config_edge_transfer_setf(uint8_t edgetransfer)
{
    ASSERT_ERR(((edgetransfer << 25) & ~0x02000000) == 0);
    I2S_CONFIG_REG = (I2S_CONFIG_REG & ~0x02000000) | (edgetransfer << 25);
}

__INLINE uint8_t i2s_config_data_extention_getf(void)
{
    uint32_t localVal = I2S_CONFIG_REG;
    return ((localVal & 0x01000000) >> 24);
}

__INLINE void i2s_config_data_extention_setf(uint8_t dataextention)
{
    ASSERT_ERR(((dataextention << 24) & ~0x01000000) == 0);
    I2S_CONFIG_REG = (I2S_CONFIG_REG & ~0x01000000) | (dataextention << 24);
}

__INLINE uint8_t i2s_config_i2s_ch1txrx_getf(void)
{
    uint32_t localVal = I2S_CONFIG_REG;
    return ((localVal & 0x00200000) >> 21);
}

__INLINE void i2s_config_i2s_ch1txrx_setf(uint8_t i2sch1txrx)
{
    ASSERT_ERR(((i2sch1txrx << 21) & ~0x00200000) == 0);
    I2S_CONFIG_REG = (I2S_CONFIG_REG & ~0x00200000) | (i2sch1txrx << 21);
}

__INLINE uint8_t i2s_config_i2s_ch0txrx_getf(void)
{
    uint32_t localVal = I2S_CONFIG_REG;
    return ((localVal & 0x00100000) >> 20);
}

__INLINE void i2s_config_i2s_ch0txrx_setf(uint8_t i2sch0txrx)
{
    ASSERT_ERR(((i2sch0txrx << 20) & ~0x00100000) == 0);
    I2S_CONFIG_REG = (I2S_CONFIG_REG & ~0x00100000) | (i2sch0txrx << 20);
}

__INLINE uint8_t i2s_config_i2s_ch1en_getf(void)
{
    uint32_t localVal = I2S_CONFIG_REG;
    return ((localVal & 0x00020000) >> 17);
}

__INLINE void i2s_config_i2s_ch1en_setf(uint8_t i2sch1en)
{
    ASSERT_ERR(((i2sch1en << 17) & ~0x00020000) == 0);
    I2S_CONFIG_REG = (I2S_CONFIG_REG & ~0x00020000) | (i2sch1en << 17);
}

__INLINE uint8_t i2s_config_i2s_ch0en_getf(void)
{
    uint32_t localVal = I2S_CONFIG_REG;
    return ((localVal & 0x00010000) >> 16);
}

__INLINE void i2s_config_i2s_ch0en_setf(uint8_t i2sch0en)
{
    ASSERT_ERR(((i2sch0en << 16) & ~0x00010000) == 0);
    I2S_CONFIG_REG = (I2S_CONFIG_REG & ~0x00010000) | (i2sch0en << 16);
}

__INLINE uint8_t i2s_config_slot_resolution_getf(void)
{
    uint32_t localVal = I2S_CONFIG_REG;
    return ((localVal & 0x00007000) >> 12);
}

__INLINE void i2s_config_slot_resolution_setf(uint8_t slotresolution)
{
    ASSERT_ERR(((slotresolution << 12) & ~0x00007000) == 0);
    I2S_CONFIG_REG = (I2S_CONFIG_REG & ~0x00007000) | (slotresolution << 12);
}

__INLINE uint8_t i2s_config_slot_width_getf(void)
{
    uint32_t localVal = I2S_CONFIG_REG;
    return ((localVal & 0x00000070) >> 4);
}

__INLINE void i2s_config_slot_width_setf(uint8_t slotwidth)
{
    ASSERT_ERR(((slotwidth << 4) & ~0x00000070) == 0);
    I2S_CONFIG_REG = (I2S_CONFIG_REG & ~0x00000070) | (slotwidth << 4);
}

/**
 * @brief I2S_CLOCK_GEN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     08          SCLK_ENABLE   0
 *     04      WS_POLARITY_I2S   0
 *  03:02            WS_FORMAT   0x0
 *     01        SCLK_POLARITY   0
 *     00             MASTEREN   0
 * </pre>
 */
#define I2S_CLOCK_GEN_REG    (*(volatile uint32_t *)(0x40011808))
#define I2S_CLOCK_GEN_ADDR   0x40011808
#define I2S_CLOCK_GEN_OFFSET 0x00000008
#define I2S_CLOCK_GEN_INDEX  0x00000002

__INLINE uint32_t i2s_clock_gen_get(void)
{
    return I2S_CLOCK_GEN_REG;
}

__INLINE void i2s_clock_gen_set(uint32_t value)
{
    I2S_CLOCK_GEN_REG = value;
}

// field definitions
#define SCLK_ENABLE_BIT        0x00000100
#define SCLK_ENABLE_POS        8
#define WS_POLARITY_I2S_BIT    0x00000010
#define WS_POLARITY_I2S_POS    4
#define WS_FORMAT_MASK         0x0000000C
#define WS_FORMAT_LSB          2
#define WS_FORMAT_WIDTH        0x00000002
#define SCLK_POLARITY_BIT      0x00000002
#define SCLK_POLARITY_POS      1
#define MASTEREN_BIT           0x00000001
#define MASTEREN_POS           0

#define SCLK_ENABLE_RST        0x0
#define WS_POLARITY_I2S_RST    0x0
#define WS_FORMAT_RST          0x0
#define SCLK_POLARITY_RST      0x0
#define MASTEREN_RST           0x0

__INLINE void i2s_clock_gen_pack(uint8_t sclkenable, uint8_t wspolarityi2s, uint8_t wsformat, uint8_t sclkpolarity, uint8_t masteren)
{
    ASSERT_ERR(((sclkenable << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((wspolarityi2s << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((wsformat << 2) & ~0x0000000C) == 0);
    ASSERT_ERR(((sclkpolarity << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((masteren << 0) & ~0x00000001) == 0);
    I2S_CLOCK_GEN_REG =  (sclkenable << 8) | (wspolarityi2s << 4) | (wsformat << 2) | (sclkpolarity << 1) | (masteren << 0);
}

__INLINE void i2s_clock_gen_unpack(uint8_t* sclkenable, uint8_t* wspolarityi2s, uint8_t* wsformat, uint8_t* sclkpolarity, uint8_t* masteren)
{
    uint32_t localVal = I2S_CLOCK_GEN_REG;

    *sclkenable = (localVal & 0x00000100) >> 8;
    *wspolarityi2s = (localVal & 0x00000010) >> 4;
    *wsformat = (localVal & 0x0000000C) >> 2;
    *sclkpolarity = (localVal & 0x00000002) >> 1;
    *masteren = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t i2s_clock_gen_sclk_enable_getf(void)
{
    uint32_t localVal = I2S_CLOCK_GEN_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void i2s_clock_gen_sclk_enable_setf(uint8_t sclkenable)
{
    ASSERT_ERR(((sclkenable << 8) & ~0x00000100) == 0);
    I2S_CLOCK_GEN_REG = (I2S_CLOCK_GEN_REG & ~0x00000100) | (sclkenable << 8);
}

__INLINE uint8_t i2s_clock_gen_ws_polarity_i2s_getf(void)
{
    uint32_t localVal = I2S_CLOCK_GEN_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void i2s_clock_gen_ws_polarity_i2s_setf(uint8_t wspolarityi2s)
{
    ASSERT_ERR(((wspolarityi2s << 4) & ~0x00000010) == 0);
    I2S_CLOCK_GEN_REG = (I2S_CLOCK_GEN_REG & ~0x00000010) | (wspolarityi2s << 4);
}

__INLINE uint8_t i2s_clock_gen_ws_format_getf(void)
{
    uint32_t localVal = I2S_CLOCK_GEN_REG;
    return ((localVal & 0x0000000C) >> 2);
}

__INLINE void i2s_clock_gen_ws_format_setf(uint8_t wsformat)
{
    ASSERT_ERR(((wsformat << 2) & ~0x0000000C) == 0);
    I2S_CLOCK_GEN_REG = (I2S_CLOCK_GEN_REG & ~0x0000000C) | (wsformat << 2);
}

__INLINE uint8_t i2s_clock_gen_sclk_polarity_getf(void)
{
    uint32_t localVal = I2S_CLOCK_GEN_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void i2s_clock_gen_sclk_polarity_setf(uint8_t sclkpolarity)
{
    ASSERT_ERR(((sclkpolarity << 1) & ~0x00000002) == 0);
    I2S_CLOCK_GEN_REG = (I2S_CLOCK_GEN_REG & ~0x00000002) | (sclkpolarity << 1);
}

__INLINE uint8_t i2s_clock_gen_masteren_getf(void)
{
    uint32_t localVal = I2S_CLOCK_GEN_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void i2s_clock_gen_masteren_setf(uint8_t masteren)
{
    ASSERT_ERR(((masteren << 0) & ~0x00000001) == 0);
    I2S_CLOCK_GEN_REG = (I2S_CLOCK_GEN_REG & ~0x00000001) | (masteren << 0);
}

/**
 * @brief I2S_RXFIFO_DATA register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00      IIS_RXFIFO_DATA   0x0
 * </pre>
 */
#define I2S_RXFIFO_DATA_REG    (*(volatile uint32_t *)(0x4001180C))
#define I2S_RXFIFO_DATA_ADDR   0x4001180C
#define I2S_RXFIFO_DATA_OFFSET 0x0000000C
#define I2S_RXFIFO_DATA_INDEX  0x00000003

__INLINE uint32_t i2s_rxfifo_data_get(void)
{
    return I2S_RXFIFO_DATA_REG;
}

__INLINE void i2s_rxfifo_data_set(uint32_t value)
{
    I2S_RXFIFO_DATA_REG = value;
}

// field definitions
#define IIS_RXFIFO_DATA_MASK   0xFFFFFFFF
#define IIS_RXFIFO_DATA_LSB    0
#define IIS_RXFIFO_DATA_WIDTH  0x00000020

#define IIS_RXFIFO_DATA_RST    0x0

__INLINE uint32_t i2s_rxfifo_data_iis_rxfifo_data_getf(void)
{
    uint32_t localVal = I2S_RXFIFO_DATA_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void i2s_rxfifo_data_iis_rxfifo_data_setf(uint32_t iisrxfifodata)
{
    ASSERT_ERR(((iisrxfifodata << 0) & ~0xFFFFFFFF) == 0);
    I2S_RXFIFO_DATA_REG = iisrxfifodata << 0;
}

/**
 * @brief I2S_TXFIFO_DATA register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00      IIS_TXFIFO_DATA   0x0
 * </pre>
 */
#define I2S_TXFIFO_DATA_REG    (*(volatile uint32_t *)(0x40011810))
#define I2S_TXFIFO_DATA_ADDR   0x40011810
#define I2S_TXFIFO_DATA_OFFSET 0x00000010
#define I2S_TXFIFO_DATA_INDEX  0x00000004

__INLINE uint32_t i2s_txfifo_data_get(void)
{
    return I2S_TXFIFO_DATA_REG;
}

__INLINE void i2s_txfifo_data_set(uint32_t value)
{
    I2S_TXFIFO_DATA_REG = value;
}

// field definitions
#define IIS_TXFIFO_DATA_MASK   0xFFFFFFFF
#define IIS_TXFIFO_DATA_LSB    0
#define IIS_TXFIFO_DATA_WIDTH  0x00000020

#define IIS_TXFIFO_DATA_RST    0x0

__INLINE uint32_t i2s_txfifo_data_iis_txfifo_data_getf(void)
{
    uint32_t localVal = I2S_TXFIFO_DATA_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void i2s_txfifo_data_iis_txfifo_data_setf(uint32_t iistxfifodata)
{
    ASSERT_ERR(((iistxfifodata << 0) & ~0xFFFFFFFF) == 0);
    I2S_TXFIFO_DATA_REG = iistxfifodata << 0;
}

/**
 * @brief I2S_FIFO_STATUS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     15     IIS_TXFIFO_FLUSH   0
 *     14   IIS_TXFIFO_PUSH_ERROR   0
 *     13   IIS_TXFIFO_POP_ERROR   0
 *     12   IIS_TXFIFO_TXLVL_TRIG   0
 *     11      IIS_TXFIFO_FULL   0
 *     10     IIS_TXFIFO_AFULL   0
 *     09     IIS_TXFIFO_EMPTY   1
 *     08    IIS_TXFIFO_AEMPTY   1
 *     07     IIS_RXFIFO_FLUSH   0
 *     06   IIS_RXFIFO_PUSH_ERROR   0
 *     05   IIS_RXFIFO_POP_ERROR   0
 *     04   IIS_RXFIFO_RXLVL_TRIG   0
 *     03      IIS_RXFIFO_FULL   0
 *     02     IIS_RXFIFO_AFULL   0
 *     01     IIS_RXFIFO_EMPTY   1
 *     00    IIS_RXFIFO_AEMPTY   1
 * </pre>
 */
#define I2S_FIFO_STATUS_REG    (*(volatile uint32_t *)(0x40011814))
#define I2S_FIFO_STATUS_ADDR   0x40011814
#define I2S_FIFO_STATUS_OFFSET 0x00000014
#define I2S_FIFO_STATUS_INDEX  0x00000005

__INLINE uint32_t i2s_fifo_status_get(void)
{
    return I2S_FIFO_STATUS_REG;
}

__INLINE void i2s_fifo_status_set(uint32_t value)
{
    I2S_FIFO_STATUS_REG = value;
}

// field definitions
#define IIS_TXFIFO_FLUSH_BIT         0x00008000
#define IIS_TXFIFO_FLUSH_POS         15
#define IIS_TXFIFO_PUSH_ERROR_BIT    0x00004000
#define IIS_TXFIFO_PUSH_ERROR_POS    14
#define IIS_TXFIFO_POP_ERROR_BIT     0x00002000
#define IIS_TXFIFO_POP_ERROR_POS     13
#define IIS_TXFIFO_TXLVL_TRIG_BIT    0x00001000
#define IIS_TXFIFO_TXLVL_TRIG_POS    12
#define IIS_TXFIFO_FULL_BIT          0x00000800
#define IIS_TXFIFO_FULL_POS          11
#define IIS_TXFIFO_AFULL_BIT         0x00000400
#define IIS_TXFIFO_AFULL_POS         10
#define IIS_TXFIFO_EMPTY_BIT         0x00000200
#define IIS_TXFIFO_EMPTY_POS         9
#define IIS_TXFIFO_AEMPTY_BIT        0x00000100
#define IIS_TXFIFO_AEMPTY_POS        8
#define IIS_RXFIFO_FLUSH_BIT         0x00000080
#define IIS_RXFIFO_FLUSH_POS         7
#define IIS_RXFIFO_PUSH_ERROR_BIT    0x00000040
#define IIS_RXFIFO_PUSH_ERROR_POS    6
#define IIS_RXFIFO_POP_ERROR_BIT     0x00000020
#define IIS_RXFIFO_POP_ERROR_POS     5
#define IIS_RXFIFO_RXLVL_TRIG_BIT    0x00000010
#define IIS_RXFIFO_RXLVL_TRIG_POS    4
#define IIS_RXFIFO_FULL_BIT          0x00000008
#define IIS_RXFIFO_FULL_POS          3
#define IIS_RXFIFO_AFULL_BIT         0x00000004
#define IIS_RXFIFO_AFULL_POS         2
#define IIS_RXFIFO_EMPTY_BIT         0x00000002
#define IIS_RXFIFO_EMPTY_POS         1
#define IIS_RXFIFO_AEMPTY_BIT        0x00000001
#define IIS_RXFIFO_AEMPTY_POS        0

#define IIS_TXFIFO_FLUSH_RST         0x0
#define IIS_TXFIFO_PUSH_ERROR_RST    0x0
#define IIS_TXFIFO_POP_ERROR_RST     0x0
#define IIS_TXFIFO_TXLVL_TRIG_RST    0x0
#define IIS_TXFIFO_FULL_RST          0x0
#define IIS_TXFIFO_AFULL_RST         0x0
#define IIS_TXFIFO_EMPTY_RST         0x1
#define IIS_TXFIFO_AEMPTY_RST        0x1
#define IIS_RXFIFO_FLUSH_RST         0x0
#define IIS_RXFIFO_PUSH_ERROR_RST    0x0
#define IIS_RXFIFO_POP_ERROR_RST     0x0
#define IIS_RXFIFO_RXLVL_TRIG_RST    0x0
#define IIS_RXFIFO_FULL_RST          0x0
#define IIS_RXFIFO_AFULL_RST         0x0
#define IIS_RXFIFO_EMPTY_RST         0x1
#define IIS_RXFIFO_AEMPTY_RST        0x1

__INLINE void i2s_fifo_status_pack(uint8_t iistxfifoflush, uint8_t iisrxfifoflush)
{
    ASSERT_ERR(((iistxfifoflush << 15) & ~0x00008000) == 0);
    ASSERT_ERR(((iisrxfifoflush << 7) & ~0x00000080) == 0);
    I2S_FIFO_STATUS_REG =  (iistxfifoflush << 15) | (iisrxfifoflush << 7);
}

__INLINE void i2s_fifo_status_unpack(uint8_t* iistxfifoflush, uint8_t* iistxfifopusherror, uint8_t* iistxfifopoperror, uint8_t* iistxfifotxlvltrig, uint8_t* iistxfifofull, uint8_t* iistxfifoafull, uint8_t* iistxfifoempty, uint8_t* iistxfifoaempty, uint8_t* iisrxfifoflush, uint8_t* iisrxfifopusherror, uint8_t* iisrxfifopoperror, uint8_t* iisrxfiforxlvltrig, uint8_t* iisrxfifofull, uint8_t* iisrxfifoafull, uint8_t* iisrxfifoempty, uint8_t* iisrxfifoaempty)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;

    *iistxfifoflush = (localVal & 0x00008000) >> 15;
    *iistxfifopusherror = (localVal & 0x00004000) >> 14;
    *iistxfifopoperror = (localVal & 0x00002000) >> 13;
    *iistxfifotxlvltrig = (localVal & 0x00001000) >> 12;
    *iistxfifofull = (localVal & 0x00000800) >> 11;
    *iistxfifoafull = (localVal & 0x00000400) >> 10;
    *iistxfifoempty = (localVal & 0x00000200) >> 9;
    *iistxfifoaempty = (localVal & 0x00000100) >> 8;
    *iisrxfifoflush = (localVal & 0x00000080) >> 7;
    *iisrxfifopusherror = (localVal & 0x00000040) >> 6;
    *iisrxfifopoperror = (localVal & 0x00000020) >> 5;
    *iisrxfiforxlvltrig = (localVal & 0x00000010) >> 4;
    *iisrxfifofull = (localVal & 0x00000008) >> 3;
    *iisrxfifoafull = (localVal & 0x00000004) >> 2;
    *iisrxfifoempty = (localVal & 0x00000002) >> 1;
    *iisrxfifoaempty = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t i2s_fifo_status_iis_txfifo_flush_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00008000) >> 15);
}

__INLINE void i2s_fifo_status_iis_txfifo_flush_setf(uint8_t iistxfifoflush)
{
    ASSERT_ERR(((iistxfifoflush << 15) & ~0x00008000) == 0);
    I2S_FIFO_STATUS_REG = (I2S_FIFO_STATUS_REG & ~0x00008000) | (iistxfifoflush << 15);
}

__INLINE uint8_t i2s_fifo_status_iis_txfifo_push_error_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00004000) >> 14);
}

__INLINE uint8_t i2s_fifo_status_iis_txfifo_pop_error_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE uint8_t i2s_fifo_status_iis_txfifo_txlvl_trig_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE uint8_t i2s_fifo_status_iis_txfifo_full_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE uint8_t i2s_fifo_status_iis_txfifo_afull_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE uint8_t i2s_fifo_status_iis_txfifo_empty_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE uint8_t i2s_fifo_status_iis_txfifo_aempty_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE uint8_t i2s_fifo_status_iis_rxfifo_flush_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void i2s_fifo_status_iis_rxfifo_flush_setf(uint8_t iisrxfifoflush)
{
    ASSERT_ERR(((iisrxfifoflush << 7) & ~0x00000080) == 0);
    I2S_FIFO_STATUS_REG = (I2S_FIFO_STATUS_REG & ~0x00000080) | (iisrxfifoflush << 7);
}

__INLINE uint8_t i2s_fifo_status_iis_rxfifo_push_error_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t i2s_fifo_status_iis_rxfifo_pop_error_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE uint8_t i2s_fifo_status_iis_rxfifo_rxlvl_trig_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t i2s_fifo_status_iis_rxfifo_full_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t i2s_fifo_status_iis_rxfifo_afull_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t i2s_fifo_status_iis_rxfifo_empty_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t i2s_fifo_status_iis_rxfifo_aempty_getf(void)
{
    uint32_t localVal = I2S_FIFO_STATUS_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief I2S_DMA_CONFIG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     17        IIS_DMA_TX_EN   0
 *     16        IIS_DMA_RX_EN   0
 *  15:08        IIS_DMA_TXLVL   0x0
 *  07:00        IIS_DMA_RXLVL   0x0
 * </pre>
 */
#define I2S_DMA_CONFIG_REG    (*(volatile uint32_t *)(0x40011818))
#define I2S_DMA_CONFIG_ADDR   0x40011818
#define I2S_DMA_CONFIG_OFFSET 0x00000018
#define I2S_DMA_CONFIG_INDEX  0x00000006

__INLINE uint32_t i2s_dma_config_get(void)
{
    return I2S_DMA_CONFIG_REG;
}

__INLINE void i2s_dma_config_set(uint32_t value)
{
    I2S_DMA_CONFIG_REG = value;
}

// field definitions
#define IIS_DMA_TX_EN_BIT    0x00020000
#define IIS_DMA_TX_EN_POS    17
#define IIS_DMA_RX_EN_BIT    0x00010000
#define IIS_DMA_RX_EN_POS    16
#define IIS_DMA_TXLVL_MASK   0x0000FF00
#define IIS_DMA_TXLVL_LSB    8
#define IIS_DMA_TXLVL_WIDTH  0x00000008
#define IIS_DMA_RXLVL_MASK   0x000000FF
#define IIS_DMA_RXLVL_LSB    0
#define IIS_DMA_RXLVL_WIDTH  0x00000008

#define IIS_DMA_TX_EN_RST    0x0
#define IIS_DMA_RX_EN_RST    0x0
#define IIS_DMA_TXLVL_RST    0x0
#define IIS_DMA_RXLVL_RST    0x0

__INLINE void i2s_dma_config_pack(uint8_t iisdmatxen, uint8_t iisdmarxen, uint8_t iisdmatxlvl, uint8_t iisdmarxlvl)
{
    ASSERT_ERR(((iisdmatxen << 17) & ~0x00020000) == 0);
    ASSERT_ERR(((iisdmarxen << 16) & ~0x00010000) == 0);
    ASSERT_ERR(((iisdmatxlvl << 8) & ~0x0000FF00) == 0);
    ASSERT_ERR(((iisdmarxlvl << 0) & ~0x000000FF) == 0);
    I2S_DMA_CONFIG_REG =  (iisdmatxen << 17) | (iisdmarxen << 16) | (iisdmatxlvl << 8) | (iisdmarxlvl << 0);
}

__INLINE void i2s_dma_config_unpack(uint8_t* iisdmatxen, uint8_t* iisdmarxen, uint8_t* iisdmatxlvl, uint8_t* iisdmarxlvl)
{
    uint32_t localVal = I2S_DMA_CONFIG_REG;

    *iisdmatxen = (localVal & 0x00020000) >> 17;
    *iisdmarxen = (localVal & 0x00010000) >> 16;
    *iisdmatxlvl = (localVal & 0x0000FF00) >> 8;
    *iisdmarxlvl = (localVal & 0x000000FF) >> 0;
}

__INLINE uint8_t i2s_dma_config_iis_dma_tx_en_getf(void)
{
    uint32_t localVal = I2S_DMA_CONFIG_REG;
    return ((localVal & 0x00020000) >> 17);
}

__INLINE void i2s_dma_config_iis_dma_tx_en_setf(uint8_t iisdmatxen)
{
    ASSERT_ERR(((iisdmatxen << 17) & ~0x00020000) == 0);
    I2S_DMA_CONFIG_REG = (I2S_DMA_CONFIG_REG & ~0x00020000) | (iisdmatxen << 17);
}

__INLINE uint8_t i2s_dma_config_iis_dma_rx_en_getf(void)
{
    uint32_t localVal = I2S_DMA_CONFIG_REG;
    return ((localVal & 0x00010000) >> 16);
}

__INLINE void i2s_dma_config_iis_dma_rx_en_setf(uint8_t iisdmarxen)
{
    ASSERT_ERR(((iisdmarxen << 16) & ~0x00010000) == 0);
    I2S_DMA_CONFIG_REG = (I2S_DMA_CONFIG_REG & ~0x00010000) | (iisdmarxen << 16);
}

__INLINE uint8_t i2s_dma_config_iis_dma_txlvl_getf(void)
{
    uint32_t localVal = I2S_DMA_CONFIG_REG;
    return ((localVal & 0x0000FF00) >> 8);
}

__INLINE void i2s_dma_config_iis_dma_txlvl_setf(uint8_t iisdmatxlvl)
{
    ASSERT_ERR(((iisdmatxlvl << 8) & ~0x0000FF00) == 0);
    I2S_DMA_CONFIG_REG = (I2S_DMA_CONFIG_REG & ~0x0000FF00) | (iisdmatxlvl << 8);
}

__INLINE uint8_t i2s_dma_config_iis_dma_rxlvl_getf(void)
{
    uint32_t localVal = I2S_DMA_CONFIG_REG;
    return ((localVal & 0x000000FF) >> 0);
}

__INLINE void i2s_dma_config_iis_dma_rxlvl_setf(uint8_t iisdmarxlvl)
{
    ASSERT_ERR(((iisdmarxlvl << 0) & ~0x000000FF) == 0);
    I2S_DMA_CONFIG_REG = (I2S_DMA_CONFIG_REG & ~0x000000FF) | (iisdmarxlvl << 0);
}

/**
 * @brief I2S_INT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06   IIS_TXFIFO_UNDERFLOW   0
 *     05   IIS_TXFIFO_OVERFLOW   0
 *     04   IIS_TXFIFO_DATA_READY   0
 *     02   IIS_RXFIFO_UNDERFLOW   0
 *     01   IIS_RXFIFO_OVERFLOW   0
 *     00   IIS_RXFIFO_DATA_READY   0
 * </pre>
 */
#define I2S_INT_REG    (*(volatile uint32_t *)(0x40011820))
#define I2S_INT_ADDR   0x40011820
#define I2S_INT_OFFSET 0x00000020
#define I2S_INT_INDEX  0x00000008

__INLINE uint32_t i2s_int_get(void)
{
    return I2S_INT_REG;
}

__INLINE void i2s_int_set(uint32_t value)
{
    I2S_INT_REG = value;
}

// field definitions
#define IIS_TXFIFO_UNDERFLOW_BIT     0x00000040
#define IIS_TXFIFO_UNDERFLOW_POS     6
#define IIS_TXFIFO_OVERFLOW_BIT      0x00000020
#define IIS_TXFIFO_OVERFLOW_POS      5
#define IIS_TXFIFO_DATA_READY_BIT    0x00000010
#define IIS_TXFIFO_DATA_READY_POS    4
#define IIS_RXFIFO_UNDERFLOW_BIT     0x00000004
#define IIS_RXFIFO_UNDERFLOW_POS     2
#define IIS_RXFIFO_OVERFLOW_BIT      0x00000002
#define IIS_RXFIFO_OVERFLOW_POS      1
#define IIS_RXFIFO_DATA_READY_BIT    0x00000001
#define IIS_RXFIFO_DATA_READY_POS    0

#define IIS_TXFIFO_UNDERFLOW_RST     0x0
#define IIS_TXFIFO_OVERFLOW_RST      0x0
#define IIS_TXFIFO_DATA_READY_RST    0x0
#define IIS_RXFIFO_UNDERFLOW_RST     0x0
#define IIS_RXFIFO_OVERFLOW_RST      0x0
#define IIS_RXFIFO_DATA_READY_RST    0x0

__INLINE void i2s_int_pack(uint8_t iistxfifounderflow, uint8_t iistxfifooverflow, uint8_t iistxfifodataready, uint8_t iisrxfifounderflow, uint8_t iisrxfifooverflow, uint8_t iisrxfifodataready)
{
    ASSERT_ERR(((iistxfifounderflow << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((iistxfifooverflow << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((iistxfifodataready << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((iisrxfifounderflow << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((iisrxfifooverflow << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((iisrxfifodataready << 0) & ~0x00000001) == 0);
    I2S_INT_REG =  (iistxfifounderflow << 6) | (iistxfifooverflow << 5) | (iistxfifodataready << 4) | (iisrxfifounderflow << 2) | (iisrxfifooverflow << 1) | (iisrxfifodataready << 0);
}

__INLINE void i2s_int_unpack(uint8_t* iistxfifounderflow, uint8_t* iistxfifooverflow, uint8_t* iistxfifodataready, uint8_t* iisrxfifounderflow, uint8_t* iisrxfifooverflow, uint8_t* iisrxfifodataready)
{
    uint32_t localVal = I2S_INT_REG;

    *iistxfifounderflow = (localVal & 0x00000040) >> 6;
    *iistxfifooverflow = (localVal & 0x00000020) >> 5;
    *iistxfifodataready = (localVal & 0x00000010) >> 4;
    *iisrxfifounderflow = (localVal & 0x00000004) >> 2;
    *iisrxfifooverflow = (localVal & 0x00000002) >> 1;
    *iisrxfifodataready = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t i2s_int_iis_txfifo_underflow_getf(void)
{
    uint32_t localVal = I2S_INT_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void i2s_int_iis_txfifo_underflow_setf(uint8_t iistxfifounderflow)
{
    ASSERT_ERR(((iistxfifounderflow << 6) & ~0x00000040) == 0);
    I2S_INT_REG = (I2S_INT_REG & ~0x00000040) | (iistxfifounderflow << 6);
}

__INLINE uint8_t i2s_int_iis_txfifo_overflow_getf(void)
{
    uint32_t localVal = I2S_INT_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void i2s_int_iis_txfifo_overflow_setf(uint8_t iistxfifooverflow)
{
    ASSERT_ERR(((iistxfifooverflow << 5) & ~0x00000020) == 0);
    I2S_INT_REG = (I2S_INT_REG & ~0x00000020) | (iistxfifooverflow << 5);
}

__INLINE uint8_t i2s_int_iis_txfifo_data_ready_getf(void)
{
    uint32_t localVal = I2S_INT_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void i2s_int_iis_txfifo_data_ready_setf(uint8_t iistxfifodataready)
{
    ASSERT_ERR(((iistxfifodataready << 4) & ~0x00000010) == 0);
    I2S_INT_REG = (I2S_INT_REG & ~0x00000010) | (iistxfifodataready << 4);
}

__INLINE uint8_t i2s_int_iis_rxfifo_underflow_getf(void)
{
    uint32_t localVal = I2S_INT_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void i2s_int_iis_rxfifo_underflow_setf(uint8_t iisrxfifounderflow)
{
    ASSERT_ERR(((iisrxfifounderflow << 2) & ~0x00000004) == 0);
    I2S_INT_REG = (I2S_INT_REG & ~0x00000004) | (iisrxfifounderflow << 2);
}

__INLINE uint8_t i2s_int_iis_rxfifo_overflow_getf(void)
{
    uint32_t localVal = I2S_INT_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void i2s_int_iis_rxfifo_overflow_setf(uint8_t iisrxfifooverflow)
{
    ASSERT_ERR(((iisrxfifooverflow << 1) & ~0x00000002) == 0);
    I2S_INT_REG = (I2S_INT_REG & ~0x00000002) | (iisrxfifooverflow << 1);
}

__INLINE uint8_t i2s_int_iis_rxfifo_data_ready_getf(void)
{
    uint32_t localVal = I2S_INT_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void i2s_int_iis_rxfifo_data_ready_setf(uint8_t iisrxfifodataready)
{
    ASSERT_ERR(((iisrxfifodataready << 0) & ~0x00000001) == 0);
    I2S_INT_REG = (I2S_INT_REG & ~0x00000001) | (iisrxfifodataready << 0);
}

/**
 * @brief I2S_INT_RAW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06   IIS_TXFIFO_UNDERFLOW_RAW   0
 *     05   IIS_TXFIFO_OVERFLOW_RAW   0
 *     04   IIS_TXFIFO_DATA_READY_RAW   0
 *     02   IIS_RXFIFO_UNDERFLOW_RAW   0
 *     01   IIS_RXFIFO_OVERFLOW_RAW   0
 *     00   IIS_RXFIFO_DATA_READY_RAW   0
 * </pre>
 */
#define I2S_INT_RAW_REG    (*(volatile uint32_t *)(0x40011824))
#define I2S_INT_RAW_ADDR   0x40011824
#define I2S_INT_RAW_OFFSET 0x00000024
#define I2S_INT_RAW_INDEX  0x00000009

__INLINE uint32_t i2s_int_raw_get(void)
{
    return I2S_INT_RAW_REG;
}

__INLINE void i2s_int_raw_set(uint32_t value)
{
    I2S_INT_RAW_REG = value;
}

// field definitions
#define IIS_TXFIFO_UNDERFLOW_RAW_BIT     0x00000040
#define IIS_TXFIFO_UNDERFLOW_RAW_POS     6
#define IIS_TXFIFO_OVERFLOW_RAW_BIT      0x00000020
#define IIS_TXFIFO_OVERFLOW_RAW_POS      5
#define IIS_TXFIFO_DATA_READY_RAW_BIT    0x00000010
#define IIS_TXFIFO_DATA_READY_RAW_POS    4
#define IIS_RXFIFO_UNDERFLOW_RAW_BIT     0x00000004
#define IIS_RXFIFO_UNDERFLOW_RAW_POS     2
#define IIS_RXFIFO_OVERFLOW_RAW_BIT      0x00000002
#define IIS_RXFIFO_OVERFLOW_RAW_POS      1
#define IIS_RXFIFO_DATA_READY_RAW_BIT    0x00000001
#define IIS_RXFIFO_DATA_READY_RAW_POS    0

#define IIS_TXFIFO_UNDERFLOW_RAW_RST     0x0
#define IIS_TXFIFO_OVERFLOW_RAW_RST      0x0
#define IIS_TXFIFO_DATA_READY_RAW_RST    0x0
#define IIS_RXFIFO_UNDERFLOW_RAW_RST     0x0
#define IIS_RXFIFO_OVERFLOW_RAW_RST      0x0
#define IIS_RXFIFO_DATA_READY_RAW_RST    0x0

__INLINE void i2s_int_raw_unpack(uint8_t* iistxfifounderflowraw, uint8_t* iistxfifooverflowraw, uint8_t* iistxfifodatareadyraw, uint8_t* iisrxfifounderflowraw, uint8_t* iisrxfifooverflowraw, uint8_t* iisrxfifodatareadyraw)
{
    uint32_t localVal = I2S_INT_RAW_REG;

    *iistxfifounderflowraw = (localVal & 0x00000040) >> 6;
    *iistxfifooverflowraw = (localVal & 0x00000020) >> 5;
    *iistxfifodatareadyraw = (localVal & 0x00000010) >> 4;
    *iisrxfifounderflowraw = (localVal & 0x00000004) >> 2;
    *iisrxfifooverflowraw = (localVal & 0x00000002) >> 1;
    *iisrxfifodatareadyraw = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t i2s_int_raw_iis_txfifo_underflow_raw_getf(void)
{
    uint32_t localVal = I2S_INT_RAW_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t i2s_int_raw_iis_txfifo_overflow_raw_getf(void)
{
    uint32_t localVal = I2S_INT_RAW_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE uint8_t i2s_int_raw_iis_txfifo_data_ready_raw_getf(void)
{
    uint32_t localVal = I2S_INT_RAW_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t i2s_int_raw_iis_rxfifo_underflow_raw_getf(void)
{
    uint32_t localVal = I2S_INT_RAW_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t i2s_int_raw_iis_rxfifo_overflow_raw_getf(void)
{
    uint32_t localVal = I2S_INT_RAW_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t i2s_int_raw_iis_rxfifo_data_ready_raw_getf(void)
{
    uint32_t localVal = I2S_INT_RAW_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief I2S_INT_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06   IIS_TXFIFO_UNDERFLOW_EN   0
 *     05   IIS_TXFIFO_OVERFLOW_EN   0
 *     04   IIS_TXFIFO_DATA_READY_EN   0
 *     02   IIS_RXFIFO_UNDERFLOW_EN   0
 *     01   IIS_RXFIFO_OVERFLOW_EN   0
 *     00   IIS_RXFIFO_DATA_READY_EN   0
 * </pre>
 */
#define I2S_INT_EN_REG    (*(volatile uint32_t *)(0x4001182C))
#define I2S_INT_EN_ADDR   0x4001182C
#define I2S_INT_EN_OFFSET 0x0000002C
#define I2S_INT_EN_INDEX  0x0000000B

__INLINE uint32_t i2s_int_en_get(void)
{
    return I2S_INT_EN_REG;
}

__INLINE void i2s_int_en_set(uint32_t value)
{
    I2S_INT_EN_REG = value;
}

// field definitions
#define IIS_TXFIFO_UNDERFLOW_EN_BIT     0x00000040
#define IIS_TXFIFO_UNDERFLOW_EN_POS     6
#define IIS_TXFIFO_OVERFLOW_EN_BIT      0x00000020
#define IIS_TXFIFO_OVERFLOW_EN_POS      5
#define IIS_TXFIFO_DATA_READY_EN_BIT    0x00000010
#define IIS_TXFIFO_DATA_READY_EN_POS    4
#define IIS_RXFIFO_UNDERFLOW_EN_BIT     0x00000004
#define IIS_RXFIFO_UNDERFLOW_EN_POS     2
#define IIS_RXFIFO_OVERFLOW_EN_BIT      0x00000002
#define IIS_RXFIFO_OVERFLOW_EN_POS      1
#define IIS_RXFIFO_DATA_READY_EN_BIT    0x00000001
#define IIS_RXFIFO_DATA_READY_EN_POS    0

#define IIS_TXFIFO_UNDERFLOW_EN_RST     0x0
#define IIS_TXFIFO_OVERFLOW_EN_RST      0x0
#define IIS_TXFIFO_DATA_READY_EN_RST    0x0
#define IIS_RXFIFO_UNDERFLOW_EN_RST     0x0
#define IIS_RXFIFO_OVERFLOW_EN_RST      0x0
#define IIS_RXFIFO_DATA_READY_EN_RST    0x0

__INLINE void i2s_int_en_pack(uint8_t iistxfifounderflowen, uint8_t iistxfifooverflowen, uint8_t iistxfifodatareadyen, uint8_t iisrxfifounderflowen, uint8_t iisrxfifooverflowen, uint8_t iisrxfifodatareadyen)
{
    ASSERT_ERR(((iistxfifounderflowen << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((iistxfifooverflowen << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((iistxfifodatareadyen << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((iisrxfifounderflowen << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((iisrxfifooverflowen << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((iisrxfifodatareadyen << 0) & ~0x00000001) == 0);
    I2S_INT_EN_REG =  (iistxfifounderflowen << 6) | (iistxfifooverflowen << 5) | (iistxfifodatareadyen << 4) | (iisrxfifounderflowen << 2) | (iisrxfifooverflowen << 1) | (iisrxfifodatareadyen << 0);
}

__INLINE void i2s_int_en_unpack(uint8_t* iistxfifounderflowen, uint8_t* iistxfifooverflowen, uint8_t* iistxfifodatareadyen, uint8_t* iisrxfifounderflowen, uint8_t* iisrxfifooverflowen, uint8_t* iisrxfifodatareadyen)
{
    uint32_t localVal = I2S_INT_EN_REG;

    *iistxfifounderflowen = (localVal & 0x00000040) >> 6;
    *iistxfifooverflowen = (localVal & 0x00000020) >> 5;
    *iistxfifodatareadyen = (localVal & 0x00000010) >> 4;
    *iisrxfifounderflowen = (localVal & 0x00000004) >> 2;
    *iisrxfifooverflowen = (localVal & 0x00000002) >> 1;
    *iisrxfifodatareadyen = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t i2s_int_en_iis_txfifo_underflow_en_getf(void)
{
    uint32_t localVal = I2S_INT_EN_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void i2s_int_en_iis_txfifo_underflow_en_setf(uint8_t iistxfifounderflowen)
{
    ASSERT_ERR(((iistxfifounderflowen << 6) & ~0x00000040) == 0);
    I2S_INT_EN_REG = (I2S_INT_EN_REG & ~0x00000040) | (iistxfifounderflowen << 6);
}

__INLINE uint8_t i2s_int_en_iis_txfifo_overflow_en_getf(void)
{
    uint32_t localVal = I2S_INT_EN_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void i2s_int_en_iis_txfifo_overflow_en_setf(uint8_t iistxfifooverflowen)
{
    ASSERT_ERR(((iistxfifooverflowen << 5) & ~0x00000020) == 0);
    I2S_INT_EN_REG = (I2S_INT_EN_REG & ~0x00000020) | (iistxfifooverflowen << 5);
}

__INLINE uint8_t i2s_int_en_iis_txfifo_data_ready_en_getf(void)
{
    uint32_t localVal = I2S_INT_EN_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void i2s_int_en_iis_txfifo_data_ready_en_setf(uint8_t iistxfifodatareadyen)
{
    ASSERT_ERR(((iistxfifodatareadyen << 4) & ~0x00000010) == 0);
    I2S_INT_EN_REG = (I2S_INT_EN_REG & ~0x00000010) | (iistxfifodatareadyen << 4);
}

__INLINE uint8_t i2s_int_en_iis_rxfifo_underflow_en_getf(void)
{
    uint32_t localVal = I2S_INT_EN_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void i2s_int_en_iis_rxfifo_underflow_en_setf(uint8_t iisrxfifounderflowen)
{
    ASSERT_ERR(((iisrxfifounderflowen << 2) & ~0x00000004) == 0);
    I2S_INT_EN_REG = (I2S_INT_EN_REG & ~0x00000004) | (iisrxfifounderflowen << 2);
}

__INLINE uint8_t i2s_int_en_iis_rxfifo_overflow_en_getf(void)
{
    uint32_t localVal = I2S_INT_EN_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void i2s_int_en_iis_rxfifo_overflow_en_setf(uint8_t iisrxfifooverflowen)
{
    ASSERT_ERR(((iisrxfifooverflowen << 1) & ~0x00000002) == 0);
    I2S_INT_EN_REG = (I2S_INT_EN_REG & ~0x00000002) | (iisrxfifooverflowen << 1);
}

__INLINE uint8_t i2s_int_en_iis_rxfifo_data_ready_en_getf(void)
{
    uint32_t localVal = I2S_INT_EN_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void i2s_int_en_iis_rxfifo_data_ready_en_setf(uint8_t iisrxfifodatareadyen)
{
    ASSERT_ERR(((iisrxfifodatareadyen << 0) & ~0x00000001) == 0);
    I2S_INT_EN_REG = (I2S_INT_EN_REG & ~0x00000001) | (iisrxfifodatareadyen << 0);
}


#endif // _XC_REG_I2S_H_

