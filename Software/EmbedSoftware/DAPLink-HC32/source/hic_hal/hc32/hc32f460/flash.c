/**
 * @file    flash_hal_stm32f103xb.c
 * @brief
 *
 * DAPLink Interface Firmware
 * Copyright (c) 2009-2019, ARM Limited, All Rights Reserved
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the "License"); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "flash_hal.h"        // FlashOS Structures
#include "target_config.h"    // target_device
#include "hc32f4xx.h"
#include "util.h"
#include "string.h"
#include "target_board.h"

#if !defined(USE_DDL_DRIVER) 
/**
 * @brief  Wait EFM operate end.
 * @param  [in] u8Shift     Specifies the flag shift bit. @ref EFM_Flag_Sel
 * @param  [in] u32Time     Specifies the time to wait while the flag not be set.
 * @retval int32_t:
 *         - LL_OK: Flash program or erase success.
 *         - LL_ERR_NOT_RDY: Flash program or erase not ready.
 *         - LL_ERR: Flash program or erase error.
 */
static int32_t EFM_WaitEnd(uint8_t u8Shift, uint32_t u32Time)
{
    volatile uint32_t u32Timeout = 0UL;
    int32_t i32Ret = LL_OK;
    uint32_t u32Flag;
    /* Wait for ready flag. */
    u32Flag = EFM_FSR_RDY << u8Shift;
    while (u32Flag != READ_REG32_BIT(CM_EFM->FSR, u32Flag)) {
        u32Timeout++;
        if (u32Timeout > u32Time) {
            i32Ret = LL_ERR_NOT_RDY;
            break;
        }
    }

    if (LL_OK == i32Ret) {
        u32Flag = EFM_FSR_OPTEND << u8Shift;
        if (u32Flag == READ_REG32_BIT(CM_EFM->FSR, u32Flag)) {
            /* Clear the operation end flag */
            WRITE_REG32(CM_EFM->FSCLR, u32Flag);
        } else {
            i32Ret = LL_ERR;
        }
    }
    return i32Ret;
}

/**
 * @brief  EFM program (single program mode).
 * @param  [in] u32Addr                   The specified program address.
 * @param  [in] pu8Buf                    The pointer of specified program data.
 * @param  [in] u32Len                    The length of specified program data.
 * @retval int32_t:
 *         - LL_OK: Program successful.
 *         - LL_ERR_NOT_RDY: EFM if not ready.
 * @note  Call EFM_REG_Unlock() unlock EFM register first.
 */
int32_t EFM_Program(uint32_t u32Addr, const uint8_t *pu8Buf, uint32_t u32Len)
{
    int32_t i32Ret = LL_OK;
    uint32_t u32Tmp;
    uint8_t u8Shift;
    uint32_t u32LoopWords = u32Len >> 2UL;
    uint32_t u32RemainBytes = u32Len % 4UL;
    uint32_t *u32pSource = (uint32_t *)(uint32_t)pu8Buf;
    uint32_t *u32pDest = (uint32_t *)u32Addr;
    uint32_t u32LastWord;

    u8Shift = 0U;

    /* Clear the error flag. */
    WRITE_REG32(CM_EFM->FSCLR, EFM_FLAG_ALL);
    /* Get CACHE status */
    u32Tmp = READ_REG32_BIT(CM_EFM->FRMC, (EFM_FRMC_CRST | EFM_FRMC_CACHE));
    /* Disable CACHE */
    CLR_REG32_BIT(CM_EFM->FRMC, (EFM_FRMC_CRST | EFM_FRMC_CACHE));

    /* Set single program mode. */
    MODIFY_REG32(CM_EFM->FWMC, EFM_FWMC_PEMOD, EFM_MD_PGM_SINGLE);

    while ((u32LoopWords-- > 0UL) && (LL_OK == i32Ret)) {
        /* program data. */
        *u32pDest++ = *u32pSource++;
        /* Wait operate end. */
        i32Ret = EFM_WaitEnd(u8Shift, EFM_PGM_TIMEOUT);
    }

    if ((0U != u32RemainBytes) && (LL_OK == i32Ret)) {
        u32LastWord = *u32pSource;
        u32LastWord |= 0xFFFFFFFFUL << (u32RemainBytes * 8UL);
        *u32pDest++ = u32LastWord;
        /* Wait operate end. */
        i32Ret = EFM_WaitEnd(u8Shift, EFM_PGM_TIMEOUT);

    }
    /* Set read only mode. */
    MODIFY_REG32(CM_EFM->FWMC, EFM_FWMC_PEMOD, EFM_MD_READONLY);
    /* Recover CACHE function */
    MODIFY_REG32(CM_EFM->FRMC, EFM_CACHE_ALL, u32Tmp);
    return i32Ret;
}

