# USBD_HID_24G_KEYBOARD

# 1. 介绍

该文档针对usbd_hid_24g_keyboard的demo进行说明，通过USB将设备枚举成键盘设备，并在此基础上加入2.4G功能。

## 1.1 工程路径

在 `..\project\example\driver\usb\usbd_hid_24g_keyboard` 

```text
usb
    |---usbd_hid_24g_keyboard
```

- usbd_hid_24g_keyboard：键盘+2.4G设备

## 1.2 工程文件结构

找到自己需要的设备类型，打开文件夹后可以看到如下app和mdk文件夹。

```text
mdk：keil工程文件夹
app:内含四个文件夹
	|---api：应用代码所需要的.h文件
	|---rf_config：rf 2.4g配置文件
	|---src：主要应用代码
	|---Startup：启动文件
```

# 2.使用说明

## usbd_hid_24g_keyboard

本工程通过USB接口实现一个HID键盘的功能，同时使用2.4G收发数据。

工程路径：..\project\example\driver\usb\usbd_hid_24g_keyboard\mdk，双击usbd_hid_24g_keyboard_xc62xx.uvprojx打开工程。

打开工程后，在app路径下可以找到main.c，main函数如下：

```c
int main(void)
{      
    clock_init();

    app_uart_init( );

    DEBUG("__USB_HID_2_4G_KEYBOARD_DEMO__\n");
    
    /* USB Device Initialization */
    USB_DEVICE_Init( );
	
/* rf 2.4g initialization configuration */
		rf24g_init();
		rf_compatible_config();

#if (XINCX_RF_TRANS_RATE == RATE_2M)
    /* Set 2M mode register configuration */
    /* Don't move this function interface */
    rf_2M_config();
#endif //(XINCX_RF_TRANS_RATE == RATE_2M)

#if (XINCX_RF_NVIC_MODE)

    /* Enable RF2.4G interrupts */
    NVIC_EnableIRQ(RF24G_IRQn);
    /* Configure the RF2.4G interrupt priority */
    NVIC_SetPriority(RF24G_IRQn, 1);
#endif // XINCX_RF_NVIC_MODE
    /* Set the communication mode */
    rf_switch_mode(XINCX_RF_MODE, XINCX_2_4G_CHANNEL);

#if (XINCX_RF_MODE == TRX_MODE) 
    timer_init(RF_TX_TIMERx, SEND_TIMERMS_CNT);
#endif
#ifdef DEBUG_LOG
    /* Register information printing */
    rf_dump_log();
#endif // DEBUG_LOG
	
	
    while(1)
    {
				rf_transmit();
#if (XINCX_RF_MODE == RX_MODE)
			if(rf_2_4g_mouse_data_ready)
			{
				app_usb_keyboard_send_data(rx_buff[0]);
				memset(rx_buff,0,sizeof(rx_buff));
				rf_2_4g_mouse_data_ready = 0;
			}
#endif
        
    }
}
```

通过上面的代码可以看到，main函数里同时包含了USB的初始化和rf 2.4g的初始化，实际工程使用时，并不需要过多关注底层代码的实现，更多的是会调用正确的 api 接口直接实现相对应的功能即可。

main函数的结构说明如下：

* `clock_init`：mcu 时钟初始化函数；
* `app_uart_init`：mcu 打印串口相关的驱动初始化；
* `USB_DEVICE_Init`：USB 设备初始化。这个函数是 USB 相关驱动应用的初始化接口，所有的 USB 功能的最开始的入口；
* `rf24g_init`:rf 2.4g初始化；
* `rf_compatible_config`:rf 2.4g兼容性配置。通过宏定义XINCX_RF_COMPATIBILITY_MODE控制；
* `rf_2M_config`:配置rf 2M速率。不需要可以不调用；
* `rf_switch_mode`:rf 2.4g接收/发送模式切换。通过修改宏XINCX_RF_MODE控制。

## 使用步骤

- 使用前准备两块开发板，并配置好想要的参数信息(也可以先不配置，使用默认的)；

- 通过RF_Config路径下的rf_config.h配置rf 2.4g的特征，配置通过宏定义控制，比如：

![usb_24g_keyboard_rfconfig](./picture/usb_24g_keyboard_rfconfig.jpg)

