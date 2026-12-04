/**
 *******************************************************************************
 * @file  hc32f4xx.h
 * @brief This file contains the common part of the HC32 series.
 @verbatim
   Change Logs:
   Date             Author          Notes
   2022-03-31       CDT             First version
 @endverbatim
 *******************************************************************************
 * Copyright (C) 2022-2025, Xiaohua Semiconductor Co., Ltd. All rights reserved.
 *
 * This software component is licensed by XHSC under BSD 3-Clause license
 * (the "License"); You may not use this file except in compliance with the
 * License. You may obtain a copy of the License at:
 *                    opensource.org/licenses/BSD-3-Clause
 *
 *******************************************************************************
 */
#ifndef __HC32F4XX_H__
#define __HC32F4XX_H__

/* C binding of definitions if building with C++ compiler */
#ifdef __cplusplus
extern "C"
{
#endif

/*******************************************************************************
 * Include files
 ******************************************************************************/
/**
 * @brief HC32F4xx Device Include
 */
#if defined(HC32F460XE) || defined(HC32F460XC)
#include "hc32f460.h"
#include "system_hc32f460.h"
#else
#error "Please select first the target HC32xxxx device used in your application (in hc32xxxx.h file)"
#endif

#if !defined(USE_DDL_DRIVER) 
/**
 * @brief PWC FCG0 Unlock/Lock code
 */
#define PWC_FCG0_REG_UNLOCK_KEY         (0xA5A50001UL)
#define PWC_FCG0_REG_LOCK_KEY           (0xA5A50000UL)
/**
 * @defgroup GPIO_Register_Protect_Key GPIO Registers Protect Key
 * @{
 */
#define GPIO_REG_LOCK_KEY               (0xA500U)
#define GPIO_REG_UNLOCK_KEY             (0xA501U)


/**
 * @defgroup EFM_Address EFM Address Area
 * @{
 */
#define EFM_START_ADDR                  (0x00000000UL)    /*!< Flash start address */

#define EFM_END_ADDR                    (0x0007FFFFUL)    /*!< Flash end address */
#define EFM_OTP_START_ADDR              (0x03000C00UL)    /*!< OTP start address */
#define EFM_OTP_END_ADDR                (0x03000FFBUL)    /*!< OTP end address */
#define EFM_OTP_LOCK_ADDR_START         (0x03000FC0UL)    /*!< OTP lock start address */
#define EFM_OTP_LOCK_ADDR_END           (0x03000FFCUL)    /*!< OTP lock end address */
#define EFM_SECURITY_START_ADDR         (0x0317FFE0UL)    /*!< Flash security start address */
#define EFM_SECURITY_END_ADDR           (0x0317FFFFUL)    /*!< Flash security end address */
/**
 * @defgroup EFM_Timeout_Definition EFM timeout definition
 * @{
 */
#define EFM_TIMEOUT                     (HCLK_VALUE / 20000UL)  /* EFM wait read timeout */
#define EFM_PGM_TIMEOUT                 (HCLK_VALUE / 20000UL)  /* EFM Program timeout max 53us */
#define EFM_ERASE_TIMEOUT               (HCLK_VALUE / 50UL)     /* EFM Erase timeout max 20ms */
#define EFM_SEQ_PGM_TIMEOUT             (HCLK_VALUE / 62500UL)  /* EFM Sequence Program timeout max 16us */
/**
 * @defgroup EFM_Cache_Mask EFM Cache Bit Mask
 * @{
 */
#define EFM_CACHE_ALL                   (EFM_FRMC_CRST | EFM_FRMC_CACHE)
/**
 * @defgroup EFM_Sector_Size EFM Sector Size
 * @{
 */
#define EFM_SECTOR_SIZE                 (0x2000UL)
/**
 * @defgroup PWC_REG_Write_Unlock_Code PWC register unlock code.
 * @brief Lock/unlock Code for each module
@verbatim
 *        PWC_UNLOCK_CODE0:
 *          Below registers are locked in CLK module.
 *              XTALCFGR, XTALSTBCR, XTALCR, XTALSTDCR, XTALSTDSR, HRCTRM, HRCCR,
 *              MRCTRM, MRCCR, PLLCFGR, PLLCR, UPLLCFGR, UPLLCR, OSCSTBSR, CKSWR,
 *              SCFGR, USBCKCFGR, TPIUCKCFGR, MCO1CFGR, MCO2CFGR, XTAL32CR,
 *              XTALC32CFGR, XTAL32NFR, LRCCR, LRCTRM.
 *        PWC_UNLOCK_CODE1:
 *          Below registers are locked in PWC module.
 *              PWRC0, PWRC1, PWRC2, PWRC3, PDWKE0, PDWKE1, PDWKE2, PDWKES, PDWKF0,
 *              PDWKF1, PWCMR, PWR_STPMCR, RAMPC0, RAMOPM.
 *          Below registers are locked in CLK module.
 *              PERICKSEL, I2SCKSEL,
 *          Below register is locked in RMU module.
 *              RSTF0
 *        PWC_UNLOCK_CODE2:
 *          Below registers are locked in PWC module.
 *              PVDCR0, PVDCR1, PVDFCR, PVDLCR, PVDICR, PVDDSR
@endverbatim
 * @{
 */
#define PWC_WRITE_ENABLE                (0xA500U)
#define PWC_UNLOCK_CODE0                (0xA501U)
#define PWC_UNLOCK_CODE1                (0xA502U)
#define PWC_UNLOCK_CODE2                (0xA508U)
/**
 * @defgroup EFM_Keys EFM Keys
 * @{
 */
#define EFM_REG_UNLOCK_KEY1             (0x0123UL)
#define EFM_REG_UNLOCK_KEY2             (0x3210UL)
#define EFM_REG_LOCK_KEY                (0x0000UL)
/**
 * @defgroup SRAM_Reg_Protect_Key SRAM Register Protect Key
 * @{
 */
#define SRAM_REG_LOCK_KEY               (0x76U)
#define SRAM_REG_UNLOCK_KEY             (0x77U)
/**
 * @defgroup EFM_Bus_Status EFM Bus Status
 * @{
 */
#define EFM_BUS_HOLD                    (0x0UL)     /*!< Bus busy while flash program or erase */
#define EFM_BUS_RELEASE                 (0x1UL)     /*!< Bus release while flash program or erase */

/**
 * @defgroup EFM_Flag_Sel  EFM Flag Selection
 * @{
 */
#define EFM_FLAG_ALL                    (EFM_FSR_PEWERR | EFM_FSR_PGMISMTCH | EFM_FSR_OPTEND | EFM_FSR_PEPRTERR | \
                                        EFM_FSR_COLERR | EFM_FSR_PGSZERR   | EFM_FSR_RDY)
