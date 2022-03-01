@Echo off
::Echo %1
Pushd "%~dp0"
if exist "Firmware\%1" cd Firmware
if exist "%1\%1.p0.hex"  del /F "%1\%1.p0.hex" 
if exist "%1\%1.p1.hex"  del /F "%1\%1.p1.hex" 
if exist "%1\%1.p2.hex"  del /F "%1\%1.p2.hex" 
if exist "%1\%1.hex"  del /F "%1\%1.hex" 
if exist "%1\%1.h2x"  del /F "%1\%1.h2x" 
popd