/**
 * @brief  EFM sector erase.
 * @param  [in] u32Addr                   The address in the specified sector.
 * @retval int32_t:
 *         - LL_OK: Erase successful.
 *         - LL_ERR_NOT_RDY: EFM is not ready.
 * @note   Call EFM_REG_Unlock() unlock EFM register first.
 */
int32_t EFM_SectorErase(uint32_t u32Addr)
{
    int32_t i32Ret;
    uint32_t u32Tmp;
    uint8_t u8Shift;

    /* Clear the error flag. */
    WRITE_REG32(CM_EFM->FSCLR, EFM_FLAG_ALL);
    /* Get CACHE status */
    u32Tmp = READ_REG32_BIT(CM_EFM->FRMC, EFM_CACHE_ALL);
    /* Disable CACHE */
    CLR_REG32_BIT(CM_EFM->FRMC, EFM_CACHE_ALL);
    u8Shift = 0U;
    /* Set sector erase mode. */
    MODIFY_REG32(CM_EFM->FWMC, EFM_FWMC_PEMOD, EFM_MD_ERASE_SECTOR);

    /* Erase */
    RW_MEM32(u32Addr) = 0UL;

    /* Wait operate end. */
    i32Ret = EFM_WaitEnd(u8Shift, EFM_ERASE_TIMEOUT);

    /* Set read only mode. */
    MODIFY_REG32(CM_EFM->FWMC, EFM_FWMC_PEMOD, EFM_MD_READONLY);
    /* Recover CACHE */
    MODIFY_REG32(CM_EFM->FRMC, EFM_CACHE_ALL, u32Tmp);

    return i32Ret;
}

#endif

/*********************************************************************
*
*       Static code
*
**********************************************************************
*/

/*********************************************************************
*
*       Public code
*
**********************************************************************
*/
uint32_t Init(uint32_t adr, uint32_t clk, uint32_t fnc)
{
    //
    // No special init required
    //
    return (0);
}

uint32_t UnInit(uint32_t fnc)
{
    //
    // No special uninit required
    //
    return (0);
}

uint32_t EraseChip(void)
{
    uint32_t u32TimesOut, SectorAddress, NbSector;
    uint32_t ret = 0;  // O.K.

    if (g_board_info.target_cfg) {

        //bootloader, interface flashing only concerns 1 flash region
        util_assert((g_board_info.target_cfg->flash_regions[0].end 
                    - g_board_info.target_cfg->flash_regions[0].start) 
                    % EFM_SECTOR_SIZE == 0);

        SectorAddress = g_board_info.target_cfg->flash_regions[0].start;
        NbSector = (g_board_info.target_cfg->flash_regions[0].end 
                  - g_board_info.target_cfg->flash_regions[0].start) 
                  / EFM_SECTOR_SIZE;

        util_assert(IS_EFM_ERASE_ADDR(SectorAddress));
        util_assert(IS_ADDR_ALIGN_WORD(SectorAddress));

        /* EFM Peripheral registers write unprotected */
        WRITE_REG32(CM_EFM->FAPRT, EFM_REG_UNLOCK_KEY1);
        WRITE_REG32(CM_EFM->FAPRT, EFM_REG_UNLOCK_KEY2);

        /* EFM_FWMC write enable */
        WRITE_REG32(bCM_EFM->FWMC_b.PEMODE, ENABLE);

        /* Wait flash ready. */
        u32TimesOut=0x20000;
        while ( READ_REG32_BIT(CM_EFM->FSR, EFM_FSR_RDY) != EFM_FSR_RDY ) {
            u32TimesOut --;
            if( u32TimesOut == 0 ) { return 1; } 
        }

        /* Hold bus while erase & program */
        WRITE_REG32(bCM_EFM->FWMC_b.BUSHLDCTL, EFM_BUS_HOLD);

        util_assert(IS_EFM_REG_UNLOCK());
        util_assert(IS_EFM_FWMC_UNLOCK());

        for( uint8_t k=0; k < NbSector; k++ ) {
            /* Erase Sector */
            EFM_SectorErase(SectorAddress);
            SectorAddress = SectorAddress + EFM_SECTOR_SIZE;
        }

        /* Release bus while erase & program */
        WRITE_REG32(bCM_EFM->FWMC_b.BUSHLDCTL, EFM_BUS_RELEASE);

        /* EFM_FWMC write Disable */
        WRITE_REG32(bCM_EFM->FWMC_b.PEMODE, DISABLE);

        /* EFM Peripheral registers write protected */
        WRITE_REG32(CM_EFM->FAPRT, EFM_REG_LOCK_KEY);
    } else {
        ret = 1;
    }
    return ret;
}

