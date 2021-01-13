/*
 * pulsecntr.h
 *
 *  Created on: 13 Jan 2021
 *      Author: h
 */

#ifndef PULSECNTR_PULSECNTR_H_
#define PULSECNTR_PULSECNTR_H_

#include "main.h"

typedef enum
{
  REED_SW= 0,
  MAGSENSE2w= 1, /*MAGSENSE2w(wmbus) and MAGSENSE2 are exactly the same. WMBUS API given to SMK doesn't have value more than 2, thus we use back value 1*/
  LCSENSE= 2,
  MAGSENSE2= 3,
  MAGSENSE1= 4,
  ELSTER_PR6= 5,
  ELSTER_PR7= 6,
  MAGSENSE2i= 7,/*magsense2 but inverted*/
  PULSECNTR_MODE_UNSUPPORTED,
} PULSECNTR_Mode;


#endif /* PULSECNTR_PULSECNTR_H_ */