/**
 * @defgroup EFM_OperateMode_Sel EFM Operate Mode Selection
 * @{
 */
#define EFM_MD_READONLY                 (0x0UL << EFM_FWMC_PEMOD_POS)   /*!< Read only mode               */
#define EFM_MD_PGM_SINGLE               (0x1UL << EFM_FWMC_PEMOD_POS)   /*!< Program single mode          */
#define EFM_MD_PGM_READBACK             (0x2UL << EFM_FWMC_PEMOD_POS)   /*!< Program and read back mode   */
#define EFM_MD_PGM_SEQ                  (0x3UL << EFM_FWMC_PEMOD_POS)   /*!< Program sequence mode        */
#define EFM_MD_ERASE_SECTOR             (0x4UL << EFM_FWMC_PEMOD_POS)   /*!< Sector erase mode            */
#define EFM_MD_ERASE_ALL_CHIP           (0x5UL << EFM_FWMC_PEMOD_POS)   /*!< Chip erase mode      */


/* Parameter validity check for efm address. */
#define IS_EFM_ADDR(x)                                                          \
(   ((x) <= EFM_END_ADDR)               ||                                      \
    (((x) >= EFM_OTP_START_ADDR) && ((x) <= EFM_OTP_END_ADDR)) ||               \
    (((x) >= EFM_SECURITY_START_ADDR) && ((x) <= EFM_SECURITY_END_ADDR)))