- 首先在上图中配置XINCX_RF_MODE=RX_Mode，然后点击重新编译，生成可烧录的.bin文件，路径为：..\mdk\Output\1_xip_download.bin，使用烧录工具将该.bin文件烧录到开发板一，此时开发板一就作为2.4g的接收端，插上USB连接到电脑可以看到枚举成键盘的设备，打印信息如下：

  ```text
  __USB_HID_2_4G_KEYBOARD_DEMO__
  ***************** 2.4G Param ******************
  CFG_TOP:       0x002bc27f
  EN_AA:         0x00000000
  EN_RXADDR:     0x00000001
  SETUP_AW:	     0x000000af
  SETUP_RETR:    0x00000010
  
  RF_CH:         0x000609ad
  SETUP_RF:      0x00000002
  STATUS:        0x00000000
  OBSERVE_TX:    0x00803700
  
  RSSI:          0x00020000
  RX_ADDR_P0:    0xe7 e7e7e7e5
  RX_ADDR_P1:    0xc2 c2c2c2c2
  RX_ADDR_P2TOP5:0xc6c5c4c3
  BER_RESULT:	 0x0000000000000000
  AGC_SETTING:   0x2bf207a8
  PGA_SETTING:   0x1c 26303a44
  TX_ADDR:	     0xe7 e7e7e7e5
  RX_PW_PX:	     0x2020 20202020
  STATUS_FIFO:   0x0009b311
  
  RSSIREC:	     0x00000000
  TXPROC_CFG:    0x080000cd
  RXPROC_CFG:    0xa0 00b06442
  DYNPD:  	     0x00000000
  FEATURE:	     0x00000300
  PGA_SETTING_H: 0x00001ce7
  HW_CONFIG:     0x00000001
  PBT_CONFIG:    0x00555555
  PBT_TIMER:     0x00000000
  PBT_SYNC_TIME: 0x00000000
  PBT_TX_HEAD:   0x00000000
  PBT_RX_HEAD:   0x00000000
  PBT_AUTO_TRX_TIME: 0x00000000
  TX_POWER       0x00000006
  ana11_reg_l:   0x0000da47
  ***********************************************
  
  sizeof(USBD_HID_Keyboard_HandleTypeDef)=0x14
  ```

- 再配置XINCX_RF_MODE=TX_Mode，然后重新编译生成.bin文件，在同一个路径，使用烧录工具将该.bin文件烧录到开发板二，此时开发板二就作为2.4g的发射端，先不要重新上电。

- 打开一个空白文档用于记录模拟按键盘产生的输入打印，最好点击一下文档确保光标在文档中。

- 给开发板二重新上电，就会看到通过开发板一不断地在向文档中打字"1234567890"。运行结果如下：

## 运行结果

![usb_24g_keyboard_print](./picture/usb_24g_keyboard_print.png)

## 代码运行逻辑

- 上电后各项初始化；
- while（1）内判断2.4g的收发；

```c
while(1)
{
  	 rf_transmit();  //判断2.4g收发
#if (XINCX_RF_MODE == RX_MODE)
    if(rf_2_4g_keyboard_data_ready) //判断有无鼠标数据需要USB发送
    {
        app_usb_keyboard_send_data(rx_buff[0]);
        memset(rx_buff,0,sizeof(rx_buff));
        rf_2_4g_keyboard_data_ready = 0;
    }
#endif
}
```

- 2.4g收发做了两套运行逻辑：中断收发和轮询收发

  ​	中断模式下通过rf24g_tx_irq_flag和rf24g_rx_irq_flag两个标志位判断是否需要接收或者发送。其中tx模式下rf24g_tx_irq_flag默认为true，随后每次发送完成后在tx中断中再置位，实现不断发送；rx模式下等待2.4g接收数据，接收到后在接收中断里置位rf24g_rx_irq_flag，再在应用端处理接收到的数据。

  ​	轮询模式下就不需要标志位判断，tx模式下间隔一定的delay发送数据；rx模式下就判断寄存器中是否有数据，有数据就接收出来。

- 当接收到鼠标数据后rf_2_4g_keyboard_data_ready=1，执行app_usb_keyboard_send_data函数实现USB转发。

注意：demo中一次键盘的按下抬起是100ms，所以发送不能太快，要同步调节
