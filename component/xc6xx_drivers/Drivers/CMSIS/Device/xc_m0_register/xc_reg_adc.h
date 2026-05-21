#ifndef _XC_REG_ADC_H_
#define _XC_REG_ADC_H_

#include <stdint.h>


#define XC_REG_ADC_BASE_ADDR 0x40018000

#define XC_REG_ADC_DECODING_MASK 0x0000003F

/**
 * @brief ADC_MAIN_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  25:22        CHAN_SW_DELAY   0x5
 *     21    CHAN_SW_SYNC_MODE   0
 *     20         AUTO_SW_16CH   0
 *  19:16     CHAN_AUTO_MAXNUM   0x9
 *  15:12       EXT_SAMPLE_NUM   0x0
 *     11        EXT_DATA_MODE   0
 *  10:08      EXT_TRIGGER_SEL   0x0
 *  05:04         EXT_EDGE_SEL   0x0
 *     03             EDGE_SEL   0
 *     02              AUTO_SW   0
 *     01              DMAS_ON   0
 *     00               ADC_EN   0
 * </pre>
 */
#define ADC_MAIN_CTL_REG    (*(volatile uint32_t *)(0x40018000))
#define ADC_MAIN_CTL_ADDR   0x40018000
#define ADC_MAIN_CTL_OFFSET 0x00000000

__INLINE uint32_t adc_main_ctl_get(void)
{
    return ADC_MAIN_CTL_REG;
}

__INLINE void adc_main_ctl_set(uint32_t value)
{
    ADC_MAIN_CTL_REG = value;
}

// field definitions
#define CHAN_SW_DELAY_MASK       0x03C00000
#define CHAN_SW_DELAY_LSB        22
#define CHAN_SW_DELAY_WIDTH      0x00000004
#define CHAN_SW_SYNC_MODE_BIT    0x00200000
#define CHAN_SW_SYNC_MODE_POS    21
#define AUTO_SW_16CH_BIT         0x00100000
#define AUTO_SW_16CH_POS         20
#define CHAN_AUTO_MAXNUM_MASK    0x000F0000
#define CHAN_AUTO_MAXNUM_LSB     16
#define CHAN_AUTO_MAXNUM_WIDTH   0x00000004
#define EXT_SAMPLE_NUM_MASK      0x0000F000
#define EXT_SAMPLE_NUM_LSB       12
#define EXT_SAMPLE_NUM_WIDTH     0x00000004
#define EXT_DATA_MODE_BIT        0x00000800
#define EXT_DATA_MODE_POS        11
#define EXT_TRIGGER_SEL_MASK     0x00000700
#define EXT_TRIGGER_SEL_LSB      8
#define EXT_TRIGGER_SEL_WIDTH    0x00000003
#define EXT_EDGE_SEL_MASK        0x00000030
#define EXT_EDGE_SEL_LSB         4
#define EXT_EDGE_SEL_WIDTH       0x00000002
#define EDGE_SEL_BIT             0x00000008
#define EDGE_SEL_POS             3
#define AUTO_SW_BIT              0x00000004
#define AUTO_SW_POS              2
#define DMAS_ON_BIT              0x00000002
#define DMAS_ON_POS              1
#define ADC_EN_BIT               0x00000001
#define ADC_EN_POS               0

#define CHAN_SW_DELAY_RST        0x5
#define CHAN_SW_SYNC_MODE_RST    0x0
#define AUTO_SW_16CH_RST         0x0
#define CHAN_AUTO_MAXNUM_RST     0x9
#define EXT_SAMPLE_NUM_RST       0x0
#define EXT_DATA_MODE_RST        0x0
#define EXT_TRIGGER_SEL_RST      0x0
#define EXT_EDGE_SEL_RST         0x0
#define EDGE_SEL_RST             0x0
#define AUTO_SW_RST              0x0
#define DMAS_ON_RST              0x0
#define ADC_EN_RST               0x0

