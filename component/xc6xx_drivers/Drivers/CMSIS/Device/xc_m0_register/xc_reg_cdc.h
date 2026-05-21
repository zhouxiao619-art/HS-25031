#ifndef _XC_REG_CDC_H_
#define _XC_REG_CDC_H_

#include <stdint.h>
#include "xc_reg_offset.h"

#define XC_REG_CDC_BASE_ADDR 0x50004000

#define XC_REG_CDC_DECODING_MASK 0x0000003F

/**
 * @brief CDC_ANA_REG0 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31              PDVBIAS   0
 *     30               PDBIAS   0
 *     29                PDMIC   0
 *     28                PDSTO   0
 *     27               PDPGAL   0
 *     26               PDPGAR   0
 *     25               PDSDML   0
 *     24               PDSDMR   0
 *     22             VBCTRL_L   0
 *     21               MICSEL   0
 *     20              MICGAIN   0
 *  19:16              STOGAIN   0x0
 *  15:12              ADCVOLL   0x0
 *  11:08              ADCVOLR   0x0
 *  07:04             ADINSELL   0x0
 *  03:00             ADINSELR   0x0
 * </pre>
 */
#define CDC_ANA_REG0_REG    (*(volatile uint32_t *)(0x50004000))
#define CDC_ANA_REG0_ADDR   0x50004000
#define CDC_ANA_REG0_OFFSET 0x00000000

__INLINE uint32_t cdc_ana_reg0_get(void)
{
    return CDC_ANA_REG0_REG;
}

__INLINE void cdc_ana_reg0_set(uint32_t value)
{
    CDC_ANA_REG0_REG = value;
}

// field definitions
#define PDVBIAS_BIT     0x80000000
#define PDVBIAS_POS     31
#define CDC_PDBIAS_BIT  0x40000000
#define CDC_PDBIAS_POS  30
#define PDMIC_BIT       0x20000000
#define PDMIC_POS       29
#define PDSTO_BIT       0x10000000
#define PDSTO_POS       28
#define PDPGAL_BIT      0x08000000
#define PDPGAL_POS      27
#define PDPGAR_BIT      0x04000000
#define PDPGAR_POS      26
#define PDSDML_BIT      0x02000000
#define PDSDML_POS      25
#define PDSDMR_BIT      0x01000000
#define PDSDMR_POS      24
#define VBCTRL_L_BIT    0x00400000
#define VBCTRL_L_POS    22
#define MICSEL_BIT      0x00200000
#define MICSEL_POS      21
#define MICGAIN_BIT     0x00100000
#define MICGAIN_POS     20
#define STOGAIN_MASK    0x000F0000
#define STOGAIN_LSB     16
#define STOGAIN_WIDTH   0x00000004
#define ADCVOLL_MASK    0x0000F000
#define ADCVOLL_LSB     12
#define ADCVOLL_WIDTH   0x00000004
#define ADCVOLR_MASK    0x00000F00
#define ADCVOLR_LSB     8
#define ADCVOLR_WIDTH   0x00000004
#define ADINSELL_MASK   0x000000F0
#define ADINSELL_LSB    4
#define ADINSELL_WIDTH  0x00000004
#define ADINSELR_MASK   0x0000000F
#define ADINSELR_LSB    0
#define ADINSELR_WIDTH  0x00000004

#define PDVBIAS_RST     0x0
#define PDBIAS_RST      0x0
#define PDMIC_RST       0x0
#define PDSTO_RST       0x0
#define PDPGAL_RST      0x0
#define PDPGAR_RST      0x0
#define PDSDML_RST      0x0
#define PDSDMR_RST      0x0
#define VBCTRL_L_RST    0x0
#define MICSEL_RST      0x0
#define MICGAIN_RST     0x0
#define STOGAIN_RST     0x0
#define ADCVOLL_RST     0x0
#define ADCVOLR_RST     0x0
#define ADINSELL_RST    0x0
#define ADINSELR_RST    0x0

__INLINE void cdc_ana_reg0_pack(uint8_t pdvbias, uint8_t pdbias, uint8_t pdmic, uint8_t pdsto, uint8_t pdpgal, uint8_t pdpgar, uint8_t pdsdml, uint8_t pdsdmr, uint8_t vbctrl_l, uint8_t micsel, uint8_t micgain, uint8_t stogain, uint8_t adcvoll, uint8_t adcvolr, uint8_t adinsell, uint8_t adinselr)
{
    ASSERT_ERR(((pdvbias << 31) & ~0x80000000) == 0);
    ASSERT_ERR(((pdbias << 30) & ~0x40000000) == 0);
    ASSERT_ERR(((pdmic << 29) & ~0x20000000) == 0);
    ASSERT_ERR(((pdsto << 28) & ~0x10000000) == 0);
    ASSERT_ERR(((pdpgal << 27) & ~0x08000000) == 0);
    ASSERT_ERR(((pdpgar << 26) & ~0x04000000) == 0);
    ASSERT_ERR(((pdsdml << 25) & ~0x02000000) == 0);
    ASSERT_ERR(((pdsdmr << 24) & ~0x01000000) == 0);
    ASSERT_ERR(((vbctrl_l << 22) & ~0x00400000) == 0);
    ASSERT_ERR(((micsel << 21) & ~0x00200000) == 0);
    ASSERT_ERR(((micgain << 20) & ~0x00100000) == 0);
    ASSERT_ERR(((stogain << 16) & ~0x000F0000) == 0);
    ASSERT_ERR(((adcvoll << 12) & ~0x0000F000) == 0);
    ASSERT_ERR(((adcvolr << 8) & ~0x00000F00) == 0);
    ASSERT_ERR(((adinsell << 4) & ~0x000000F0) == 0);
    ASSERT_ERR(((adinselr << 0) & ~0x0000000F) == 0);
    CDC_ANA_REG0_REG =  (pdvbias << 31) | (pdbias << 30) | (pdmic << 29) | (pdsto << 28) | (pdpgal << 27) | (pdpgar << 26) | (pdsdml << 25) | (pdsdmr << 24) | (vbctrl_l << 22) | (micsel << 21) | (micgain << 20) | (stogain << 16) | (adcvoll << 12) | (adcvolr << 8) | (adinsell << 4) | (adinselr << 0);
}

__INLINE void cdc_ana_reg0_unpack(uint8_t* pdvbias, uint8_t* pdbias, uint8_t* pdmic, uint8_t* pdsto, uint8_t* pdpgal, uint8_t* pdpgar, uint8_t* pdsdml, uint8_t* pdsdmr, uint8_t* vbctrl_l, uint8_t* micsel, uint8_t* micgain, uint8_t* stogain, uint8_t* adcvoll, uint8_t* adcvolr, uint8_t* adinsell, uint8_t* adinselr)
{
    uint32_t localVal = CDC_ANA_REG0_REG;

    *pdvbias = (localVal & 0x80000000) >> 31;
    *pdbias = (localVal & 0x40000000) >> 30;
    *pdmic = (localVal & 0x20000000) >> 29;
    *pdsto = (localVal & 0x10000000) >> 28;
    *pdpgal = (localVal & 0x08000000) >> 27;
    *pdpgar = (localVal & 0x04000000) >> 26;
    *pdsdml = (localVal & 0x02000000) >> 25;
    *pdsdmr = (localVal & 0x01000000) >> 24;
    *vbctrl_l = (localVal & 0x00400000) >> 22;
    *micsel = (localVal & 0x00200000) >> 21;
    *micgain = (localVal & 0x00100000) >> 20;
    *stogain = (localVal & 0x000F0000) >> 16;
    *adcvoll = (localVal & 0x0000F000) >> 12;
    *adcvolr = (localVal & 0x00000F00) >> 8;
    *adinsell = (localVal & 0x000000F0) >> 4;
    *adinselr = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cdc_ana_reg0__pdvbias__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x80000000) >> 31);
}

__INLINE void cdc_ana_reg0__pdvbias__setf(uint8_t pdvbias)
{
    ASSERT_ERR(((pdvbias << 31) & ~0x80000000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x80000000) | (pdvbias << 31);
}

__INLINE uint8_t cdc_ana_reg0__pdbias__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x40000000) >> 30);
}

__INLINE void cdc_ana_reg0__pdbias__setf(uint8_t pdbias)
{
    ASSERT_ERR(((pdbias << 30) & ~0x40000000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x40000000) | (pdbias << 30);
}

__INLINE uint8_t cdc_ana_reg0__pdmic__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x20000000) >> 29);
}

__INLINE void cdc_ana_reg0__pdmic__setf(uint8_t pdmic)
{
    ASSERT_ERR(((pdmic << 29) & ~0x20000000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x20000000) | (pdmic << 29);
}

__INLINE uint8_t cdc_ana_reg0__pdsto__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x10000000) >> 28);
}

__INLINE void cdc_ana_reg0__pdsto__setf(uint8_t pdsto)
{
    ASSERT_ERR(((pdsto << 28) & ~0x10000000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x10000000) | (pdsto << 28);
}

__INLINE uint8_t cdc_ana_reg0__pdpgal__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x08000000) >> 27);
}

__INLINE void cdc_ana_reg0__pdpgal__setf(uint8_t pdpgal)
{
    ASSERT_ERR(((pdpgal << 27) & ~0x08000000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x08000000) | (pdpgal << 27);
}

__INLINE uint8_t cdc_ana_reg0__pdpgar__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x04000000) >> 26);
}

__INLINE void cdc_ana_reg0__pdpgar__setf(uint8_t pdpgar)
{
    ASSERT_ERR(((pdpgar << 26) & ~0x04000000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x04000000) | (pdpgar << 26);
}

__INLINE uint8_t cdc_ana_reg0__pdsdml__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x02000000) >> 25);
}

__INLINE void cdc_ana_reg0__pdsdml__setf(uint8_t pdsdml)
{
    ASSERT_ERR(((pdsdml << 25) & ~0x02000000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x02000000) | (pdsdml << 25);
}

__INLINE uint8_t cdc_ana_reg0__pdsdmr__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x01000000) >> 24);
}

__INLINE void cdc_ana_reg0__pdsdmr__setf(uint8_t pdsdmr)
{
    ASSERT_ERR(((pdsdmr << 24) & ~0x01000000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x01000000) | (pdsdmr << 24);
}

__INLINE uint8_t cdc_ana_reg0__vbctrl_l__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x00400000) >> 22);
}

__INLINE void cdc_ana_reg0__vbctrl_l__setf(uint8_t vbctrl_l)
{
    ASSERT_ERR(((vbctrl_l << 22) & ~0x00400000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x00400000) | (vbctrl_l << 22);
}

__INLINE uint8_t cdc_ana_reg0__micsel__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x00200000) >> 21);
}

__INLINE void cdc_ana_reg0__micsel__setf(uint8_t micsel)
{
    ASSERT_ERR(((micsel << 21) & ~0x00200000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x00200000) | (micsel << 21);
}

__INLINE uint8_t cdc_ana_reg0__micgain__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x00100000) >> 20);
}

__INLINE void cdc_ana_reg0__micgain__setf(uint8_t micgain)
{
    ASSERT_ERR(((micgain << 20) & ~0x00100000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x00100000) | (micgain << 20);
}

__INLINE uint8_t cdc_ana_reg0__stogain__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x000F0000) >> 16);
}

__INLINE void cdc_ana_reg0__stogain__setf(uint8_t stogain)
{
    ASSERT_ERR(((stogain << 16) & ~0x000F0000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x000F0000) | (stogain << 16);
}

__INLINE uint8_t cdc_ana_reg0__adcvoll__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x0000F000) >> 12);
}

__INLINE void cdc_ana_reg0__adcvoll__setf(uint8_t adcvoll)
{
    ASSERT_ERR(((adcvoll << 12) & ~0x0000F000) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x0000F000) | (adcvoll << 12);
}

__INLINE uint8_t cdc_ana_reg0__adcvolr__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE void cdc_ana_reg0__adcvolr__setf(uint8_t adcvolr)
{
    ASSERT_ERR(((adcvolr << 8) & ~0x00000F00) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x00000F00) | (adcvolr << 8);
}

__INLINE uint8_t cdc_ana_reg0__adinsell__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x000000F0) >> 4);
}

__INLINE void cdc_ana_reg0__adinsell__setf(uint8_t adinsell)
{
    ASSERT_ERR(((adinsell << 4) & ~0x000000F0) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x000000F0) | (adinsell << 4);
}

