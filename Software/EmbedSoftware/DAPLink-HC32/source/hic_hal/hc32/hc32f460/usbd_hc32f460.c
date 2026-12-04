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
*      Name:    usbd_STM32F103.c
*      Purpose: Hardware Layer module for ST STM32F103
*      Rev.:    V4.70
*---------------------------------------------------------------------------*/

/* Double Buffering is not supported                                         */

#include <rl_usb.h>
#include "hc32f4xx.h"
#include "usbreg.h"
#include "IO_Config.h"
#include "cortex_m.h"
#include "string.h"

#include "usb_lib.h"

#define __NO_USB_LIB_C
#include "usb_config.c"

/* Device Data FIFO scheme
  The controller has a single SPRAM of otg_dfifo_depth 32-bit words shared between all FIFOs and optional DMA metadata.
  otg_dfifo_depth = ghwcfg3.dfifo_depth + EP_LOC_CNT. It is split up into:

  - EPInfo: for storing DMA address registers (DxEPDMAn), only required when DMA is used.
    gdfifocfg.EPINFOBASE and gdfifocfg.GDFIFOCfg must be configured before gahbcfg.dmaen is set.
    The number of words needed per endpoint direction depends on the DMA mode used at runtime:
      - Buffer DMA mode: 1 word per endpoint direction
      - Scatter/Gather DMA mode: 4 words per endpoint direction
  - TX FIFO: one fifo for each IN endpoint. Size is dynamic depending on packet size, starting from top with EP0 IN.
  - Shared RX FIFO: a shared fifo for all OUT endpoints. Typically, can hold up to 2 packets of the largest EP size.

  We allocate TX FIFOs from top to bottom (using a top pointer), this to allow the RX FIFO to grow dynamically, which is
  possible since the free space is located between the RX and TX FIFOs.

   --------------- otg_dfifo_depth
  |  EPInfo      |   DxEPDMAn (DMA only, sized per runtime DMA mode)
  |-------------|-- gdfifocfg.EPINFOBASE (start of EPInfo; FIFO space sized by GDFIFOCFG)
  | IN FIFO 0   |       control EP
  |-------------|
  | IN FIFO 1   |
  |-------------|
  |   . . . .   |
  |-------------|
  | IN FIFO n   |
  |-------------|
  |    FREE     |
  |-------------|-- GRXFSIZ (expandable)
  |  OUT FIFO   |
  | ( Shared )  |
  --------------- 0

  According to "FIFO RAM allocation" section in RM, FIFO RAM are allocated as follows (each word 32-bits):
  - Each EP IN needs at least max packet size
  - All EP OUT shared a unique OUT FIFO which uses (for Slave or Buffer DMA, Scatt/Gather DMA use different formula):
    - 13 for setup packets + control words (up to 3 setup packets).
    - 1 for global NAK (not required/used here).
    - Largest_EPsize/4 + 1. (FS: 64 bytes, HS: 512 bytes). Recommended is  "2 x (Largest_EPsize/4 + 1)"
    - 2 for each used OUT endpoint.

    Therefore, GRXFSIZ = 13 + 1 + 2 x (Largest_EPsize/4 + 1) + 2 x EPOUTnum
*/
#define FIFO_TOTAL_SIZE             1280
/* USB FIFO CONFIGURATION, FIFO Total Size=1.25KB=1280Byte */
#define RX_FIFO_FS_SIZE             (13 + 1 + 2*(USBD_MAX_PACKET/4 + 1) + 2*(USBD_EP_OUT_NUM+1))

#define TX0_FIFO_FS_SIZE            (USBD_MAX_PACKET0/4)

//EP1 TXFIFO Size
#if (USBD_HID_EP_INTIN==1)
#define TX1_FIFO_FS_SIZE            (USBD_HID_MAX_PACKET/4)
#elif (USBD_MSC_EP_BULKIN==1)
#define TX1_FIFO_FS_SIZE            (USBD_MSC_MAX_PACKET/4)
#elif (USBD_CDC_ACM_EP_INTIN==1)
#define TX1_FIFO_FS_SIZE            (USBD_CDC_ACM_MAX_PACKET/4)
#elif (USBD_CDC_ACM_EP_BULKIN==1)
#define TX1_FIFO_FS_SIZE            (USBD_CDC_ACM_MAX_PACKET1/4)
#elif (USBD_BULK_EP_BULKIN==1)
#define TX1_FIFO_FS_SIZE            (USBD_BULK_MAX_PACKET/4)
#else
#define TX1_FIFO_FS_SIZE            (0U)
#endif

//EP2 TXFIFO Size
#if (USBD_HID_EP_INTIN==2)
#define TX2_FIFO_FS_SIZE            (USBD_HID_MAX_PACKET/4)
#elif (USBD_MSC_EP_BULKIN==2)
#define TX2_FIFO_FS_SIZE            (USBD_MSC_MAX_PACKET/4)
#elif (USBD_CDC_ACM_EP_INTIN==2)
#define TX2_FIFO_FS_SIZE            (USBD_CDC_ACM_MAX_PACKET/4)
#elif (USBD_CDC_ACM_EP_BULKIN==2)
#define TX2_FIFO_FS_SIZE            (USBD_CDC_ACM_MAX_PACKET1/4)
#elif (USBD_BULK_EP_BULKIN==2)
#define TX2_FIFO_FS_SIZE            (USBD_BULK_MAX_PACKET/4)
#else
#define TX2_FIFO_FS_SIZE            (0U)
#endif

//EP3 TXFIFO Size
#if (USBD_HID_EP_INTIN==3)
#define TX3_FIFO_FS_SIZE            (USBD_HID_MAX_PACKET/4)
#elif (USBD_MSC_EP_BULKIN==3)
#define TX3_FIFO_FS_SIZE            (USBD_MSC_MAX_PACKET/4)
#elif (USBD_CDC_ACM_EP_INTIN==3)
#define TX3_FIFO_FS_SIZE            (USBD_CDC_ACM_MAX_PACKET/4)
#elif (USBD_CDC_ACM_EP_BULKIN==3)
#define TX3_FIFO_FS_SIZE            (USBD_CDC_ACM_MAX_PACKET1/4)
#elif (USBD_BULK_EP_BULKIN==3)
#define TX3_FIFO_FS_SIZE            (USBD_BULK_MAX_PACKET/4)
#else
#define TX3_FIFO_FS_SIZE            (0U)
#endif

//EP4 TXFIFO Size
#if (USBD_HID_EP_INTIN==4)
#define TX4_FIFO_FS_SIZE            (USBD_HID_MAX_PACKET/4)
#elif (USBD_MSC_EP_BULKIN==4)
#define TX4_FIFO_FS_SIZE            (USBD_MSC_MAX_PACKET/4)
#elif (USBD_CDC_ACM_EP_INTIN==4)
#define TX4_FIFO_FS_SIZE            (USBD_CDC_ACM_MAX_PACKET/4)
#elif (USBD_CDC_ACM_EP_BULKIN==4)
#define TX4_FIFO_FS_SIZE            (USBD_CDC_ACM_MAX_PACKET1/4)
#elif (USBD_BULK_EP_BULKIN==4)
#define TX4_FIFO_FS_SIZE            (USBD_BULK_MAX_PACKET/4)
#else
#define TX4_FIFO_FS_SIZE            (0U)
#endif

//EP5 TXFIFO Size
#if (USBD_HID_EP_INTIN==5)
#define TX5_FIFO_FS_SIZE            (USBD_HID_MAX_PACKET/4)
#elif (USBD_MSC_EP_BULKIN==5)
#define TX5_FIFO_FS_SIZE            (USBD_MSC_MAX_PACKET/4)
#elif (USBD_CDC_ACM_EP_INTIN==5)
#define TX5_FIFO_FS_SIZE            (USBD_CDC_ACM_MAX_PACKET/4)
#elif (USBD_CDC_ACM_EP_BULKIN==5)
#define TX5_FIFO_FS_SIZE            (USBD_CDC_ACM_MAX_PACKET1/4)
#elif (USBD_BULK_EP_BULKIN==5)
#define TX5_FIFO_FS_SIZE            (USBD_BULK_MAX_PACKET/4)
#else
#define TX5_FIFO_FS_SIZE            (0U)
#endif

