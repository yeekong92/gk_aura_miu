@Echo off
Pushd "%~dp0"
srec_cat.exe ..\Debug\aura-miu.binary -Binary -offset 0x08000000 -o aura-miu.hex -Intel -Output_Block_size=16
srec_cat.exe aura-miu.hex -Intel aura-miu.hex -Intel -offset 0x00010000 -o aura-miu-128KB.hex -Intel -Output_Block_size=16
srec_cat.exe aura-miu.hex -Intel aura-miu.hex -Intel -offset 0x00018000 -o aura-miu-192KB.hex -Intel -Output_Block_size=16
xcopy /s /y ..\Debug\aura-miu.binary ..\Output
popd