__INLINE uint8_t cdc_ana_reg0__adinselr__getf(void)
{
    uint32_t localVal = CDC_ANA_REG0_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cdc_ana_reg0__adinselr__setf(uint8_t adinselr)
{
    ASSERT_ERR(((adinselr << 0) & ~0x0000000F) == 0);
    CDC_ANA_REG0_REG = (CDC_ANA_REG0_REG & ~0x0000000F) | (adinselr << 0);
}

/**
 * @brief CDC_ANA_REG1 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:28               DMSELL   0x0
 *  27:24               DMSELR   0x0
 *  19:16               DACAVR   0x0
 *  11:08               DACAVL   0x0
 *     03              DMICSEL   0
 *     02                ENADC   0
 *     01                ENHPF   0
 *     00              ADCMONO   0
 * </pre>
 */
#define CDC_ANA_REG1_REG    (*(volatile uint32_t *)(0x50004004))
#define CDC_ANA_REG1_ADDR   0x50004004
#define CDC_ANA_REG1_OFFSET 0x00000004

__INLINE uint32_t cdc_ana_reg1_get(void)
{
    return CDC_ANA_REG1_REG;
}

__INLINE void cdc_ana_reg1_set(uint32_t value)
{
    CDC_ANA_REG1_REG = value;
}

// field definitions
#define DMSELL_MASK    0xF0000000
#define DMSELL_LSB     28
#define DMSELL_WIDTH   0x00000004
#define DMSELR_MASK    0x0F000000
#define DMSELR_LSB     24
#define DMSELR_WIDTH   0x00000004
#define DACAVR_MASK    0x000F0000
#define DACAVR_LSB     16
#define DACAVR_WIDTH   0x00000004
#define DACAVL_MASK    0x00000F00
#define DACAVL_LSB     8
#define DACAVL_WIDTH   0x00000004
#define DMICSEL_BIT    0x00000008
#define DMICSEL_POS    3
#define ENADC_BIT      0x00000004
#define ENADC_POS      2
#define ENHPF_BIT      0x00000002
#define ENHPF_POS      1
#define ADCMONO_BIT    0x00000001
#define ADCMONO_POS    0

#define DMSELL_RST     0x0
#define DMSELR_RST     0x0
#define DACAVR_RST     0x0
#define DACAVL_RST     0x0
#define DMICSEL_RST    0x0
#define ENADC_RST      0x0
#define ENHPF_RST      0x0
#define ADCMONO_RST    0x0

__INLINE void cdc_ana_reg1_pack(uint8_t dmsell, uint8_t dmselr, uint8_t dacavr, uint8_t dacavl, uint8_t dmicsel, uint8_t enadc, uint8_t enhpf, uint8_t adcmono)
{
    ASSERT_ERR(((dmsell << 28) & ~0xF0000000) == 0);
    ASSERT_ERR(((dmselr << 24) & ~0x0F000000) == 0);
    ASSERT_ERR(((dacavr << 16) & ~0x000F0000) == 0);
    ASSERT_ERR(((dacavl << 8) & ~0x00000F00) == 0);
    ASSERT_ERR(((dmicsel << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((enadc << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((enhpf << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((adcmono << 0) & ~0x00000001) == 0);
    CDC_ANA_REG1_REG =  (dmsell << 28) | (dmselr << 24) | (dacavr << 16) | (dacavl << 8) | (dmicsel << 3) | (enadc << 2) | (enhpf << 1) | (adcmono << 0);
}

__INLINE void cdc_ana_reg1_unpack(uint8_t* dmsell, uint8_t* dmselr, uint8_t* dacavr, uint8_t* dacavl, uint8_t* dmicsel, uint8_t* enadc, uint8_t* enhpf, uint8_t* adcmono)
{
    uint32_t localVal = CDC_ANA_REG1_REG;

    *dmsell = (localVal & 0xF0000000) >> 28;
    *dmselr = (localVal & 0x0F000000) >> 24;
    *dacavr = (localVal & 0x000F0000) >> 16;
    *dacavl = (localVal & 0x00000F00) >> 8;
    *dmicsel = (localVal & 0x00000008) >> 3;
    *enadc = (localVal & 0x00000004) >> 2;
    *enhpf = (localVal & 0x00000002) >> 1;
    *adcmono = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cdc_ana_reg1__dmsell__getf(void)
{
    uint32_t localVal = CDC_ANA_REG1_REG;
    return ((localVal & 0xF0000000) >> 28);
}

__INLINE void cdc_ana_reg1__dmsell__setf(uint8_t dmsell)
{
    ASSERT_ERR(((dmsell << 28) & ~0xF0000000) == 0);
    CDC_ANA_REG1_REG = (CDC_ANA_REG1_REG & ~0xF0000000) | (dmsell << 28);
}

__INLINE uint8_t cdc_ana_reg1__dmselr__getf(void)
{
    uint32_t localVal = CDC_ANA_REG1_REG;
    return ((localVal & 0x0F000000) >> 24);
}

__INLINE void cdc_ana_reg1__dmselr__setf(uint8_t dmselr)
{
    ASSERT_ERR(((dmselr << 24) & ~0x0F000000) == 0);
    CDC_ANA_REG1_REG = (CDC_ANA_REG1_REG & ~0x0F000000) | (dmselr << 24);
}

__INLINE uint8_t cdc_ana_reg1__dacavr__getf(void)
{
    uint32_t localVal = CDC_ANA_REG1_REG;
    return ((localVal & 0x000F0000) >> 16);
}

__INLINE void cdc_ana_reg1__dacavr__setf(uint8_t dacavr)
{
    ASSERT_ERR(((dacavr << 16) & ~0x000F0000) == 0);
    CDC_ANA_REG1_REG = (CDC_ANA_REG1_REG & ~0x000F0000) | (dacavr << 16);
}

__INLINE uint8_t cdc_ana_reg1__dacavl__getf(void)
{
    uint32_t localVal = CDC_ANA_REG1_REG;
    return ((localVal & 0x00000F00) >> 8);
}

__INLINE void cdc_ana_reg1__dacavl__setf(uint8_t dacavl)
{
    ASSERT_ERR(((dacavl << 8) & ~0x00000F00) == 0);
    CDC_ANA_REG1_REG = (CDC_ANA_REG1_REG & ~0x00000F00) | (dacavl << 8);
}

__INLINE uint8_t cdc_ana_reg1__hpfbypass__getf(void)
{
    uint32_t localVal = CDC_ANA_REG1_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cdc_ana_reg1__hpfbypass__setf(uint8_t hpfbypass)
{
    ASSERT_ERR(((hpfbypass << 3) & ~0x00000010) == 0);
    CDC_ANA_REG1_REG = (CDC_ANA_REG1_REG & ~0x00000010) | (hpfbypass << 4);
}

__INLINE uint8_t cdc_ana_reg1__dmicsel__getf(void)
{
    uint32_t localVal = CDC_ANA_REG1_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cdc_ana_reg1__dmicsel__setf(uint8_t dmicsel)
{
    ASSERT_ERR(((dmicsel << 3) & ~0x00000008) == 0);
    CDC_ANA_REG1_REG = (CDC_ANA_REG1_REG & ~0x00000008) | (dmicsel << 3);
}

__INLINE uint8_t cdc_ana_reg1__enadc__getf(void)
{
    uint32_t localVal = CDC_ANA_REG1_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cdc_ana_reg1__enadc__setf(uint8_t enadc)
{
    ASSERT_ERR(((enadc << 2) & ~0x00000004) == 0);
    CDC_ANA_REG1_REG = (CDC_ANA_REG1_REG & ~0x00000004) | (enadc << 2);
}

__INLINE uint8_t cdc_ana_reg1__enhpf__getf(void)
{
    uint32_t localVal = CDC_ANA_REG1_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cdc_ana_reg1__enhpf__setf(uint8_t enhpf)
{
    ASSERT_ERR(((enhpf << 1) & ~0x00000002) == 0);
    CDC_ANA_REG1_REG = (CDC_ANA_REG1_REG & ~0x00000002) | (enhpf << 1);
}

__INLINE uint8_t cdc_ana_reg1__adcmono__getf(void)
{
    uint32_t localVal = CDC_ANA_REG1_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cdc_ana_reg1__adcmono__setf(uint8_t adcmono)
{
    ASSERT_ERR(((adcmono << 0) & ~0x00000001) == 0);
    CDC_ANA_REG1_REG = (CDC_ANA_REG1_REG & ~0x00000001) | (adcmono << 0);
}

/**
 * @brief CDC_ANA_REG2 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24              DACVOLR   0x0
 *  23:16              DACVOLL   0x0
 *     12                ENDAC   0
 *  11:10              DACMONO   0x0
 *     09               DMUTEL   0
 *     08               DMUTER   0
 *     07                HPSEN   0
 *     06               VMSEL1   0
 *     05               VMSEL2   0
 *  04:00                ICTRL   0x0
 * </pre>
 */
#define CDC_ANA_REG2_REG    (*(volatile uint32_t *)(0x50004008))
#define CDC_ANA_REG2_ADDR   0x50004008
#define CDC_ANA_REG2_OFFSET 0x00000008

__INLINE uint32_t cdc_ana_reg2_get(void)
{
    return CDC_ANA_REG2_REG;
}

__INLINE void cdc_ana_reg2_set(uint32_t value)
{
    CDC_ANA_REG2_REG = value;
}

// field definitions
#define DACVOLR_MASK   0xFF000000
#define DACVOLR_LSB    24
#define DACVOLR_WIDTH  0x00000008
#define DACVOLL_MASK   0x00FF0000
#define DACVOLL_LSB    16
#define DACVOLL_WIDTH  0x00000008
#define ENDAC_BIT      0x00001000
#define ENDAC_POS      12
#define DACMONO_MASK   0x00000C00
#define DACMONO_LSB    10
#define DACMONO_WIDTH  0x00000002
#define DMUTEL_BIT     0x00000200
#define DMUTEL_POS     9
#define DMUTER_BIT     0x00000100
#define DMUTER_POS     8
#define HPSEN_BIT      0x00000080
#define HPSEN_POS      7
#define VMSEL1_BIT     0x00000040
#define VMSEL1_POS     6
#define VMSEL2_BIT     0x00000020
#define VMSEL2_POS     5
#define ICTRL_MASK     0x0000001F
#define ICTRL_LSB      0
#define ICTRL_WIDTH    0x00000005

#define DACVOLR_RST    0x0
#define DACVOLL_RST    0x0
#define ENDAC_RST      0x0
#define DACMONO_RST    0x0
#define DMUTEL_RST     0x0
#define DMUTER_RST     0x0
#define HPSEN_RST      0x0
#define VMSEL1_RST     0x0
#define VMSEL2_RST     0x0
#define ICTRL_RST      0x0

__INLINE void cdc_ana_reg2_pack(uint8_t dacvolr, uint8_t dacvoll, uint8_t endac, uint8_t dacmono, uint8_t dmutel, uint8_t dmuter, uint8_t hpsen, uint8_t vmsel1, uint8_t vmsel2, uint8_t ictrl)
{
    ASSERT_ERR(((dacvolr << 24) & ~0xFF000000) == 0);
    ASSERT_ERR(((dacvoll << 16) & ~0x00FF0000) == 0);
    ASSERT_ERR(((endac << 12) & ~0x00001000) == 0);
    ASSERT_ERR(((dacmono << 10) & ~0x00000C00) == 0);
    ASSERT_ERR(((dmutel << 9) & ~0x00000200) == 0);
    ASSERT_ERR(((dmuter << 8) & ~0x00000100) == 0);
    ASSERT_ERR(((hpsen << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((vmsel1 << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((vmsel2 << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((ictrl << 0) & ~0x0000001F) == 0);
    CDC_ANA_REG2_REG =  (dacvolr << 24) | (dacvoll << 16) | (endac << 12) | (dacmono << 10) | (dmutel << 9) | (dmuter << 8) | (hpsen << 7) | (vmsel1 << 6) | (vmsel2 << 5) | (ictrl << 0);
}

__INLINE void cdc_ana_reg2_unpack(uint8_t* dacvolr, uint8_t* dacvoll, uint8_t* endac, uint8_t* dacmono, uint8_t* dmutel, uint8_t* dmuter, uint8_t* hpsen, uint8_t* vmsel1, uint8_t* vmsel2, uint8_t* ictrl)
{
    uint32_t localVal = CDC_ANA_REG2_REG;

    *dacvolr = (localVal & 0xFF000000) >> 24;
    *dacvoll = (localVal & 0x00FF0000) >> 16;
    *endac = (localVal & 0x00001000) >> 12;
    *dacmono = (localVal & 0x00000C00) >> 10;
    *dmutel = (localVal & 0x00000200) >> 9;
    *dmuter = (localVal & 0x00000100) >> 8;
    *hpsen = (localVal & 0x00000080) >> 7;
    *vmsel1 = (localVal & 0x00000040) >> 6;
    *vmsel2 = (localVal & 0x00000020) >> 5;
    *ictrl = (localVal & 0x0000001F) >> 0;
}

__INLINE uint8_t cdc_ana_reg2__dacvolr__getf(void)
{
    uint32_t localVal = CDC_ANA_REG2_REG;
    return ((localVal & 0xFF000000) >> 24);
}

__INLINE void cdc_ana_reg2__dacvolr__setf(uint8_t dacvolr)
{
    ASSERT_ERR(((dacvolr << 24) & ~0xFF000000) == 0);
    CDC_ANA_REG2_REG = (CDC_ANA_REG2_REG & ~0xFF000000) | (dacvolr << 24);
}

__INLINE uint8_t cdc_ana_reg2__dacvoll__getf(void)
{
    uint32_t localVal = CDC_ANA_REG2_REG;
    return ((localVal & 0x00FF0000) >> 16);
}

__INLINE void cdc_ana_reg2__dacvoll__setf(uint8_t dacvoll)
{
    ASSERT_ERR(((dacvoll << 16) & ~0x00FF0000) == 0);
    CDC_ANA_REG2_REG = (CDC_ANA_REG2_REG & ~0x00FF0000) | (dacvoll << 16);
}

__INLINE uint8_t cdc_ana_reg2__endac__getf(void)
{
    uint32_t localVal = CDC_ANA_REG2_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE void cdc_ana_reg2__endac__setf(uint8_t endac)
{
    ASSERT_ERR(((endac << 12) & ~0x00001000) == 0);
    CDC_ANA_REG2_REG = (CDC_ANA_REG2_REG & ~0x00001000) | (endac << 12);
}

__INLINE uint8_t cdc_ana_reg2__dacmono__getf(void)
{
    uint32_t localVal = CDC_ANA_REG2_REG;
    return ((localVal & 0x00000C00) >> 10);
}

__INLINE void cdc_ana_reg2__dacmono__setf(uint8_t dacmono)
{
    ASSERT_ERR(((dacmono << 10) & ~0x00000C00) == 0);
    CDC_ANA_REG2_REG = (CDC_ANA_REG2_REG & ~0x00000C00) | (dacmono << 10);
}

__INLINE uint8_t cdc_ana_reg2__dmutel__getf(void)
{
    uint32_t localVal = CDC_ANA_REG2_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE void cdc_ana_reg2__dmutel__setf(uint8_t dmutel)
{
    ASSERT_ERR(((dmutel << 9) & ~0x00000200) == 0);
    CDC_ANA_REG2_REG = (CDC_ANA_REG2_REG & ~0x00000200) | (dmutel << 9);
}

__INLINE uint8_t cdc_ana_reg2__dmuter__getf(void)
{
    uint32_t localVal = CDC_ANA_REG2_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE void cdc_ana_reg2__dmuter__setf(uint8_t dmuter)
{
    ASSERT_ERR(((dmuter << 8) & ~0x00000100) == 0);
    CDC_ANA_REG2_REG = (CDC_ANA_REG2_REG & ~0x00000100) | (dmuter << 8);
}

__INLINE uint8_t cdc_ana_reg2__hpsen__getf(void)
{
    uint32_t localVal = CDC_ANA_REG2_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void cdc_ana_reg2__hpsen__setf(uint8_t hpsen)
{
    ASSERT_ERR(((hpsen << 7) & ~0x00000080) == 0);
    CDC_ANA_REG2_REG = (CDC_ANA_REG2_REG & ~0x00000080) | (hpsen << 7);
}

__INLINE uint8_t cdc_ana_reg2__vmsel1__getf(void)
{
    uint32_t localVal = CDC_ANA_REG2_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void cdc_ana_reg2__vmsel1__setf(uint8_t vmsel1)
{
    ASSERT_ERR(((vmsel1 << 6) & ~0x00000040) == 0);
    CDC_ANA_REG2_REG = (CDC_ANA_REG2_REG & ~0x00000040) | (vmsel1 << 6);
}

__INLINE uint8_t cdc_ana_reg2__vmsel2__getf(void)
{
    uint32_t localVal = CDC_ANA_REG2_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cdc_ana_reg2__vmsel2__setf(uint8_t vmsel2)
{
    ASSERT_ERR(((vmsel2 << 5) & ~0x00000020) == 0);
    CDC_ANA_REG2_REG = (CDC_ANA_REG2_REG & ~0x00000020) | (vmsel2 << 5);
}

__INLINE uint8_t cdc_ana_reg2__ictrl__getf(void)
{
    uint32_t localVal = CDC_ANA_REG2_REG;
    return ((localVal & 0x0000001F) >> 0);
}

__INLINE void cdc_ana_reg2__ictrl__setf(uint8_t ictrl)
{
    ASSERT_ERR(((ictrl << 0) & ~0x0000001F) == 0);
    CDC_ANA_REG2_REG = (CDC_ANA_REG2_REG & ~0x0000001F) | (ictrl << 0);
}

/**
 * @brief CDC_ANA_REG3 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     31                PDCHG   0
 *     30                  PDL   0
 *     29                PDPAL   0
 *     28                PDPAR   0
 *     27                  PDR   0
 *     26              PDVMOS1   0
 *     25              PDVMOS2   0
 *     24                PDSEN   0
 *     15                PDSEL   0
 *  14:11               SELVOL   0x0
 *  10:08                SMSEL   0x0
 *     04              I2SLOOP   0
 *     03            ADCLK_INV   0
 *     02            DACLK_INV   0
 *     01            I2SBITWID   0
 *     00              I2SMODE   0
 * </pre>
 */
#define CDC_ANA_REG3_REG    (*(volatile uint32_t *)(0x5000400C))
#define CDC_ANA_REG3_ADDR   0x5000400C
#define CDC_ANA_REG3_OFFSET 0x0000000C

__INLINE uint32_t cdc_ana_reg3_get(void)
{
    return CDC_ANA_REG3_REG;
}

__INLINE void cdc_ana_reg3_set(uint32_t value)
{
    CDC_ANA_REG3_REG = value;
}

// field definitions
#define PDCHG_BIT        0x80000000
#define PDCHG_POS        31
#define PDL_BIT          0x40000000
#define PDL_POS          30
#define PDPAL_BIT        0x20000000
#define PDPAL_POS        29
#define PDPAR_BIT        0x10000000
#define PDPAR_POS        28
#define PDR_BIT          0x08000000
#define PDR_POS          27
#define PDVMOS1_BIT      0x04000000
#define PDVMOS1_POS      26
#define PDVMOS2_BIT      0x02000000
#define PDVMOS2_POS      25
#define PDSEN_BIT        0x01000000
#define PDSEN_POS        24
#define PDSEL_BIT        0x00008000
#define PDSEL_POS        15
#define SELVOL_MASK      0x00007800
#define SELVOL_LSB       11
#define SELVOL_WIDTH     0x00000004
#define SMSEL_MASK       0x00000700
#define SMSEL_LSB        8
#define SMSEL_WIDTH      0x00000003
#define I2SLOOP_BIT      0x00000010
#define I2SLOOP_POS      4
#define ADCLK_INV_BIT    0x00000008
#define ADCLK_INV_POS    3
#define DACLK_INV_BIT    0x00000004
#define DACLK_INV_POS    2
#define I2SBITWID_BIT    0x00000002
#define I2SBITWID_POS    1
#define I2SMODE_BIT      0x00000001
#define I2SMODE_POS      0

#define PDCHG_RST        0x0
#define PDL_RST          0x0
#define PDPAL_RST        0x0
#define PDPAR_RST        0x0
#define PDR_RST          0x0
#define PDVMOS1_RST      0x0
#define PDVMOS2_RST      0x0
#define PDSEN_RST        0x0
#define PDSEL_RST        0x0
#define SELVOL_RST       0x0
#define SMSEL_RST        0x0
#define I2SLOOP_RST      0x0
#define ADCLK_INV_RST    0x0
#define DACLK_INV_RST    0x0
#define I2SBITWID_RST    0x0
#define I2SMODE_RST      0x0

__INLINE void cdc_ana_reg3_pack(uint8_t pdchg, uint8_t pdl, uint8_t pdpal, uint8_t pdpar, uint8_t pdr, uint8_t pdvmos1, uint8_t pdvmos2, uint8_t pdsen, uint8_t pdsel, uint8_t selvol, uint8_t smsel, uint8_t i2sloop, uint8_t adclk_inv, uint8_t daclk_inv, uint8_t i2sbitwid, uint8_t i2smode)
{
    ASSERT_ERR(((pdchg << 31) & ~0x80000000) == 0);
    ASSERT_ERR(((pdl << 30) & ~0x40000000) == 0);
    ASSERT_ERR(((pdpal << 29) & ~0x20000000) == 0);
    ASSERT_ERR(((pdpar << 28) & ~0x10000000) == 0);
    ASSERT_ERR(((pdr << 27) & ~0x08000000) == 0);
    ASSERT_ERR(((pdvmos1 << 26) & ~0x04000000) == 0);
    ASSERT_ERR(((pdvmos2 << 25) & ~0x02000000) == 0);
    ASSERT_ERR(((pdsen << 24) & ~0x01000000) == 0);
    ASSERT_ERR(((pdsel << 15) & ~0x00008000) == 0);
    ASSERT_ERR(((selvol << 11) & ~0x00007800) == 0);
    ASSERT_ERR(((smsel << 8) & ~0x00000700) == 0);
    ASSERT_ERR(((i2sloop << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((adclk_inv << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((daclk_inv << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((i2sbitwid << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((i2smode << 0) & ~0x00000001) == 0);
    CDC_ANA_REG3_REG =  (pdchg << 31) | (pdl << 30) | (pdpal << 29) | (pdpar << 28) | (pdr << 27) | (pdvmos1 << 26) | (pdvmos2 << 25) | (pdsen << 24) | (pdsel << 15) | (selvol << 11) | (smsel << 8) | (i2sloop << 4) | (adclk_inv << 3) | (daclk_inv << 2) | (i2sbitwid << 1) | (i2smode << 0);
}

__INLINE void cdc_ana_reg3_unpack(uint8_t* pdchg, uint8_t* pdl, uint8_t* pdpal, uint8_t* pdpar, uint8_t* pdr, uint8_t* pdvmos1, uint8_t* pdvmos2, uint8_t* pdsen, uint8_t* pdsel, uint8_t* selvol, uint8_t* smsel, uint8_t* i2sloop, uint8_t* adclk_inv, uint8_t* daclk_inv, uint8_t* i2sbitwid, uint8_t* i2smode)
{
    uint32_t localVal = CDC_ANA_REG3_REG;

    *pdchg = (localVal & 0x80000000) >> 31;
    *pdl = (localVal & 0x40000000) >> 30;
    *pdpal = (localVal & 0x20000000) >> 29;
    *pdpar = (localVal & 0x10000000) >> 28;
    *pdr = (localVal & 0x08000000) >> 27;
    *pdvmos1 = (localVal & 0x04000000) >> 26;
    *pdvmos2 = (localVal & 0x02000000) >> 25;
    *pdsen = (localVal & 0x01000000) >> 24;
    *pdsel = (localVal & 0x00008000) >> 15;
    *selvol = (localVal & 0x00007800) >> 11;
    *smsel = (localVal & 0x00000700) >> 8;
    *i2sloop = (localVal & 0x00000010) >> 4;
    *adclk_inv = (localVal & 0x00000008) >> 3;
    *daclk_inv = (localVal & 0x00000004) >> 2;
    *i2sbitwid = (localVal & 0x00000002) >> 1;
    *i2smode = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cdc_ana_reg3__pdchg__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x80000000) >> 31);
}

__INLINE void cdc_ana_reg3__pdchg__setf(uint8_t pdchg)
{
    ASSERT_ERR(((pdchg << 31) & ~0x80000000) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x80000000) | (pdchg << 31);
}

__INLINE uint8_t cdc_ana_reg3__pdl__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x40000000) >> 30);
}

__INLINE void cdc_ana_reg3__pdl__setf(uint8_t pdl)
{
    ASSERT_ERR(((pdl << 30) & ~0x40000000) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x40000000) | (pdl << 30);
}

__INLINE uint8_t cdc_ana_reg3__pdpal__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x20000000) >> 29);
}

__INLINE void cdc_ana_reg3__pdpal__setf(uint8_t pdpal)
{
    ASSERT_ERR(((pdpal << 29) & ~0x20000000) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x20000000) | (pdpal << 29);
}

__INLINE uint8_t cdc_ana_reg3__pdpar__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x10000000) >> 28);
}

__INLINE void cdc_ana_reg3__pdpar__setf(uint8_t pdpar)
{
    ASSERT_ERR(((pdpar << 28) & ~0x10000000) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x10000000) | (pdpar << 28);
}

__INLINE uint8_t cdc_ana_reg3__pdr__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x08000000) >> 27);
}

__INLINE void cdc_ana_reg3__pdr__setf(uint8_t pdr)
{
    ASSERT_ERR(((pdr << 27) & ~0x08000000) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x08000000) | (pdr << 27);
}

__INLINE uint8_t cdc_ana_reg3__pdvmos1__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x04000000) >> 26);
}

__INLINE void cdc_ana_reg3__pdvmos1__setf(uint8_t pdvmos1)
{
    ASSERT_ERR(((pdvmos1 << 26) & ~0x04000000) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x04000000) | (pdvmos1 << 26);
}

__INLINE uint8_t cdc_ana_reg3__pdvmos2__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x02000000) >> 25);
}

__INLINE void cdc_ana_reg3__pdvmos2__setf(uint8_t pdvmos2)
{
    ASSERT_ERR(((pdvmos2 << 25) & ~0x02000000) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x02000000) | (pdvmos2 << 25);
}

__INLINE uint8_t cdc_ana_reg3__pdsen__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x01000000) >> 24);
}

__INLINE void cdc_ana_reg3__pdsen__setf(uint8_t pdsen)
{
    ASSERT_ERR(((pdsen << 24) & ~0x01000000) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x01000000) | (pdsen << 24);
}

__INLINE uint8_t cdc_ana_reg3__pdsel__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x00008000) >> 15);
}

__INLINE void cdc_ana_reg3__pdsel__setf(uint8_t pdsel)
{
    ASSERT_ERR(((pdsel << 15) & ~0x00008000) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x00008000) | (pdsel << 15);
}

__INLINE uint8_t cdc_ana_reg3__selvol__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x00007800) >> 11);
}

__INLINE void cdc_ana_reg3__selvol__setf(uint8_t selvol)
{
    ASSERT_ERR(((selvol << 11) & ~0x00007800) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x00007800) | (selvol << 11);
}

__INLINE uint8_t cdc_ana_reg3__smsel__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x00000700) >> 8);
}

__INLINE void cdc_ana_reg3__smsel__setf(uint8_t smsel)
{
    ASSERT_ERR(((smsel << 8) & ~0x00000700) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x00000700) | (smsel << 8);
}

__INLINE uint8_t cdc_ana_reg3__i2sloop__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cdc_ana_reg3__i2sloop__setf(uint8_t i2sloop)
{
    ASSERT_ERR(((i2sloop << 4) & ~0x00000010) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x00000010) | (i2sloop << 4);
}

__INLINE uint8_t cdc_ana_reg3__adclk_inv__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cdc_ana_reg3__adclk_inv__setf(uint8_t adclk_inv)
{
    ASSERT_ERR(((adclk_inv << 3) & ~0x00000008) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x00000008) | (adclk_inv << 3);
}

__INLINE uint8_t cdc_ana_reg3__daclk_inv__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cdc_ana_reg3__daclk_inv__setf(uint8_t daclk_inv)
{
    ASSERT_ERR(((daclk_inv << 2) & ~0x00000004) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x00000004) | (daclk_inv << 2);
}

__INLINE uint8_t cdc_ana_reg3__i2sbitwid__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cdc_ana_reg3__i2sbitwid__setf(uint8_t i2sbitwid)
{
    ASSERT_ERR(((i2sbitwid << 1) & ~0x00000002) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x00000002) | (i2sbitwid << 1);
}

__INLINE uint8_t cdc_ana_reg3__i2smode__getf(void)
{
    uint32_t localVal = CDC_ANA_REG3_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cdc_ana_reg3__i2smode__setf(uint8_t i2smode)
{
    ASSERT_ERR(((i2smode << 0) & ~0x00000001) == 0);
    CDC_ANA_REG3_REG = (CDC_ANA_REG3_REG & ~0x00000001) | (i2smode << 0);
}

/**
 * @brief CDC_ANA_REG4 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  29:24             ACDC_VOL   0x0
 *  23:16                   NC   0x0
 *  15:08                   MC   0x0
 *     07               PLLBYP   0
 *     06              PLLMNEN   0
 *  03:00                  SEL   0x0
 * </pre>
 */
#define CDC_ANA_REG4_REG    (*(volatile uint32_t *)(0x50004010))
#define CDC_ANA_REG4_ADDR   0x50004010
#define CDC_ANA_REG4_OFFSET 0x00000010

__INLINE uint32_t cdc_ana_reg4_get(void)
{
    return CDC_ANA_REG4_REG;
}

__INLINE void cdc_ana_reg4_set(uint32_t value)
{
    CDC_ANA_REG4_REG = value;
}

// field definitions
#define ACDC_VOL_MASK   0x3F000000
#define ACDC_VOL_LSB    24
#define ACDC_VOL_WIDTH  0x00000006
#define NC_MASK         0x00FF0000
#define NC_LSB          16
#define NC_WIDTH        0x00000008
#define MC_MASK         0x0000FF00
#define MC_LSB          8
#define MC_WIDTH        0x00000008
#define PLLBYP_BIT      0x00000080
#define PLLBYP_POS      7
#define PLLMNEN_BIT     0x00000040
#define PLLMNEN_POS     6
#define SEL_MASK        0x0000000F
#define SEL_LSB         0
#define SEL_WIDTH       0x00000004

#define ACDC_VOL_RST    0x0
#define NC_RST          0x0
#define MC_RST          0x0
#define PLLBYP_RST      0x0
#define PLLMNEN_RST     0x0
#define SEL_RST         0x0

__INLINE void cdc_ana_reg4_pack(uint8_t acdc_vol, uint8_t nc, uint8_t mc, uint8_t pllbyp, uint8_t pllmnen, uint8_t sel)
{
    ASSERT_ERR(((acdc_vol << 24) & ~0x3F000000) == 0);
    ASSERT_ERR(((nc << 16) & ~0x00FF0000) == 0);
    ASSERT_ERR(((mc << 8) & ~0x0000FF00) == 0);
    ASSERT_ERR(((pllbyp << 7) & ~0x00000080) == 0);
    ASSERT_ERR(((pllmnen << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((sel << 0) & ~0x0000000F) == 0);
    CDC_ANA_REG4_REG =  (acdc_vol << 24) | (nc << 16) | (mc << 8) | (pllbyp << 7) | (pllmnen << 6) | (sel << 0);
}

__INLINE void cdc_ana_reg4_unpack(uint8_t* acdc_vol, uint8_t* nc, uint8_t* mc, uint8_t* pllbyp, uint8_t* pllmnen, uint8_t* sel)
{
    uint32_t localVal = CDC_ANA_REG4_REG;

    *acdc_vol = (localVal & 0x3F000000) >> 24;
    *nc = (localVal & 0x00FF0000) >> 16;
    *mc = (localVal & 0x0000FF00) >> 8;
    *pllbyp = (localVal & 0x00000080) >> 7;
    *pllmnen = (localVal & 0x00000040) >> 6;
    *sel = (localVal & 0x0000000F) >> 0;
}

__INLINE uint8_t cdc_ana_reg4__acdc_vol__getf(void)
{
    uint32_t localVal = CDC_ANA_REG4_REG;
    return ((localVal & 0x3F000000) >> 24);
}

__INLINE void cdc_ana_reg4__acdc_vol__setf(uint8_t acdc_vol)
{
    ASSERT_ERR(((acdc_vol << 24) & ~0x3F000000) == 0);
    CDC_ANA_REG4_REG = (CDC_ANA_REG4_REG & ~0x3F000000) | (acdc_vol << 24);
}

__INLINE uint8_t cdc_ana_reg4__nc__getf(void)
{
    uint32_t localVal = CDC_ANA_REG4_REG;
    return ((localVal & 0x00FF0000) >> 16);
}

__INLINE void cdc_ana_reg4__nc__setf(uint8_t nc)
{
    ASSERT_ERR(((nc << 16) & ~0x00FF0000) == 0);
    CDC_ANA_REG4_REG = (CDC_ANA_REG4_REG & ~0x00FF0000) | (nc << 16);
}

__INLINE uint8_t cdc_ana_reg4__mc__getf(void)
{
    uint32_t localVal = CDC_ANA_REG4_REG;
    return ((localVal & 0x0000FF00) >> 8);
}

__INLINE void cdc_ana_reg4__mc__setf(uint8_t mc)
{
    ASSERT_ERR(((mc << 8) & ~0x0000FF00) == 0);
    CDC_ANA_REG4_REG = (CDC_ANA_REG4_REG & ~0x0000FF00) | (mc << 8);
}

__INLINE uint8_t cdc_ana_reg4__pllbyp__getf(void)
{
    uint32_t localVal = CDC_ANA_REG4_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void cdc_ana_reg4__pllbyp__setf(uint8_t pllbyp)
{
    ASSERT_ERR(((pllbyp << 7) & ~0x00000080) == 0);
    CDC_ANA_REG4_REG = (CDC_ANA_REG4_REG & ~0x00000080) | (pllbyp << 7);
}

__INLINE uint8_t cdc_ana_reg4__pllmnen__getf(void)
{
    uint32_t localVal = CDC_ANA_REG4_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void cdc_ana_reg4__pllmnen__setf(uint8_t pllmnen)
{
    ASSERT_ERR(((pllmnen << 6) & ~0x00000040) == 0);
    CDC_ANA_REG4_REG = (CDC_ANA_REG4_REG & ~0x00000040) | (pllmnen << 6);
}

__INLINE uint8_t cdc_ana_reg4__sel__getf(void)
{
    uint32_t localVal = CDC_ANA_REG4_REG;
    return ((localVal & 0x0000000F) >> 0);
}

__INLINE void cdc_ana_reg4__sel__setf(uint8_t sel)
{
    ASSERT_ERR(((sel << 0) & ~0x0000000F) == 0);
    CDC_ANA_REG4_REG = (CDC_ANA_REG4_REG & ~0x0000000F) | (sel << 0);
}

/**
 * @brief CDC_ANA_REG5 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     04                 CFG3   0
 *     03                 CFG2   0
 *     02                 CFG1   0
 *     01                 CFG0   0
 *     00         dac_data_sel   0
 * </pre>
 */
#define CDC_ANA_REG5_REG    (*(volatile uint32_t *)(0x50004014))
#define CDC_ANA_REG5_ADDR   0x50004014
#define CDC_ANA_REG5_OFFSET 0x00000014

__INLINE uint32_t cdc_ana_reg5_get(void)
{
    return CDC_ANA_REG5_REG;
}

__INLINE void cdc_ana_reg5_set(uint32_t value)
{
    CDC_ANA_REG5_REG = value;
}

// field definitions
#define CFG3_BIT            0x00000010
#define CFG3_POS            4
#define CFG2_BIT            0x00000008
#define CFG2_POS            3
#define CFG1_BIT            0x00000004
#define CFG1_POS            2
#define CFG0_BIT            0x00000002
#define CFG0_POS            1
#define DAC_DATA_SEL_BIT    0x00000001
#define DAC_DATA_SEL_POS    0

#define CFG3_RST            0x0
#define CFG2_RST            0x0
#define CFG1_RST            0x0
#define CFG0_RST            0x0
#define DAC_DATA_SEL_RST    0x0

__INLINE void cdc_ana_reg5_pack(uint8_t cfg3, uint8_t cfg2, uint8_t cfg1, uint8_t cfg0, uint8_t dac_data_sel)
{
    ASSERT_ERR(((cfg3 << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((cfg2 << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((cfg1 << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((cfg0 << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((dac_data_sel << 0) & ~0x00000001) == 0);
    CDC_ANA_REG5_REG =  (cfg3 << 4) | (cfg2 << 3) | (cfg1 << 2) | (cfg0 << 1) | (dac_data_sel << 0);
}

__INLINE void cdc_ana_reg5_unpack(uint8_t* cfg3, uint8_t* cfg2, uint8_t* cfg1, uint8_t* cfg0, uint8_t* dac_data_sel)
{
    uint32_t localVal = CDC_ANA_REG5_REG;

    *cfg3 = (localVal & 0x00000010) >> 4;
    *cfg2 = (localVal & 0x00000008) >> 3;
    *cfg1 = (localVal & 0x00000004) >> 2;
    *cfg0 = (localVal & 0x00000002) >> 1;
    *dac_data_sel = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cdc_ana_reg5__cfg3__getf(void)
{
    uint32_t localVal = CDC_ANA_REG5_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cdc_ana_reg5__cfg3__setf(uint8_t cfg3)
{
    ASSERT_ERR(((cfg3 << 4) & ~0x00000010) == 0);
    CDC_ANA_REG5_REG = (CDC_ANA_REG5_REG & ~0x00000010) | (cfg3 << 4);
}

__INLINE uint8_t cdc_ana_reg5__cfg2__getf(void)
{
    uint32_t localVal = CDC_ANA_REG5_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cdc_ana_reg5__cfg2__setf(uint8_t cfg2)
{
    ASSERT_ERR(((cfg2 << 3) & ~0x00000008) == 0);
    CDC_ANA_REG5_REG = (CDC_ANA_REG5_REG & ~0x00000008) | (cfg2 << 3);
}

__INLINE uint8_t cdc_ana_reg5__cfg1__getf(void)
{
    uint32_t localVal = CDC_ANA_REG5_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cdc_ana_reg5__cfg1__setf(uint8_t cfg1)
{
    ASSERT_ERR(((cfg1 << 2) & ~0x00000004) == 0);
    CDC_ANA_REG5_REG = (CDC_ANA_REG5_REG & ~0x00000004) | (cfg1 << 2);
}

__INLINE uint8_t cdc_ana_reg5__cfg0__getf(void)
{
    uint32_t localVal = CDC_ANA_REG5_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cdc_ana_reg5__cfg0__setf(uint8_t cfg0)
{
    ASSERT_ERR(((cfg0 << 1) & ~0x00000002) == 0);
    CDC_ANA_REG5_REG = (CDC_ANA_REG5_REG & ~0x00000002) | (cfg0 << 1);
}

__INLINE uint8_t cdc_ana_reg5__dac_data_sel__getf(void)
{
    uint32_t localVal = CDC_ANA_REG5_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cdc_ana_reg5__dac_data_sel__setf(uint8_t dac_data_sel)
{
    ASSERT_ERR(((dac_data_sel << 0) & ~0x00000001) == 0);
    CDC_ANA_REG5_REG = (CDC_ANA_REG5_REG & ~0x00000001) | (dac_data_sel << 0);
}

/**
 * @brief CDC_ANA_REG6 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:24              ADC_DNL   0x0
 *     23            CLKD_INTI   0
 *     22             SEL_NONI   0
 *     21            SEL_PLLDA   0
 *     20            SEL_PLLAD   0
 *     19            ADC_DM8_2   0
 *     18            ADC_DN8_2   0
 *     17            ADC_DM8_1   0
 *     16            ADC_DN8_1   0
 *     15              WAV_INV   0
 *     14             SDM_INIT   0
 *     13             FILT_INT   0
 *  12:10             DITH_SEL   0x0
 *  09:08             FILT_SEL   0x0
 * </pre>
 */
#define CDC_ANA_REG6_REG    (*(volatile uint32_t *)(0x50004018))
#define CDC_ANA_REG6_ADDR   0x50004018
#define CDC_ANA_REG6_OFFSET 0x00000018

__INLINE uint32_t cdc_ana_reg6_get(void)
{
    return CDC_ANA_REG6_REG;
}

// field definitions
#define ADC_DNL_MASK     0xFF000000
#define ADC_DNL_LSB      24
#define ADC_DNL_WIDTH    0x00000008
#define CLKD_INTI_BIT    0x00800000
#define CLKD_INTI_POS    23
#define SEL_NONI_BIT     0x00400000
#define SEL_NONI_POS     22
#define SEL_PLLDA_BIT    0x00200000
#define SEL_PLLDA_POS    21
#define SEL_PLLAD_BIT    0x00100000
#define SEL_PLLAD_POS    20
#define ADC_DM8_2_BIT    0x00080000
#define ADC_DM8_2_POS    19
#define ADC_DN8_2_BIT    0x00040000
#define ADC_DN8_2_POS    18
#define ADC_DM8_1_BIT    0x00020000
#define ADC_DM8_1_POS    17
#define ADC_DN8_1_BIT    0x00010000
#define ADC_DN8_1_POS    16
#define WAV_INV_BIT      0x00008000
#define WAV_INV_POS      15
#define SDM_INIT_BIT     0x00004000
#define SDM_INIT_POS     14
#define FILT_INT_BIT     0x00002000
#define FILT_INT_POS     13
#define DITH_SEL_MASK    0x00001C00
#define DITH_SEL_LSB     10
#define DITH_SEL_WIDTH   0x00000003
#define FILT_SEL_MASK    0x00000300
#define FILT_SEL_LSB     8
#define FILT_SEL_WIDTH   0x00000002

#define ADC_DNL_RST      0x0
#define CLKD_INTI_RST    0x0
#define SEL_NONI_RST     0x0
#define SEL_PLLDA_RST    0x0
#define SEL_PLLAD_RST    0x0
#define ADC_DM8_2_RST    0x0
#define ADC_DN8_2_RST    0x0
#define ADC_DM8_1_RST    0x0
#define ADC_DN8_1_RST    0x0
#define WAV_INV_RST      0x0
#define SDM_INIT_RST     0x0
#define FILT_INT_RST     0x0
#define DITH_SEL_RST     0x0
#define FILT_SEL_RST     0x0

__INLINE void cdc_ana_reg6_unpack(uint8_t* adc_dnl, uint8_t* clkd_inti, uint8_t* sel_noni, uint8_t* sel_pllda, uint8_t* sel_pllad, uint8_t* adc_dm8_2, uint8_t* adc_dn8_2, uint8_t* adc_dm8_1, uint8_t* adc_dn8_1, uint8_t* wav_inv, uint8_t* sdm_init, uint8_t* filt_int, uint8_t* dith_sel, uint8_t* filt_sel)
{
    uint32_t localVal = CDC_ANA_REG6_REG;

    *adc_dnl = (localVal & 0xFF000000) >> 24;
    *clkd_inti = (localVal & 0x00800000) >> 23;
    *sel_noni = (localVal & 0x00400000) >> 22;
    *sel_pllda = (localVal & 0x00200000) >> 21;
    *sel_pllad = (localVal & 0x00100000) >> 20;
    *adc_dm8_2 = (localVal & 0x00080000) >> 19;
    *adc_dn8_2 = (localVal & 0x00040000) >> 18;
    *adc_dm8_1 = (localVal & 0x00020000) >> 17;
    *adc_dn8_1 = (localVal & 0x00010000) >> 16;
    *wav_inv = (localVal & 0x00008000) >> 15;
    *sdm_init = (localVal & 0x00004000) >> 14;
    *filt_int = (localVal & 0x00002000) >> 13;
    *dith_sel = (localVal & 0x00001C00) >> 10;
    *filt_sel = (localVal & 0x00000300) >> 8;
}

__INLINE uint8_t cdc_ana_reg6__adc_dnl__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0xFF000000) >> 24);
}

__INLINE void cdc_ana_reg6__adc_dnl__setf(uint8_t adc_dnl)
{
    ASSERT_ERR(((adc_dnl << 24) & ~0xFF000000) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0xFF000000) | (adc_dnl << 24);
}

__INLINE uint8_t cdc_ana_reg6__clkd_inti__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00800000) >> 23);
}

__INLINE void cdc_ana_reg6__clkd_inti__setf(uint8_t clkd_inti)
{
    ASSERT_ERR(((clkd_inti << 23) & ~0x00800000) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00800000) | (clkd_inti << 23);
}

__INLINE uint8_t cdc_ana_reg6__sel_noni__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00400000) >> 22);
}

__INLINE void cdc_ana_reg6__sel_noni__setf(uint8_t sel_noni)
{
    ASSERT_ERR(((sel_noni << 22) & ~0x00400000) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00400000) | (sel_noni << 22);
}

__INLINE uint8_t cdc_ana_reg6__sel_pllda__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00200000) >> 21);
}

__INLINE void cdc_ana_reg6__sel_pllda__setf(uint8_t sel_pllda)
{
    ASSERT_ERR(((sel_pllda << 21) & ~0x00200000) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00200000) | (sel_pllda << 21);
}

__INLINE uint8_t cdc_ana_reg6__sel_pllad__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00100000) >> 20);
}

__INLINE void cdc_ana_reg6__sel_pllad__setf(uint8_t sel_pllad)
{
    ASSERT_ERR(((sel_pllad << 20) & ~0x00100000) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00100000) | (sel_pllad << 20);
}

__INLINE uint8_t cdc_ana_reg6__adc_dm8_2__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00080000) >> 19);
}

__INLINE void cdc_ana_reg6__adc_dm8_2__setf(uint8_t adc_dm8_2)
{
    ASSERT_ERR(((adc_dm8_2 << 19) & ~0x00080000) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00080000) | (adc_dm8_2 << 19);
}

__INLINE uint8_t cdc_ana_reg6__adc_dn8_2__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00040000) >> 18);
}