__INLINE void adc_main_ctl_pack(uint8_t chan_sw_delay, uint8_t chan_sw_sync_mode, uint8_t auto_sw_16ch, uint8_t chan_auto_maxnum, uint8_t ext_sample_num, uint8_t ext_data_mode, uint8_t ext_trigger_sel, uint8_t ext_edge_sel, uint8_t edge_sel, uint8_t auto_sw, uint8_t dmas_on, uint8_t adc_en)
{
    ASSERT_ERR(((chan_sw_delay << 22) & ~0x03C00000) == 0);
    ASSERT_ERR(((chan_sw_sync_mode << 21) & ~0x00200000) == 0);
    ASSERT_ERR(((auto_sw_16ch << 20) & ~0x00100000) == 0);
    ASSERT_ERR(((chan_auto_maxnum << 16) & ~0x000F0000) == 0);
    ASSERT_ERR(((ext_sample_num << 12) & ~0x0000F000) == 0);
    ASSERT_ERR(((ext_data_mode << 11) & ~0x00000800) == 0);
    ASSERT_ERR(((ext_trigger_sel << 8) & ~0x00000700) == 0);
    ASSERT_ERR(((ext_edge_sel << 4) & ~0x00000030) == 0);
    ASSERT_ERR(((edge_sel << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((auto_sw << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((dmas_on << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((adc_en << 0) & ~0x00000001) == 0);
    ADC_MAIN_CTL_REG =  (chan_sw_delay << 22) | (chan_sw_sync_mode << 21) | (auto_sw_16ch << 20) | (chan_auto_maxnum << 16) | (ext_sample_num << 12) | (ext_data_mode << 11) | (ext_trigger_sel << 8) | (ext_edge_sel << 4) | (edge_sel << 3) | (auto_sw << 2) | (dmas_on << 1) | (adc_en << 0);
}

__INLINE void adc_main_ctl_unpack(uint8_t* chan_sw_delay, uint8_t* chan_sw_sync_mode, uint8_t* auto_sw_16ch, uint8_t* chan_auto_maxnum, uint8_t* ext_sample_num, uint8_t* ext_data_mode, uint8_t* ext_trigger_sel, uint8_t* ext_edge_sel, uint8_t* edge_sel, uint8_t* auto_sw, uint8_t* dmas_on, uint8_t* adc_en)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;

    *chan_sw_delay = (localVal & 0x03C00000) >> 22;
    *chan_sw_sync_mode = (localVal & 0x00200000) >> 21;
    *auto_sw_16ch = (localVal & 0x00100000) >> 20;
    *chan_auto_maxnum = (localVal & 0x000F0000) >> 16;
    *ext_sample_num = (localVal & 0x0000F000) >> 12;
    *ext_data_mode = (localVal & 0x00000800) >> 11;
    *ext_trigger_sel = (localVal & 0x00000700) >> 8;
    *ext_edge_sel = (localVal & 0x00000030) >> 4;
    *edge_sel = (localVal & 0x00000008) >> 3;
    *auto_sw = (localVal & 0x00000004) >> 2;
    *dmas_on = (localVal & 0x00000002) >> 1;
    *adc_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t adc_main_ctl__chan_sw_delay__getf(void)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;
    return ((localVal & 0x03C00000) >> 22);
}

__INLINE void adc_main_ctl__chan_sw_delay__setf(uint8_t chan_sw_delay)
{
    ASSERT_ERR(((chan_sw_delay << 22) & ~0x03C00000) == 0);
    ADC_MAIN_CTL_REG = (ADC_MAIN_CTL_REG & ~0x03C00000) | (chan_sw_delay << 22);
}

__INLINE uint8_t adc_main_ctl__chan_sw_sync_mode__getf(void)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;
    return ((localVal & 0x00200000) >> 21);
}

__INLINE void adc_main_ctl__chan_sw_sync_mode__setf(uint8_t chan_sw_sync_mode)
{
    ASSERT_ERR(((chan_sw_sync_mode << 21) & ~0x00200000) == 0);
    ADC_MAIN_CTL_REG = (ADC_MAIN_CTL_REG & ~0x00200000) | (chan_sw_sync_mode << 21);
}

__INLINE uint8_t adc_main_ctl__auto_sw_16ch__getf(void)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;
    return ((localVal & 0x00100000) >> 20);
}

__INLINE void adc_main_ctl__auto_sw_16ch__setf(uint8_t auto_sw_16ch)
{
    ASSERT_ERR(((auto_sw_16ch << 20) & ~0x00100000) == 0);
    ADC_MAIN_CTL_REG = (ADC_MAIN_CTL_REG & ~0x00100000) | (auto_sw_16ch << 20);
}

__INLINE uint8_t adc_main_ctl__chan_auto_maxnum__getf(void)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;
    return ((localVal & 0x000F0000) >> 16);
}

__INLINE void adc_main_ctl__chan_auto_maxnum__setf(uint8_t chan_auto_maxnum)
{
    ASSERT_ERR(((chan_auto_maxnum << 16) & ~0x000F0000) == 0);
    ADC_MAIN_CTL_REG = (ADC_MAIN_CTL_REG & ~0x000F0000) | (chan_auto_maxnum << 16);
}

__INLINE uint8_t adc_main_ctl__ext_sample_num__getf(void)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;
    return ((localVal & 0x0000F000) >> 12);
}

__INLINE void adc_main_ctl__ext_sample_num__setf(uint8_t ext_sample_num)
{
    ASSERT_ERR(((ext_sample_num << 12) & ~0x0000F000) == 0);
    ADC_MAIN_CTL_REG = (ADC_MAIN_CTL_REG & ~0x0000F000) | (ext_sample_num << 12);
}

__INLINE uint8_t adc_main_ctl__ext_data_mode__getf(void)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE void adc_main_ctl__ext_data_mode__setf(uint8_t ext_data_mode)
{
    ASSERT_ERR(((ext_data_mode << 11) & ~0x00000800) == 0);
    ADC_MAIN_CTL_REG = (ADC_MAIN_CTL_REG & ~0x00000800) | (ext_data_mode << 11);
}

__INLINE uint8_t adc_main_ctl__ext_trigger_sel__getf(void)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;
    return ((localVal & 0x00000700) >> 8);
}

__INLINE void adc_main_ctl__ext_trigger_sel__setf(uint8_t ext_trigger_sel)
{
    ASSERT_ERR(((ext_trigger_sel << 8) & ~0x00000700) == 0);
    ADC_MAIN_CTL_REG = (ADC_MAIN_CTL_REG & ~0x00000700) | (ext_trigger_sel << 8);
}

__INLINE uint8_t adc_main_ctl__ext_edge_sel__getf(void)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;
    return ((localVal & 0x00000030) >> 4);
}

__INLINE void adc_main_ctl__ext_edge_sel__setf(uint8_t ext_edge_sel)
{
    ASSERT_ERR(((ext_edge_sel << 4) & ~0x00000030) == 0);
    ADC_MAIN_CTL_REG = (ADC_MAIN_CTL_REG & ~0x00000030) | (ext_edge_sel << 4);
}

__INLINE uint8_t adc_main_ctl__edge_sel__getf(void)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void adc_main_ctl__edge_sel__setf(uint8_t edge_sel)
{
    ASSERT_ERR(((edge_sel << 3) & ~0x00000008) == 0);
    ADC_MAIN_CTL_REG = (ADC_MAIN_CTL_REG & ~0x00000008) | (edge_sel << 3);
}

__INLINE uint8_t adc_main_ctl__auto_sw__getf(void)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void adc_main_ctl__auto_sw__setf(uint8_t auto_sw)
{
    ASSERT_ERR(((auto_sw << 2) & ~0x00000004) == 0);
    ADC_MAIN_CTL_REG = (ADC_MAIN_CTL_REG & ~0x00000004) | (auto_sw << 2);
}

__INLINE uint8_t adc_main_ctl__dmas_on__getf(void)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void adc_main_ctl__dmas_on__setf(uint8_t dmas_on)
{
    ASSERT_ERR(((dmas_on << 1) & ~0x00000002) == 0);
    ADC_MAIN_CTL_REG = (ADC_MAIN_CTL_REG & ~0x00000002) | (dmas_on << 1);
}

