# Boot Sequence Summary

This document outlines the step-by-step boot sequence of the firmware, from hardware reset to the execution of the main application.

The system employs a two-stage boot process involving a bootloader and a main application. The flash memory is partitioned to accommodate the bootloader, two separate application slots (for A/B firmware updates), and a configuration area.

## 1. Hardware Reset

The boot sequence begins when the STM32L4 microcontroller is reset. This can be triggered by one of the following events:
-   Power-on reset (POR)
-   An external reset signal on the `NRST` pin
-   An internal watchdog reset

Upon reset, the ARM Cortex-M4 core's program counter (PC) is loaded with the address of the `Reset_Handler` from the vector table, which is located at the start of the flash memory (`0x08000000`). The initial Main Stack Pointer (MSP) is also loaded from this address. Since the bootloader is located at the beginning of the flash, it is the bootloader's `Reset_Handler` that is executed first.

## 2. Bootloader Execution

The bootloader is a small program responsible for verifying and launching the main application.

### 2.1. Startup Code (`Startup/startup_stm32l433xx.S`)

The `Reset_Handler` in the assembly startup file performs the following low-level initializations:
1.  **Set Stack Pointer**: The MSP is set to the top of RAM (defined as `_estack` in the linker script).
2.  **System Initialization**: The `SystemInit` function (in `system_stm32l4xx.c`) is called to configure the microcontroller's clock system.
3.  **C Runtime Initialization**:
    -   The `.data` section (initialized global and static variables) is copied from flash to RAM.
    -   The `.bss` section (uninitialized global and static variables) is cleared to zero in RAM.
4.  **Jump to C Code**: The startup code calls `__libc_init_array` for C++ static constructor initialization and then jumps to the bootloader's `main` function, which is located in `Bootloader/bootloader.c`.

### 2.2. Bootloader Main Logic (`Bootloader/bootloader.c`)

The bootloader's `main` function (`BTLD_Main`) performs the following actions:
1.  **Hardware Initialization**: It performs minimal GPIO initialization (`BTLD_InitGPIO`) and latches the main power supply on (`BTLD_MainPower_Latch`).
2.  **Read Configuration**: It reads a configuration structure (`Flash_t`) from a dedicated configuration partition in flash (`CFG_PARTITION_CONFIG_ADDR`). This structure contains metadata about the currently active application, including its start address (`partitionStartAddress`), length (`partitionLength`), and checksum (`partitionChecksum`).
3.  **Validate and Jump**:
    -   The bootloader first verifies the checksum of the configuration structure itself.
    -   If the configuration is valid, it proceeds to verify the checksum of the application firmware image located at `partitionStartAddress`.
    -   If the application's checksum is also valid, the bootloader prepares to jump to the application by calling `BTLD_JumpToMain`.
4.  **Failsafe**: If either the configuration or the application checksum is invalid, the bootloader enters a failsafe mode (`BTLD_Task`) where it attempts to boot from a default application partition (`CFG_PARTITION_1_ADDR`).

## 3. Application Execution

### 3.1. Jump to Application

The `BTLD_JumpToMain` function handles the transition from the bootloader to the main application:
1.  **Get Application Vector Table**: It reads the application's initial stack pointer and entry point address from the application's vector table, which is located at `partitionStartAddress`.
2.  **Set Stack Pointer and VTOR**: It disables interrupts, sets the MSP to the application's stack pointer, and, crucially, updates the Vector Table Offset Register (`SCB->VTOR`) to point to the application's vector table. This remapping is essential for the application to handle its own interrupts correctly.
3.  **Jump**: It re-enables interrupts and jumps to the application's entry point (its own `Reset_Handler`).

### 3.2. Application Startup

The application begins executing its own startup code, which is the same `Startup/startup_stm32l433xx.S` file but linked with the application code. This performs the same low-level initializations as the bootloader (setting SP, initializing clocks, setting up .data and .bss).

### 3.3. Application Main (`Src/main.c`)

Finally, the application's startup code jumps to its `main` function in `Src/main.c`. This function initializes all the application-level modules (peripherals, drivers, communication stacks, etc.) and then enters the main application loop (`while(3)`).

This concludes the boot sequence. The system is now fully operational and running the main application code.