__INLINE void cdc_ana_reg6__adc_dn8_2__setf(uint8_t adc_dn8_2)
{
    ASSERT_ERR(((adc_dn8_2 << 18) & ~0x00040000) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00040000) | (adc_dn8_2 << 18);
}

__INLINE uint8_t cdc_ana_reg6__adc_dm8_1__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00020000) >> 17);
}

__INLINE void cdc_ana_reg6__adc_dm8_1__setf(uint8_t adc_dm8_1)
{
    ASSERT_ERR(((adc_dm8_1 << 17) & ~0x00020000) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00020000) | (adc_dm8_1 << 17);
}

__INLINE uint8_t cdc_ana_reg6__adc_dn8_1__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00010000) >> 16);
}

__INLINE void cdc_ana_reg6__adc_dn8_1__setf(uint8_t adc_dn8_1)
{
    ASSERT_ERR(((adc_dn8_1 << 16) & ~0x00010000) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00010000) | (adc_dn8_1 << 16);
}

__INLINE uint8_t cdc_ana_reg6__wav_inv__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00008000) >> 15);
}

__INLINE void cdc_ana_reg6__wav_inv__setf(uint8_t wav_inv)
{
    ASSERT_ERR(((wav_inv << 15) & ~0x00008000) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00008000) | (wav_inv << 15);
}