__INLINE uint8_t adc_main_ctl__adc_en__getf(void)
{
    uint32_t localVal = ADC_MAIN_CTL_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void adc_main_ctl__adc_en__setf(uint8_t adc_en)
{
    ASSERT_ERR(((adc_en << 0) & ~0x00000001) == 0);
    ADC_MAIN_CTL_REG = (ADC_MAIN_CTL_REG & ~0x00000001) | (adc_en << 0);
}

/**
 * @brief ADC_CHAN_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  11:08            CHAN_AUTO   0x0
 *  05:04        VCM_CHAN_AUTO   0x0
 *  03:00          SELECT_CHAN   0x0
 * </pre>
 */
#define ADC_CHAN_CTL_REG    (*(volatile uint32_t *)(0x40018004))
#define ADC_CHAN_CTL_ADDR   0x40018004
#define ADC_CHAN_CTL_OFFSET 0x00000004

__INLINE uint32_t adc_chan_ctl_get(void)
{
    return ADC_CHAN_CTL_REG;
}

__INLINE void adc_chan_ctl_set(uint32_t value)
{
    ADC_CHAN_CTL_REG = value;
}

// field definitions
#define CHAN_AUTO_MASK       0x00000F00
#define CHAN_AUTO_LSB        8
#define CHAN_AUTO_WIDTH      0x00000004
#define VCM_CHAN_AUTO_MASK   0x00000030
#define VCM_CHAN_AUTO_LSB    4
#define VCM_CHAN_AUTO_WIDTH  0x00000002
#define SELECT_CHAN_MASK     0x0000000F
#define SELECT_CHAN_LSB      0
#define SELECT_CHAN_WIDTH    0x00000004

#define CHAN_AUTO_RST        0x0
#define VCM_CHAN_AUTO_RST    0x0
#define SELECT_CHAN_RST      0x0

__INLINE void adc_chan_ctl_pack(uint8_t chan_auto, uint8_t vcm_chan_auto, uint8_t select_chan)
{
    ASSERT_ERR(((chan_auto << 8) & ~0x00000F00) == 0);
    ASSERT_ERR(((vcm_chan_auto << 4) & ~0x00000030) == 0);
    ASSERT_ERR(((select_chan << 0) & ~0x0000000F) == 0);
    ADC_CHAN_CTL_REG =  (chan_auto << 8) | (vcm_chan_auto << 4) | (select_chan << 0);
}

__INLINE void adc_chan_ctl_unpack(uint8_t* chan_auto, uint8_t* vcm_chan_auto, uint8_t* select_chan)
{
    uint32_t localVal = ADC_CHAN_CTL_REG;

    *chan_auto = (localVal & 0x00000F00) >> 8;
    *vcm_chan_auto = (localVal & 0x00000030) >> 4;
    *select_chan = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t adc_chan_ctl__chan_auto__getf(void)
{
    uint32_t localVal = ADC_CHAN_CTL_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE void adc_chan_ctl__chan_auto__setf(uint8_t chan_auto)
{
    ASSERT_ERR(((chan_auto << 8) & ~0x00000F00) == 0);
    ADC_CHAN_CTL_REG = (ADC_CHAN_CTL_REG & ~0x00000F00) | (chan_auto << 8);
}

__INLINE uint8_t adc_chan_ctl__vcm_chan_auto__getf(void)
{
    uint32_t localVal = ADC_CHAN_CTL_REG;
    return ((localVal & 0x00000030) >> 4);
}

__INLINE void adc_chan_ctl__vcm_chan_auto__setf(uint8_t vcm_chan_auto)
{
    ASSERT_ERR(((vcm_chan_auto << 4) & ~0x00000030) == 0);
    ADC_CHAN_CTL_REG = (ADC_CHAN_CTL_REG & ~0x00000030) | (vcm_chan_auto << 4);
}

__INLINE uint8_t adc_chan_ctl__select_chan__getf(void)
{
    uint32_t localVal = ADC_CHAN_CTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void adc_chan_ctl__select_chan__setf(uint8_t select_chan)
{
    ASSERT_ERR(((select_chan << 0) & ~0x0000000F) == 0);
    ADC_CHAN_CTL_REG = (ADC_CHAN_CTL_REG & ~0x0000000F) | (select_chan << 0);
}

/**
 * @brief ADC_FIFO_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04           FIFO_FLUSH   0
 *  03:00      READ_REQ_THRESH   0x0
 * </pre>
 */
#define ADC_FIFO_CTL_REG    (*(volatile uint32_t *)(0x40018008))
#define ADC_FIFO_CTL_ADDR   0x40018008
#define ADC_FIFO_CTL_OFFSET 0x00000008

__INLINE uint32_t adc_fifo_ctl_get(void)
{
    return ADC_FIFO_CTL_REG;
}

__INLINE void adc_fifo_ctl_set(uint32_t value)
{
    ADC_FIFO_CTL_REG = value;
}

// field definitions
#define FIFO_FLUSH_BIT         0x00000010
#define FIFO_FLUSH_POS         4
#define READ_REQ_THRESH_MASK   0x0000000F
#define READ_REQ_THRESH_LSB    0
#define READ_REQ_THRESH_WIDTH  0x00000004

#define FIFO_FLUSH_RST         0x0
#define READ_REQ_THRESH_RST    0x0

__INLINE void adc_fifo_ctl_pack(uint8_t fifo_flush, uint8_t read_req_thresh)
{
    ASSERT_ERR(((fifo_flush << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((read_req_thresh << 0) & ~0x0000000F) == 0);
    ADC_FIFO_CTL_REG =  (fifo_flush << 4) | (read_req_thresh << 0);
}

__INLINE void adc_fifo_ctl_unpack(uint8_t* fifo_flush, uint8_t* read_req_thresh)
{
    uint32_t localVal = ADC_FIFO_CTL_REG;

    *fifo_flush = (localVal & 0x00000010) >> 4;
    *read_req_thresh = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t adc_fifo_ctl__fifo_flush__getf(void)
{
    uint32_t localVal = ADC_FIFO_CTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void adc_fifo_ctl__fifo_flush__setf(uint8_t fifo_flush)
{
    ASSERT_ERR(((fifo_flush << 4) & ~0x00000010) == 0);
    ADC_FIFO_CTL_REG = (ADC_FIFO_CTL_REG & ~0x00000010) | (fifo_flush << 4);
}

__INLINE uint8_t adc_fifo_ctl__read_req_thresh__getf(void)
{
    uint32_t localVal = ADC_FIFO_CTL_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void adc_fifo_ctl__read_req_thresh__setf(uint8_t read_req_thresh)
{
    ASSERT_ERR(((read_req_thresh << 0) & ~0x0000000F) == 0);
    ADC_FIFO_CTL_REG = (ADC_FIFO_CTL_REG & ~0x0000000F) | (read_req_thresh << 0);
}

/**
 * @brief ADC_TIMER0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  07:00          SW_WAIT_CNT   0x0
 * </pre>
 */
#define ADC_TIMER0_REG    (*(volatile uint32_t *)(0x4001800C))
#define ADC_TIMER0_ADDR   0x4001800C
#define ADC_TIMER0_OFFSET 0x0000000C

__INLINE uint32_t adc_timer0_get(void)
{
    return ADC_TIMER0_REG;
}

__INLINE void adc_timer0_set(uint32_t value)
{
    ADC_TIMER0_REG = value;
}

// field definitions
#define SW_WAIT_CNT_MASK   0x000000FF
#define SW_WAIT_CNT_LSB    0
#define SW_WAIT_CNT_WIDTH  0x00000008

#define SW_WAIT_CNT_RST    0x0

__INLINE uint8_t adc_timer0__sw_wait_cnt__getf(void)
{
    uint32_t localVal = ADC_TIMER0_REG;
    ASSERT_ERR((localVal & ~0x000000FF) == 0);
    return (localVal >> 0);
}

__INLINE void adc_timer0__sw_wait_cnt__setf(uint8_t sw_wait_cnt)
{
    ASSERT_ERR(((sw_wait_cnt << 0) & ~0x000000FF) == 0);
    ADC_TIMER0_REG = sw_wait_cnt << 0;
}

/**
 * @brief ADC_TIMER1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  15:00          AUTO_SW_CNT   0x0
 * </pre>
 */
#define ADC_TIMER1_REG    (*(volatile uint32_t *)(0x40018010))
#define ADC_TIMER1_ADDR   0x40018010
#define ADC_TIMER1_OFFSET 0x00000010

__INLINE uint32_t adc_timer1_get(void)
{
    return ADC_TIMER1_REG;
}

__INLINE void adc_timer1_set(uint32_t value)
{
    ADC_TIMER1_REG = value;
}

// field definitions
#define AUTO_SW_CNT_MASK   0x0000FFFF
#define AUTO_SW_CNT_LSB    0
#define AUTO_SW_CNT_WIDTH  0x00000010

#define AUTO_SW_CNT_RST    0x0

__INLINE uint16_t adc_timer1__auto_sw_cnt__getf(void)
{
    uint32_t localVal = ADC_TIMER1_REG;
    ASSERT_ERR((localVal & ~0x0000FFFF) == 0);
    return (localVal >> 0);
}

__INLINE void adc_timer1__auto_sw_cnt__setf(uint16_t auto_sw_cnt)
{
    ASSERT_ERR(((auto_sw_cnt << 0) & ~0x0000FFFF) == 0);
    ADC_TIMER1_REG = auto_sw_cnt << 0;
}

/**
 * @brief ADC_INT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01       FIFO_ERROR_INT   0
 *     00         READ_REQ_INT   0
 * </pre>
 */
#define ADC_INT_REG    (*(volatile uint32_t *)(0x40018014))
#define ADC_INT_ADDR   0x40018014
#define ADC_INT_OFFSET 0x00000014

__INLINE uint32_t adc_int_get(void)
{
    return ADC_INT_REG;
}

__INLINE void adc_int_set(uint32_t value)
{
    ADC_INT_REG = value;
}

// field definitions
#define FIFO_ERROR_INT_BIT    0x00000002
#define FIFO_ERROR_INT_POS    1
#define READ_REQ_INT_BIT      0x00000001
#define READ_REQ_INT_POS      0

#define FIFO_ERROR_INT_RST    0x0
#define READ_REQ_INT_RST      0x0

__INLINE void adc_int_pack(uint8_t fifo_error_int, uint8_t read_req_int)
{
    ASSERT_ERR(((fifo_error_int << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((read_req_int << 0) & ~0x00000001) == 0);
    ADC_INT_REG =  (fifo_error_int << 1) | (read_req_int << 0);
}

__INLINE void adc_int_unpack(uint8_t* fifo_error_int, uint8_t* read_req_int)
{
    uint32_t localVal = ADC_INT_REG;

    *fifo_error_int = (localVal & 0x00000002) >> 1;
    *read_req_int = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t adc_int__fifo_error_int__getf(void)
{
    uint32_t localVal = ADC_INT_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void adc_int__fifo_error_int__setf(uint8_t fifo_error_int)
{
    ASSERT_ERR(((fifo_error_int << 1) & ~0x00000002) == 0);
    ADC_INT_REG = (ADC_INT_REG & ~0x00000002) | (fifo_error_int << 1);
}

__INLINE uint8_t adc_int__read_req_int__getf(void)
{
    uint32_t localVal = ADC_INT_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void adc_int__read_req_int__setf(uint8_t read_req_int)
{
    ASSERT_ERR(((read_req_int << 0) & ~0x00000001) == 0);
    ADC_INT_REG = (ADC_INT_REG & ~0x00000001) | (read_req_int << 0);
}

/**
 * @brief ADC_INT_RAW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01       FIFO_ERROR_RAW   0
 *     00         READ_REQ_RAW   0
 * </pre>
 */
#define ADC_INT_RAW_REG    (*(volatile uint32_t *)(0x40018018))
#define ADC_INT_RAW_ADDR   0x40018018
#define ADC_INT_RAW_OFFSET 0x00000018

__INLINE uint32_t adc_int_raw_get(void)
{
    return ADC_INT_RAW_REG;
}

// field definitions
#define FIFO_ERROR_RAW_BIT    0x00000002
#define FIFO_ERROR_RAW_POS    1
#define READ_REQ_RAW_BIT      0x00000001
#define READ_REQ_RAW_POS      0

#define FIFO_ERROR_RAW_RST    0x0
#define READ_REQ_RAW_RST      0x0

__INLINE void adc_int_raw_unpack(uint8_t* fifo_error_raw, uint8_t* read_req_raw)
{
    uint32_t localVal = ADC_INT_RAW_REG;

    *fifo_error_raw = (localVal & 0x00000002) >> 1;
    *read_req_raw = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t adc_int_raw__fifo_error_raw__getf(void)
{
    uint32_t localVal = ADC_INT_RAW_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t adc_int_raw__read_req_raw__getf(void)
{
    uint32_t localVal = ADC_INT_RAW_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief ADC_INT_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     01        FIFO_ERROR_EN   0
 *     00          READ_REQ_EN   0
 * </pre>
 */
#define ADC_INT_EN_REG    (*(volatile uint32_t *)(0x4001801C))
#define ADC_INT_EN_ADDR   0x4001801C
#define ADC_INT_EN_OFFSET 0x0000001C

__INLINE uint32_t adc_int_en_get(void)
{
    return ADC_INT_EN_REG;
}

__INLINE void adc_int_en_set(uint32_t value)
{
    ADC_INT_EN_REG = value;
}

// field definitions
#define FIFO_ERROR_EN_BIT    0x00000002
#define FIFO_ERROR_EN_POS    1
#define READ_REQ_EN_BIT      0x00000001
#define READ_REQ_EN_POS      0

#define FIFO_ERROR_EN_RST    0x0
#define READ_REQ_EN_RST      0x0

__INLINE void adc_int_en_pack(uint8_t fifo_error_en, uint8_t read_req_en)
{
    ASSERT_ERR(((fifo_error_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((read_req_en << 0) & ~0x00000001) == 0);
    ADC_INT_EN_REG =  (fifo_error_en << 1) | (read_req_en << 0);
}

__INLINE void adc_int_en_unpack(uint8_t* fifo_error_en, uint8_t* read_req_en)
{
    uint32_t localVal = ADC_INT_EN_REG;

    *fifo_error_en = (localVal & 0x00000002) >> 1;
    *read_req_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t adc_int_en__fifo_error_en__getf(void)
{
    uint32_t localVal = ADC_INT_EN_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void adc_int_en__fifo_error_en__setf(uint8_t fifo_error_en)
{
    ASSERT_ERR(((fifo_error_en << 1) & ~0x00000002) == 0);
    ADC_INT_EN_REG = (ADC_INT_EN_REG & ~0x00000002) | (fifo_error_en << 1);
}

__INLINE uint8_t adc_int_en__read_req_en__getf(void)
{
    uint32_t localVal = ADC_INT_EN_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void adc_int_en__read_req_en__setf(uint8_t read_req_en)
{
    ASSERT_ERR(((read_req_en << 0) & ~0x00000001) == 0);
    ADC_INT_EN_REG = (ADC_INT_EN_REG & ~0x00000001) | (read_req_en << 0);
}

/**
 * @brief ADC_FIFO register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:00            FIFO_DOUT   0x0
 * </pre>
 */
#define ADC_FIFO_REG    (*(volatile uint32_t *)(0x40018020))
#define ADC_FIFO_ADDR   0x40018020
#define ADC_FIFO_OFFSET 0x00000020

__INLINE uint32_t adc_fifo_get(void)
{
    return ADC_FIFO_REG;
}

// field definitions
#define FIFO_DOUT_MASK   0xFFFFFFFF
#define FIFO_DOUT_LSB    0
#define FIFO_DOUT_WIDTH  0x00000020

#define FIFO_DOUT_RST    0x0

__INLINE uint32_t adc_fifo__fifo_dout__getf(void)
{
    uint32_t localVal = ADC_FIFO_REG;
    ASSERT_ERR((localVal & ~0xFFFFFFFF) == 0);
    return (localVal >> 0);
}

/**
 * @brief ADC_RF_CTL register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     16    ADC_CLKDIV_BYPASS   0
 *  15:08           adc_clkdiv   0x0
 *     04          ADC_ctl_mux   0
 *     03              rst_ADC   0
 *     02          diffsel_ADC   0
 *     01        gadc_vref_sel   0
 *     00               pd_ADC   0
 * </pre>
 */
#define ADC_RF_CTL_REG    (*(volatile uint32_t *)(0x40018024))
#define ADC_RF_CTL_ADDR   0x40018024
#define ADC_RF_CTL_OFFSET 0x00000024

__INLINE uint32_t adc_rf_ctl_get(void)
{
    return ADC_RF_CTL_REG;
}

__INLINE void adc_rf_ctl_set(uint32_t value)
{
    ADC_RF_CTL_REG = value;
}

// field definitions
#define ADC_CLKDIV_BYPASS_BIT    0x00010000
#define ADC_CLKDIV_BYPASS_POS    16
#define ADC_CLKDIV_MASK          0x0000FF00
#define ADC_CLKDIV_LSB           8
#define ADC_CLKDIV_WIDTH         0x00000008
#define ADC_CTL_MUX_BIT          0x00000010
#define ADC_CTL_MUX_POS          4
#define RST_ADC_BIT              0x00000008
#define RST_ADC_POS              3
#define DIFFSEL_ADC_BIT          0x00000004
#define DIFFSEL_ADC_POS          2
#define GADC_VREF_SEL_BIT        0x00000002
#define GADC_VREF_SEL_POS        1
#define PD_ADC_BIT               0x00000001
#define PD_ADC_POS               0

#define ADC_CLKDIV_BYPASS_RST    0x0
#define ADC_CLKDIV_RST           0x0
#define ADC_CTL_MUX_RST          0x0
#define RST_ADC_RST              0x0
#define DIFFSEL_ADC_RST          0x0
#define GADC_VREF_SEL_RST        0x0
#define PD_ADC_RST               0x0

__INLINE void adc_rf_ctl_pack(uint8_t adc_clkdiv_bypass, uint8_t adc_clkdiv, uint8_t adc_ctl_mux, uint8_t rst_adc, uint8_t diffsel_adc, uint8_t gadc_vref_sel, uint8_t pd_adc)
{
    ASSERT_ERR(((adc_clkdiv_bypass << 16) & ~0x00010000) == 0);
    ASSERT_ERR(((adc_clkdiv << 8) & ~0x0000FF00) == 0);
    ASSERT_ERR(((adc_ctl_mux << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((rst_adc << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((diffsel_adc << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((gadc_vref_sel << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((pd_adc << 0) & ~0x00000001) == 0);
    ADC_RF_CTL_REG =  (adc_clkdiv_bypass << 16) | (adc_clkdiv << 8) | (adc_ctl_mux << 4) | (rst_adc << 3) | (diffsel_adc << 2) | (gadc_vref_sel << 1) | (pd_adc << 0);
}

__INLINE void adc_rf_ctl_unpack(uint8_t* adc_clkdiv_bypass, uint8_t* adc_clkdiv, uint8_t* adc_ctl_mux, uint8_t* rst_adc, uint8_t* diffsel_adc, uint8_t* gadc_vref_sel, uint8_t* pd_adc)
{
    uint32_t localVal = ADC_RF_CTL_REG;

    *adc_clkdiv_bypass = (localVal & 0x00010000) >> 16;
    *adc_clkdiv = (localVal & 0x0000FF00) >> 8;
    *adc_ctl_mux = (localVal & 0x00000010) >> 4;
    *rst_adc = (localVal & 0x00000008) >> 3;
    *diffsel_adc = (localVal & 0x00000004) >> 2;
    *gadc_vref_sel = (localVal & 0x00000002) >> 1;
    *pd_adc = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t adc_rf_ctl__adc_clkdiv_bypass__getf(void)
{
    uint32_t localVal = ADC_RF_CTL_REG;
    return ((localVal & 0x00010000) >> 16);
}

__INLINE void adc_rf_ctl__adc_clkdiv_bypass__setf(uint8_t adc_clkdiv_bypass)
{
    ASSERT_ERR(((adc_clkdiv_bypass << 16) & ~0x00010000) == 0);
    ADC_RF_CTL_REG = (ADC_RF_CTL_REG & ~0x00010000) | (adc_clkdiv_bypass << 16);
}

__INLINE uint8_t adc_rf_ctl__adc_clkdiv__getf(void)
{
    uint32_t localVal = ADC_RF_CTL_REG;
    return ((localVal & 0x0000FF00) >> 8);
}

__INLINE void adc_rf_ctl__adc_clkdiv__setf(uint8_t adc_clkdiv)
{
    ASSERT_ERR(((adc_clkdiv << 8) & ~0x0000FF00) == 0);
    ADC_RF_CTL_REG = (ADC_RF_CTL_REG & ~0x0000FF00) | (adc_clkdiv << 8);
}

__INLINE uint8_t adc_rf_ctl__adc_ctl_mux__getf(void)
{
    uint32_t localVal = ADC_RF_CTL_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void adc_rf_ctl__adc_ctl_mux__setf(uint8_t adc_ctl_mux)
{
    ASSERT_ERR(((adc_ctl_mux << 4) & ~0x00000010) == 0);
    ADC_RF_CTL_REG = (ADC_RF_CTL_REG & ~0x00000010) | (adc_ctl_mux << 4);
}

__INLINE uint8_t adc_rf_ctl__rst_adc__getf(void)
{
    uint32_t localVal = ADC_RF_CTL_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void adc_rf_ctl__rst_adc__setf(uint8_t rst_adc)
{
    ASSERT_ERR(((rst_adc << 3) & ~0x00000008) == 0);
    ADC_RF_CTL_REG = (ADC_RF_CTL_REG & ~0x00000008) | (rst_adc << 3);
}

__INLINE uint8_t adc_rf_ctl__diffsel_adc__getf(void)
{
    uint32_t localVal = ADC_RF_CTL_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void adc_rf_ctl__diffsel_adc__setf(uint8_t diffsel_adc)
{
    ASSERT_ERR(((diffsel_adc << 2) & ~0x00000004) == 0);
    ADC_RF_CTL_REG = (ADC_RF_CTL_REG & ~0x00000004) | (diffsel_adc << 2);
}

__INLINE uint8_t adc_rf_ctl__gadc_vref_sel__getf(void)
{
    uint32_t localVal = ADC_RF_CTL_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void adc_rf_ctl__gadc_vref_sel__setf(uint8_t gadc_vref_sel)
{
    ASSERT_ERR(((gadc_vref_sel << 1) & ~0x00000002) == 0);
    ADC_RF_CTL_REG = (ADC_RF_CTL_REG & ~0x00000002) | (gadc_vref_sel << 1);
}

__INLINE uint8_t adc_rf_ctl__pd_adc__getf(void)
{
    uint32_t localVal = ADC_RF_CTL_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void adc_rf_ctl__pd_adc__setf(uint8_t pd_adc)
{
    ASSERT_ERR(((pd_adc << 0) & ~0x00000001) == 0);
    ADC_RF_CTL_REG = (ADC_RF_CTL_REG & ~0x00000001) | (pd_adc << 0);
}

/**
 * @brief ADC_CH_REMAP0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:28     CHAN_AUTO_REMAP0   0x1
 *  27:24     CHAN_AUTO_REMAP1   0x2
 *  23:20     CHAN_AUTO_REMAP2   0x3
 *  19:16     CHAN_AUTO_REMAP3   0x4
 *  15:12     CHAN_AUTO_REMAP4   0x5
 *  11:08     CHAN_AUTO_REMAP5   0x6
 *  07:04     CHAN_AUTO_REMAP6   0x7
 *  03:00     CHAN_AUTO_REMAP7   0xD
 * </pre>
 */
#define ADC_CH_REMAP0_REG    (*(volatile uint32_t *)(0x40018028))
#define ADC_CH_REMAP0_ADDR   0x40018028
#define ADC_CH_REMAP0_OFFSET 0x00000028

__INLINE uint32_t adc_ch_remap0_get(void)
{
    return ADC_CH_REMAP0_REG;
}

__INLINE void adc_ch_remap0_set(uint32_t value)
{
    ADC_CH_REMAP0_REG = value;
}

// field definitions
#define CHAN_AUTO_REMAP0_MASK   0xF0000000
#define CHAN_AUTO_REMAP0_LSB    28
#define CHAN_AUTO_REMAP0_WIDTH  0x00000004
#define CHAN_AUTO_REMAP1_MASK   0x0F000000
#define CHAN_AUTO_REMAP1_LSB    24
#define CHAN_AUTO_REMAP1_WIDTH  0x00000004
#define CHAN_AUTO_REMAP2_MASK   0x00F00000
#define CHAN_AUTO_REMAP2_LSB    20
#define CHAN_AUTO_REMAP2_WIDTH  0x00000004
#define CHAN_AUTO_REMAP3_MASK   0x000F0000
#define CHAN_AUTO_REMAP3_LSB    16
#define CHAN_AUTO_REMAP3_WIDTH  0x00000004
#define CHAN_AUTO_REMAP4_MASK   0x0000F000
#define CHAN_AUTO_REMAP4_LSB    12
#define CHAN_AUTO_REMAP4_WIDTH  0x00000004
#define CHAN_AUTO_REMAP5_MASK   0x00000F00
#define CHAN_AUTO_REMAP5_LSB    8
#define CHAN_AUTO_REMAP5_WIDTH  0x00000004
#define CHAN_AUTO_REMAP6_MASK   0x000000F0
#define CHAN_AUTO_REMAP6_LSB    4
#define CHAN_AUTO_REMAP6_WIDTH  0x00000004
#define CHAN_AUTO_REMAP7_MASK   0x0000000F
#define CHAN_AUTO_REMAP7_LSB    0
#define CHAN_AUTO_REMAP7_WIDTH  0x00000004

#define CHAN_AUTO_REMAP0_RST    0x1
#define CHAN_AUTO_REMAP1_RST    0x2
#define CHAN_AUTO_REMAP2_RST    0x3
#define CHAN_AUTO_REMAP3_RST    0x4
#define CHAN_AUTO_REMAP4_RST    0x5
#define CHAN_AUTO_REMAP5_RST    0x6
#define CHAN_AUTO_REMAP6_RST    0x7
#define CHAN_AUTO_REMAP7_RST    0xD

__INLINE void adc_ch_remap0_pack(uint8_t chan_auto_remap0, uint8_t chan_auto_remap1, uint8_t chan_auto_remap2, uint8_t chan_auto_remap3, uint8_t chan_auto_remap4, uint8_t chan_auto_remap5, uint8_t chan_auto_remap6, uint8_t chan_auto_remap7)
{
    ASSERT_ERR(((chan_auto_remap0 << 28) & ~0xF0000000) == 0);
    ASSERT_ERR(((chan_auto_remap1 << 24) & ~0x0F000000) == 0);
    ASSERT_ERR(((chan_auto_remap2 << 20) & ~0x00F00000) == 0);
    ASSERT_ERR(((chan_auto_remap3 << 16) & ~0x000F0000) == 0);
    ASSERT_ERR(((chan_auto_remap4 << 12) & ~0x0000F000) == 0);
    ASSERT_ERR(((chan_auto_remap5 << 8) & ~0x00000F00) == 0);
    ASSERT_ERR(((chan_auto_remap6 << 4) & ~0x000000F0) == 0);
    ASSERT_ERR(((chan_auto_remap7 << 0) & ~0x0000000F) == 0);
    ADC_CH_REMAP0_REG =  (chan_auto_remap0 << 28) | (chan_auto_remap1 << 24) | (chan_auto_remap2 << 20) | (chan_auto_remap3 << 16) | (chan_auto_remap4 << 12) | (chan_auto_remap5 << 8) | (chan_auto_remap6 << 4) | (chan_auto_remap7 << 0);
}

__INLINE void adc_ch_remap0_unpack(uint8_t* chan_auto_remap0, uint8_t* chan_auto_remap1, uint8_t* chan_auto_remap2, uint8_t* chan_auto_remap3, uint8_t* chan_auto_remap4, uint8_t* chan_auto_remap5, uint8_t* chan_auto_remap6, uint8_t* chan_auto_remap7)
{
    uint32_t localVal = ADC_CH_REMAP0_REG;

    *chan_auto_remap0 = (localVal & 0xF0000000) >> 28;
    *chan_auto_remap1 = (localVal & 0x0F000000) >> 24;
    *chan_auto_remap2 = (localVal & 0x00F00000) >> 20;
    *chan_auto_remap3 = (localVal & 0x000F0000) >> 16;
    *chan_auto_remap4 = (localVal & 0x0000F000) >> 12;
    *chan_auto_remap5 = (localVal & 0x00000F00) >> 8;
    *chan_auto_remap6 = (localVal & 0x000000F0) >> 4;
    *chan_auto_remap7 = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t adc_ch_remap0__chan_auto_remap0__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP0_REG;
    return ((localVal & 0xF0000000) >> 28);
}

__INLINE void adc_ch_remap0__chan_auto_remap0__setf(uint8_t chan_auto_remap0)
{
    ASSERT_ERR(((chan_auto_remap0 << 28) & ~0xF0000000) == 0);
    ADC_CH_REMAP0_REG = (ADC_CH_REMAP0_REG & ~0xF0000000) | (chan_auto_remap0 << 28);
}

__INLINE uint8_t adc_ch_remap0__chan_auto_remap1__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP0_REG;
    return ((localVal & 0x0F000000) >> 24);
}

__INLINE void adc_ch_remap0__chan_auto_remap1__setf(uint8_t chan_auto_remap1)
{
    ASSERT_ERR(((chan_auto_remap1 << 24) & ~0x0F000000) == 0);
    ADC_CH_REMAP0_REG = (ADC_CH_REMAP0_REG & ~0x0F000000) | (chan_auto_remap1 << 24);
}

__INLINE uint8_t adc_ch_remap0__chan_auto_remap2__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP0_REG;
    return ((localVal & 0x00F00000) >> 20);
}

__INLINE void adc_ch_remap0__chan_auto_remap2__setf(uint8_t chan_auto_remap2)
{
    ASSERT_ERR(((chan_auto_remap2 << 20) & ~0x00F00000) == 0);
    ADC_CH_REMAP0_REG = (ADC_CH_REMAP0_REG & ~0x00F00000) | (chan_auto_remap2 << 20);
}

__INLINE uint8_t adc_ch_remap0__chan_auto_remap3__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP0_REG;
    return ((localVal & 0x000F0000) >> 16);
}

__INLINE void adc_ch_remap0__chan_auto_remap3__setf(uint8_t chan_auto_remap3)
{
    ASSERT_ERR(((chan_auto_remap3 << 16) & ~0x000F0000) == 0);
    ADC_CH_REMAP0_REG = (ADC_CH_REMAP0_REG & ~0x000F0000) | (chan_auto_remap3 << 16);
}

__INLINE uint8_t adc_ch_remap0__chan_auto_remap4__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP0_REG;
    return ((localVal & 0x0000F000) >> 12);
}

__INLINE void adc_ch_remap0__chan_auto_remap4__setf(uint8_t chan_auto_remap4)
{
    ASSERT_ERR(((chan_auto_remap4 << 12) & ~0x0000F000) == 0);
    ADC_CH_REMAP0_REG = (ADC_CH_REMAP0_REG & ~0x0000F000) | (chan_auto_remap4 << 12);
}

__INLINE uint8_t adc_ch_remap0__chan_auto_remap5__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP0_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE void adc_ch_remap0__chan_auto_remap5__setf(uint8_t chan_auto_remap5)
{
    ASSERT_ERR(((chan_auto_remap5 << 8) & ~0x00000F00) == 0);
    ADC_CH_REMAP0_REG = (ADC_CH_REMAP0_REG & ~0x00000F00) | (chan_auto_remap5 << 8);
}

__INLINE uint8_t adc_ch_remap0__chan_auto_remap6__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP0_REG;
    return ((localVal & 0x000000F0) >> 4);
}

__INLINE void adc_ch_remap0__chan_auto_remap6__setf(uint8_t chan_auto_remap6)
{
    ASSERT_ERR(((chan_auto_remap6 << 4) & ~0x000000F0) == 0);
    ADC_CH_REMAP0_REG = (ADC_CH_REMAP0_REG & ~0x000000F0) | (chan_auto_remap6 << 4);
}

__INLINE uint8_t adc_ch_remap0__chan_auto_remap7__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP0_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void adc_ch_remap0__chan_auto_remap7__setf(uint8_t chan_auto_remap7)
{
    ASSERT_ERR(((chan_auto_remap7 << 0) & ~0x0000000F) == 0);
    ADC_CH_REMAP0_REG = (ADC_CH_REMAP0_REG & ~0x0000000F) | (chan_auto_remap7 << 0);
}

/**
 * @brief ADC_CH_REMAP1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:28     CHAN_AUTO_REMAP8   0xE
 *  27:24     CHAN_AUTO_REMAP9   0xF
 *  23:20    CHAN_AUTO_REMAP10   0x0
 *  19:16    CHAN_AUTO_REMAP11   0x0
 *  15:12    CHAN_AUTO_REMAP12   0x0
 *  11:08    CHAN_AUTO_REMAP13   0x0
 *  07:04    CHAN_AUTO_REMAP14   0x0
 *  03:00    CHAN_AUTO_REMAP15   0x0
 * </pre>
 */
#define ADC_CH_REMAP1_REG    (*(volatile uint32_t *)(0x4001802C))
#define ADC_CH_REMAP1_ADDR   0x4001802C
#define ADC_CH_REMAP1_OFFSET 0x0000002C

__INLINE uint32_t adc_ch_remap1_get(void)
{
    return ADC_CH_REMAP1_REG;
}

__INLINE void adc_ch_remap1_set(uint32_t value)
{
    ADC_CH_REMAP1_REG = value;
}

// field definitions
#define CHAN_AUTO_REMAP8_MASK    0xF0000000
#define CHAN_AUTO_REMAP8_LSB     28
#define CHAN_AUTO_REMAP8_WIDTH   0x00000004
#define CHAN_AUTO_REMAP9_MASK    0x0F000000
#define CHAN_AUTO_REMAP9_LSB     24
#define CHAN_AUTO_REMAP9_WIDTH   0x00000004
#define CHAN_AUTO_REMAP10_MASK   0x00F00000
#define CHAN_AUTO_REMAP10_LSB    20
#define CHAN_AUTO_REMAP10_WIDTH  0x00000004
#define CHAN_AUTO_REMAP11_MASK   0x000F0000
#define CHAN_AUTO_REMAP11_LSB    16
#define CHAN_AUTO_REMAP11_WIDTH  0x00000004
#define CHAN_AUTO_REMAP12_MASK   0x0000F000
#define CHAN_AUTO_REMAP12_LSB    12
#define CHAN_AUTO_REMAP12_WIDTH  0x00000004
#define CHAN_AUTO_REMAP13_MASK   0x00000F00
#define CHAN_AUTO_REMAP13_LSB    8
#define CHAN_AUTO_REMAP13_WIDTH  0x00000004
#define CHAN_AUTO_REMAP14_MASK   0x000000F0
#define CHAN_AUTO_REMAP14_LSB    4
#define CHAN_AUTO_REMAP14_WIDTH  0x00000004
#define CHAN_AUTO_REMAP15_MASK   0x0000000F
#define CHAN_AUTO_REMAP15_LSB    0
#define CHAN_AUTO_REMAP15_WIDTH  0x00000004

#define CHAN_AUTO_REMAP8_RST     0xE
#define CHAN_AUTO_REMAP9_RST     0xF
#define CHAN_AUTO_REMAP10_RST    0x0
#define CHAN_AUTO_REMAP11_RST    0x0
#define CHAN_AUTO_REMAP12_RST    0x0
#define CHAN_AUTO_REMAP13_RST    0x0
#define CHAN_AUTO_REMAP14_RST    0x0
#define CHAN_AUTO_REMAP15_RST    0x0

__INLINE void adc_ch_remap1_pack(uint8_t chan_auto_remap8, uint8_t chan_auto_remap9, uint8_t chan_auto_remap10, uint8_t chan_auto_remap11, uint8_t chan_auto_remap12, uint8_t chan_auto_remap13, uint8_t chan_auto_remap14, uint8_t chan_auto_remap15)
{
    ASSERT_ERR(((chan_auto_remap8 << 28) & ~0xF0000000) == 0);
    ASSERT_ERR(((chan_auto_remap9 << 24) & ~0x0F000000) == 0);
    ASSERT_ERR(((chan_auto_remap10 << 20) & ~0x00F00000) == 0);
    ASSERT_ERR(((chan_auto_remap11 << 16) & ~0x000F0000) == 0);
    ASSERT_ERR(((chan_auto_remap12 << 12) & ~0x0000F000) == 0);
    ASSERT_ERR(((chan_auto_remap13 << 8) & ~0x00000F00) == 0);
    ASSERT_ERR(((chan_auto_remap14 << 4) & ~0x000000F0) == 0);
    ASSERT_ERR(((chan_auto_remap15 << 0) & ~0x0000000F) == 0);
    ADC_CH_REMAP1_REG =  (chan_auto_remap8 << 28) | (chan_auto_remap9 << 24) | (chan_auto_remap10 << 20) | (chan_auto_remap11 << 16) | (chan_auto_remap12 << 12) | (chan_auto_remap13 << 8) | (chan_auto_remap14 << 4) | (chan_auto_remap15 << 0);
}

__INLINE void adc_ch_remap1_unpack(uint8_t* chan_auto_remap8, uint8_t* chan_auto_remap9, uint8_t* chan_auto_remap10, uint8_t* chan_auto_remap11, uint8_t* chan_auto_remap12, uint8_t* chan_auto_remap13, uint8_t* chan_auto_remap14, uint8_t* chan_auto_remap15)
{
    uint32_t localVal = ADC_CH_REMAP1_REG;

    *chan_auto_remap8 = (localVal & 0xF0000000) >> 28;
    *chan_auto_remap9 = (localVal & 0x0F000000) >> 24;
    *chan_auto_remap10 = (localVal & 0x00F00000) >> 20;
    *chan_auto_remap11 = (localVal & 0x000F0000) >> 16;
    *chan_auto_remap12 = (localVal & 0x0000F000) >> 12;
    *chan_auto_remap13 = (localVal & 0x00000F00) >> 8;
    *chan_auto_remap14 = (localVal & 0x000000F0) >> 4;
    *chan_auto_remap15 = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t adc_ch_remap1__chan_auto_remap8__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP1_REG;
    return ((localVal & 0xF0000000) >> 28);
}

__INLINE void adc_ch_remap1__chan_auto_remap8__setf(uint8_t chan_auto_remap8)
{
    ASSERT_ERR(((chan_auto_remap8 << 28) & ~0xF0000000) == 0);
    ADC_CH_REMAP1_REG = (ADC_CH_REMAP1_REG & ~0xF0000000) | (chan_auto_remap8 << 28);
}

__INLINE uint8_t adc_ch_remap1__chan_auto_remap9__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP1_REG;
    return ((localVal & 0x0F000000) >> 24);
}

__INLINE void adc_ch_remap1__chan_auto_remap9__setf(uint8_t chan_auto_remap9)
{
    ASSERT_ERR(((chan_auto_remap9 << 24) & ~0x0F000000) == 0);
    ADC_CH_REMAP1_REG = (ADC_CH_REMAP1_REG & ~0x0F000000) | (chan_auto_remap9 << 24);
}

__INLINE uint8_t adc_ch_remap1__chan_auto_remap10__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP1_REG;
    return ((localVal & 0x00F00000) >> 20);
}

__INLINE void adc_ch_remap1__chan_auto_remap10__setf(uint8_t chan_auto_remap10)
{
    ASSERT_ERR(((chan_auto_remap10 << 20) & ~0x00F00000) == 0);
    ADC_CH_REMAP1_REG = (ADC_CH_REMAP1_REG & ~0x00F00000) | (chan_auto_remap10 << 20);
}

__INLINE uint8_t adc_ch_remap1__chan_auto_remap11__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP1_REG;
    return ((localVal & 0x000F0000) >> 16);
}

__INLINE void adc_ch_remap1__chan_auto_remap11__setf(uint8_t chan_auto_remap11)
{
    ASSERT_ERR(((chan_auto_remap11 << 16) & ~0x000F0000) == 0);
    ADC_CH_REMAP1_REG = (ADC_CH_REMAP1_REG & ~0x000F0000) | (chan_auto_remap11 << 16);
}

__INLINE uint8_t adc_ch_remap1__chan_auto_remap12__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP1_REG;
    return ((localVal & 0x0000F000) >> 12);
}

__INLINE void adc_ch_remap1__chan_auto_remap12__setf(uint8_t chan_auto_remap12)
{
    ASSERT_ERR(((chan_auto_remap12 << 12) & ~0x0000F000) == 0);
    ADC_CH_REMAP1_REG = (ADC_CH_REMAP1_REG & ~0x0000F000) | (chan_auto_remap12 << 12);
}

__INLINE uint8_t adc_ch_remap1__chan_auto_remap13__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP1_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE void adc_ch_remap1__chan_auto_remap13__setf(uint8_t chan_auto_remap13)
{
    ASSERT_ERR(((chan_auto_remap13 << 8) & ~0x00000F00) == 0);
    ADC_CH_REMAP1_REG = (ADC_CH_REMAP1_REG & ~0x00000F00) | (chan_auto_remap13 << 8);
}

__INLINE uint8_t adc_ch_remap1__chan_auto_remap14__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP1_REG;
    return ((localVal & 0x000000F0) >> 4);
}

__INLINE void adc_ch_remap1__chan_auto_remap14__setf(uint8_t chan_auto_remap14)
{
    ASSERT_ERR(((chan_auto_remap14 << 4) & ~0x000000F0) == 0);
    ADC_CH_REMAP1_REG = (ADC_CH_REMAP1_REG & ~0x000000F0) | (chan_auto_remap14 << 4);
}

__INLINE uint8_t adc_ch_remap1__chan_auto_remap15__getf(void)
{
    uint32_t localVal = ADC_CH_REMAP1_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void adc_ch_remap1__chan_auto_remap15__setf(uint8_t chan_auto_remap15)
{
    ASSERT_ERR(((chan_auto_remap15 << 0) & ~0x0000000F) == 0);
    ADC_CH_REMAP1_REG = (ADC_CH_REMAP1_REG & ~0x0000000F) | (chan_auto_remap15 << 0);
}


#endif // _XC_REG_ADC_H_

