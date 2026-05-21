#ifndef SDK_SINGLE_CONFIG_H
#define SDK_SINGLE_CONFIG_H

// <<< Use Configuration Wizard in Context Menu >>>

// <o> XINCX_2_4G_CHANNEL_SINGLE  - 2.4g Channel Set
#ifndef XINCX_2_4G_CHANNEL_SINGLE
#define XINCX_2_4G_CHANNEL_SINGLE 2440
#endif

// <o> XINCX_POWER_SINGLE  - rf Power Set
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
#ifndef XINCX_POWER_SINGLE
#define XINCX_POWER_SINGLE 0x00006
#endif

// <o> XINCX_2_4G_FREQ_DEV  - 2.4g freq dev
//<0x0=>       0 k
//<0x8=>      10 k
//<0x10=>     20 k
//<0x19=>     30 k
//<0x21=>     40 k
//<0x29=>     50 k
//<0x31=>     60 k
//<0x39=>     70 k
//<0x42=>     80 k
//<0x4a=>     90 k
//<0x52=>    100 k
//<0x5a=>    110 k
//<0x62=>    120 k
//<0x6b=>    130 k
//<0x73=>    140 k
//<0x7b=>    150 k
//<0x83=>    160 k
//<0x8b=>    170 k
//<0x94=>    180 k
//<0x9c=>    190 k
//<0xa4=>    200 k
//<0xac=>    210 k
//<0xb4=>    220 k
//<0xbd=>    230 k
//<0xc5=>    240 k
//<0xcd=>    250 k
//<0xd5=>    260 k
//<0xdd=>    270 k
//<0xe6=>    280 k
//<0xee=>    290 k
//<0xf6=>    300 k
//<0xfe=>    310 k
//<0x106=>   320 k
//<0x10f=>   330 k
#ifndef XINCX_2_4G_FREQ_DEV
#define XINCX_2_4G_FREQ_DEV 0x00
#endif

// XINCX_2_4G_CRY_CPT_ARRAY_SINGLE  - 2.4g Crystal capacitor array
#ifndef XINCX_2_4G_CRY_CPT_ARRAY_SINGLE
#ifdef XC62XX
#define XINCX_2_4G_CRY_CPT_ARRAY_SINGLE 0x38
#else
#define XINCX_2_4G_CRY_CPT_ARRAY_SINGLE 0x36
#endif
#endif

// <<< end of configuration section >>>

#endif // SDK_SINGLE_CONFIG_H