__INLINE uint8_t cdc_ana_reg6__sdm_init__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00004000) >> 14);
}

__INLINE void cdc_ana_reg6__sdm_init__setf(uint8_t sdm_init)
{
    ASSERT_ERR(((sdm_init << 14) & ~0x00004000) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00004000) | (sdm_init << 14);
}

__INLINE uint8_t cdc_ana_reg6__filt_int__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00002000) >> 13);
}

__INLINE void cdc_ana_reg6__filt_int__setf(uint8_t filt_int)
{
    ASSERT_ERR(((filt_int << 13) & ~0x00002000) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00002000) | (filt_int << 13);
}

__INLINE uint8_t cdc_ana_reg6__dith_sel__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00001C00) >> 10);
}

__INLINE void cdc_ana_reg6__dith_sel__setf(uint8_t dith_sel)
{
    ASSERT_ERR(((dith_sel << 10) & ~0x00001C00) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00001C00) | (dith_sel << 10);
}

__INLINE uint8_t cdc_ana_reg6__filt_sel__getf(void)
{
    uint32_t localVal = CDC_ANA_REG6_REG;
    return ((localVal & 0x00000300) >> 8);
}

__INLINE void cdc_ana_reg6__filt_sel__setf(uint8_t filt_sel)
{
    ASSERT_ERR(((filt_sel << 8) & ~0x00000300) == 0);
    CDC_ANA_REG6_REG = (CDC_ANA_REG6_REG & ~0x00000300) | (filt_sel << 8);
}

