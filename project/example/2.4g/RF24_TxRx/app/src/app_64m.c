#include "app_64m.h"

void use_64m_crtstal_init(void)
{
    testpin_64M_config();
    xc_pwr_pwrkey_init();
    Init_rtc_gpio(4, 0x00);
}

__RAM_CODE void rf_64M_set_rx_channel(uint16_t channel)
{
    channel           -= 1;
    uint16_t ch        = channel % 2;
    XC_RF_2_4G->RF_CH &= ~(0x3fff);
    switch (ch) {
        case 0:
            XC_RF_2_4G->RF_CH                  |= (channel / 2);
            *((uint32_t volatile *)0x53022064)  = (((channel / 2) << 16));
            break;
        case 1:
            XC_RF_2_4G->RF_CH                  |= (channel / 2);
            *((uint32_t volatile *)0x53022064)  = (((channel / 2) << 16) | 0x80008000);
            break;
        default:
            break;
    }
    (*(volatile unsigned int *)(0x53023010)) &= ~((1 << 24) | (2 << 28));
}

__RAM_CODE void rf_64M_set_tx_channel(uint16_t channel)
{
    uint16_t ch        = channel % 2;
    XC_RF_2_4G->RF_CH &= ~(0x3fff);
    switch (ch) {
        case 0:
            XC_RF_2_4G->RF_CH                  |= (channel / 2);
            *((uint32_t volatile *)0x53022064)  = (((channel / 2) << 16));
            break;
        case 1:
            XC_RF_2_4G->RF_CH                  |= (channel / 2 + 1);
            *((uint32_t volatile *)0x53022064)  = (((channel / 2) << 16) | 0x80008000);
            break;
        default:
            break;
    }
    (*(volatile unsigned int *)(0x53023010)) |= ((0x3 << 16) | (1 << 24) | (2 << 28));
}

void testpin_64M_config(void)
{
    uint32_t val;

    val                                       = (*(volatile unsigned int *)(0x53022040));
    val                                      |= (0x7 << 4) | (0x7);
    (*(volatile unsigned int *)(0x53022040))  = val; // TPORT_DATA0_SEL set

    val                                       = (*(volatile unsigned int *)(0x40000134));
    (*(volatile unsigned int *)(0x40000134))  = ((val & ~(0xfu << 28)) | (1u << 28)); // testpin1_ctrl[3:0]=1
    // printf("after 0x40000134=0x%x, 0x40000134=0x%x\n", *(volatile unsigned int *)(0x40000134),
    //    *(volatile unsigned int *)(0x40000134));

    val                                       = (*(volatile unsigned int *)(0x53023010));
    val                                      &= ~(3 << 28);

#if 1 // diag = 0xc //diag = 0x3

    val                                      |= (0x3 << 20) | (0x3 << 16 | 1 << 24 | 2 << 28); // 0xc
    (*(volatile unsigned int *)(0x53023010))  = val;                                           // diag_sel[3:0] set
#endif

    // LOGI("after 0x53022040=0x%x, 0x53022010=0x%x\n", *(volatile unsigned int *)(0x53022040),
    //*(volatile unsigned int *)(0x53023010));

    uint32_t addr_val = 0;

    xc_gpio_fun_sel(GPIO_4, GPIO_Dx);
    xc_gpio_mux_ctl(GPIO_4, GPIO_Mux3); // en test_pin[1]
    addr_val                         = 0x40000174;
    *((uint32_t volatile *)addr_val) = 7;
}

void Init_rtc_gpio(uint32_t num, uint8_t inter_mode)
{
    uint32_t val;
    //	    if(!((inter_mode>=0x08) &&(inter_mode<=0x0c))) return;
    __write_hw_reg32(CPR_CTLAPBCLKEN_GRCTL, 0x20002);
    __write_hw_reg32(CPR_AOCLKEN_GRCTL, 0x20002);

    __read_hw_reg32(AO_GPIO_MODE, val);
    val &= ~(0x0f << (num << 2));
    val |= (inter_mode << (num << 2));
    __write_hw_reg32(AO_GPIO_MODE, val);

    __read_hw_reg32(AO_GPIO_CTL, val);
    val |= (1 << (8 + num));
    __write_hw_reg32(AO_GPIO_CTL, val);
    //	rtc_ao_gpio_mode__aogpio_debounce_en3__setf(1);
    NVIC_EnableIRQ(RTC_IRQn);
}
