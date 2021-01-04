rem @Echo off
rem Pushd "%~dp0"
rem srec_cat.exe ..\Debug\aura-miu.binary -Binary -offset 0x08000000 -o aura-miu.hex -Intel -Output_Block_size=16
rem srec_cat.exe aura-miu.hex -Intel aura-miu.hex -Intel -offset 0x00010000 -o aura-miu-128KB.hex -Intel -Output_Block_size=16
rem srec_cat.exe aura-miu.hex -Intel aura-miu.hex -Intel -offset 0x00018000 -o aura-miu-192KB.hex -Intel -Output_Block_size=16
rem xcopy /s /y ..\Debug\aura-miu.binary ..\Output
rem popd