/**
 * @brief CDC_ANA_REG7 register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  31:28           DAC_INT_DN   0x0
 *  27:24           ADC_INT_DN   0x0
 *  23:16              DAC_DML   0x0
 *  15:08              DAC_DNL   0x0
 *  07:00              ADC_DML   0x0
 * </pre>
 */
#define CDC_ANA_REG7_REG    (*(volatile uint32_t *)(0x5000401C))
#define CDC_ANA_REG7_ADDR   0x5000401C
#define CDC_ANA_REG7_OFFSET 0x0000001C

__INLINE uint32_t cdc_ana_reg7_get(void)
{
    return CDC_ANA_REG7_REG;
}

__INLINE void cdc_ana_reg7_set(uint32_t value)
{
    CDC_ANA_REG7_REG = value;
}

// field definitions
#define DAC_INT_DN_MASK   0xF0000000
#define DAC_INT_DN_LSB    28
#define DAC_INT_DN_WIDTH  0x00000004
#define ADC_INT_DN_MASK   0x0F000000
#define ADC_INT_DN_LSB    24
#define ADC_INT_DN_WIDTH  0x00000004
#define DAC_DML_MASK      0x00FF0000
#define DAC_DML_LSB       16
#define DAC_DML_WIDTH     0x00000008
#define DAC_DNL_MASK      0x0000FF00
#define DAC_DNL_LSB       8
#define DAC_DNL_WIDTH     0x00000008
#define ADC_DML_MASK      0x000000FF
#define ADC_DML_LSB       0
#define ADC_DML_WIDTH     0x00000008

#define DAC_INT_DN_RST    0x0
#define ADC_INT_DN_RST    0x0
#define DAC_DML_RST       0x0
#define DAC_DNL_RST       0x0
#define ADC_DML_RST       0x0