/* Parameter validity check for efm erase address. */
#define IS_EFM_ERASE_ADDR(x)            ((x) <= EFM_END_ADDR)

/* Parameter validity check for efm erase mode . */
#define IS_EFM_ERASE_MD(x)                                                      \
(   ((x) == EFM_MD_ERASE_ONE_CHIP)      ||                                      \
    ((x) == EFM_MD_ERASE_FULL))

/* Parameter validity check for EFM lock status. */
#define IS_EFM_REG_UNLOCK()             (CM_EFM->FAPRT == 0x00000001UL)

/* Parameter validity check for EFM_FWMC register lock status. */
#define IS_EFM_FWMC_UNLOCK()            (bCM_EFM->FWMC_b.PEMODE == 1U)


/**
 * @defgroup GPIO_Registers_Setting_definition GPIO Registers setting definition
 * @{
 */
#define GPIO_PSPCR_RST_VALUE        (0x001FU)
#define GPIO_PCCR_RST_VALUE         (0x4000U)
#define GPIO_PINAER_RST_VALUE       (0x0000U)
#define GPIO_PIN_NUM_MAX            (16U)
#define GPIO_PORT_OFFSET            (0x40UL)
#define GPIO_PIN_OFFSET             (0x04UL)
#define GPIO_REG_OFFSET             (0x10UL)
#define GPIO_REG_TYPE               uint16_t
#define GPIO_PIDR_BASE              ((uint32_t)(&CM_GPIO->PIDRA))
#define GPIO_PODR_BASE              ((uint32_t)(&CM_GPIO->PODRA))
#define GPIO_POSR_BASE              ((uint32_t)(&CM_GPIO->POSRA))
#define GPIO_PORR_BASE              ((uint32_t)(&CM_GPIO->PORRA))
#define GPIO_POTR_BASE              ((uint32_t)(&CM_GPIO->POTRA))
#define GPIO_POER_BASE              ((uint32_t)(&CM_GPIO->POERA))
#define GPIO_PCR_BASE               ((uint32_t)(&CM_GPIO->PCRA0))
#define GPIO_PFSR_BASE              ((uint32_t)(&CM_GPIO->PFSRA0))

#define PIDR_REG(x)                 (*(volatile GPIO_REG_TYPE *)(GPIO_PIDR_BASE + GPIO_REG_OFFSET * (x)))
#define PODR_REG(x)                 (*(volatile GPIO_REG_TYPE *)(GPIO_PODR_BASE + GPIO_REG_OFFSET * (x)))
#define POSR_REG(x)                 (*(volatile GPIO_REG_TYPE *)(GPIO_POSR_BASE + GPIO_REG_OFFSET * (x)))
#define PORR_REG(x)                 (*(volatile GPIO_REG_TYPE *)(GPIO_PORR_BASE + GPIO_REG_OFFSET * (x)))
#define POTR_REG(x)                 (*(volatile GPIO_REG_TYPE *)(GPIO_POTR_BASE + GPIO_REG_OFFSET * (x)))
#define POER_REG(x)                 (*(volatile GPIO_REG_TYPE *)(GPIO_POER_BASE + GPIO_REG_OFFSET * (x)))
#define PCR_REG(x, y)               (*(volatile uint16_t *)(GPIO_PCR_BASE +  (uint32_t)((x) * GPIO_PORT_OFFSET) + (y) * GPIO_PIN_OFFSET))
#define PFSR_REG(x, y)              (*(volatile uint16_t *)(GPIO_PFSR_BASE + (uint32_t)((x) * GPIO_PORT_OFFSET) + (y) * GPIO_PIN_OFFSET))

/**
 * @defgroup GPIO_Port_Source GPIO Port Source
 * @{
 */
#define GPIO_PORT_A                 (0x00U)     /*!< Port A selected  */
#define GPIO_PORT_B                 (0x01U)     /*!< Port B selected  */
#define GPIO_PORT_C                 (0x02U)     /*!< Port C selected  */
#define GPIO_PORT_D                 (0x03U)     /*!< Port D selected  */
#define GPIO_PORT_E                 (0x04U)     /*!< Port E selected  */
#define GPIO_PORT_H                 (0x05U)     /*!< Port H selected  */
/**
 * @defgroup GPIO_Pins_Define GPIO Pin Source
 * @{
 */
