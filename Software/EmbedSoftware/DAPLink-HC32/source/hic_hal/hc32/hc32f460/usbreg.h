/*
 * Copyright (c) 2004-2016 ARM Limited. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*----------------------------------------------------------------------------
 *      RL-ARM - USB
 *----------------------------------------------------------------------------
 *      Name:    usbreg.h
 *      Purpose: Hardware Layer Definitions for ST STM32F10x
 *---------------------------------------------------------------------------*/

#ifndef __USBREG_H
#define __USBREG_H


/*******************************************************************************
 * Global pre-processor symbols/macros ('#define')
 ******************************************************************************/
// clang-format off
#if   defined ( __CC_ARM )
#ifndef   __UNALIGNED_UINT32_WRITE
  #define __UNALIGNED_UINT32_WRITE(addr, val)    ((*((__packed uint32_t *)(addr))) = (val))
#endif
#ifndef   __UNALIGNED_UINT32_READ
  #define __UNALIGNED_UINT32_READ(addr)          (*((const __packed uint32_t *)(addr)))
#endif
#elif defined (__ARMCC_VERSION) && (__ARMCC_VERSION >= 6010050)
#ifndef   __UNALIGNED_UINT32_WRITE
  #pragma clang diagnostic push
  #pragma clang diagnostic ignored "-Wpacked"
/*lint -esym(9058, T_UINT32_WRITE)*/ /* disable MISRA 2012 Rule 2.4 for T_UINT32_WRITE */
  __PACKED_STRUCT T_UINT32_WRITE { uint32_t v; };
  #pragma clang diagnostic pop
  #define __UNALIGNED_UINT32_WRITE(addr, val)    (void)((((struct T_UINT32_WRITE *)(void *)(addr))->v) = (val))
#endif
#ifndef   __UNALIGNED_UINT32_READ
  #pragma clang diagnostic push
  #pragma clang diagnostic ignored "-Wpacked"
/*lint -esym(9058, T_UINT32_READ)*/ /* disable MISRA 2012 Rule 2.4 for T_UINT32_READ */
  __PACKED_STRUCT T_UINT32_READ { uint32_t v; };
  #pragma clang diagnostic pop
  #define __UNALIGNED_UINT32_READ(addr)          (((const struct T_UINT32_READ *)(const void *)(addr))->v)
#endif
#elif defined ( __GNUC__ )
#ifndef   __UNALIGNED_UINT32_WRITE
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wpacked"
  #pragma GCC diagnostic ignored "-Wattributes"
  __PACKED_STRUCT T_UINT32_WRITE { uint32_t v; };
  #pragma GCC diagnostic pop
  #define __UNALIGNED_UINT32_WRITE(addr, val)    (void)((((struct T_UINT32_WRITE *)(void *)(addr))->v) = (val))
#endif
#ifndef   __UNALIGNED_UINT32_READ
  #pragma GCC diagnostic push
  #pragma GCC diagnostic ignored "-Wpacked"
  #pragma GCC diagnostic ignored "-Wattributes"
  __PACKED_STRUCT T_UINT32_READ { uint32_t v; };
  #pragma GCC diagnostic pop
  #define __UNALIGNED_UINT32_READ(addr)          (((const struct T_UINT32_READ *)(const void *)(addr))->v)
#endif
#endif
// clang-format on
/**
 * @defgroup USB_Global_Macros USB Global Macros
 * @{
 */
#define USB_MAX_TX_FIFOS                    (6U)
#define USB_MAX_CH_NUM                      (12U)
#define USB_MAX_EP_NUM                      (USB_MAX_TX_FIFOS)

/* USB Core ID define */
#define USBFS_CORE_ID                       (0U)
#define USBHS_CORE_ID                       (1U)

/* USB PHY type define for USBHS core */
#define USBHS_PHY_EMBED                     (0U)
#define USBHS_PHY_EXT                       (1U)