#if ((RX_FIFO_FS_SIZE + TX0_FIFO_FS_SIZE + TX1_FIFO_FS_SIZE + TX2_FIFO_FS_SIZE + TX3_FIFO_FS_SIZE + TX4_FIFO_FS_SIZE + \
      TX5_FIFO_FS_SIZE) > (FIFO_TOTAL_SIZE/4))
#error  "The USB max FIFO size is 320 x 4 Bytes!"
#endif


U32 usb_ep_out_buffer[USBD_EP_OUT_NUM+1][RX_FIFO_FS_SIZE];
ep_state_t usb_ep_out[USBD_EP_OUT_NUM+1];
//ep_state_t usb_ep_in[USBD_EP_IN_NUM+1];

#define USBFS_IRQn                  INT007_IRQn
#define USBFS_IRQn_Handler          IRQ007_Handler
#define USBFS_DMAEN                 0

extern void DelayUS(U32 u32Count);
extern void DelayMS(U32 u32Count);


//#define VBUS_SENSING_ENABLED

void usb_enumfinish_isr(void);
void usb_rxstsqlvl_isr(void);
void usb_inep_isr(void);
void usb_outep_isr(void);
#ifdef VBUS_SENSING_ENABLED
void usb_sessionrequest_isr(void);
#endif



/**
 * @brief  core software reset
 * @param  None
 * @retval None
 */
void usb_coresoftrst(void)
{
    volatile U8 u8Status = USB_OK;;
    volatile U32 u32Count = 0UL;

    /* Wait for AHB master to be idle. */
    do {
        DelayUS(1UL);
        if (++u32Count > 100000UL) {
            u8Status = USB_ERROR;
        }
    } while (0UL == (USBFS_GRSTCTL & USBFS_GRSTCTL_AHBIDL));

    if (USB_OK == u8Status) {
        /* Write the Core Soft Reset bit to reset the USB core */
        u32Count = 0UL;
        USBFS_GRSTCTL |= USBFS_GRSTCTL_CSRST;

        /* Wait for the reset finishing */
        do {
            if (u32Count > 100000UL) {
                break;
            }
            u32Count++;
            DelayUS(1UL);
        } while (0UL != (USBFS_GRSTCTL & USBFS_GRSTCTL_CSRST));
        /* Wait for at least 3 PHY clocks after the core resets */
        DelayUS(3UL);
    }
}

void usb_DevFSFifoConfig(void)
{
    U8 epnum;
    U32 u32StardAddr;

    for( epnum=0; epnum <= USBD_EP_OUT_NUM; epnum++ ) {
        usb_ep_out[epnum].xfer_count=0;
        usb_ep_out[epnum].xfer_len=RX_FIFO_FS_SIZE;
        usb_ep_out[epnum].xfer_buf=(U8 *)usb_ep_out_buffer[epnum];
    }

    /* Set RXFIFO all endpoint, Unit is word */
    USBFS_GRXFSIZ = RX_FIFO_FS_SIZE;

    /* Set TXFIFO of EP0, Unit is word */
    u32StardAddr = RX_FIFO_FS_SIZE;
    USBFS_DIEPTXF0 = (u32StardAddr << USBFS_HNPTXFSIZ_NPTXFSA_POS)| 
                     (TX0_FIFO_FS_SIZE << USBFS_HNPTXFSIZ_NPTXFD_POS);
    
#if TX1_FIFO_FS_SIZE
    /* set txFIFO size of EP1, Unit is word */
    u32StardAddr += TX0_FIFO_FS_SIZE;
    USBFS_DIEPTXFx(1) = (u32StardAddr << USBFS_DIEPTXF_INEPTXSA_POS) | 
                        (TX1_FIFO_FS_SIZE << USBFS_DIEPTXF_INEPTXFD_POS);
#endif

#if TX2_FIFO_FS_SIZE
    /* set txFIFO size of EP2, Unit is word */
    u32StardAddr += TX1_FIFO_FS_SIZE;
    USBFS_DIEPTXFx(2) = (u32StardAddr << USBFS_DIEPTXF_INEPTXSA_POS) | 
                        (TX2_FIFO_FS_SIZE << USBFS_DIEPTXF_INEPTXFD_POS);
#endif

#if TX3_FIFO_FS_SIZE
    /* set txFIFO size of EP3, Unit is word */
    u32StardAddr += TX2_FIFO_FS_SIZE;
    USBFS_DIEPTXFx(3) = (u32StardAddr << USBFS_DIEPTXF_INEPTXSA_POS) | 
                        (TX3_FIFO_FS_SIZE << USBFS_DIEPTXF_INEPTXFD_POS); 
#endif

#if TX4_FIFO_FS_SIZE
    /* set txFIFO size of EP4, Unit is word */
    u32StardAddr += TX3_FIFO_FS_SIZE;
    USBFS_DIEPTXFx(4) = (u32StardAddr << USBFS_DIEPTXF_INEPTXSA_POS) | 
                        (TX4_FIFO_FS_SIZE << USBFS_DIEPTXF_INEPTXFD_POS); 
#endif

#if TX5_FIFO_FS_SIZE
    /* set txFIFO size of EP5, Unit is word */
    u32StardAddr += TX4_FIFO_FS_SIZE;
    USBFS_DIEPTXFx(5) = (u32StardAddr << USBFS_DIEPTXF_INEPTXSA_POS) | 
                        (TX5_FIFO_FS_SIZE << USBFS_DIEPTXF_INEPTXFD_POS); 
#endif

    // flush TX fifo and wait for it cleared，all tx fifo
    USBFS_GRSTCTL = USBFS_GRSTCTL_TXFFLSH | (0x10 << USBFS_GRSTCTL_TXFNUM_POS);
    while (0 != (USBFS_GRSTCTL & USBFS_GRSTCTL_TXFFLSH)) {
    }
    // flush RX fifo and wait for it cleared
    USBFS_GRSTCTL = USBFS_GRSTCTL_RXFFLSH;
    while (0 != (USBFS_GRSTCTL & USBFS_GRSTCTL_RXFFLSH)) {
    }    
}

/**
 * @brief  initializes the initial status of all endpoints of the device to be
 *         disable.
 * @param  None
 * @retval None
 */
void usb_devepdis(void)
{
    /* IN Endpoint */
    U8 epidx = 0U;
    while (epidx <= USBD_EP_IN_NUM) {
        if (0UL != ( USBFS_DIEPCTLx(epidx) &USBFS_DIEPCTL_EPENA )) {
            USBFS_DIEPCTLx(epidx) = USBFS_DIEPCTL_EPDIS | USBFS_DIEPCTL_SNAK;
        } else {
            USBFS_DIEPCTLx(epidx) = 0UL;
        }
        USBFS_DIEPTSIZx(epidx) = 0UL;
        USBFS_DIEPINTx(epidx) = 0xFFUL;
        epidx++;
    }

    /* OUT Endpoint */
    epidx = 0U;
    while (epidx <= USBD_EP_OUT_NUM) {
        if (0UL != ( USBFS_DOEPCTLx(epidx) & USBFS_DOEPCTL_EPENA)) {
            USBFS_DOEPCTLx(epidx) = USBFS_DOEPCTL_EPDIS | USBFS_DOEPCTL_SNAK;
        } else {
            USBFS_DOEPCTLx(epidx) = 0UL;
        }
        USBFS_DOEPTSIZx(epidx) = 0UL;
        USBFS_DOEPINTx(epidx) = 0xFFUL;
        epidx++;
    }
}

/**
 * @brief  Enable the interrupt setting when in device mode.
 * @param  [in] u8DmaEn     USB DMA status
 * @retval None
 */