#define GPIO_PIN_00                 (0x0001U)  /*!< Pin 00 selected   */
#define GPIO_PIN_01                 (0x0002U)  /*!< Pin 01 selected   */
#define GPIO_PIN_02                 (0x0004U)  /*!< Pin 02 selected   */
#define GPIO_PIN_03                 (0x0008U)  /*!< Pin 03 selected   */
#define GPIO_PIN_04                 (0x0010U)  /*!< Pin 04 selected   */
#define GPIO_PIN_05                 (0x0020U)  /*!< Pin 05 selected   */
#define GPIO_PIN_06                 (0x0040U)  /*!< Pin 06 selected   */
#define GPIO_PIN_07                 (0x0080U)  /*!< Pin 07 selected   */
#define GPIO_PIN_08                 (0x0100U)  /*!< Pin 08 selected   */
#define GPIO_PIN_09                 (0x0200U)  /*!< Pin 09 selected   */
#define GPIO_PIN_10                 (0x0400U)  /*!< Pin 10 selected   */
#define GPIO_PIN_11                 (0x0800U)  /*!< Pin 11 selected   */
#define GPIO_PIN_12                 (0x1000U)  /*!< Pin 12 selected   */
#define GPIO_PIN_13                 (0x2000U)  /*!< Pin 13 selected   */
#define GPIO_PIN_14                 (0x4000U)  /*!< Pin 14 selected   */
#define GPIO_PIN_15                 (0x8000U)  /*!< Pin 15 selected   */
#define GPIO_PIN_ALL                (0xFFFFU)  /*!< All pins selected */

/**
 * @defgroup GPIO_Function_Sel GPIO Function Selection
 * @{
 */
#define GPIO_FUNC_0                 (0U)
#define GPIO_FUNC_1                 (1U)
#define GPIO_FUNC_2                 (2U)
#define GPIO_FUNC_3                 (3U)
#define GPIO_FUNC_4                 (4U)
#define GPIO_FUNC_5                 (5U)
#define GPIO_FUNC_6                 (6U)
#define GPIO_FUNC_7                 (7U)
#define GPIO_FUNC_8                 (8U)
#define GPIO_FUNC_9                 (9U)
#define GPIO_FUNC_10                (10U)
#define GPIO_FUNC_11                (11U)
#define GPIO_FUNC_12                (12U)
#define GPIO_FUNC_13                (13U)
#define GPIO_FUNC_14                (14U)
#define GPIO_FUNC_15                (15U)
#define GPIO_FUNC_32                (32U)
#define GPIO_FUNC_33                (33U)
#define GPIO_FUNC_34                (34U)
#define GPIO_FUNC_35                (35U)
#define GPIO_FUNC_36                (36U)
#define GPIO_FUNC_37                (37U)
#define GPIO_FUNC_38                (38U)
#define GPIO_FUNC_39                (39U)
#define GPIO_FUNC_40                (40U)
#define GPIO_FUNC_41                (41U)
#define GPIO_FUNC_42                (42U)
#define GPIO_FUNC_43                (43U)
#define GPIO_FUNC_44                (44U)
#define GPIO_FUNC_45                (45U)
#define GPIO_FUNC_46                (46U)
#define GPIO_FUNC_47                (47U)
#define GPIO_FUNC_48                (48U)
#define GPIO_FUNC_49                (49U)
#define GPIO_FUNC_50                (50U)
#define GPIO_FUNC_51                (51U)
#define GPIO_FUNC_52                (52U)
#define GPIO_FUNC_53                (53U)
#define GPIO_FUNC_54                (54U)
#define GPIO_FUNC_55                (55U)
#define GPIO_FUNC_56                (56U)
#define GPIO_FUNC_57                (57U)
#define GPIO_FUNC_58                (58U)
#define GPIO_FUNC_59                (59U)

/**
 * @defgroup GPIO_ReadCycle_Sel GPIO Pin Read Wait Cycle Selection
 * @{
 */