#define USB_MAX_EP0_SIZE                    (64U)
/* working mode of the USB core */
#define DEVICE_MODE                         (0U)
#define HOST_MODE                           (1U)

/* Macro definitions for device mode*/
#define DSTS_ENUMSPD_HS_PHY_30MHZ_OR_60MHZ  (0U << USBFS_DSTS_ENUMSPD_POS)
#define DSTS_ENUMSPD_FS_PHY_30MHZ_OR_60MHZ  (1U << USBFS_DSTS_ENUMSPD_POS)
#define DSTS_ENUMSPD_LS_PHY_6MHZ            (2U << USBFS_DSTS_ENUMSPD_POS)
#define DSTS_ENUMSPD_FS_PHY_48MHZ           (3U << USBFS_DSTS_ENUMSPD_POS)

/* EP type */
#define EP_TYPE_CTRL                        (0U)
#define EP_TYPE_ISOC                        (1U)
#define EP_TYPE_BULK                        (2U)
#define EP_TYPE_INTR                        (3U)
#define EP_TYPE_MSK                         (3U)

/* USB port speed */
#define PRTSPD_FULL_SPEED                   (1U)
#define PRTSPD_LOW_SPEED                    (2U)

/* PHY clock */
#define HCFG_30_60_MHZ                      (0U)
#define HCFG_48_MHZ                         (1U)
#define HCFG_6_MHZ                          (2U)

#define USB_EP_TX_DIS                       (0x0000U)
#define USB_EP_TX_STALL                     (0x0010U)
#define USB_EP_TX_NAK                       (0x0020U)
#define USB_EP_TX_VALID                     (0x0030U)

#define USB_EP_RX_DIS                       (0x0000U)
#define USB_EP_RX_STALL                     (0x1000U)
#define USB_EP_RX_NAK                       (0x2000U)
#define USB_EP_RX_VALID                     (0x3000U)

#define USB_OK                              (0U)
#define USB_ERROR                           (1U)

#define USB_FRAME_INTERVAL_80               (0UL << USBFS_DCFG_PFIVL_POS)
#define USB_FRAME_INTERVAL_85               (1UL << USBFS_DCFG_PFIVL_POS)
#define USB_FRAME_INTERVAL_90               (2UL << USBFS_DCFG_PFIVL_POS)
#define USB_FRAME_INTERVAL_95               (3UL << USBFS_DCFG_PFIVL_POS)

#define SWAPBYTE(addr)                      (((uint16_t)(*((uint8_t *)(addr)))) + \
                                            (uint16_t)(((uint16_t)(*(((uint8_t *)(addr)) + 1U))) << 8U))
#define LOBYTE(x)                           ((uint8_t)((uint16_t)(x) & 0x00FFU))
#define HIBYTE(x)                           ((uint8_t)(((uint16_t)(x) & 0xFF00U) >>8U))

#ifdef USB_INTERNAL_DMA_ENABLED
#define __USB_ALIGN_END
#if defined   (__GNUC__)      /* GNU Compiler */
#define __USB_ALIGN_BEGIN       __attribute__ ((aligned (4)))
#elif defined   (__CC_ARM)    /* ARM Compiler */
#define __USB_ALIGN_BEGIN       __align(4)
#elif defined (__ICCARM__)    /* IAR Compiler */
#define __USB_ALIGN_BEGIN
#elif defined  (__TASKING__)  /* TASKING Compiler */
#define __USB_ALIGN_BEGIN       __align(4)
#endif
#else
#define __USB_ALIGN_BEGIN
#define __USB_ALIGN_END
#endif

/**
 * @}
 */
/*******************************************************************************
 * Global type definitions ('typedef')
 ******************************************************************************/
/**
 * @defgroup USB_Global_Types USB Global Types
 * @{
 */