void usb_devinten(void)
{
    U32 u32gintmsk = 0UL;

    //clear all the pending device interrupt bits and mask the IN and OUT endpoint interrupts.
    USBFS_DIEPMSK = 0UL;
    USBFS_DOEPMSK = 0UL;
    USBFS_DAINT = 0xFFFFFFFFUL;
    USBFS_DAINTMSK = 0UL;
    /* Disable all interrupts. */
    USBFS_GINTMSK = 0UL;
    /* Clear any pending interrupts */
    USBFS_GINTSTS = 0xBFFFFFFFUL;

    /* Enable interrupts matching to the Device mode ONLY */
    u32gintmsk = USBFS_GINTMSK_WKUIM | USBFS_GINTMSK_USBSUSPM | USBFS_GINTMSK_USBRSTM | \
                    USBFS_GINTMSK_ENUMDNEM | USBFS_GINTMSK_IEPIM | USBFS_GINTMSK_OEPIM;

#if USBFS_DMAEN
    /* Burst length/type, Signal */
    USBFS_GAHBCFG &= ~USBFS_GAHBCFG_HBSTLEN;
    USBFS_GAHBCFG |= USBFS_GAHBCFG_DMAEN | ( 0x7U << USBFS_GAHBCFG_HBSTLEN_POS);
#else
    u32gintmsk |= USBFS_GINTMSK_RXFNEM;
#endif

#ifdef __RTX
    u32gintmsk |= ((USBD_RTX_DevTask   != 0) ? USBFS_GINTMSK_SOFM : 0);
#else
    u32gintmsk |= ((USBD_P_SOF_Event   != 0) ? USBFS_GINTMSK_SOFM : 0);
#endif

#ifdef VBUS_SENSING_ENABLED
    u32gintmsk |= USBFS_GINTMSK_VBUSVIM;
#endif

    USBFS_GINTMSK = u32gintmsk;
}

/**
 * @brief  Writes a packet whose byte number is len into the Tx FIFO associated
 *         with the EP
 * @param  [in] ep_idx      endpoint index
 * @param  [in] src         source pointer used to hold the transmitted data
 * @param  [in] len         length in bytes
 * @retval None
 */
void usb_write_fifox(U8 ep_idx, U8 *src, U16 len)
{
    //U32 *pSrc = (U32 *)src;
    U32 DataSrc;
    U32 count32b, i;

    count32b = ((U32)len + 3U) / 4U;
    for (i = 0U; i < count32b; i++) {
        memcpy(&DataSrc, src+4*i, 4);
        USBFS_DFIFOx(ep_idx) = DataSrc;
        //USBFS_DFIFOx(ep_idx) = __UNALIGNED_UINT32_READ(pSrc);
        //pSrc++;
    }
}

/**
 * @brief  Reads a packet whose byte number is len from the Rx FIFO
 * @param  [in] dest        destination pointer that point to the received data
 * @param  [in] len         number of bytes
 * @retval None
 */
void usb_read_fifo(U8 *dest, U16 len)
{
    //U32 *pDest = (U32 *)dest;
    U32 DataDest;
    U32 i;
    U32 count32b = ((U32)len + 3U) / 4U;

    for (i = 0U; i < count32b; i++) {
        DataDest = USBFS_DFIFOx(0U);
        memcpy(dest+4*i, &DataDest, 4);
        //__UNALIGNED_UINT32_WRITE(pDest, USBFS_DFIFOx(0U));
        //pDest++;
    }
}

/*
 *  USB Device Initialize Function
 *   Called by the User to initialize USB
 *    Return Value:    None
 */

void USBD_Init(void)
{
    volatile U32 *INTC_SELx;
    volatile U16 *GP_REG16;

    /* 1.USBFS GPIO config and enable peripheral */
    /* Register write enable for some required peripherals. */
    WRITE_REG16(CM_GPIO->PWPR, GPIO_REG_UNLOCK_KEY);
    /* FCG registers write unprotected */
    //WRITE_REG32(CM_PWC->FCG0PC, PWC_FCG0_REG_UNLOCK_KEY);

    /* Enable USBFS peripheral Function */
    CLR_REG32_BIT(CM_PWC->FCG1, PWC_FCG1_USBFS);

    /* Configure USB_DP, USB_DN, USB_VBUS Pin */
    /* Disable PA12 digital function */
    GP_REG16 = &PCR_REG(GPIO_PORT_A, 12); //DP=PA12
    WRITE_REG16(*GP_REG16, GPIO_PCR_DDIS);
    /* Disable PA11 digital function */
    GP_REG16 = &PCR_REG(GPIO_PORT_A, 11); //DN=PA11
    WRITE_REG16(*GP_REG16, GPIO_PCR_DDIS); 
#if 1
    /* Set PA9 Pin function as USB_VBUS */
    GP_REG16 = &PFSR_REG(GPIO_PORT_A, 9);//VBUS=PA9
    MODIFY_REG16(*GP_REG16, GPIO_PFSR_FSEL, GPIO_FUNC_10);
#else
    /* Foce VBUS Status, for USB Power On */
    USBFS_GVBUSCFG |= USBFS_GVBUSCFG_VBUSVAL;
    USBFS_GVBUSCFG |= USBFS_GVBUSCFG_VBUSOVEN;
#endif

    /* Register write protected for some required peripherals. */
    WRITE_REG16(CM_GPIO->PWPR, GPIO_REG_LOCK_KEY);
    /* FCG registers write protected */
    //WRITE_REG32(CM_PWC->FCG0PC, PWC_FCG0_REG_LOCK_KEY);

    /* 2.Enable and config USBFS Interrupts vector */
    /* INT_SEL05 Register, 0x40051000+0x005C+4*n = 0x40051070 */
    INTC_SELx = (volatile U32 *)(0x4005105C + (4U*((U32)USBFS_IRQn)));
    *INTC_SELx = (U32)INT_SRC_USBFS_GLB;
    /* Clear USBFS_IRQn Pending */
    NVIC_ClearPendingIRQ(USBFS_IRQn);
    /* Set USBFS_IRQn priority, Group Priority[3:0], SubPriority None */
    NVIC_SetPriority(USBFS_IRQn, 2U);
    /* Enable USBFS_IRQn */
    NVIC_EnableIRQ(USBFS_IRQn);

    /* 3.USBFS common's initial step */

    /* Disable the controller's Global interrupt in the AHB Configuration */
    USBFS_GAHBCFG &= ~USBFS_GAHBCFG_GINTMSK;

    /* Soft disconnect */
    USB_CONNECT_OFF();

    /* Select USBFS Embedded PHY for USB core */
    USBFS_GUSBCFG |= USBFS_GUSBCFG_PHYSEL;

    /* Reset after a PHY select */
    usb_coresoftrst();
    DelayMS(20UL);

#if USBFS_DMAEN
    /* burst length/type(HBstLen) 64-words x32-bit,  core operates in a DMA mode*/
    USBFS_GAHBCFG &= ~USBFS_GAHBCFG_HBSTLEN;
    USBFS_GAHBCFG |= ((U32)5U << USBFS_GAHBCFG_HBSTLEN_POS) | ( 1U << USBFS_GAHBCFG_DMAEN_POS );
    USBFS_GAHBCFG |= USBFS_GAHBCFG_DMAEN;
#endif

    /* Force device mode */
    USBFS_GUSBCFG &= ~USBFS_GUSBCFG_FHMOD;
    USBFS_GUSBCFG |= USBFS_GUSBCFG_FDMOD;
    /* Waite for the change to take effect */
    DelayMS(50UL);

    /* initializes the USB controller, include the size of txFIFO, rxFIFO
     * status of endpoints, interrupt register */
    USBFS_DCFG &= ~USBFS_DCFG_PFIVL;    //USB frame interval 80%
    USBFS_DCFG |= USBFS_DCFG_DSPD;      //Device speed, USB1.1 FS

    usb_DevFSFifoConfig();              //Config the size of txFIFO

    //initializes the initial status of all endpoints of the device to be disable.
    usb_devepdis();

    //Enable the interrupt setting when in device mode.
    usb_devinten();

    /* Enable USB Global interrupt */
    USBFS_GAHBCFG |= USBFS_GAHBCFG_GINTMSK;
    /* Soft connect */
    // USB_CONNECT_ON();
}

/*
 *  USB Device Connect Function
 *   Called by the User to Connect/Disconnect USB Device
 *    Parameters:      con:   1->Connect/0->Disconnect
 *    Return Value:    None
 */