#define GPIO_RD_WAIT0               (0x00U << GPIO_PCCR_RDWT_POS)
#define GPIO_RD_WAIT1               (0x01U << GPIO_PCCR_RDWT_POS)
#define GPIO_RD_WAIT2               (0x02U << GPIO_PCCR_RDWT_POS)
#define GPIO_RD_WAIT3               (0x03U << GPIO_PCCR_RDWT_POS)
/**
 * @defgroup INTC_Local_Macros INTC Local Macros
 * @{
 */
/**
 * @brief   Maximum IRQ handler number
 */
#define IRQ_NUM_MAX                 (128U)
#define IRQn_MIN                    (INT000_IRQn)
#define IRQn_MAX                    (INT127_IRQn)
#define IRQn_OFFSET                 (0U)
#define EXTINT_CH_NUM_MAX           (16U)
#define EIRQCFR_REG                 (CM_INTC->EIFCR)
#define EIRQFR_REG                  (CM_INTC->EIFR)
#define NMIENR_REG                  (CM_INTC->NMIENR)
#define NMICFR_REG                  (CM_INTC->NMICFR)
#define INTSEL_REG                  (uint32_t)(&CM_INTC->SEL0)
#define INTWKEN_REG                 (CM_INTC->WUPEN)
#define INTSEL_RST_VALUE            (0x1FFUL)
#define IRQ_GRP_MOD                 (32UL)
#define IRQ_GRP_NUM                 (6UL)
#define IRQ_GRP_LOW                 (32UL)
#define IRQ_GRP_HIGH                (37UL)
#define IRQ_GRP_BASE                (32UL)
/**
 * @defgroup DMA_Local_Macros DMA Local Macros
 * @{
 */
#define DMA_CH_REG(reg_base, ch)    (*(__IO uint32_t *)((uint32_t)(&(reg_base)) + ((ch) * 0x40UL)))
/**
 * @defgroup DMA_Channel_selection DMA Channel Position selection
 * @{
 */
#define DMA_CH0                         (0x00U)        /*!< DMA Channel 0 */
#define DMA_CH1                         (0x01U)        /*!< DMA Channel 1 */
#define DMA_CH2                         (0x02U)        /*!< DMA Channel 2 */
#define DMA_CH3                         (0x03U)        /*!< DMA Channel 3 */

/**
 * @brief  Dma LLP(linked list pointer) descriptor structure definition
 */
typedef struct {
    uint32_t SARx;              /*!< LLP source address */
    uint32_t DARx;              /*!< LLP destination address */
    uint32_t DTCTLx;            /*!< LLP transfer count and block size */
    uint32_t RPTx;              /*!< LLP source & destination repeat size */
    uint32_t SNSEQCTLx;         /*!< LLP source non-seq count and offset */
    uint32_t DNSEQCTLx;         /*!< LLP destination non-seq count and offset */
    uint32_t LLPx;              /*!< LLP next list pointer */
    uint32_t CHCTLx;            /*!< LLP channel control */
} stc_dma_llp_descriptor_t;

#endif
/*******************************************************************************
 * Global type definitions ('typedef')
 ******************************************************************************/

/*******************************************************************************
 * Global pre-processor symbols/macros ('#define')
 ******************************************************************************/
#define MSTR_CAT2_(a, b)                a##b
#define MSTR_CAT2(a, b)                 MSTR_CAT2_(a, b)

#define MSTR_CAT3_(a, b, c)             a##b##c
#define MSTR_CAT3(a, b, c)              MSTR_CAT3_(a, b, c)

#define MSTR_CAT4_(a, b, c, d)          a##b##c##d
#define MSTR_CAT4(a, b, c, d)           MSTR_CAT4_(a, b, c, d)
/*******************************************************************************
 * Global variable definitions ('extern')
 ******************************************************************************/

/*******************************************************************************
 * Global function prototypes (definition in C source)
 ******************************************************************************/

#ifdef __cplusplus
}
#endif

#endif /* __HC32F4XX_H__ */

/*******************************************************************************
 * EOF (not truncated)
 ******************************************************************************/