__INLINE void cdc_ana_reg7_pack(uint8_t dac_int_dn, uint8_t adc_int_dn, uint8_t dac_dml, uint8_t dac_dnl, uint8_t adc_dml)
{
    ASSERT_ERR(((dac_int_dn << 28) & ~0xF0000000) == 0);
    ASSERT_ERR(((adc_int_dn << 24) & ~0x0F000000) == 0);
    ASSERT_ERR(((dac_dml << 16) & ~0x00FF0000) == 0);
    ASSERT_ERR(((dac_dnl << 8) & ~0x0000FF00) == 0);
    ASSERT_ERR(((adc_dml << 0) & ~0x000000FF) == 0);
    CDC_ANA_REG7_REG =  (dac_int_dn << 28) | (adc_int_dn << 24) | (dac_dml << 16) | (dac_dnl << 8) | (adc_dml << 0);
}

__INLINE void cdc_ana_reg7_unpack(uint8_t* dac_int_dn, uint8_t* adc_int_dn, uint8_t* dac_dml, uint8_t* dac_dnl, uint8_t* adc_dml)
{
    uint32_t localVal = CDC_ANA_REG7_REG;

    *dac_int_dn = (localVal & 0xF0000000) >> 28;
    *adc_int_dn = (localVal & 0x0F000000) >> 24;
    *dac_dml = (localVal & 0x00FF0000) >> 16;
    *dac_dnl = (localVal & 0x0000FF00) >> 8;
    *adc_dml = (localVal & 0x000000FF) >> 0;
}

__INLINE uint8_t cdc_ana_reg7__dac_int_dn__getf(void)
{
    uint32_t localVal = CDC_ANA_REG7_REG;
    return ((localVal & 0xF0000000) >> 28);
}

__INLINE void cdc_ana_reg7__dac_int_dn__setf(uint8_t dac_int_dn)
{
    ASSERT_ERR(((dac_int_dn << 28) & ~0xF0000000) == 0);
    CDC_ANA_REG7_REG = (CDC_ANA_REG7_REG & ~0xF0000000) | (dac_int_dn << 28);
}

__INLINE uint8_t cdc_ana_reg7__adc_int_dn__getf(void)
{
    uint32_t localVal = CDC_ANA_REG7_REG;
    return ((localVal & 0x0F000000) >> 24);
}

__INLINE void cdc_ana_reg7__adc_int_dn__setf(uint8_t adc_int_dn)
{
    ASSERT_ERR(((adc_int_dn << 24) & ~0x0F000000) == 0);
    CDC_ANA_REG7_REG = (CDC_ANA_REG7_REG & ~0x0F000000) | (adc_int_dn << 24);
}

__INLINE uint8_t cdc_ana_reg7__dac_dml__getf(void)
{
    uint32_t localVal = CDC_ANA_REG7_REG;
    return ((localVal & 0x00FF0000) >> 16);
}

__INLINE void cdc_ana_reg7__dac_dml__setf(uint8_t dac_dml)
{
    ASSERT_ERR(((dac_dml << 16) & ~0x00FF0000) == 0);
    CDC_ANA_REG7_REG = (CDC_ANA_REG7_REG & ~0x00FF0000) | (dac_dml << 16);
}

__INLINE uint8_t cdc_ana_reg7__dac_dnl__getf(void)
{
    uint32_t localVal = CDC_ANA_REG7_REG;
    return ((localVal & 0x0000FF00) >> 8);
}

__INLINE void cdc_ana_reg7__dac_dnl__setf(uint8_t dac_dnl)
{
    ASSERT_ERR(((dac_dnl << 8) & ~0x0000FF00) == 0);
    CDC_ANA_REG7_REG = (CDC_ANA_REG7_REG & ~0x0000FF00) | (dac_dnl << 8);
}

__INLINE uint8_t cdc_ana_reg7__adc_dml__getf(void)
{
    uint32_t localVal = CDC_ANA_REG7_REG;
    return ((localVal & 0x000000FF) >> 0);
}

__INLINE void cdc_ana_reg7__adc_dml__setf(uint8_t adc_dml)
{
    ASSERT_ERR(((adc_dml << 0) & ~0x000000FF) == 0);
    CDC_ANA_REG7_REG = (CDC_ANA_REG7_REG & ~0x000000FF) | (adc_dml << 0);
}

/**
 * @brief CDC_RXFIFO_DATA register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:00          RXFIFO_DATA   0x0
 * </pre>
 */
#define CDC_RXFIFO_DATA_REG    (*(volatile uint32_t *)(0x50004020))
#define CDC_RXFIFO_DATA_ADDR   0x50004020
#define CDC_RXFIFO_DATA_OFFSET 0x00000020

__INLINE uint32_t cdc_rxfifo_data_get(void)
{
    return CDC_RXFIFO_DATA_REG;
}

__INLINE void cdc_rxfifo_data_set(uint32_t value)
{
    CDC_RXFIFO_DATA_REG = value;
}

// field definitions
#define RXFIFO_DATA_MASK   0x00FFFFFF
#define RXFIFO_DATA_LSB    0
#define RXFIFO_DATA_WIDTH  0x00000018

#define RXFIFO_DATA_RST    0x0

__INLINE uint32_t cdc_rxfifo_data__rxfifo_data__getf(void)
{
    uint32_t localVal = CDC_RXFIFO_DATA_REG;
    ASSERT_ERR((localVal & ~0x00FFFFFF) == 0);
    return (localVal >> 0);
}

/**
 * @brief CDC_FIFO_STATUS register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     15         TXFIFO_FLUSH   0
 *     12    TXFIFO_TXLVL_TRIG   0
 *     11          TXFIFO_FULL   0
 *     10         TXFIFO_AFULL   0
 *     09         TXFIFO_EMPTY   0
 *     08        TXFIFO_AEMPTY   0
 *     07         RXFIFO_FLUSH   0
 *     04    RXFIFO_RXLVL_TRIG   0
 *     03          RXFIFO_FULL   0
 *     02         RXFIFO_AFULL   0
 *     01         RXFIFO_EMPTY   0
 *     00        RXFIFO_AEMPTY   0
 * </pre>
 */
#define CDC_FIFO_STATUS_REG    (*(volatile uint32_t *)(0x50004024))
#define CDC_FIFO_STATUS_ADDR   0x50004024
#define CDC_FIFO_STATUS_OFFSET 0x00000024

__INLINE uint32_t cdc_fifo_status_get(void)
{
    return CDC_FIFO_STATUS_REG;
}

__INLINE void cdc_fifo_status_set(uint32_t value)
{
    CDC_FIFO_STATUS_REG = value;
}

// field definitions
#define TXFIFO_FLUSH_BIT         0x00008000
#define TXFIFO_FLUSH_POS         15
#define TXFIFO_TXLVL_TRIG_BIT    0x00001000
#define TXFIFO_TXLVL_TRIG_POS    12
#define TXFIFO_FULL_BIT          0x00000800
#define TXFIFO_FULL_POS          11
#define TXFIFO_AFULL_BIT         0x00000400
#define TXFIFO_AFULL_POS         10
#define TXFIFO_EMPTY_BIT         0x00000200
#define TXFIFO_EMPTY_POS         9
#define TXFIFO_AEMPTY_BIT        0x00000100
#define TXFIFO_AEMPTY_POS        8
#define RXFIFO_FLUSH_BIT         0x00000080
#define RXFIFO_FLUSH_POS         7
#define RXFIFO_RXLVL_TRIG_BIT    0x00000010
#define RXFIFO_RXLVL_TRIG_POS    4
#define RXFIFO_FULL_BIT          0x00000008
#define RXFIFO_FULL_POS          3
#define RXFIFO_AFULL_BIT         0x00000004
#define RXFIFO_AFULL_POS         2
#define RXFIFO_EMPTY_BIT         0x00000002
#define RXFIFO_EMPTY_POS         1
#define RXFIFO_AEMPTY_BIT        0x00000001
#define RXFIFO_AEMPTY_POS        0

#define TXFIFO_FLUSH_RST         0x0
#define TXFIFO_TXLVL_TRIG_RST    0x0
#define TXFIFO_FULL_RST          0x0
#define TXFIFO_AFULL_RST         0x0
#define TXFIFO_EMPTY_RST         0x0
#define TXFIFO_AEMPTY_RST        0x0
#define RXFIFO_FLUSH_RST         0x0
#define RXFIFO_RXLVL_TRIG_RST    0x0
#define RXFIFO_FULL_RST          0x0
#define RXFIFO_AFULL_RST         0x0
#define RXFIFO_EMPTY_RST         0x0
#define RXFIFO_AEMPTY_RST        0x0

__INLINE void cdc_fifo_status_pack(uint8_t txfifo_flush, uint8_t rxfifo_flush)
{
    ASSERT_ERR(((txfifo_flush << 15) & ~0x00008000) == 0);
    ASSERT_ERR(((rxfifo_flush << 7) & ~0x00000080) == 0);
    CDC_FIFO_STATUS_REG =  (txfifo_flush << 15) | (rxfifo_flush << 7);
}

__INLINE void cdc_fifo_status_unpack(uint8_t* txfifo_flush, uint8_t* txfifo_txlvl_trig, uint8_t* txfifo_full, uint8_t* txfifo_afull, uint8_t* txfifo_empty, uint8_t* txfifo_aempty, uint8_t* rxfifo_flush, uint8_t* rxfifo_rxlvl_trig, uint8_t* rxfifo_full, uint8_t* rxfifo_afull, uint8_t* rxfifo_empty, uint8_t* rxfifo_aempty)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;

    *txfifo_flush = (localVal & 0x00008000) >> 15;
    *txfifo_txlvl_trig = (localVal & 0x00001000) >> 12;
    *txfifo_full = (localVal & 0x00000800) >> 11;
    *txfifo_afull = (localVal & 0x00000400) >> 10;
    *txfifo_empty = (localVal & 0x00000200) >> 9;
    *txfifo_aempty = (localVal & 0x00000100) >> 8;
    *rxfifo_flush = (localVal & 0x00000080) >> 7;
    *rxfifo_rxlvl_trig = (localVal & 0x00000010) >> 4;
    *rxfifo_full = (localVal & 0x00000008) >> 3;
    *rxfifo_afull = (localVal & 0x00000004) >> 2;
    *rxfifo_empty = (localVal & 0x00000002) >> 1;
    *rxfifo_aempty = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cdc_fifo_status__txfifo_flush__getf(void)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;
    return ((localVal & 0x00008000) >> 15);
}

__INLINE void cdc_fifo_status__txfifo_flush__setf(uint8_t txfifo_flush)
{
    ASSERT_ERR(((txfifo_flush << 15) & ~0x00008000) == 0);
    CDC_FIFO_STATUS_REG = (CDC_FIFO_STATUS_REG & ~0x00008000) | (txfifo_flush << 15);
}

__INLINE uint8_t cdc_fifo_status__txfifo_txlvl_trig__getf(void)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;
    return ((localVal & 0x00001000) >> 12);
}

__INLINE uint8_t cdc_fifo_status__txfifo_full__getf(void)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;
    return ((localVal & 0x00000800) >> 11);
}

__INLINE uint8_t cdc_fifo_status__txfifo_afull__getf(void)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;
    return ((localVal & 0x00000400) >> 10);
}

__INLINE uint8_t cdc_fifo_status__txfifo_empty__getf(void)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;
    return ((localVal & 0x00000200) >> 9);
}

__INLINE uint8_t cdc_fifo_status__txfifo_aempty__getf(void)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;
    return ((localVal & 0x00000100) >> 8);
}

__INLINE uint8_t cdc_fifo_status__rxfifo_flush__getf(void)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;
    return ((localVal & 0x00000080) >> 7);
}

__INLINE void cdc_fifo_status__rxfifo_flush__setf(uint8_t rxfifo_flush)
{
    ASSERT_ERR(((rxfifo_flush << 7) & ~0x00000080) == 0);
    CDC_FIFO_STATUS_REG = (CDC_FIFO_STATUS_REG & ~0x00000080) | (rxfifo_flush << 7);
}