void USBD_Connect(BOOL con)
{
    if (con) {
        /* Switch On USB Device */
        //USBFS_PCGCCTL &= ~( USBFS_GCCTL_STPPCLK | USBFS_GCCTL_GATEHCLK );
        /* Force USB Reset */
        //usb_coresoftrst();
        /* Clear Interrupt Status, VBUS valid interrupt */
        //USBFS_GINTSTS = 0xBFFFFFFFUL;  
        /* Enable USB Global interrupt Global interrupt in the AHB Configuration  */
        //USBFS_GAHBCFG |= USBFS_GAHBCFG_GINTMSK;
        /* Soft connect */
        USB_CONNECT_ON();   
    } else {
        /* Switch Off USB Device */
        //USBFS_PCGCCTL |= (USBFS_GCCTL_STPPCLK | USBFS_GCCTL_GATEHCLK);
        /* Disable the controller's Global interrupt in the AHB Configuration */
        //USBFS_GAHBCFG &= ~USBFS_GAHBCFG_GINTMSK;
        /* Soft disconnect */
        USB_CONNECT_OFF();  
    }
}


/*
 *  USB Device Reset Function
 *   Called automatically on USB Device Reset
 *    Return Value:    None
 */

void USBD_Reset(void)
{
    U8 epidx;

    USBFS_GINTSTS = USBFS_GINTSTS_USBRST;
    USBFS_DCTL &= ~USBFS_DCTL_RWUSIG;

    // 1. NAK for all OUT endpoints
    USBFS_DOEPCTLx(0) = USBFS_DOEPCTL_SNAK;
    for (epidx = 1; epidx <= USBD_EP_OUT_NUM; epidx++) {
        if ( USBFS_DOEPCTLx(epidx) & USBFS_DOEPCTL_USBAEP ) {
            USBFS_DOEPCTLx(epidx) = USBFS_DOEPCTL_SNAK | USBFS_DOEPCTL_EPDIS;
        } else {
            USBFS_DOEPCTLx(epidx) = 0;
        }
    }    

    // Disable all IN endpoints
    USBFS_DIEPCTLx(0) = USBFS_DIEPCTL_SNAK;
    for (epidx = 1; epidx <= USBD_EP_IN_NUM; epidx++) {
        if ( USBFS_DIEPCTLx(epidx) & USBFS_DIEPCTL_USBAEP ) {
            USBFS_DIEPCTLx(epidx) = USBFS_DIEPCTL_SNAK | USBFS_DIEPCTL_EPDIS;
        } else {
            USBFS_DIEPCTLx(epidx) = 0;
        }
    }

    // 2. Set up interrupt mask for EP0
    USBFS_DAINTMSK = (1U<<USBFS_DAINT_IEPINT_POS) | (1U<<USBFS_DAINT_OEPINT_POS);

    /* Enable endponit interrupt */
    USBFS_DOEPMSK = USBFS_DOEPMSK_STUPM | USBFS_DOEPMSK_XFRCM;
    USBFS_DIEPMSK = USBFS_DIEPMSK_TOM | USBFS_DIEPMSK_XFRCM;

    // 4. Set up DFIFO
    usb_DevFSFifoConfig();

    // 5. Reset device address
    USBFS_DCFG &= ~USBFS_DCFG_DAD;

    // 6. Configure maximum packet size for EP0
#if (USBD_MAX_PACKET0==8)
    USBFS_DIEPCTLx(0) &= ~USBFS_DIEPCTL0_MPSIZ;
    USBFS_DOEPCTLx(0) &= ~USBFS_DOEPCTL0_MPSIZ;
    USBFS_DIEPCTLx(0) |= 3 << USBFS_DIEPCTL0_MPSIZ_POS;
    USBFS_DOEPCTLx(0) |= 3 << USBFS_DOEPCTL0_MPSIZ_POS;
#elif (USBD_MAX_PACKET0==16)
    USBFS_DIEPCTLx(0) &= ~USBFS_DIEPCTL0_MPSIZ;
    USBFS_DOEPCTLx(0) &= ~USBFS_DOEPCTL0_MPSIZ;
    USBFS_DIEPCTLx(0) |= 2 << USBFS_DIEPCTL0_MPSIZ_POS;
    USBFS_DOEPCTLx(0) |= 2 << USBFS_DOEPCTL0_MPSIZ_POS;
#elif (USBD_MAX_PACKET0==32)
    USBFS_DIEPCTLx(0) &= ~USBFS_DIEPCTL0_MPSIZ;
    USBFS_DOEPCTLx(0) &= ~USBFS_DOEPCTL0_MPSIZ;
    USBFS_DIEPCTLx(0) |= 1 << USBFS_DIEPCTL0_MPSIZ_POS;
    USBFS_DOEPCTLx(0) |= 1 << USBFS_DOEPCTL0_MPSIZ_POS;
#elif (USBD_MAX_PACKET0==64)
    USBFS_DIEPCTLx(0) &= ~USBFS_DIEPCTL0_MPSIZ;
    USBFS_DOEPCTLx(0) &= ~USBFS_DOEPCTL0_MPSIZ;
#else
    #error "USBD_MAX_PACKET0 Only support 8, 16, 32, 64Byte."
#endif

#if USBFS_DMAEN
    // Receive only 1 packet
    USBFS_DOEPTSIZx(0) = (1 << USBFS_DOEPTSIZ0_STUPCNT_POS) | (1 << USBFS_DOEPTSIZ0_PKTCNT_POS) | (USBD_MAX_PACKET0 << USBFS_DOEPTSIZ0_XFRSIZ_POS);
    USBFS_DOEPDMAx(n) = USBD_EP0Buf;
    USBFS_DOEPCTLx(0) |= DOEPCTL_EPENA | DOEPCTL_USBAEP;
#else
    USBFS_DOEPTSIZx(0) = (3 << USBFS_DOEPTSIZ0_STUPCNT_POS) | (1 << USBFS_DOEPTSIZ0_PKTCNT_POS) | (USBD_MAX_PACKET0 << USBFS_DOEPTSIZ0_XFRSIZ_POS);
#endif

    USBFS_GINTMSK |= USBFS_GINTMSK_IEPIM | USBFS_GINTMSK_OEPIM | USBFS_GINTMSK_IISOIXFRM;
}

void USBD_WakeUp(void)
{
    /* Not needed  */
}


void USBD_Suspend(void)
{
    /* Not needed  */
}

void USBD_Resume(void)
{
    /* Not needed  */
}


void USBD_ClearEPBuf(U32 EPNum)
{
    /* Not needed  */
}


/*
 *  USB Device Set Address Function
 *    Parameters:      adr:   USB Device Address
 *                     setup: Called in setup stage (!=0), else after status stage
 *    Return Value:    None
 */
void USBD_SetAddress(U32 adr, U32 setup)
{
    if (!setup) { //HC32F460 set address at setup stage, don't need set address status stage.
        return;
    }
    USBFS_DCFG = ( USBFS_DCFG & (~USBFS_DCFG_DAD))| ((U32)adr<<USBFS_DCFG_DAD_POS);
}


/*
 *  USB Device Configure Function
 *    Parameters:      cfg:   Device Configure/Deconfigure
 *    Return Value:    None
 */

void USBD_Configure(BOOL cfg)
{
    if (cfg == __FALSE) {
    }
}

/*
 *  USB Device Remote Wakeup Configuration Function
 *    Parameters:      cfg:   Device Enable/Disable
 *    Return Value:    None
 */

void USBD_WakeUpCfg(BOOL cfg)
{
    /* Not needed  */
}

/*
 *  Configure USB Device Endpoint according to Descriptor
 *    Parameters:      pEPD:  Pointer to Device Endpoint Descriptor
 *    Return Value:    None
 */
