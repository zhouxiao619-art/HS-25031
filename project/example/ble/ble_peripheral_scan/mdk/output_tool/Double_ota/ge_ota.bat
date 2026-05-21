@echo off
set Download_bin=.\output_bin\ble_peripheral_scan.bin
set Ota_use_bin=.\output_bin\ota_data_single.bin
set AES_OUTPUT_BIN= .\output_bin\ota_data_aes.bin

set Host_bin=.\output_tool\host
set Host_addr=0x11002000

set App_bin=.\app.bin
set App_loading_addr=0x11013000
set App_save_addr=0x13000


set Ota_app_bin=.\app.bin
set ota_Loading_Save_addr=0x11019000

set soft_ver=0x10
set hard_ver=0x20

set Is_xip_mode=1
REM If If_add_app is set to 1, then Download_bin = Host_bin + Ota_app_bin + App_bin; else Download_bin = Host_bin + Ota_app_bin.
set Is_add_app=1
set Is_add_app2=0
REM Set boot2 start app,Only 1 can set 1.
set RUN1=0
set RUN2=1
set RUN3=0

REM AES Config
set AES_START=1
set KEY=0b0c0d0405060708090a0b0c0d0e0f10
set MODE=ECB
set PADDING=NONE
set BLOCK_SIZE=128Bits
@REM A area
.\output_tool\Double_ota\ge.exe %App_bin% ^
%soft_ver%          %hard_ver% ^
%App_save_addr%     %App_loading_addr% ^
%Ota_app_bin%       %ota_Loading_Save_addr% ^
%Is_xip_mode% ^
%Ota_use_bin%

.\output_tool\aes.exe ^
%AES_START%  %Ota_use_bin% %AES_OUTPUT_BIN%   ^
%KEY% %MODE% %PADDING% %BLOCK_SIZE% 

copy %Download_bin%  .\

@REM B area
set App_save_addr=0x1e000
set Ota_use_bin=.\output_bin\ota_data_double.bin
.\output_tool\Double_ota\ge.exe %App_bin% ^
%soft_ver%          %hard_ver% ^
%App_save_addr%     %App_loading_addr% ^
%Ota_app_bin%       %ota_Loading_Save_addr% ^
%Is_xip_mode% ^
%Ota_use_bin%

.\output_tool\Double_ota\xinchip_bootloader2_tool.exe  .\output_tool\Double_ota\boot2 ^
%Host_bin%          %Host_addr%              %RUN1% ^
%App_bin%       	%App_loading_addr%  %RUN2%  ^
%Ota_app_bin%       %ota_Loading_Save_addr%       %RUN3%   ^
%Download_bin%      %Is_add_app% %Is_add_app2%

.\output_tool\aes.exe ^
%AES_START%  %Ota_use_bin% %AES_OUTPUT_BIN%   ^
%KEY% %MODE% %PADDING% %BLOCK_SIZE% 

copy %Download_bin%  .\



