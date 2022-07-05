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

if exist "%1\%1.p0.hex"  del /F "%1\%1.p0.hex" 
xcopy /s /y ..\..\Debug.p0\aura-miu.p0.hex "%1"
ren "%1\aura-miu.p0.hex" "%1.p0.hex"

if exist "%1\%1.p1.hex"  del /F "%1\%1.p1.hex" 
xcopy /s /y ..\..\Debug.p1\aura-miu.p1.hex "%1"
ren "%1\aura-miu.p1.hex" "%1.p1.hex" 

if exist "%1\%1.p2.hex"  del /F "%1\%1.p2.hex" 
xcopy /s /y ..\..\Debug.p2\aura-miu.p2.hex "%1"
ren "%1\aura-miu.p2.hex" "%1.p2.hex" 


::hex file is combination of p0(bootloader) + p1 + p2
..\srec_cat ..\..\Debug.p0\aura-miu.p0.hex -Intel ..\..\Debug.p1\aura-miu.p1.hex -Intel -o temp.hex -Intel -Output_Block_size=16
..\srec_cat temp.hex -Intel ..\..\Debug.p2\aura-miu.p2.hex -Intel -o %1\%1.hex -Intel -Output_Block_size=16
del /F "temp.hex" 

::h2x file is combination of p1 + p2 only, for in-application firmware update.
if exist "%1\%1.h2x"  del /F "%1\%1.h2x" 
type ..\..\Debug.p1\aura-miu.p1.hex ..\..\Debug.p2\aura-miu.p2.hex >>%1\%1.h2x
popd