void USBD_ConfigEP(USB_ENDPOINT_DESCRIPTOR *pEPD)
{
    U8 epidx, ep_type, fifo_num;
    U16 mps;
    U32 u32Daintmsk;

    fifo_num = 0;
    epidx = pEPD->bEndpointAddress & 0x0F;
    mps = pEPD->wMaxPacketSize;
    ep_type = pEPD->bmAttributes & USB_ENDPOINT_TYPE_MASK;

    /* Enable an EP to be active */
    if ( pEPD->bEndpointAddress & USB_ENDPOINT_DIRECTION_MASK ) { //IN Endpoint
        u32Daintmsk = 1UL << epidx;
        fifo_num = epidx;
        if (0UL == (USBFS_DIEPCTLx(epidx) & USBFS_DIEPCTL_USBAEP)) {
            USBFS_DIEPCTLx(epidx) = ((mps << USBFS_DIEPCTL_MPSIZ_POS) //Maximum packet size
                        | (((U32)ep_type) << USBFS_DIEPCTL_EPTYP_POS) //Endpoint type
                        | (((U32)fifo_num) << USBFS_DIEPCTL_TXFNUM_POS) //FIFO number
                        | USBFS_DIEPCTL_SD0PID_SEVNFRM //DATA0
                        | USBFS_DIEPCTL_USBAEP); //
        }
    } else { //OUT Endpoint
        /* Program the transfer size and packet count
        * as follows: xfersize = N * maxpacket + short_packet 
        *               pktcnt = N + (short_packet exist ? 1 : 0)
        */
        U16 pktcnt = (U16)(((RX_FIFO_FS_SIZE*4) + mps - 1U) / mps);
        u32Daintmsk = 1UL << (USBFS_DAINTMSK_OEPINTM_POS + epidx);
        if (0UL == (USBFS_DOEPTSIZx(epidx) & USBFS_DOEPCTL_USBAEP)) {
#if USBFS_DMAEN
            USBFS_DOEPDMAx(epidx) = (U32)usb_ep_out[epidx].xfer_buf;
#endif
            USBFS_DOEPCTLx(epidx) = ((mps << USBFS_DOEPCTL_MPSIZ_POS) //Maximum packet size
                        | (((U32)ep_type) << USBFS_DOEPCTL_EPTYP_POS) //Endpoint type
                        | USBFS_DOEPCTL_SD0PID //DATA0
                        | USBFS_DOEPCTL_USBAEP); //Active endpoint

            
            if( ep_type == EP_TYPE_INTR ) { //intr type recomannd realtimes, one mps is max xfer size
                USBFS_DOEPTSIZx(epidx) = (1 << USBFS_DOEPTSIZ_PKTCNT_POS) | mps;
            } else {
                USBFS_DOEPTSIZx(epidx) = (USBFS_DOEPTSIZ_PKTCNT & (pktcnt << USBFS_DOEPTSIZ_PKTCNT_POS));
                USBFS_DOEPTSIZx(epidx) |= (USBFS_DOEPTSIZ_XFRSIZ & (RX_FIFO_FS_SIZE*4));
            }
        }
    }
    USBFS_DAINTMSK |= u32Daintmsk; //Enbale Endpoint interrupt
}


/*
 *  Set Direction for USB Device Control Endpoint
 *    Parameters:      dir:   Out (dir == 0), In (dir <> 0)
 *    Return Value:    None
 */

void USBD_DirCtrlEP(U32 dir)
{
    /* Not needed */
}


/*
 *  Enable USB Device Endpoint
 *    Parameters:      EPNum: Device Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *    Return Value:    None
 */

void USBD_EnableEP(U32 EPNum)
{
    U8 epidx;
    epidx = EPNum & 0x0F;

    if ( EPNum & USB_ENDPOINT_DIRECTION_MASK ) { //IN Endpoint, TX_NAK
        if ( (USBFS_DIEPCTLx(epidx) & USBFS_DIEPCTL_STALL) != 0UL ) {
            USBFS_DIEPCTLx(epidx) &= (~USBFS_DIEPCTL_STALL);
            USBFS_DIEPCTLx(epidx) |= USBFS_DIEPCTL_SD0PID_SEVNFRM; //PID_DATA0
        }
        USBFS_DIEPCTLx(epidx) |= USBFS_DIEPCTL_SNAK; 
    } else { //OUT Endpoint, RX_VAILD
        if ( (USBFS_DOEPCTLx(epidx) & USBFS_DOEPCTL_STALL) != 0UL ) {
            USBFS_DOEPCTLx(epidx) &= (~USBFS_DOEPCTL_STALL);
            USBFS_DOEPCTLx(epidx) |= USBFS_DOEPCTL_SD0PID; //PID_DATA0
        }
        USBFS_DOEPCTLx(epidx) |= (USBFS_DOEPCTL_CNAK | USBFS_DOEPCTL_EPENA);
    }
}


/*
 *  Disable USB Endpoint
 *    Parameters:      EPNum: Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *    Return Value:    None
 */

void USBD_DisableEP(U32 EPNum)
{
    U8 epidx;
    epidx = EPNum & 0x0F;
#if 1
    if ( EPNum & USB_ENDPOINT_DIRECTION_MASK ) { //IN Endpoint, USB_EP_TX_DIS
        USBFS_DIEPCTLx(epidx) &= ~USBFS_DOEPCTL_USBAEP;
    } else { //OUT Endpoint, USB_EP_RX_DIS
        USBFS_DOEPCTLx(epidx) &= USBFS_DOEPCTL_USBAEP;
    }
#else
    if ( EPNum & USB_ENDPOINT_DIRECTION_MASK ) { //IN Endpoint, USB_EP_TX_DIS
        if((USBFS_DIEPCTLx(epidx) & USBFS_DIEPCTL_EPENA) == 0 ) {
            USBFS_DIEPCTLx(epidx) |= USBFS_DIEPCTL_SNAK;
        } else {
            // Stop transmitting packets and NAK IN xfers.
            USBFS_DIEPCTLx(epidx) |= USBFS_DIEPCTL_SNAK;
            while ((USBFS_DIEPINTx(epidx) & USBFS_DIEPINT_INEPNE) == 0) {}

            // Disable the endpoint.
            USBFS_DIEPCTLx(epidx) |= USBFS_DIEPCTL_EPDIS;
            // Wait endponit disable
            while ((USBFS_DIEPINTx(epidx) & USBFS_DIEPINT_EPDISD) == 0) {}
            USBFS_DIEPINTx(epidx) = USBFS_DIEPINT_EPDISD;            
        }
        // flush TX fifo and wait for it cleared
        USBFS_GRSTCTL = USBFS_GRSTCTL_TXFFLSH | (epidx << USBFS_GRSTCTL_TXFNUM_POS);
        while (0 != (USBFS_GRSTCTL & USBFS_GRSTCTL_TXFFLSH)) {}
    } else { //OUT Endpoint, USB_EP_RX_DIS
        if((USBFS_DOEPCTLx(epidx) & USBFS_DIEPCTL_EPENA) == 0 ) {
            USBFS_DOEPCTLx(epidx) |= USBFS_DOEPCTL_SNAK;
        } else {
            // Asserting GONAK is required to STALL an OUT endpoint.
            // Simpler to use polling here, we don't use the "B"OUTNAKEFF interrupt
            // anyway, and it can't be cleared by user code. If this while loop never
            // finishes, we have bigger problems than just the stack.
            USBFS_DCTL |= USBFS_DCTL_SGONAK;
            while ((USBFS_GINTSTS & USBFS_GINTSTS_GONAKEFF) == 0) {}

            // Ditto here disable the endpoint.
            USBFS_DOEPCTLx(epidx) |= ( USBFS_DOEPCTL_EPDIS | USBFS_DOEPCTL_SNAK );
            // Wait endponit disable
            while ((USBFS_DOEPINTx(epidx) & USBFS_DOEPINT_EPDISD) == 0) {}
            USBFS_DOEPINTx(epidx) = USBFS_DOEPINT_EPDISD;

            // Allow other OUT endpoints to keep receiving.
            USBFS_DCTL |= USBFS_DCTL_CGONAK;
        }
    }
#endif
    
}


/*
 *  Reset USB Device Endpoint
 *    Parameters:      EPNum: Device Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *    Return Value:    None
 */

