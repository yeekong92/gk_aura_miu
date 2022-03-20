/*
 * diagnostic.c
 *
 *  Created on: 27 Mar 2021
 *      Author: muhammad.ahmad@georgekent.net
 */

#include "common.h"
#include "diag.h"

static DIAG_t *pConfig;
__IO static uint8_t pucBuffer[DIAG_CFG_BUFFER_SIZE];
__IO static uint8_t *pBuffer;
__IO static uint8_t *pBufferMax;

void DIAG_Code(uint16_t _dcode, uint32_t _value)
{
	uint8_t _buf[DIAG_CFG_ENTRY_SIZE];
	*((uint16_t *)  (_buf))= _dcode;
	*((uint32_t *)  (_buf+ 2))= SYS_GetTimestamp_s();
	*((uint32_t *) 	(_buf+ 2+ 4))= _value;

	QUEUE_FIFO_Push(&pConfig->queue, _buf);
}

void DIAG_Code_f(uint16_t _dcode, float _value)
{
	uint8_t _buf[DIAG_CFG_ENTRY_SIZE];
	*((uint16_t *)  (_buf))= (0x4000| _dcode);
	*((uint32_t *)  (_buf+ 2))= SYS_GetTimestamp_s();
	*((float *) 	(_buf+ 2+ 4))= _value;

	QUEUE_FIFO_Push(&pConfig->queue, _buf);
}

uint16_t DIAG_Code_Pop(uint8_t *_buffer, uint16_t _count)
{
	uint16_t _popped;
	for(_popped= 0; _popped< _count; _popped++)
	{
		void * _element= QUEUE_FIFO_Pop(&pConfig->queue);
		if(NULL== _element)
		{
			break;
		}
		memcpy(_buffer+ (_popped* DIAG_CFG_ENTRY_SIZE), _element, DIAG_CFG_ENTRY_SIZE);
	}
	DBG_Print("Diag popped: %d.\r\n", _popped);
	return _popped;
}

uint16_t DIAG_Code_UnPop(uint16_t _backcount)
{
	uint16_t _unPopped= QUEUE_FIFO_UnPop(&pConfig->queue, _backcount);

	DBG_Print("Diag unPopped: %d.\r\n", _unPopped);
	return _unPopped;
}

void DIAG_TLVRequest(TLV_t *_tlv)
{
	_tlv->rv[0]= SUCCESS;
	_tlv->rl= 1;

	switch(_tlv->t)
	{
		case CODE_DiagTLVTag:
			_tlv->rv[_tlv->rl++]= _tlv->v[0];
			switch(_tlv->v[0])
			{
				case 0:/*pop*/
					{
						_tlv->rl+= (DIAG_CFG_ENTRY_SIZE* DIAG_Code_Pop(_tlv->rv+ _tlv->rl, (249/ DIAG_CFG_ENTRY_SIZE)- 2));
					}
					break;
				case 1:/*unpop*/
					{
						uint16_t _backcount= MAKEWORD(_tlv->v[2], _tlv->v[1]);
						_backcount= DIAG_Code_UnPop(_backcount);
						_tlv->rl+= UTILI_Array_Copy16(_tlv->rv+ _tlv->rl, _backcount);
					}
					break;
				default:
					_tlv->rv[0]= ERROR;
					return;
			}
			break;

		default:
			_tlv->rv[0]= ERROR;
			break;
	}
}

void DIAG_Init_Hw(void)
{

    /*DBP : Enable access to Backup domain */
	LL_PWR_EnableBkUpAccess();
    /*PWREN : Enable backup domain access  */
	LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_PWR);
    /*BRE : Enable backup regulator
      BRR : Wait for backup regulator to stabilize */
    HAL_PWREx_EnableBkUpReg();
   /*DBP : Disable access to Backup domain */
    LL_PWR_DisableBkUpAccess();
}


//int main()
//{
//   enable_backup_sram();
//   writeBkpSram(write_arr);
//   while(1)
//   {
//      read_arr = readBkpSram();
//   }
//}
//void enable_backup_sram(void)
//{
//    /*DBP : Enable access to Backup domain */
//    HAL_PWR_EnableBkUpAccess();
//    /*PWREN : Enable backup domain access  */
//    __HAL_RCC_PWR_CLK_ENABLE();
//    /*BRE : Enable backup regulator
//      BRR : Wait for backup regulator to stabilize */
//    HAL_PWREx_EnableBkUpReg();
//   /*DBP : Disable access to Backup domain */
//    HAL_PWR_DisableBkUpAccess();
//}
//
//void writeBkpSram(uint32_t l_data)
//{
//   /* Enable clock to BKPSRAM */
//  __HAL_RCC_BKPSRAM_CLK_ENABLE();
//  /* Pointer write on specific location of backup SRAM */
//  (uint32_t *) (BKPSRAM_BASE + WRITE_READ_ADDR) = l_data;
// /* Disable clock to BKPSRAM */
// __HAL_RCC_BKPSRAM_CLK_DISABLE();
//}
//
//uint32_t readBkpSram(void)
//{
//   uint32_t i_retval;
//
//  /* Enable clock to BKPSRAM */
//  __HAL_RCC_BKPSRAM_CLK_ENABLE();
//  /* Pointer write from specific location of backup SRAM */
//  i_retval =  *(uint32_t*) (BKPSRAM_BASE + WRITE_READ_ADDR);
//  /* Disable clock to BKPSRAM */
//  __HAL_RCC_BKPSRAM_CLK_DISABLE();
//  return i_retval;
//}

void DIAG_Init(DIAG_t *_config)
{
	pConfig= _config;

	if((pucBuffer!= pConfig->queue.storage)|| (1== LL_RCC_IsActiveFlag_BORRST()))
	{
		QUEUE_FIFO_Init(&(pConfig->queue), pucBuffer, DIAG_CFG_ENTRY_SIZE, DIAG_CFG_MAX_ENTRY);
	}
}

void DIAG_Task(void)
{
}

uint8_t DIAG_TaskState(void)
{
	return SLEEP_TaskState;
}