/* USB System Control Register */
#define USB_SYCTLREG                        (*(volatile uint32_t *)(0x40055400)) /* USBFS System Control Register */
/* USB Golobal Registers */
#define USBFS_GVBUSCFG                      (*(volatile uint32_t *)(CM_USBFS_BASE + 0x000)) /* VBUS Configuration Register */
#define USBFS_GAHBCFG                       (*(volatile uint32_t *)(CM_USBFS_BASE + 0x008)) /* AHB Configuration Register */
#define USBFS_GUSBCFG                       (*(volatile uint32_t *)(CM_USBFS_BASE + 0x00C)) /* USBFS USB configuration register */
#define USBFS_GRSTCTL                       (*(volatile uint32_t *)(CM_USBFS_BASE + 0x010)) /* USBFS reset register */
#define USBFS_GINTSTS                       (*(volatile uint32_t *)(CM_USBFS_BASE + 0x014)) /* USBFS interrupt status register */
#define USBFS_GINTMSK                       (*(volatile uint32_t *)(CM_USBFS_BASE + 0x018)) /* USBFS interrupt mask register */
#define USBFS_GRXSTSR                       (*(volatile uint32_t *)(CM_USBFS_BASE + 0x01C)) /* USBFS Receive status debug read */
#define USBFS_GRXSTSP                       (*(volatile uint32_t *)(CM_USBFS_BASE + 0x020)) /* USBFS status read and pop registers */
#define USBFS_GRXFSIZ                       (*(volatile uint32_t *)(CM_USBFS_BASE + 0x024)) /* USBFS Receive FIFO size register */
#define USBFS_DIEPTXF0                      (*(volatile uint32_t *)(CM_USBFS_BASE + 0x028)) /* Device endpoint0 transmit FIFO size register */
#define USBFS_HNPTXSTS                      (*(volatile uint32_t *)(CM_USBFS_BASE + 0x02C)) /* Non-periodic transmit FIFO status register */
#define USBFS_GCID                          (*(volatile uint32_t *)(CM_USBFS_BASE + 0x03C)) /* USBFS core ID register */
/* USBFS device IN endpoint transmit FIFO size register，n=1~5 */
#define USBFS_DIEPTXFx(n)                   (*(volatile uint32_t *)(CM_USBFS_BASE + 0x104 + 0x04*(n-1))) 