void USBD_ResetEP(U32 EPNum)
{
    U8 epidx;
    epidx = EPNum & 0x0F;

    if ( EPNum & USB_ENDPOINT_DIRECTION_MASK ) { //IN Endpoint
        USBFS_DIEPCTLx(epidx) |= USBFS_DIEPCTL_SD0PID_SEVNFRM; //PID_DATA0
    } else { //OUT Endpoint
        USBFS_DOEPCTLx(epidx) |= USBFS_DOEPCTL_SD0PID; //PID_DATA0
    }
}


/*
 *  Set Stall for USB Device Endpoint
 *    Parameters:      EPNum: Device Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *    Return Value:    None
 */

void USBD_SetStallEP(U32 EPNum)
{
    U8 epidx = EPNum&0x0F;

    if (EPNum & 0x80) {  /* IN Endpoint  */
        if (0UL != ( USBFS_DIEPCTLx(epidx) & USBFS_DIEPCTL_EPENA)) {
            USBFS_DIEPCTLx(epidx) |= USBFS_DIEPCTL_EPDIS;
        }
        USBFS_DIEPCTLx(epidx) |= USBFS_DIEPCTL_STALL;//Set STALL
    } else {            /* OUT Endpoint */
        USBFS_DOEPCTLx(epidx) |= USBFS_DOEPCTL_STALL;//Set STALL
    }
}


/*
 *  Clear Stall for USB Device Endpoint
 *    Parameters:      EPNum: Device Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *    Return Value:    None
 */

void USBD_ClrStallEP(U32 EPNum)
{
    volatile U32 * DEPCTL;
    U32 u32depctl;
    U8 epidx = EPNum&0x0F;
    U8 ep_type;

    if (EPNum & 0x80) {  //IN Endpoint
        DEPCTL = &USBFS_DIEPCTLx(epidx);
        u32depctl = *DEPCTL;
    } else { //Out Endpoint, RX_VAILD
        DEPCTL = &USBFS_DOEPCTLx(epidx);
        u32depctl = *DEPCTL;
        //RX VAILD
        u32depctl |= (USBFS_DOEPCTL_CNAK | USBFS_DOEPCTL_USBAEP | USBFS_DOEPCTL_EPENA);
    }

    // Clear STALL and reset data toggle
    u32depctl &= ~USBFS_DIEPCTL_STALL; //Clear STALL
    ep_type = (u32depctl & USBFS_DOEPCTL_EPTYP) >> USBFS_DOEPCTL_EPTYP_POS;
    if( ep_type == EP_TYPE_BULK || ep_type == EP_TYPE_INTR ) {
        u32depctl |= USBFS_DIEPCTL_SD0PID_SEVNFRM; //PID_DATA0
    }
    *DEPCTL = u32depctl;
}



/*
 *  Read USB Device Endpoint Data
 *    Parameters:      EPNum: Device Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *                     pData: Pointer to Data Buffer
 *    Return Value:    Number of bytes read
 */

U32 USBD_ReadEP(U32 EPNum, U8 *pData, U32 bufsz)
{
    U8 epidx=EPNum&0x0F;
    U8 ep_type = (USBFS_DOEPCTLx(epidx) & USBFS_DOEPCTL_EPTYP) >> USBFS_DOEPCTL_EPTYP_POS;

    if( bufsz > 0 ) {
        /* Get data form rxbuffer */
        bufsz = bufsz > usb_ep_out[epidx].xfer_count ? usb_ep_out[epidx].xfer_count : bufsz;
        memcpy(pData, usb_ep_out[epidx].xfer_buf, bufsz);
        usb_ep_out[epidx].xfer_count = usb_ep_out[epidx].xfer_count - bufsz;
    }
    
    if( epidx == 0 ) { //endpoint0 contiune recvied
        USBFS_DOEPTSIZx(0) = (3UL << USBFS_DOEPTSIZ0_STUPCNT_POS) |
                             (1UL << USBFS_DOEPTSIZ0_PKTCNT_POS) |
                             (USBD_MAX_PACKET0 << USBFS_DOEPTSIZ0_XFRSIZ_POS);
        USBFS_DOEPCTLx(0) |= (USBFS_DOEPCTL_CNAK | USBFS_DOEPCTL_EPENA);
    } else {
        if ( ep_type == EP_TYPE_ISOC) {
            //Frame number of the received SOF, Judge Even or Odd frame
            if (( USBFS_DSTS & (1U << USBFS_DSTS_FNSOF_POS) ) == 0U) { 
                USBFS_DOEPCTLx(epidx) &= ~USBFS_DOEPCTL_SD0PID;
                USBFS_DOEPCTLx(epidx) |= USBFS_DOEPCTL_SD1PID;
            } else {
                USBFS_DOEPCTLx(epidx) &= ~USBFS_DOEPCTL_SD1PID;
                USBFS_DOEPCTLx(epidx) = USBFS_DOEPCTL_SD0PID;
            }
        }
        /* Program the transfer size and packet count
        * as follows: xfersize = N * maxpacket + short_packet 
        *               pktcnt = N + (short_packet exist ? 1 : 0)
        */
        U8 ep_mps = USBFS_DOEPCTLx(epidx) & USBFS_DOEPCTL_MPSIZ;
        U16 pktcnt = (U16)((USBD_MAX_PACKET + ep_mps - 1U) / ep_mps);

        if( ep_type == EP_TYPE_INTR ) {
            USBFS_DOEPTSIZx(epidx) = (1 << USBFS_DOEPTSIZ_PKTCNT_POS) | ep_mps;
        } else {
            USBFS_DOEPTSIZx(epidx) = (pktcnt << USBFS_DOEPTSIZ0_PKTCNT_POS) |
                                    (USBD_MAX_PACKET << USBFS_DOEPTSIZ0_XFRSIZ_POS);      
        }
        USBFS_DOEPCTLx(epidx) |= (USBFS_DOEPCTL_CNAK | USBFS_DOEPCTL_EPENA);
    }

    return (bufsz);
}


/*
 *  Write USB Device Endpoint Data
 *    Parameters:      EPNum: Device Endpoint Number
 *                       EPNum.0..3: Address
 *                       EPNum.7:    Dir
 *                     pData: Pointer to Data Buffer
 *                     cnt:   Number of bytes to write
 *    Return Value:    Number of bytes written
 */

U32 USBD_WriteEP(U32 EPNum, U8 *pData, U32 cnt)
{
    U8 epidx = EPNum & 0x0F;
    U8 ep_type, pktcnt;
    U16 RemainLen;

    if((USBFS_DIEPCTLx(epidx) & USBFS_DIEPCTL_STALL) != 0 &&
       (USBFS_DIEPTSIZx(epidx) & USBFS_DIEPTSIZ_PKTCNT) != 0 ) {
        /* Don't make EP valid and tansmit if stalled */
        return (0);
    }

    /* Check FIFO free space size */
    RemainLen = (USBFS_DTXFSTSx(epidx) & USBFS_DTXFSTS_INEPTFSAV) << 2;
    cnt = cnt > RemainLen ? RemainLen : cnt;

    /* Clear pakage count and transimit size */
    USBFS_DIEPTSIZx(epidx) &= ~( USBFS_DIEPTSIZ_PKTCNT | USBFS_DIEPTSIZ_XFRSIZ );

    if (cnt == 0) {
        /* Zero Length Packet? */
        pktcnt = 1;
    } else if (epidx == 0) {
        /* Endpoint0 Pakcnt = 1 */
        pktcnt = 1;
        cnt = cnt > USBD_MAX_PACKET0 ? USBD_MAX_PACKET0 : cnt;
    } else {
        /* Program the transfer size and packet count
        * as follows: xfersize = N * maxpacket + short_packet 
        *               pktcnt = N + (short_packet exist ? 1 : 0)
        */
        U8 ep_mps = ((USBFS_DIEPCTLx(epidx) & USBFS_DIEPCTL_MPSIZ) >> USBFS_DIEPCTL_MPSIZ_POS);
        pktcnt = ((cnt + ep_mps - 1U) / ep_mps);

        ep_type = ((USBFS_DIEPCTLx(epidx) & USBFS_DIEPCTL_EPTYP) >> USBFS_DIEPCTL_EPTYP_POS);
        if ( ep_type == EP_TYPE_ISOC) {
            if (((USBFS_DSTS >> USBFS_DSTS_FNSOF_POS) & 0x1U) == 0U) {
                USBFS_DIEPCTLx(epidx) |= USBFS_DIEPCTL_SODDFRM;
            } else {
                USBFS_DIEPCTLx(epidx) |= USBFS_DIEPCTL_SD0PID_SEVNFRM;
            }
        }
    }
#if USBFS_DMAEN
    USBFS_DIEPDMAx(epidx) = (U32)data;
    USBFS_DIEPCTLx(epidx) |= (USBFS_DIEPCTL_CNAK | USBFS_DIEPCTL_EPENA);
#else
    /* Setting current tansfer size, pktcnt*mps + short_pkt */
    USBFS_DIEPTSIZx(epidx) = (cnt | (pktcnt << USBFS_DIEPTSIZ_PKTCNT_POS));

    /* Enable transmit EPENA */
    USBFS_DIEPCTLx(epidx) |= (USBFS_DIEPCTL_CNAK | USBFS_DIEPCTL_EPENA);

    if (cnt > 0U && pData != NULL ) {
        usb_write_fifox(epidx, pData, cnt);
    }

    /* if ( ep_type != EP_TYPE_ISOC ) {
        // Enable the Tx FIFO Empty Interrupt for this EP
        if (cnt > 0U) {
            USBFS_DIEPEMPMSK |= 1UL << epidx;
        }
    } */
#endif
    return (cnt);
}


