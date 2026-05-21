@echo off
cd ..\..\..\..\..\

set UV=C:\Keil_v5\UV4\UV4.exe
::查找uvprojx工程文件
for /f "usebackq delims=" %%j in (`dir /s /b %cd%\boot2.uvprojx`) do (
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

:: 替换符合衄1�7
python .\project\example\ble\ble_peripheral_lib\mdk\rom_auto_complie_center_host.py
rd .\project\example\ble\ble_peripheral_lib\mdk\Objects  /s/q

::查找uvprojx工程文件
for /f "usebackq delims=" %%j in (`dir /s /b %cd%\ble_central_lib.uvprojx`) do (
if exist %%j (
set UV_PRO_PATH="%%j"))
echo ---------------------------------------------------------------
echo %UV_PRO_PATH%
echo Init building ...
echo >build_log.txt
%UV% -j0 -sg -b %UV_PRO_PATH% -o %cd%\build_log.txt
type build_log.txt

@REM copy .\project\example\ble\ble_peripheral_lib\mdk\Objects\Xinc_ble_sdk_central.lib  .\project\example\ble\ble_central_at_cmd\app\src\Xinc_ble_sdk_central.lib
copy .\component\boot2\mdk\boot2 .\Project\example\ble\ble_central_at_cmd\mdk\output_tool\boot2
copy .\Project\example\ble\rom_stack\mdk\stack_d7c6fc5c_2023_11_22.bin  .\Project\example\ble\ble_central_at_cmd\mdk\output_tool\stack.bin

copy .\project\example\ble\ble_central\app\src\rom_symdefs.o .\project\example\ble\ble_central_at_cmd\app\src\rom_symdefs.o
python .\project\example\ble\ble_central_at_cmd\mdk\rom_auto_complie_center.py

::查找uvprojx工程文件
for /f "usebackq delims=" %%j in (`dir /s /b %cd%\ble_central_at_cmd.uvprojx`) do (
if exist %%j (
set UV_PRO_PATH="%%j"))
echo ---------------------------------------------------------------
echo %UV_PRO_PATH%
echo Init building ...
echo >build_log.txt
%UV% -j0 -sg -b %UV_PRO_PATH% -o %cd%\build_log.txt
type build_log.txt

@REM @REM copy .\Project\example\ble\rom_stack\mdk\stack_d7c6fc5c_2023_11_22.bin  .\Project\example\ble\ble_central_at_cmd\output_bin\stack.bin
copy .\Project\example\ble\ble_central_at_cmd\mdk\app.bin .\Project\example\ble\ble_central_at_cmd\output_bin\app.bin 
copy .\project\example\ble\ble_peripheral_lib\mdk\host.bin        .\Project\example\ble\ble_central_at_cmd\output_bin\host.bin
copy .\project\example\ble\ble_peripheral_lib\mdk\host.bin  .\Project\example\ble\ble_central_at_cmd\mdk\output_tool\stack.bin
copy .\component\boot2\mdk\boot2                               .\Project\example\ble\ble_central_at_cmd\output_bin\boot2

@REM @REM copy .\Project\example\ble\rom_stack\mdk\stack_d7c6fc5c_2023_11_22.bin  .\Project\example\ble\ble_central_at_cmd\mdk\output_tool\stack.bin
@REM copy .\component\boot2\mdk\boot2 .\Project\example\ble\ble_central_at_cmd\mdk\output_tool\boot2

.\Project\example\ble\ble_central_at_cmd\output_bin\xinchip_bootloader2_tool.exe  .\Project\example\ble\ble_central_at_cmd\output_bin\boot2  ^
.\Project\example\ble\ble_central_at_cmd\output_bin\host.bin  0x11002000  0 ^
.\Project\example\ble\ble_central_at_cmd\output_bin\app.bin  0x11016000  1  ^
.\Project\example\ble\ble_central_at_cmd\output_bin\ble_Central.bin 1

cd .\project\example\ble\ble_central_at_cmd\mdk