/* USB Device Registers */
#define USBFS_DCFG                          (*(volatile uint32_t *)(CM_USBFS_BASE + 0x800)) /* USBFS Device configuration register */
#define USBFS_DCTL                          (*(volatile uint32_t *)(CM_USBFS_BASE + 0x804)) /* USBFS Device control register */
#define USBFS_DSTS                          (*(volatile uint32_t *)(CM_USBFS_BASE + 0x808)) /* USBFS Device status register */
#define USBFS_DIEPMSK                       (*(volatile uint32_t *)(CM_USBFS_BASE + 0x810)) /* USBFS Device IN endpoint common interrupt mask register */
#define USBFS_DOEPMSK                       (*(volatile uint32_t *)(CM_USBFS_BASE + 0x814)) /* USBFS Device OUT endpoint common interrupt mask register */
#define USBFS_DAINT                         (*(volatile uint32_t *)(CM_USBFS_BASE + 0x818)) /* USBFS Device all endpoints interrupt register */
#define USBFS_DAINTMSK                      (*(volatile uint32_t *)(CM_USBFS_BASE + 0x81C)) /* USBFS Device all endpoints interrupt mask register */
#define USBFS_DIEPEMPMSK                    (*(volatile uint32_t *)(CM_USBFS_BASE + 0x834)) /* USBFS Device IN endpoint FIFO empty interrupt mask register */
/* EndPoint Control Registers */
/* USBFS Device IN endpoint x control register, x=0~5 */
#define USBFS_DIEPCTLx(n)                   (*(volatile uint32_t *)(CM_USBFS_BASE + 0x900 + 0x20*(n)))
/* USBFS Device IN endpoint x interrupt register, x=0~5 */
#define USBFS_DIEPINTx(n)                   (*(volatile uint32_t *)(CM_USBFS_BASE + 0x908 + 0x20*(n)))
/* USBFS Device IN endpoint x transfer size register, x=0~5 */
#define USBFS_DIEPTSIZx(n)                  (*(volatile uint32_t *)(CM_USBFS_BASE + 0x910 + 0x20*(n)))
/* USBFS Device IN endpoint x DMA address register, x=0~5 */
#define USBFS_DIEPDMAx(n)                   (*(volatile uint32_t *)(CM_USBFS_BASE + 0x914 + 0x20*(n)))
/* USBFS Device IN endpoint transmit FIFO status register, x=0~5 */
#define USBFS_DTXFSTSx(n)                   (*(volatile uint32_t *)(CM_USBFS_BASE + 0x918 + 0x20*(n)))
/* USBFS Device OUT endpoint x control register, x=0~5 */
#define USBFS_DOEPCTLx(n)                   (*(volatile uint32_t *)(CM_USBFS_BASE + 0xB00 + 0x20*(n)))
/* USBFS Device OUT endpoint x interrupt register, x=0~5  */
#define USBFS_DOEPINTx(n)                   (*(volatile uint32_t *)(CM_USBFS_BASE + 0xB08 + 0x20*(n)))
/* USBFS Device OUT endpoint x transfer size register, x=0~5 */
#define USBFS_DOEPTSIZx(n)                  (*(volatile uint32_t *)(CM_USBFS_BASE + 0xB10 + 0x20*(n)))
/* USBFS Device OUT endpoint x DMA address register, x=0~5 */
#define USBFS_DOEPDMAx(n)                   (*(volatile uint32_t *)(CM_USBFS_BASE + 0xB14 + 0x20*(n)))

#define USBFS_PCGCCTL                       (*(volatile uint32_t *)(CM_USBFS_BASE + 0xE00))

/* USBFS FIFO Memory register */
#define USBFS_FIFO_OFFSET_BASE              0x1000UL
#define USBFS_FIFO_SIZE                     0x1000UL
#define USBFS_DFIFOx(n)                     (*(volatile uint32_t *)(CM_USBFS_BASE + USBFS_FIFO_OFFSET_BASE + (n * USBFS_FIFO_SIZE)))