/*
 *  Get USB Device Last Frame Number
 *    Parameters:      None
 *    Return Value:    Frame Number
 */

U32 USBD_GetFrame(void)
{
    //USBFS_DSTS: b21~b8
    return (USBFS_DSTS & USBFS_DSTS_FNSOF)>>USBFS_DSTS_FNSOF_POS;
}


#ifdef __RTX
U32 LastError; /* Last Error */
/*
 *  Get USB Last Error Code
 *    Parameters:      None
 *    Return Value:    Error Code
 */

U32 USBD_GetError(void)
{
    return (LastError);
}
#endif

/*
 *  USB Device Interrupt Service Routine
 */
void USBFS_IRQn_Handler(void)
{
    //USBFS_GAHBCFG &= ~USBFS_GAHBCFG_GINTMSK;
    NVIC_DisableIRQ(USBFS_IRQn);
    USBD_SignalHandler();
}

void USBD_Handler(void)
{
    U32 u32gintsts;

    /* Get USB interrupt status */
    u32gintsts  = USBFS_GINTSTS;
    u32gintsts &= USBFS_GINTMSK;

    /* Avoid spurious interrupt */
    if (u32gintsts == 0) {
        goto USBD_Hander_End;
    }

#if !USBFS_DMAEN
    /* RX FIFO not empty Interrupts */
    if ((u32gintsts & RXFLVL_INT) != 0UL) {
        usb_rxstsqlvl_isr();
    }
#endif

    /* Endpoint OUT Interrupts */
    if ((u32gintsts & OUTEP_INT) != 0UL) {
        usb_outep_isr();
    }

    /* Endpoint IN Interrupts */
    if ((u32gintsts & INEP_INT) != 0UL) {
        usb_inep_isr();
    }  

    if ((u32gintsts & ENUMDONE_INT) != 0UL) {
        // ENUMDNE is the end of reset where speed of the link is detected
        USBFS_GINTSTS = USBFS_GINTSTS_ENUMDNE;
        // There may be a pending suspend event, so we clear it first
        USBFS_GINTSTS = USBFS_GINTSTS_USBSUSP;
        USBFS_GINTMSK |= USBFS_GINTMSK_USBSUSPM;
        usb_enumfinish_isr();
    }  

    /* USB Reset Request  */
    if ((u32gintsts & USBRST_INT) != 0UL ) {
        USBFS_GINTSTS = USBRST_INT;
        USBD_Reset();
        //usbd_reset_core();
#ifdef __RTX
        if (USBD_RTX_DevTask) {
            isr_evt_set(USBD_EVT_RESET, USBD_RTX_DevTask);
        }
#else
        if (USBD_P_Reset_Event) {
            USBD_P_Reset_Event();
        }
#endif
    }

    /* USB Suspend Request */
    if ((u32gintsts & USBSUSP_INT) != 0UL ) {
        USBFS_GINTSTS = USBSUSP_INT;
        USBFS_GINTMSK &= ~USBFS_GINTMSK_USBSUSPM;
#ifdef __RTX
        if (USBD_RTX_DevTask) {
            isr_evt_set(USBD_EVT_SUSPEND, USBD_RTX_DevTask);
        }
#else
        if (USBD_P_Suspend_Event) {
            USBD_P_Suspend_Event();
        }
#endif
    }

    /* USB Wakeup */
    if ((u32gintsts & WAKEUP_INT) != 0UL ) {
        USBFS_GINTSTS = WAKEUP_INT;
        //USBFS_GINTSTS &= ~USBFS_DCTL_RWUSIG;
        USBFS_GINTMSK |= USBFS_GINTMSK_USBSUSPM;
#ifdef __RTX
        if (USBD_RTX_DevTask) {
            isr_evt_set(USBD_EVT_RESUME,  USBD_RTX_DevTask);
        }
#else
        if (USBD_P_Resume_Event) {
            USBD_P_Resume_Event();
        }
#endif
    }

    /* Start of Frame */
    if ((u32gintsts & SOF_INT) != 0UL ) {
        USBFS_GINTSTS = SOF_INT;
#ifdef __RTX
        if (USBD_RTX_DevTask) {
            isr_evt_set(USBD_EVT_SOF, USBD_RTX_DevTask);
        }
#else
        if (USBD_P_SOF_Event) {
        
        #if 0 //Test SOF
            volatile U16 *POx;
            // LED is togle, Output a 500Hz square waveform
            POx = &POTR_REG(PIN_HID_LED_PORT);
            SET_REG_BIT(*POx, (GPIO_REG_TYPE)PIN_HID_LED);
        #endif
            USBD_P_SOF_Event();
        }

#endif
    }

#ifdef VBUS_SENSING_ENABLED
    if ((u32gintsts & VBUSV_INT) != 0UL) {
        usb_sessionrequest_isr();
    }
#endif
USBD_Hander_End:
    /* Enable USB Global interrupt */
    //USBFS_GAHBCFG |= USBFS_GAHBCFG_GINTMSK;
    NVIC_EnableIRQ(USBFS_IRQn);
}


/**
 * @brief  Indicates that at leadt one IN EP has a pending interrupt
 * @param  [in] pdev        device instance
 * @retval None
 */
void usb_inep_isr(void)
{
    U32 u32diepint;
    U32 u32EpIntr;
    U8 u8epnum;
    U32 u32diepempmsk;

    u32EpIntr = USBFS_DAINT;
    u32EpIntr = u32EpIntr & USBFS_DAINTMSK;
    u8epnum = 0U;
    while ((0U != u32EpIntr) && (u8epnum <= USBD_EP_IN_NUM)) {
        if ((u32EpIntr & 0x1UL) != 0UL) {
            u32diepint = USBFS_DIEPINTx(u8epnum);
            u32diepint = u32diepint & USBFS_DIEPMSK;
            if ((u32diepint & IEPx_XFRC_INT) != 0UL) {
                u32diepempmsk = 1UL << u8epnum;
                USBFS_DIEPEMPMSK &= ~u32diepempmsk; //Disbale IN EP Tx FIFO empty interrupt flags
#ifdef __RTX
                if (USBD_RTX_EPTask[u8epnum]) {
                    isr_evt_set(USBD_EVT_IN, USBD_RTX_EPTask[u8epnum]);
                }
#else
                if (USBD_P_EP[u8epnum]) {
                    USBD_P_EP[u8epnum](USBD_EVT_IN);
                }
#endif
                USBFS_DIEPINTx(u8epnum) = IEPx_XFRC_INT; //Clear Transfer completed interrupt flags
            }

            if ((u32diepint & IEPx_EPDISD_INT) != 0UL) {
                USBFS_DIEPINTx(u8epnum) = IEPx_EPDISD_INT; //Clear Endpoint disabled interrupt flags
            }

            if ((u32diepint & IEPx_TOC_INT) != 0UL) {
                USBFS_DIEPINTx(u8epnum) = IEPx_TOC_INT; //Clear Timeout condition flags
            }

            if ((u32diepint & IEPx_TTXFE_INT) != 0UL) {
                USBFS_DIEPINTx(u8epnum) = IEPx_TTXFE_INT; //Clear IN token received when TxFIFO is empty flags
            }

            if ((u32diepint & IEPx_INEPNE_INT) != 0UL) {
                USBFS_DIEPINTx(u8epnum) = IEPx_INEPNE_INT; //Clear IN endpoint NAK effective flags
            }

            if ((u32diepint & IEPx_TXFE_INT) != 0UL) {
                USBFS_DIEPINTx(u8epnum) = IEPx_TXFE_INT; //Clear Transmit FIFO empty flags
            }
        }
        u8epnum++;
        u32EpIntr >>= 1U;
    }
}

