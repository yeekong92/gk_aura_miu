@Echo off
::Echo %1
Pushd "%~dp0"
::srec_cat.exe ..\Debug\aura-miu.binary -Binary -offset 0x08000000 -o aura-miu.hex -Intel -Output_Block_size=16
::srec_cat.exe aura-miu.hex -Intel aura-miu.hex -Intel -offset 0x00010000 -o aura-miu-128KB.hex -Intel -Output_Block_size=16
::srec_cat.exe aura-miu.hex -Intel aura-miu.hex -Intel -offset 0x00018000 -o aura-miu-192KB.hex -Intel -Output_Block_size=16
::xcopy /s /y ..\Debug\aura-miu.binary ..\Output
if not exist "Firmware\%1" mkdir "Firmware\%1"
cd Firmware
if not exist "%1" mkdir "%1"

if exist "%1\%1.p0.temp.hex"  del /F "%1\%1.p0.temp.hex" 
xcopy /s /y ..\..\Debug.p0\aura-miu.p0.hex "%1"
ren "%1\aura-miu.p0.hex" "%1.p0.temp.hex"

if exist "%1\%1.p1.temp.hex"  del /F "%1\%1.p1.temp.hex" 
xcopy /s /y ..\..\Debug.p1\aura-miu.p1.hex "%1"
ren "%1\aura-miu.p1.hex" "%1.p1.temp.hex" 

if exist "%1\%1.p2.temp.hex"  del /F "%1\%1.p2.temp.hex" 
xcopy /s /y ..\..\Debug.p2\aura-miu.p2.hex "%1"
ren "%1\aura-miu.p2.hex" "%1.p2.temp.hex" 

::remove anything in RAM2 address, we don't need this to be initialized.  
..\srec_cat "%1\%1.p0.temp.hex" -Intel -exclude 0x10000000 0x10004000 -o "%1\%1.p0.hex" -Intel -Output_Block_size=16
..\srec_cat "%1\%1.p1.temp.hex" -Intel -exclude 0x10000000 0x10004000 -o "%1\%1.p1.hex" -Intel -Output_Block_size=16
..\srec_cat "%1\%1.p2.temp.hex" -Intel -exclude 0x10000000 0x10004000 -o "%1\%1.p2.hex" -Intel -Output_Block_size=16
del /F "%1\%1.p0.temp.hex" 
del /F "%1\%1.p1.temp.hex" 
del /F "%1\%1.p2.temp.hex" 

::hex file is COMBINATION of p0(bootloader) + p1 + p2
if exist "%1\%1.hex"  del /F "%1\%1.hex" 
..\srec_cat %1\%1.p0.hex -Intel %1\%1.p1.hex -Intel -o temp.hex -Intel -Output_Block_size=16
..\srec_cat temp.hex -Intel %1\%1.p2.hex -Intel -o %1\%1.hex -Intel -Output_Block_size=16
del /F "temp.hex" 

::h2x file is CONCATENATION of p1 + p2 only, for in-application firmware update.
if exist "%1\%1.h2x"  del /F "%1\%1.h2x" 
type %1\%1.p1.hex %1\%1.p2.hex >>%1\%1.h2x

::h3x file is CONCATENATION of p0 + p1 + p2, for future in-application firmware & bootloader update.
if exist "%1\%1.h3x"  del /F "%1\%1.h3x" 
type %1\%1.p0.hex %1\%1.h2x >>%1\%1.h3x

::convert to binary for OTA server format
if exist "%1\%1.bin"  del /F "%1\%1.bin" 
..\aura_binary_cli %1\%1.h2x %1\%1.bin 16

::test firmware file for leshan
if exist "%1\vF.F.N.test.h2x"  del /F "%1\vF.F.N.test.h2x" 
type %1\%1.p1.hex %1\%1.p2.hex >>%1\vF.F.N.test.h2x
if exist "%1\vF.F.N.test.bin"  del /F "%1\vF.F.N.test.bin" 
..\aura_binary_cli %1\vF.F.N.test.h2x %1\vF.F.N.test.bin 16

popd