__INLINE uint8_t cdc_fifo_status__rxfifo_rxlvl_trig__getf(void)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t cdc_fifo_status__rxfifo_full__getf(void)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t cdc_fifo_status__rxfifo_afull__getf(void)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t cdc_fifo_status__rxfifo_empty__getf(void)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t cdc_fifo_status__rxfifo_aempty__getf(void)
{
    uint32_t localVal = CDC_FIFO_STATUS_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief CDC_DMA_CONFIG register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     17            DMA_TX_EN   0
 *     16            DMA_RX_EN   0
 *  15:08            DMA_TXLVL   0x0
 *  07:00            DMA_RXLVL   0x0
 * </pre>
 */
#define CDC_DMA_CONFIG_REG    (*(volatile uint32_t *)(0x50004028))
#define CDC_DMA_CONFIG_ADDR   0x50004028
#define CDC_DMA_CONFIG_OFFSET 0x00000028

__INLINE uint32_t cdc_dma_config_get(void)
{
    return CDC_DMA_CONFIG_REG;
}

__INLINE void cdc_dma_config_set(uint32_t value)
{
    CDC_DMA_CONFIG_REG = value;
}

// field definitions
#define DMA_TX_EN_BIT    0x00020000
#define DMA_TX_EN_POS    17
#define DMA_RX_EN_BIT    0x00010000
#define DMA_RX_EN_POS    16
#define DMA_TXLVL_MASK   0x0000FF00
#define DMA_TXLVL_LSB    8
#define DMA_TXLVL_WIDTH  0x00000008
#define DMA_RXLVL_MASK   0x000000FF
#define DMA_RXLVL_LSB    0
#define DMA_RXLVL_WIDTH  0x00000008

#define DMA_TX_EN_RST    0x0
#define DMA_RX_EN_RST    0x0
#define DMA_TXLVL_RST    0x0
#define DMA_RXLVL_RST    0x0

__INLINE void cdc_dma_config_pack(uint8_t dma_tx_en, uint8_t dma_rx_en, uint8_t dma_txlvl, uint8_t dma_rxlvl)
{
    ASSERT_ERR(((dma_tx_en << 17) & ~0x00020000) == 0);
    ASSERT_ERR(((dma_rx_en << 16) & ~0x00010000) == 0);
    ASSERT_ERR(((dma_txlvl << 8) & ~0x0000FF00) == 0);
    ASSERT_ERR(((dma_rxlvl << 0) & ~0x000000FF) == 0);
    CDC_DMA_CONFIG_REG =  (dma_tx_en << 17) | (dma_rx_en << 16) | (dma_txlvl << 8) | (dma_rxlvl << 0);
}

__INLINE void cdc_dma_config_unpack(uint8_t* dma_tx_en, uint8_t* dma_rx_en, uint8_t* dma_txlvl, uint8_t* dma_rxlvl)
{
    uint32_t localVal = CDC_DMA_CONFIG_REG;

    *dma_tx_en = (localVal & 0x00020000) >> 17;
    *dma_rx_en = (localVal & 0x00010000) >> 16;
    *dma_txlvl = (localVal & 0x0000FF00) >> 8;
    *dma_rxlvl = (localVal & 0x000000FF) >> 0;
}

__INLINE uint8_t cdc_dma_config__dma_tx_en__getf(void)
{
    uint32_t localVal = CDC_DMA_CONFIG_REG;
    return ((localVal & 0x00020000) >> 17);
}

__INLINE void cdc_dma_config__dma_tx_en__setf(uint8_t dma_tx_en)
{
    ASSERT_ERR(((dma_tx_en << 17) & ~0x00020000) == 0);
    CDC_DMA_CONFIG_REG = (CDC_DMA_CONFIG_REG & ~0x00020000) | (dma_tx_en << 17);
}

__INLINE uint8_t cdc_dma_config__dma_rx_en__getf(void)
{
    uint32_t localVal = CDC_DMA_CONFIG_REG;
    return ((localVal & 0x00010000) >> 16);
}

__INLINE void cdc_dma_config__dma_rx_en__setf(uint8_t dma_rx_en)
{
    ASSERT_ERR(((dma_rx_en << 16) & ~0x00010000) == 0);
    CDC_DMA_CONFIG_REG = (CDC_DMA_CONFIG_REG & ~0x00010000) | (dma_rx_en << 16);
}

__INLINE uint8_t cdc_dma_config__dma_txlvl__getf(void)
{
    uint32_t localVal = CDC_DMA_CONFIG_REG;
    return ((localVal & 0x0000FF00) >> 8);
}

__INLINE void cdc_dma_config__dma_txlvl__setf(uint8_t dma_txlvl)
{
    ASSERT_ERR(((dma_txlvl << 8) & ~0x0000FF00) == 0);
    CDC_DMA_CONFIG_REG = (CDC_DMA_CONFIG_REG & ~0x0000FF00) | (dma_txlvl << 8);
}

__INLINE uint8_t cdc_dma_config__dma_rxlvl__getf(void)
{
    uint32_t localVal = CDC_DMA_CONFIG_REG;
    return ((localVal & 0x000000FF) >> 0);
}

__INLINE void cdc_dma_config__dma_rxlvl__setf(uint8_t dma_rxlvl)
{
    ASSERT_ERR(((dma_rxlvl << 0) & ~0x000000FF) == 0);
    CDC_DMA_CONFIG_REG = (CDC_DMA_CONFIG_REG & ~0x000000FF) | (dma_rxlvl << 0);
}

/**
 * @brief CDC_INT register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06             JACK_DET   0
 *     05     TXFIFO_UNDERFLOW   0
 *     04      TXFIFO_OVERFLOW   0
 *     03    TXFIFO_DATA_READY   0
 *     02     RXFIFO_UNDERFLOW   0
 *     01      RXFIFO_OVERFLOW   0
 *     00    RXFIFO_DATA_READY   0
 * </pre>
 */
#define CDC_INT_REG    (*(volatile uint32_t *)(0x5000402C))
#define CDC_INT_ADDR   0x5000402C
#define CDC_INT_OFFSET 0x0000002C

__INLINE uint32_t cdc_int_get(void)
{
    return CDC_INT_REG;
}

__INLINE void cdc_int_set(uint32_t value)
{
    CDC_INT_REG = value;
}

// field definitions
#define JACK_DET_BIT             0x00000040
#define JACK_DET_POS             6
#define TXFIFO_UNDERFLOW_BIT     0x00000020
#define TXFIFO_UNDERFLOW_POS     5
#define TXFIFO_OVERFLOW_BIT      0x00000010
#define TXFIFO_OVERFLOW_POS      4
#define TXFIFO_DATA_READY_BIT    0x00000008
#define TXFIFO_DATA_READY_POS    3
#define RXFIFO_UNDERFLOW_BIT     0x00000004
#define RXFIFO_UNDERFLOW_POS     2
#define RXFIFO_OVERFLOW_BIT      0x00000002
#define RXFIFO_OVERFLOW_POS      1
#define RXFIFO_DATA_READY_BIT    0x00000001
#define RXFIFO_DATA_READY_POS    0

#define JACK_DET_RST             0x0
#define TXFIFO_UNDERFLOW_RST     0x0
#define TXFIFO_OVERFLOW_RST      0x0
#define TXFIFO_DATA_READY_RST    0x0
#define RXFIFO_UNDERFLOW_RST     0x0
#define RXFIFO_OVERFLOW_RST      0x0
#define RXFIFO_DATA_READY_RST    0x0

__INLINE void cdc_int_pack(uint8_t jack_det, uint8_t txfifo_underflow, uint8_t txfifo_overflow, uint8_t txfifo_data_ready, uint8_t rxfifo_underflow, uint8_t rxfifo_overflow, uint8_t rxfifo_data_ready)
{
    ASSERT_ERR(((jack_det << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((txfifo_underflow << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((txfifo_overflow << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((txfifo_data_ready << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((rxfifo_underflow << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((rxfifo_overflow << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((rxfifo_data_ready << 0) & ~0x00000001) == 0);
    CDC_INT_REG =  (jack_det << 6) | (txfifo_underflow << 5) | (txfifo_overflow << 4) | (txfifo_data_ready << 3) | (rxfifo_underflow << 2) | (rxfifo_overflow << 1) | (rxfifo_data_ready << 0);
}

__INLINE void cdc_int_unpack(uint8_t* jack_det, uint8_t* txfifo_underflow, uint8_t* txfifo_overflow, uint8_t* txfifo_data_ready, uint8_t* rxfifo_underflow, uint8_t* rxfifo_overflow, uint8_t* rxfifo_data_ready)
{
    uint32_t localVal = CDC_INT_REG;

    *jack_det = (localVal & 0x00000040) >> 6;
    *txfifo_underflow = (localVal & 0x00000020) >> 5;
    *txfifo_overflow = (localVal & 0x00000010) >> 4;
    *txfifo_data_ready = (localVal & 0x00000008) >> 3;
    *rxfifo_underflow = (localVal & 0x00000004) >> 2;
    *rxfifo_overflow = (localVal & 0x00000002) >> 1;
    *rxfifo_data_ready = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cdc_int__jack_det__getf(void)
{
    uint32_t localVal = CDC_INT_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void cdc_int__jack_det__setf(uint8_t jack_det)
{
    ASSERT_ERR(((jack_det << 6) & ~0x00000040) == 0);
    CDC_INT_REG = (CDC_INT_REG & ~0x00000040) | (jack_det << 6);
}

__INLINE uint8_t cdc_int__txfifo_underflow__getf(void)
{
    uint32_t localVal = CDC_INT_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cdc_int__txfifo_underflow__setf(uint8_t txfifo_underflow)
{
    ASSERT_ERR(((txfifo_underflow << 5) & ~0x00000020) == 0);
    CDC_INT_REG = (CDC_INT_REG & ~0x00000020) | (txfifo_underflow << 5);
}

__INLINE uint8_t cdc_int__txfifo_overflow__getf(void)
{
    uint32_t localVal = CDC_INT_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cdc_int__txfifo_overflow__setf(uint8_t txfifo_overflow)
{
    ASSERT_ERR(((txfifo_overflow << 4) & ~0x00000010) == 0);
    CDC_INT_REG = (CDC_INT_REG & ~0x00000010) | (txfifo_overflow << 4);
}

__INLINE uint8_t cdc_int__txfifo_data_ready__getf(void)
{
    uint32_t localVal = CDC_INT_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cdc_int__txfifo_data_ready__setf(uint8_t txfifo_data_ready)
{
    ASSERT_ERR(((txfifo_data_ready << 3) & ~0x00000008) == 0);
    CDC_INT_REG = (CDC_INT_REG & ~0x00000008) | (txfifo_data_ready << 3);
}

__INLINE uint8_t cdc_int__rxfifo_underflow__getf(void)
{
    uint32_t localVal = CDC_INT_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cdc_int__rxfifo_underflow__setf(uint8_t rxfifo_underflow)
{
    ASSERT_ERR(((rxfifo_underflow << 2) & ~0x00000004) == 0);
    CDC_INT_REG = (CDC_INT_REG & ~0x00000004) | (rxfifo_underflow << 2);
}

__INLINE uint8_t cdc_int__rxfifo_overflow__getf(void)
{
    uint32_t localVal = CDC_INT_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cdc_int__rxfifo_overflow__setf(uint8_t rxfifo_overflow)
{
    ASSERT_ERR(((rxfifo_overflow << 1) & ~0x00000002) == 0);
    CDC_INT_REG = (CDC_INT_REG & ~0x00000002) | (rxfifo_overflow << 1);
}

__INLINE uint8_t cdc_int__rxfifo_data_ready__getf(void)
{
    uint32_t localVal = CDC_INT_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cdc_int__rxfifo_data_ready__setf(uint8_t rxfifo_data_ready)
{
    ASSERT_ERR(((rxfifo_data_ready << 0) & ~0x00000001) == 0);
    CDC_INT_REG = (CDC_INT_REG & ~0x00000001) | (rxfifo_data_ready << 0);
}

/**
 * @brief CDC_INT_RAW register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06         JACK_DET_RAW   0
 *     05   TXFIFO_UNDERFLOW_RAW   0
 *     04   TXFIFO_OVERFLOW_RAW   0
 *     03   TXFIFO_DATA_READY_RAW   0
 *     02   RXFIFO_UNDERFLOW_RAW   0
 *     01   RXFIFO_OVERFLOW_RAW   0
 *     00   RXFIFO_DATA_READY_RAW   0
 * </pre>
 */
#define CDC_INT_RAW_REG    (*(volatile uint32_t *)(0x50004030))
#define CDC_INT_RAW_ADDR   0x50004030
#define CDC_INT_RAW_OFFSET 0x00000030

__INLINE uint32_t cdc_int_raw_get(void)
{
    return CDC_INT_RAW_REG;
}

__INLINE void cdc_int_raw_set(uint32_t value)
{
    CDC_INT_RAW_REG = value;
}

// field definitions
#define JACK_DET_RAW_BIT             0x00000040
#define JACK_DET_RAW_POS             6
#define TXFIFO_UNDERFLOW_RAW_BIT     0x00000020
#define TXFIFO_UNDERFLOW_RAW_POS     5
#define TXFIFO_OVERFLOW_RAW_BIT      0x00000010
#define TXFIFO_OVERFLOW_RAW_POS      4
#define TXFIFO_DATA_READY_RAW_BIT    0x00000008
#define TXFIFO_DATA_READY_RAW_POS    3
#define RXFIFO_UNDERFLOW_RAW_BIT     0x00000004
#define RXFIFO_UNDERFLOW_RAW_POS     2
#define RXFIFO_OVERFLOW_RAW_BIT      0x00000002
#define RXFIFO_OVERFLOW_RAW_POS      1
#define RXFIFO_DATA_READY_RAW_BIT    0x00000001
#define RXFIFO_DATA_READY_RAW_POS    0

#define JACK_DET_RAW_RST             0x0
#define TXFIFO_UNDERFLOW_RAW_RST     0x0
#define TXFIFO_OVERFLOW_RAW_RST      0x0
#define TXFIFO_DATA_READY_RAW_RST    0x0
#define RXFIFO_UNDERFLOW_RAW_RST     0x0
#define RXFIFO_OVERFLOW_RAW_RST      0x0
#define RXFIFO_DATA_READY_RAW_RST    0x0

__INLINE void cdc_int_raw_unpack(uint8_t* jack_det_raw, uint8_t* txfifo_underflow_raw, uint8_t* txfifo_overflow_raw, uint8_t* txfifo_data_ready_raw, uint8_t* rxfifo_underflow_raw, uint8_t* rxfifo_overflow_raw, uint8_t* rxfifo_data_ready_raw)
{
    uint32_t localVal = CDC_INT_RAW_REG;

    *jack_det_raw = (localVal & 0x00000040) >> 6;
    *txfifo_underflow_raw = (localVal & 0x00000020) >> 5;
    *txfifo_overflow_raw = (localVal & 0x00000010) >> 4;
    *txfifo_data_ready_raw = (localVal & 0x00000008) >> 3;
    *rxfifo_underflow_raw = (localVal & 0x00000004) >> 2;
    *rxfifo_overflow_raw = (localVal & 0x00000002) >> 1;
    *rxfifo_data_ready_raw = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cdc_int_raw__jack_det_raw__getf(void)
{
    uint32_t localVal = CDC_INT_RAW_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE uint8_t cdc_int_raw__txfifo_underflow_raw__getf(void)
{
    uint32_t localVal = CDC_INT_RAW_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE uint8_t cdc_int_raw__txfifo_overflow_raw__getf(void)
{
    uint32_t localVal = CDC_INT_RAW_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE uint8_t cdc_int_raw__txfifo_data_ready_raw__getf(void)
{
    uint32_t localVal = CDC_INT_RAW_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE uint8_t cdc_int_raw__rxfifo_underflow_raw__getf(void)
{
    uint32_t localVal = CDC_INT_RAW_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE uint8_t cdc_int_raw__rxfifo_overflow_raw__getf(void)
{
    uint32_t localVal = CDC_INT_RAW_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE uint8_t cdc_int_raw__rxfifo_data_ready_raw__getf(void)
{
    uint32_t localVal = CDC_INT_RAW_REG;
    return ((localVal & 0x00000001) >> 0);
}

/**
 * @brief CDC_INT_EN register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *     06          JACK_DET_EN   0
 *     05   TXFIFO_UNDERFLOW_EN   0
 *     04   TXFIFO_OVERFLOW_EN   0
 *     03   TXFIFO_DATA_READY_EN   0
 *     02   RXFIFO_UNDERFLOW_EN   0
 *     01   RXFIFO_OVERFLOW_EN   0
 *     00   RXFIFO_DATA_READY_EN   0
 * </pre>
 */
#define CDC_INT_EN_REG    (*(volatile uint32_t *)(0x50004034))
#define CDC_INT_EN_ADDR   0x50004034
#define CDC_INT_EN_OFFSET 0x00000034

__INLINE uint32_t cdc_int_en_get(void)
{
    return CDC_INT_EN_REG;
}

__INLINE void cdc_int_en_set(uint32_t value)
{
    CDC_INT_EN_REG = value;
}

// field definitions
#define JACK_DET_EN_BIT             0x00000040
#define JACK_DET_EN_POS             6
#define TXFIFO_UNDERFLOW_EN_BIT     0x00000020
#define TXFIFO_UNDERFLOW_EN_POS     5
#define TXFIFO_OVERFLOW_EN_BIT      0x00000010
#define TXFIFO_OVERFLOW_EN_POS      4
#define TXFIFO_DATA_READY_EN_BIT    0x00000008
#define TXFIFO_DATA_READY_EN_POS    3
#define RXFIFO_UNDERFLOW_EN_BIT     0x00000004
#define RXFIFO_UNDERFLOW_EN_POS     2
#define RXFIFO_OVERFLOW_EN_BIT      0x00000002
#define RXFIFO_OVERFLOW_EN_POS      1
#define RXFIFO_DATA_READY_EN_BIT    0x00000001
#define RXFIFO_DATA_READY_EN_POS    0

#define JACK_DET_EN_RST             0x0
#define TXFIFO_UNDERFLOW_EN_RST     0x0
#define TXFIFO_OVERFLOW_EN_RST      0x0
#define TXFIFO_DATA_READY_EN_RST    0x0
#define RXFIFO_UNDERFLOW_EN_RST     0x0
#define RXFIFO_OVERFLOW_EN_RST      0x0
#define RXFIFO_DATA_READY_EN_RST    0x0

__INLINE void cdc_int_en_pack(uint8_t jack_det_en, uint8_t txfifo_underflow_en, uint8_t txfifo_overflow_en, uint8_t txfifo_data_ready_en, uint8_t rxfifo_underflow_en, uint8_t rxfifo_overflow_en, uint8_t rxfifo_data_ready_en)
{
    ASSERT_ERR(((jack_det_en << 6) & ~0x00000040) == 0);
    ASSERT_ERR(((txfifo_underflow_en << 5) & ~0x00000020) == 0);
    ASSERT_ERR(((txfifo_overflow_en << 4) & ~0x00000010) == 0);
    ASSERT_ERR(((txfifo_data_ready_en << 3) & ~0x00000008) == 0);
    ASSERT_ERR(((rxfifo_underflow_en << 2) & ~0x00000004) == 0);
    ASSERT_ERR(((rxfifo_overflow_en << 1) & ~0x00000002) == 0);
    ASSERT_ERR(((rxfifo_data_ready_en << 0) & ~0x00000001) == 0);
    CDC_INT_EN_REG =  (jack_det_en << 6) | (txfifo_underflow_en << 5) | (txfifo_overflow_en << 4) | (txfifo_data_ready_en << 3) | (rxfifo_underflow_en << 2) | (rxfifo_overflow_en << 1) | (rxfifo_data_ready_en << 0);
}

__INLINE void cdc_int_en_unpack(uint8_t* jack_det_en, uint8_t* txfifo_underflow_en, uint8_t* txfifo_overflow_en, uint8_t* txfifo_data_ready_en, uint8_t* rxfifo_underflow_en, uint8_t* rxfifo_overflow_en, uint8_t* rxfifo_data_ready_en)
{
    uint32_t localVal = CDC_INT_EN_REG;

    *jack_det_en = (localVal & 0x00000040) >> 6;
    *txfifo_underflow_en = (localVal & 0x00000020) >> 5;
    *txfifo_overflow_en = (localVal & 0x00000010) >> 4;
    *txfifo_data_ready_en = (localVal & 0x00000008) >> 3;
    *rxfifo_underflow_en = (localVal & 0x00000004) >> 2;
    *rxfifo_overflow_en = (localVal & 0x00000002) >> 1;
    *rxfifo_data_ready_en = (localVal & 0x00000001) >> 0;
}

__INLINE uint8_t cdc_int_en__jack_det_en__getf(void)
{
    uint32_t localVal = CDC_INT_EN_REG;
    return ((localVal & 0x00000040) >> 6);
}

__INLINE void cdc_int_en__jack_det_en__setf(uint8_t jack_det_en)
{
    ASSERT_ERR(((jack_det_en << 6) & ~0x00000040) == 0);
    CDC_INT_EN_REG = (CDC_INT_EN_REG & ~0x00000040) | (jack_det_en << 6);
}

__INLINE uint8_t cdc_int_en__txfifo_underflow_en__getf(void)
{
    uint32_t localVal = CDC_INT_EN_REG;
    return ((localVal & 0x00000020) >> 5);
}

__INLINE void cdc_int_en__txfifo_underflow_en__setf(uint8_t txfifo_underflow_en)
{
    ASSERT_ERR(((txfifo_underflow_en << 5) & ~0x00000020) == 0);
    CDC_INT_EN_REG = (CDC_INT_EN_REG & ~0x00000020) | (txfifo_underflow_en << 5);
}

__INLINE uint8_t cdc_int_en__txfifo_overflow_en__getf(void)
{
    uint32_t localVal = CDC_INT_EN_REG;
    return ((localVal & 0x00000010) >> 4);
}

__INLINE void cdc_int_en__txfifo_overflow_en__setf(uint8_t txfifo_overflow_en)
{
    ASSERT_ERR(((txfifo_overflow_en << 4) & ~0x00000010) == 0);
    CDC_INT_EN_REG = (CDC_INT_EN_REG & ~0x00000010) | (txfifo_overflow_en << 4);
}

__INLINE uint8_t cdc_int_en__txfifo_data_ready_en__getf(void)
{
    uint32_t localVal = CDC_INT_EN_REG;
    return ((localVal & 0x00000008) >> 3);
}

__INLINE void cdc_int_en__txfifo_data_ready_en__setf(uint8_t txfifo_data_ready_en)
{
    ASSERT_ERR(((txfifo_data_ready_en << 3) & ~0x00000008) == 0);
    CDC_INT_EN_REG = (CDC_INT_EN_REG & ~0x00000008) | (txfifo_data_ready_en << 3);
}

__INLINE uint8_t cdc_int_en__rxfifo_underflow_en__getf(void)
{
    uint32_t localVal = CDC_INT_EN_REG;
    return ((localVal & 0x00000004) >> 2);
}

__INLINE void cdc_int_en__rxfifo_underflow_en__setf(uint8_t rxfifo_underflow_en)
{
    ASSERT_ERR(((rxfifo_underflow_en << 2) & ~0x00000004) == 0);
    CDC_INT_EN_REG = (CDC_INT_EN_REG & ~0x00000004) | (rxfifo_underflow_en << 2);
}

__INLINE uint8_t cdc_int_en__rxfifo_overflow_en__getf(void)
{
    uint32_t localVal = CDC_INT_EN_REG;
    return ((localVal & 0x00000002) >> 1);
}

__INLINE void cdc_int_en__rxfifo_overflow_en__setf(uint8_t rxfifo_overflow_en)
{
    ASSERT_ERR(((rxfifo_overflow_en << 1) & ~0x00000002) == 0);
    CDC_INT_EN_REG = (CDC_INT_EN_REG & ~0x00000002) | (rxfifo_overflow_en << 1);
}

__INLINE uint8_t cdc_int_en__rxfifo_data_ready_en__getf(void)
{
    uint32_t localVal = CDC_INT_EN_REG;
    return ((localVal & 0x00000001) >> 0);
}

__INLINE void cdc_int_en__rxfifo_data_ready_en__setf(uint8_t rxfifo_data_ready_en)
{
    ASSERT_ERR(((rxfifo_data_ready_en << 0) & ~0x00000001) == 0);
    CDC_INT_EN_REG = (CDC_INT_EN_REG & ~0x00000001) | (rxfifo_data_ready_en << 0);
}

/**
 * @brief CDC_TXFIFO_DATA register definition
 * <pre>
 *   Bits           Field Name   Reset Value
 *  -----   ------------------   -----------
 *  23:00          TXFIFO_DATA   0x0
 * </pre>
 */
#define CDC_TXFIFO_DATA_REG    (*(volatile uint32_t *)(0x50004038))
#define CDC_TXFIFO_DATA_ADDR   0x50004038
#define CDC_TXFIFO_DATA_OFFSET 0x00000038

__INLINE uint32_t cdc_txfifo_data_get(void)
{
    return CDC_TXFIFO_DATA_REG;
}

__INLINE void cdc_txfifo_data_set(uint32_t value)
{
    CDC_TXFIFO_DATA_REG = value;
}

// field definitions
#define TXFIFO_DATA_MASK   0x00FFFFFF
#define TXFIFO_DATA_LSB    0
#define TXFIFO_DATA_WIDTH  0x00000018

#define TXFIFO_DATA_RST    0x0

__INLINE uint32_t cdc_txfifo_data__txfifo_data__getf(void)
{
    uint32_t localVal = CDC_TXFIFO_DATA_REG;
    ASSERT_ERR((localVal & ~0x00FFFFFF) == 0);
    return (localVal >> 0);
}

__INLINE void cdc_txfifo_data__txfifo_data__setf(uint32_t txfifo_data)
{
    ASSERT_ERR(((txfifo_data << 0) & ~0x00FFFFFF) == 0);
    CDC_TXFIFO_DATA_REG = txfifo_data << 0;
}


#endif // _XC_REG_CDC_H_