/**
 * @brief  Indicates that an OUT EP has a pending Interrupt
 * @param  [in] pdev        device instance
 * @retval None
 */
void usb_outep_isr(void)
{
    U32 u32EpIntr;
    U32 u32doepint;
    U8 u8epnum = 0U;
    U32 u32dctl;
    U32 u32gintsts;

    u32EpIntr = USBFS_DAINT;
    u32EpIntr = u32EpIntr & USBFS_DAINTMSK;
    u32EpIntr = ((u32EpIntr & 0xFFFF0000UL) >> 16U);

    while ((u32EpIntr != 0UL) && (u8epnum <= USBD_EP_OUT_NUM)) {
        if ((u32EpIntr & 0x1UL) != 0UL) {
            u32doepint = USBFS_DOEPINTx(u8epnum);

            if ((u32doepint & OEPx_XFRC_INT) != 0UL) {
#ifdef __RTX
                    if (USBD_RTX_EPTask[u8epnum]) {
                        isr_evt_set(USBD_EVT_OUT, USBD_RTX_EPTask[u8epnum]);
                    }
#else
                    if (USBD_P_EP[u8epnum]) {
                    #if 0 //Test OUT_DATA
                        if( u8epnum == 1 ) {
                            volatile U16 *POx;
                            // LED is togle, Output a 500Hz square waveform
                            POx = &POTR_REG(GPIO_PORT_B);
                            SET_REG_BIT(*POx, (GPIO_REG_TYPE)GPIO_PIN_13);                               
                        }
                    #endif
                        USBD_P_EP[u8epnum](USBD_EVT_OUT);
                    }
#endif
                USBFS_DOEPINTx(u8epnum) = OEPx_XFRC_INT; //Clear XFRC flag
            }

            if ((u32doepint & OEPx_STUP_INT) != 0UL) {
#ifdef __RTX
                if (USBD_RTX_EPTask[0]) {
                    isr_evt_set(USBD_EVT_SETUP, USBD_RTX_EPTask[0]);
                }
    #else
                if (USBD_P_EP[0]) {
                    USBD_P_EP[0](USBD_EVT_SETUP);
                }
#endif
                USBFS_DOEPINTx(u8epnum) = OEPx_STUP_INT; //Clear SETUP phase done
            }

            if ((u32doepint & OEPx_EPDISD_INT) != 0UL) {
                u32gintsts = USBFS_GINTSTS;
                u32dctl = USBFS_DCTL;
                if ((u32gintsts & USBFS_GINTSTS_GONAKEFF) != 0UL) {
                    u32dctl |= USBFS_DCTL_CGONAK;
                    USBFS_DCTL = u32dctl;
                }
                USBFS_DOEPINTx(u8epnum) = OEPx_EPDISD_INT;
            }

            if ((u32doepint & OEPx_OTEPDIS_INT) != 0UL) {
                USBFS_DOEPINTx(u8epnum) = OEPx_OTEPDIS_INT; //Clear OUT token received when endpoint disabled
            }

            if ((u32doepint & OEPx_STSPHSERCVD_INT) != 0UL) {
                USBFS_DOEPINTx(u8epnum) =  OEPx_STSPHSERCVD_INT;
            }

            if ((u32doepint & OEPx_NAKINTRPT_INT) != 0UL) {
                USBFS_DOEPINTx(u8epnum) = OEPx_NAKINTRPT_INT;
            }
        }
        u8epnum++;
        u32EpIntr >>= 1U;
    }
}

void usb_enumfinish_isr(void)
{
#if (USBD_MAX_PACKET0==8)
    USBFS_DIEPCTLx(0) &= ~USBFS_DIEPCTL_MPSIZ;
    USBFS_DIEPCTLx(0) |= (3UL << USBFS_DIEPCTL_MPSIZ_POS);
#elif (USBD_MAX_PACKET0==16)
    USBFS_DIEPCTLx(0) &= ~USBFS_DIEPCTL_MPSIZ;
    USBFS_DIEPCTLx(0) |= (2UL << USBFS_DIEPCTL_MPSIZ_POS);
#elif (USBD_MAX_PACKET0==32)
    USBFS_DIEPCTLx(0) &= ~USBFS_DIEPCTL_MPSIZ;
    USBFS_DIEPCTLx(0) |= (1UL << USBFS_DIEPCTL_MPSIZ_POS);
#elif (USBD_MAX_PACKET0==64)
    USBFS_DIEPCTLx(0) &= ~USBFS_DIEPCTL_MPSIZ;
#else
    ep0_mps = 0; 
#endif
    /* Clear global IN NAK */
    USBFS_DCTL |= USBFS_DCTL_CGINAK;

    /* The USBTRD is configured according to the tables below, depending on AHB frequency
    used by application. In the low AHB frequency range it is used to stretch enough the USB response
    time to IN tokens, the USB turnaround time, so to compensate for the longer AHB read access
    latency to the Data FIFO */
    USBFS_GUSBCFG |= USBFS_GUSBCFG_TRDT;

    /* Clear enum done flag */
    USBFS_GINTSTS = USBFS_GINTSTS_ENUMDNE;
}

/**
 * @brief  Handles the Rx Status Queue Level Interrupt
 * @param  None
 * @retval status
 */
void usb_rxstsqlvl_isr(void)
{
    U32 u32grxsts;
    U8 epidx, read_count;
    U8 u8PktStatus;

    USBFS_GINTMSK &= ~USBFS_GINTMSK_RXFNEM;

    do {
        /* Pop USBRX status and FIFO */
        u32grxsts  = USBFS_GRXSTSP;
        epidx = (uint8_t)(u32grxsts & USBFS_GRXSTSP_CHNUM_EPNUM);
        u8PktStatus = (uint8_t)((u32grxsts & USBFS_GRXSTSP_PKTSTS) >> USBFS_GRXSTSP_PKTSTS_POS);
        read_count = (u32grxsts & USBFS_GRXSTSP_BCNT) >> USBFS_GRXSTSP_BCNT_POS;
        if( u8PktStatus == STS_DATA_UPDT ) { //DATA OUT
            if (read_count != 0) {
                usb_read_fifo(usb_ep_out[epidx].xfer_buf + usb_ep_out[epidx].xfer_count, read_count);
                usb_ep_out[epidx].xfer_count += read_count;
            }
        } else if( u8PktStatus == STS_SETUP_UPDT ) { //Steup Data
                usb_read_fifo(usb_ep_out[epidx].xfer_buf + usb_ep_out[epidx].xfer_count, read_count);
                usb_ep_out[epidx].xfer_count += read_count;
        } else {

        }
    } while(USBFS_GINTSTS & USBFS_GINTSTS_RXFNE);

    USBFS_GINTMSK |= USBFS_GINTMSK_RXFNEM;
}

#ifdef VBUS_SENSING_ENABLED
/**
 * @brief  Indicates that the USB_OTG controller has detected a connection
 * @param  None
 * @retval None
 */
void usb_sessionrequest_isr(void)
{
    //dev_int_cbkpr->devctrlconnect(pdev, 1U);
    USBFS_GINTSTS = USBFS_GINTSTS_VBUSVINT;
}
#endif