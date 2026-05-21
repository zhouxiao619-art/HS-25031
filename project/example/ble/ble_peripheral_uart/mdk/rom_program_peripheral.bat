@echo off
cd ..\..\..\..\..\

REM set "folderPath=.\component\boot2\mdk\Objects"
REM if exist "%folderPath%" (
    REM rmdir /s /q "%folderPath%"
    REM echo Folder deleted successfully.
REM ) else (
    REM echo The folder does not exist.
REM )

set UV=C:\Keil_v5\UV4\UV4.exe
::查找uvprojx工程文件
for /f "usebackq delims=" %%j in (`dir /s /b %cd%\component\boot2.uvprojx`) do (
if exist %%j (
set UV_PRO_PATH="%%j"))
echo ---------------------------------------------------------------
echo %UV_PRO_PATH%
echo Init building ...
echo >build_log.txt
%UV% -j0 -sg -b %UV_PRO_PATH% -o %cd%\build_log.txt
type build_log.txt

REM ::查找uvprojx工程文件
REM for /f "usebackq delims=" %%j in (`dir /s /b %cd%\rom_stack.uvprojx`) do (
REM if exist %%j (
REM set UV_PRO_PATH="%%j"))
REM echo ---------------------------------------------------------------
REM echo %UV_PRO_PATH%
REM echo Init building ...
REM echo >build_log.txt
REM %UV% -j0 -sg -b %UV_PRO_PATH% -o %cd%\build_log.txt
REM type build_log.txt
python .\project\example\ble\ble_peripheral_lib\mdk\rom_auto_complie_host.py

REM set "folderPath=.\project\example\ble\ble_peripheral_lib\mdk\Objects"
REM if exist "%folderPath%" (
    REM rmdir /s /q "%folderPath%"
    REM echo Folder deleted successfully.
REM ) else (
    REM echo The folder does not exist.
REM )

rd .\project\example\ble\ble_peripheral_lib\mdk\Objects  /s/q
::查找uvprojx工程文件
for /f "usebackq delims=" %%j in (`dir /s /b %cd%\ble_peripheral_lib.uvprojx`) do (
if exist %%j (
set UV_PRO_PATH="%%j"))
echo ---------------------------------------------------------------
echo %UV_PRO_PATH%
echo Init building ...
echo >build_log.txt
%UV% -j0 -sg -b %UV_PRO_PATH% -o %cd%\build_log.txt
type build_log.txt

:: 替换符合衄1�7
python .\project\example\ble\ble_peripheral\mdk\rom_auto_complie.py

@REM copy .\Project\example\ble\ble_peripheral_lib\mdk\Objects\Xinc_ble_sdk.lib  .\Project\example\ble\ble_peripheral\app\src\Xinc_ble_sdk.lib

copy .\Project\example\ble\rom_stack\mdk\stack_d7c6fc5c_2023_11_22.bin  .\Project\example\ble\ble_peripheral\mdk\output_bin\stack.bin
copy .\component\boot2\mdk\boot2 .\Project\example\ble\ble_peripheral\mdk\output_bin\boot2

REM set "folderPath=.\project\example\ble\ble_peripheral\mdk\Objects"
REM if exist "%folderPath%" (
    REM rmdir /s /q "%folderPath%"
    REM echo Folder deleted successfully.
REM ) else (
    REM echo The folder does not exist.
REM )
copy .\project\example\ble\ble_peripheral\app\src\rom_symdefs.o  .\project\example\ble\ble_peripheral_ota\app\src\rom_symdefs.o
:: ble_peripheral_ota.uvprojx
for /f "usebackq delims=" %%j in (`dir /s /b %cd%\ble_peripheral_ota.uvprojx`) do (
if exist %%j (
set UV_PRO_PATH="%%j"))
echo ---------------------------------------------------------------
echo %UV_PRO_PATH%
echo Init building ...
echo >build_log.txt
%UV% -j0 -sg -b %UV_PRO_PATH% -o %cd%\build_log.txt
type build_log.txt

copy .\project\example\ble\ble_peripheral\app\src\rom_symdefs.o  .\project\example\ble\ble_peripheral_uart\app\src\rom_symdefs.o
:: ble_peripheral_uart.uvprojx
for /f "usebackq delims=" %%j in (`dir /s /b %cd%\ble_peripheral_uart.uvprojx`) do (
if exist %%j (
set UV_PRO_PATH="%%j"))
echo ---------------------------------------------------------------
echo %UV_PRO_PATH%
echo Init building ...
echo >build_log.txt
%UV% -j0 -sg -b %UV_PRO_PATH% -o %cd%\build_log.txt
type build_log.txt


::查找uvprojx工程文件
for /f "usebackq delims=" %%j in (`dir /s /b %cd%\ble_peripheral.uvprojx`) do (
if exist %%j (
set UV_PRO_PATH="%%j"))
echo ---------------------------------------------------------------
echo %UV_PRO_PATH%
echo Init building ...
echo >build_log.txt
%UV% -j0 -sg -b %UV_PRO_PATH% -o %cd%\build_log.txt
type build_log.txt


copy .\project\example\ble\ble_peripheral_lib\mdk\host.bin  .\Project\example\ble\ble_peripheral\output_bin\host.bin
copy .\project\example\ble\ble_peripheral_lib\mdk\host.bin  .\Project\example\ble\ble_peripheral\mdk\output_tool\host

copy .\project\example\ble\ble_peripheral_lib\mdk\host.bin  .\Project\example\ble\ble_peripheral_ota\mdk\output_tool\host

copy .\project\example\ble\ble_peripheral_lib\mdk\host.bin  .\Project\example\ble\ble_peripheral_uart\mdk\output_tool\host

copy .\Project\example\ble\ble_peripheral_uart\mdk\app.bin .\Project\example\ble\ble_peripheral_uart\output_bin\app.bin 
copy .\component\boot2\mdk\boot2 .\Project\example\ble\ble_peripheral\output_bin\boot2
copy .\component\boot2\mdk\boot2 .\Project\example\ble\ble_peripheral\mdk\output_tool\Double_ota\boot2


.\Project\example\ble\ble_peripheral\output_bin\xinchip_bootloader2_tool.exe  .\Project\example\ble\ble_peripheral\output_bin\boot2  ^
.\Project\example\ble\ble_peripheral\output_bin\host.bin  0x11002000  0 ^
.\Project\example\ble\ble_peripheral\output_bin\app.bin            0x11013000  1  ^
.\Project\example\ble\ble_peripheral\output_bin\ble_peripheral.bin 1

cd .\project\example\ble\ble_peripheral\mdk
