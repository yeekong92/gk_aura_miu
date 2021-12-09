/*
 * swmgt.h
 *
 *  Created on: 9 Dec 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#ifndef NBIOT_LWM2M_OBJECTS_SOFTWAREMGT_H_
#define NBIOT_LWM2M_OBJECTS_SOFTWAREMGT_H_

#include "main.h"
#include "objutil.h"

typedef enum
{
	FOTA_SwMgtInstance= 0,
	MAX_SwMgtInstance,
}SWMGT_SwMgtInstance_t;

typedef enum
{
	PKG_NAME_SwMgtResource= 0,
	PKG_VERSION_SwMgtResource= 1,
	PACKAGE_SwMgtResource= 2,
	INSTALL_SwMgtResource= 4,
	UNINSTALL_SwMgtResource= 6,
	UPDATE_STATE_SwMgtResource= 7,
	UPDATE_RESULT_SwMgtResource= 9,
	ACTIVATE_SwMgtResource= 10,
	DEACTIVATE_SwMgtResource= 11,
	ACTIVATION_STATE_SwMgtResource= 12,
	MAX_SwMgtResource= 10,/*total count*/
}SWMGT_SwMgtResource_t;

#endif /* NBIOT_LWM2M_OBJECTS_SOFTWAREMGT_H_ */
