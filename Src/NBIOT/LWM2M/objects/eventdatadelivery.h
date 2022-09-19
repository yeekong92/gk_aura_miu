/*
 * eventdatadelivery.h
 *
 *  Created on: 18 Sep 2022
 *      Author: muhgin
 */

#ifndef NBIOT_LWM2M_OBJECTS_EVENTDATADELIVERY_H_
#define NBIOT_LWM2M_OBJECTS_EVENTDATADELIVERY_H_

#include "main.h"
#include "lwresource.h"

typedef enum
{
	ALARM_EDDInstance= 0,
	MAX_EDDInstance,
}EDD_SwMgtInstance_t;

typedef enum
{
	NAME_EDDResource= 0,
	EVENT_DATA_VERSION_EDDResource= 1,
	LATEST_EVENT_LOG_EDDResource= 2,/*TODO: restructure so that we don't have to have fillers*/
	SCHEDULE_EDDResource= 3,
	MAX_EDDResource,/*total count*/
}EDD_EDDResource_t;

typedef enum
{
	NON_RT_BACKFLOW_EDDAlarmType= 0,
	MAX_EDDAlarmType
}EDD_EDDAlarmType;

typedef struct
{
	bool enabled;
	float prevData[2];
}EDD_Rte_t;

typedef struct
{
	LWOBJ_Resource_t resource[MAX_EDDResource];
	EDD_Rte_t rte;
}EDD_ResourceHolder_t;

#endif /* NBIOT_LWM2M_OBJECTS_EVENTDATADELIVERY_H_ */
