/*
 * stop_mode.h
 *
 *  Created on: 14 May 2018
 *      Author: h
 */

#ifndef MGT_H_
#define MGT_H_

#include <stdint.h>
#include <stdbool.h>

void MGT_Init(void);
void MGT_LED_Init(void);
void MGT_LED(uint8_t _level);
bool MGT_LEDIsOn(void);
void MGT_StopMode_Init(void);
void MGT_StopMode_Enter(void);
void MGT_RequestReboot(bool _switchBank);
bool MGT_RebootRequested(void);
void MGT_RequestShutdown(void);
bool MGT_ShutdownRequested(void);
void MGT_RelocateNVIC(uint32_t address);
ErrorStatus MGT_SaveContext(void);
ErrorStatus MGT_HardfaultSaveContext(void);
void MGT_HardFaultReboot(uint32_t _pc);
void MGT_FailsaveReboot(void);
void MGT_Reboot(void);
void MGT_HardReboot(void);
void MGT_Shutdown(void);
void MGT_HardShutdown(void);
bool MGT_BoardIsBatteryPowered(void);
void MGT_Task(void);

#endif /* MGT_H_ */