uint32_t EraseSector(uint32_t adr)
{
    uint32_t u32TimesOut;
    uint32_t ret = 0;  // O.K.

    util_assert(IS_EFM_ERASE_ADDR(adr));
    util_assert(IS_ADDR_ALIGN_WORD(adr));

    /* EFM Peripheral registers write unprotected */
    WRITE_REG32(CM_EFM->FAPRT, EFM_REG_UNLOCK_KEY1);
    WRITE_REG32(CM_EFM->FAPRT, EFM_REG_UNLOCK_KEY2);

    /* Wait flash ready. */
    u32TimesOut=0x20000;
    while ( READ_REG32_BIT(CM_EFM->FSR, EFM_FSR_RDY) != EFM_FSR_RDY ) {
        u32TimesOut --;
        if( u32TimesOut == 0 ) { return 1; } 
    }

    /* EFM_FWMC write enable */
    WRITE_REG32(bCM_EFM->FWMC_b.PEMODE, ENABLE);

    /* Hold bus while erase & program */
    WRITE_REG32(bCM_EFM->FWMC_b.BUSHLDCTL, EFM_BUS_HOLD);

    util_assert(IS_EFM_REG_UNLOCK());
    util_assert(IS_EFM_FWMC_UNLOCK());

    /* Erase Sector */
    EFM_SectorErase(adr);

    /* Release bus while erase & program */
    WRITE_REG32(bCM_EFM->FWMC_b.BUSHLDCTL, EFM_BUS_RELEASE);

    /* EFM_FWMC write Disable */
    WRITE_REG32(bCM_EFM->FWMC_b.PEMODE, DISABLE);

    /* EFM Peripheral registers write protected */
    WRITE_REG32(CM_EFM->FAPRT, EFM_REG_LOCK_KEY);

    return ret;
}

uint32_t ProgramPage(uint32_t adr, uint32_t sz, uint32_t *buf)
{
    uint32_t u32TimesOut;
    uint32_t ret = 0;  // O.K.

    util_assert(IS_EFM_ADDR(adr));
    util_assert(IS_EFM_ADDR(adr + sz - 1UL));
    util_assert(IS_ADDR_ALIGN_WORD(adr));

    /* EFM Peripheral registers write unprotected */
    WRITE_REG32(CM_EFM->FAPRT, EFM_REG_UNLOCK_KEY1);
    WRITE_REG32(CM_EFM->FAPRT, EFM_REG_UNLOCK_KEY2);

    /* Wait flash ready. */
    u32TimesOut=0x20000;
    while( READ_REG32_BIT(CM_EFM->FSR, EFM_FSR_RDY) != EFM_FSR_RDY ) {
        u32TimesOut --;
        if( u32TimesOut == 0 ) { return 1; } 
    }

    /* EFM_FWMC write enable */
    WRITE_REG32(bCM_EFM->FWMC_b.PEMODE, ENABLE);

    /* Hold bus while erase & program */
    WRITE_REG32(bCM_EFM->FWMC_b.BUSHLDCTL, EFM_BUS_HOLD);

    util_assert(IS_EFM_REG_UNLOCK());
    util_assert(IS_EFM_FWMC_UNLOCK());

    /* Program Flash */
    //EFM_SequenceProgram(adr, buf, sz);
    EFM_Program(adr,(const uint8_t *)buf, sz);

    /* Release bus while erase & program */
    WRITE_REG32(bCM_EFM->FWMC_b.BUSHLDCTL, EFM_BUS_RELEASE);

    /* EFM_FWMC write Disable */
    WRITE_REG32(bCM_EFM->FWMC_b.PEMODE, DISABLE);

    /* EFM Peripheral registers write protected */
    WRITE_REG32(CM_EFM->FAPRT, EFM_REG_LOCK_KEY);

    return ret;
}