/* The bit of the USBFS interrupt status register(GINTSTS) */
#define MODEMIS_INT                         (1UL<<1 )   /* Current mode of operation, 0-Device, 1-Host */
#define SOF_INT                             (1UL<<3 )   /* Start of frame interrupt */
#define RXFLVL_INT                          (1UL<<4 )   /* RxFIFO non-empty interrupt */
#define USBSUSP_INT                         (1UL<<11)   /* USB suspend interrupt */
#define USBRST_INT                          (1UL<<12)   /* USB reset interrupt */
#define ENUMDONE_INT                        (1UL<<13)   /* Enumeration done interrupt */
#define INEP_INT                            (1UL<<18)   /* IN endpoint interrupt */
#define OUTEP_INT                           (1UL<<19)   /* OUT endpoint interrupt */
#define INCOMPLSOIN                         (1UL<<20)   /* Incomplete isochronous IN transfer */
#define INCOMPLSOOUT                        (1UL<<21)   /* Incomplete periodic transfer */
#define HPRT_INT                            (1UL<<24)   /* Host port interrupt */
#define HC_INT                              (1UL<<25)   /* Host channels interrupt */
#define PTXFE_INT                           (1UL<<26)   /* Periodic TxFIFO empty interrupt */
#define DISC_INT                            (1UL<<29)   /* Disconnect detected interrupt */
#define VBUSV_INT                           (1UL<<30)   /* VBUS valid interrupt */
#define WAKEUP_INT                          (1UL<<31)   /* Resume/remote wakeup detected interrupt */
/* The bit of the USBFS Device all endpoint common interrupt mask register(USBFS_DAINT) */
#define OEPIN_INT_MASK                      (0x003F0000) /* OUT endpoint interrupt mask bits */
#define OEP0IN_INT                          (1UL<<16)   /* OUT endpoint 0 interrupt bits */
#define OEP1IN_INT                          (1UL<<17)   /* OUT endpoint 0 interrupt bits */
#define OEP2IN_INT                          (1UL<<18)   /* OUT endpoint 0 interrupt bits */
#define OEP3IN_INT                          (1UL<<19)   /* OUT endpoint 0 interrupt bits */
#define OEP4IN_INT                          (1UL<<20)   /* OUT endpoint 0 interrupt bits */
#define OEP5IN_INT                          (1UL<<21)   /* OUT endpoint 0 interrupt bits */
#define IEPIN_INT_MASK                      (0x0000003F) /* IN endpoint interrupt mask bits */
#define IEP0IN_INT                          (1UL<<0 )   /* OUT endpoint 0 interrupt bits */
#define IEP1IN_INT                          (1UL<<1 )   /* OUT endpoint 0 interrupt bits */
#define IEP2IN_INT                          (1UL<<2 )   /* OUT endpoint 0 interrupt bits */
#define IEP3IN_INT                          (1UL<<3 )   /* OUT endpoint 0 interrupt bits */
#define IEP4IN_INT                          (1UL<<4 )   /* OUT endpoint 0 interrupt bits */
#define IEP5IN_INT                          (1UL<<5 )   /* OUT endpoint 0 interrupt bits */
/* The bit of the USBFS Device INT endpoint x interrupt register(USBFS_DIEPINTx) */
#define IEPx_XFRC_INT                       (1UL<<0 )   /* Transfer completed interrupt */
#define IEPx_EPDISD_INT                     (1UL<<1 )   /* Endpoint disabled interrupt */
#define IEPx_TOC_INT                        (1UL<<3 )   /* Timeout condition */
#define IEPx_TTXFE_INT                      (1UL<<4 )   /* IN token received when TxFIFO is empty */
#define IEPx_INEPNE_INT                     (1UL<<6 )   /* IN endpoint NAK effective */
#define IEPx_TXFE_INT                       (1UL<<7 )   /* Transmit FIFO empty */
/* The bit of the USBFS Device OUT endpoint x interrupt register(USBFS_DOEPINTx) */
#define OEPx_XFRC_INT                       (1UL<<0 )   /* Transfer completed interrupt */
#define OEPx_EPDISD_INT                     (1UL<<1 )   /* Endpoint disabled interrupt */
#define OEPx_STUP_INT                       (1UL<<3 )   /* SETUP phase done */
#define OEPx_OTEPDIS_INT                    (1UL<<4 )   /* OUT token received when endpoint disabled */
#define OEPx_STSPHSERCVD_INT                (1UL<<5 )   
#define OEPx_B2BSTUP_INT                    (1UL<<6 )   /* Back-to-back SETUP packets received */
#define OEPx_NAKINTRPT_INT                  (1UL<<13)
#define OEPx_STUPPKTRCVD_INT                (1UL<<15)
/* Data packet status for device mode */
#define STS_GOUT_NAK      (1U)
#define STS_DATA_UPDT     (2U)
#define STS_XFER_COMP     (3U)
#define STS_SETUP_COMP    (4U)
#define STS_SETUP_UPDT    (6U)


/* Endpoint state */
typedef struct ep_state {
  U16 ep_mps;    /* Endpoint max packet size */
  //U8 ep_type;    /* Endpoint type */
  //U8 ep_stalled; /* Endpoint stall flag */
  U16 xfer_count;
  U8 *xfer_buf;
  U16 xfer_len;
}ep_state_t;


#endif  /* __USBREG_H */
