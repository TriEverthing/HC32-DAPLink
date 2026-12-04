/**
 * @file    uart.c
 * @brief
 *
 * DAPLink Interface Firmware
 * Copyright (c) 2009-2016, ARM Limited, All Rights Reserved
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

#include "string.h"

#include "hc32f4xx.h"
#include "uart.h"
#include "gpio.h"
#include "util.h"
#include "circ_buf.h"
#include "IO_Config.h"


/**
 * @defgroup TMR0_Function TMR0 Function
 * @{
 */
#define RXTO_TMR0_FUNC_CMP              (0UL)   /*!< Output compare function */

// For usart
#define CDC_USART_NUM                   2  //USART2
#define CDC_USART                       MSTR_CAT2(CM_USART,CDC_USART_NUM)
#define CDC_UART_ENABLE()               CLR_REG32_BIT(CM_PWC->FCG1, MSTR_CAT2(PWC_FCG1_USART,CDC_USART_NUM))
#define CDC_UART_DISABLE()              SET_REG32_BIT(CM_PWC->FCG1, MSTR_CAT2(PWC_FCG1_USART,CDC_USART_NUM))
// UART RX TimeOUT Intterupt
#define CDC_UART_RTO_IRQn               INT002_IRQn
#define CDC_UART_RTO_IRQn_Handler       IRQ002_Handler
#define CDC_UART_INT_RTO_SRC            MSTR_CAT3(INT_SRC_USART,CDC_USART_NUM,_RTO)
// UART RX Error Intterupt
#define CDC_UART_REI_IRQn               INT004_IRQn
#define CDC_UART_REI_IRQn_Handler       IRQ004_Handler
#define CDC_UART_INT_REI_SRC            MSTR_CAT3(INT_SRC_USART,CDC_USART_NUM,_EI)
/* Timer0 unit & channel definition */
#define TMR0_TRIG_SEL                   (CM_AOS->TMR0_TRGSEL) //TMR0_TRGSEL
#define TMR0_TRIG_EVT_SRC               MSTR_CAT3(EVT_SRC_USART,CDC_USART_NUM,_RI)
/* USART timeout bits definition */
#define USART_TIMEOUT_BITS              (2000U)

#if (CDC_USART_NUM == 1)
#define GPIO_TXD_FUNCx                  GPIO_FUNC_32  //Func_Grp1
#define GPIO_RXD_FUNCx                  GPIO_FUNC_33  //Func_Grp1
#define GPIO_RTS_FUNCx                  GPIO_FUNC_34  //Func_Grp1
#define GPIO_CTS_FUNCx                  GPIO_FUNC_35  //Func_Grp1
#define RXTO_TMR0_CH                    (0UL)
#define RXTO_TMR0_BASE                  CM_TMR0_1_BASE
#define RXTO_TMR0_FCG_ENABLE()          CLR_REG32_BIT(CM_PWC->FCG2, PWC_FCG2_TIMER0_1)
#elif (CDC_USART_NUM == 2)
#define GPIO_TXD_FUNCx                  GPIO_FUNC_36  //Func_Grp1
#define GPIO_RXD_FUNCx                  GPIO_FUNC_37  //Func_Grp1
#define GPIO_RTS_FUNCx                  GPIO_FUNC_38  //Func_Grp1
#define GPIO_CTS_FUNCx                  GPIO_FUNC_39  //Func_Grp1
#define RXTO_TMR0_CH                    (1UL)
#define RXTO_TMR0_BASE                  CM_TMR0_1_BASE
#define RXTO_TMR0_FCG_ENABLE()          CLR_REG32_BIT(CM_PWC->FCG2, PWC_FCG2_TIMER0_1)
#elif (CDC_USART_NUM == 3)
#define GPIO_TXD_FUNCx                  GPIO_FUNC_32  //Func_Grp2
#define GPIO_RXD_FUNCx                  GPIO_FUNC_33  //Func_Grp2
#define GPIO_RTS_FUNCx                  GPIO_FUNC_34  //Func_Grp2
#define GPIO_CTS_FUNCx                  GPIO_FUNC_35  //Func_Grp2
#define RXTO_TMR0_CH                    (0UL)
#define RXTO_TMR0_BASE                  CM_TMR0_2_BASE
#define RXTO_TMR0_FCG_ENABLE()          CLR_REG32_BIT(CM_PWC->FCG2, PWC_FCG2_TIMER0_2)
#elif (CDC_USART_NUM == 4) 
#define GPIO_TXD_FUNCx                  GPIO_FUNC_36  //Func_Grp2
#define GPIO_RXD_FUNCx                  GPIO_FUNC_37  //Func_Grp2
#define GPIO_RTS_FUNCx                  GPIO_FUNC_38  //Func_Grp2
#define GPIO_CTS_FUNCx                  GPIO_FUNC_39  //Func_Grp2
#define RXTO_TMR0_CH                    (1UL)
#define RXTO_TMR0_BASE                  CM_TMR0_2_BASE
#define RXTO_TMR0_FCG_ENABLE()          CLR_REG32_BIT(CM_PWC->FCG2, PWC_FCG2_TIMER0_2)
#else
#error "Devce only support USART1, USART2, USART3, USART3!"
#endif

#define RXTO_TMR0_CNTxR                 (*((volatile uint32_t *)(RXTO_TMR0_BASE+0x00U+4*RXTO_TMR0_CH)))
#define RXTO_TMR0_CMPxR                 (*((volatile uint32_t *)(RXTO_TMR0_BASE+0x08U+4*RXTO_TMR0_CH)))
#define RXTO_TMR0_BCONR                 (*((volatile uint32_t *)(RXTO_TMR0_BASE+0x10U)))
#define RXTO_TMR0_STFLR                 (*((volatile uint32_t *)(RXTO_TMR0_BASE+0x14U)))

//DMA for UART
//DMA for UART_RX
#define CDC_RX_DMA_NUM                  1   //DMA1
#define CDC_RX_DMA_CH                   0   //Channel0
#define CDC_RX_DMA                      MSTR_CAT2(CM_DMA,CDC_RX_DMA_NUM)
#define CDC_RX_DMA_FCG_ENABLE()         CLR_REG32_BIT(CM_PWC->FCG0, MSTR_CAT2(PWC_FCG0_DMA,CDC_RX_DMA_NUM))
//DMA RX AOS
#define CDC_RX_DMA_TRIG_SEL             CM_AOS->MSTR_CAT4(DMA,CDC_RX_DMA_NUM,_TRGSEL,CDC_RX_DMA_CH) //DMA1_TRGSEL0
#define CDC_RX_DMA_TRIG_EVT_SRC         MSTR_CAT3(EVT_SRC_USART,CDC_USART_NUM,_RI)
#define CDC_RX_DMA_TC_INT_MSK           (1U << ( CDC_RX_DMA_CH + DMA_INTMASK1_MSKTC_POS ))
#define CDC_RX_DMA_TC_FLAG              (1U << ( CDC_RX_DMA_CH + DMA_INTSTAT1_TC_POS ))
//DMA RX Interrupt
#define CDC_RX_DMA_TC_IRQsn             INT001_IRQn
#define CDC_RX_DMA_IRQn_Handler         IRQ001_Handler
#define CDC_RX_DMA_TC_INT_SRC           MSTR_CAT4(INT_SRC_DMA,CDC_RX_DMA_NUM,_TC,CDC_RX_DMA_CH)

//DMA for UART_TX
#define CDC_TX_DMA_NUM                  2   //DMA2
#define CDC_TX_DMA_CH                   0   //Channel0
#define CDC_TX_DMA                      MSTR_CAT2(CM_DMA,CDC_TX_DMA_NUM)
#define CDC_TX_DMA_FCG_ENABLE()         CLR_REG32_BIT(CM_PWC->FCG0, MSTR_CAT2(PWC_FCG0_DMA,CDC_TX_DMA_NUM))
//DMA TX AOS
#define CDC_TX_DMA_TRIG_SEL             CM_AOS->MSTR_CAT4(DMA,CDC_TX_DMA_NUM,_TRGSEL,CDC_TX_DMA_CH) //DMA2_TRGSEL0
#define CDC_TX_DMA_TRIG_EVT_SRC         MSTR_CAT3(EVT_SRC_USART,CDC_USART_NUM,_TI)
#define CDC_TX_DMA_TC_INT_MSK           (1U << ( CDC_TX_DMA_CH + DMA_INTMASK1_MSKTC_POS ))
#define CDC_TX_DMA_TC_FLAG              (1U << ( CDC_TX_DMA_CH + DMA_INTSTAT1_TC_POS ))
#define CDC_TX_DMA_TRANS_STATUS         MSTR_CAT2(DMA_CHSTAT_CHACT_,CDC_TX_DMA_CH)
//DMA RX Interrupt
#define CDC_TX_DMA_TC_IRQsn             INT003_IRQn
#define CDC_TX_DMA_IRQn_Handler         IRQ003_Handler
#define CDC_TX_DMA_TC_INT_SRC           MSTR_CAT4(INT_SRC_DMA,CDC_TX_DMA_NUM,_TC,CDC_TX_DMA_CH)

//GPIO for UART
//UART_TX
#define CDC_UART_TX_PORT                GPIO_PORT_B
#define CDC_UART_TX_PIN_Bits            01
#define CDC_UART_TX_PIN                 (0x0001U << CDC_UART_TX_PIN_Bits)

//UART_XRX
#define CDC_UART_RX_PORT                GPIO_PORT_A
#define CDC_UART_RX_PIN_Bits            10
#define CDC_UART_RX_PIN                 (0x0001U << CDC_UART_RX_PIN_Bits)

//UART_CTS
#define CDC_UART_CTS_PORT               GPIO_PORT_A
#define CDC_UART_CTS_PIN_Bits           0
#define CDC_UART_CTS_PIN                (0x0001U << CDC_UART_CTS_PIN_Bits)
//UART_RTS
#define CDC_UART_RTS_PORT               GPIO_PORT_A
#define CDC_UART_RTS_PIN_Bits           1
#define CDC_UART_RTS_PIN                (0x0001U << CDC_UART_RTS_PIN_Bits)


#define BUFFER_SIZE                     (4096)
#define RX_OVRF_MSG                     "<DAPLink:Overflow>\r\n"
#define RX_OVRF_MSG_SIZE                (sizeof(RX_OVRF_MSG) - 1)
circ_buf_t read_buffer;
uint8_t read_buffer_data[BUFFER_SIZE];


static UART_Configuration configuration = {
    .Baudrate = 115200,
    .DataBits = UART_DATA_BITS_8,
    .Parity = UART_PARITY_NONE,
    .StopBits = UART_STOP_BITS_1,
    .FlowControl = UART_FLOW_CONTROL_NONE,
};

extern uint32_t SystemCoreClock;

//USART_DMA_RX buffer
#define UARTRX_DMA_BUFFER_SIZE           (512) //Must small 1024
static uint8_t cdc_uart_rx_buf[UARTRX_DMA_BUFFER_SIZE];
static uint16_t cdc_uart_rx_rptr=0;

#define UARTRX_LLI_DMA_SZIE 	         (64)
#define UARTRX_LLI_DMA_NUM               (UARTRX_DMA_BUFFER_SIZE/UARTRX_LLI_DMA_SZIE + (UARTRX_DMA_BUFFER_SIZE % UARTRX_LLI_DMA_SZIE ? 1 : 0 ))
static stc_dma_llp_descriptor_t stcLlpDesc[UARTRX_LLI_DMA_NUM];

//USART_DMA_TX buffer
#define UARTTX_DMA_BUFFER_SIZE           (512) //Must small 1024
static uint8_t cdc_uart_tx_buf1[UARTTX_DMA_BUFFER_SIZE];
static uint8_t cdc_uart_tx_buf2[UARTTX_DMA_BUFFER_SIZE];
static uint8_t * cdc_uart_tx_buf = cdc_uart_tx_buf1;
static uint16_t cdc_uart_tx_wptr=0;

static uint8_t uart_is_initialzed=0;



void uart_rx_dma_fulsh(void);
void uart_tx_dma_fulsh(void);

void UART_TimeOout_TMR0_Config(uint16_t u16TimeoutBits);


static void clear_buffers(void)
{
    circ_buf_init(&read_buffer, read_buffer_data, BUFFER_SIZE);
    //cdc_uart_rx_rptr=0;

    cdc_uart_tx_wptr=0;
    cdc_uart_tx_buf = cdc_uart_tx_buf1;
}


/**
 * @brief  Set USART baudrate.
 * @param  [in] USARTx                  Pointer to USART instance register base
 *         This parameter can be one of the following values:
 *           @arg CM_USARTx:            USART unit instance register base
 * @param  [in] u32Baudrate             UART baudrate
 * @retval int32_t:
 *           - LL_OK:                   Set successfully.
 *           - LL_ERR_INVD_PARAM:       Set unsuccessfully.
 * @note The function uses fraction division to ensure baudrate accuracy if USART unit supports baudrate fraction division.
 */
int32_t USART_SetBaudrate(CM_USART_TypeDef *USARTx, uint32_t u32Baudrate)
{
    /* uart mode */
    uint8_t OVER8;
    uint32_t B_OVER;
    uint32_t C;
    uint32_t C_Integer;
    uint64_t u64Temp;
    uint32_t DIV_Integer;
    uint32_t DIV_IntegerMod;
    uint32_t DIV_Fraction=0xFFUL;

    /* Get USART clock frequency */
    C = SystemCoreClock >> (READ_REG32_BIT(CM_CMU->SCFGR, CMU_SCFGR_PCLK1S) >> CMU_SCFGR_PCLK1S_POS);

    if ((C > 0UL) && (u32Baudrate > 0UL)) {
        OVER8 = READ_REG32_BIT(USARTx->CR1, USART_CR1_OVER8) >> USART_CR1_OVER8_POS;
        /* UART mode baudrate integer calculation formula:      */
        /*      B = C / (8 * (2 - OVER8) * (DIV_Integer + 1))   */
        /*      DIV_Integer = (C / (B * 8 * (2 - OVER8))) - 1   */
        B_OVER = u32Baudrate * 8UL * (2UL - OVER8);

        for(uint8_t k=0; k<4; k++ ) {  //DIV1, DIV4, DIV16, DIV64, 4^(k)
            /* Set prescaler register register: PR */
            CDC_USART->PR = k;
            DIV_Integer = (C / B_OVER ) - 1U;
            if (DIV_Integer <= 0xFF) {
                break;
            }
            C = C >> 2;
        }

        if (DIV_Integer <= 0xFF) {
            DIV_IntegerMod = C % B_OVER;
            if (DIV_IntegerMod) {
                /* UART mode baudrate fraction calculation formula:                                 */
                /*      B = C * (128 + DIV_Fraction) / (8 * (2 - OVER8) * (DIV_Integer + 1) * 256)  */
                /*      DIV_Fraction = (256 * (8 * (2 - OVER8) * (DIV_Integer + 1) * B) / C) - 128  */
                /* C_Integer = (8 * (2 - OVER8) * (DIV_Integer + 1) * B)  */
                C_Integer = B_OVER *(DIV_Integer+1UL);
                /* u64Temp = C_Integer*256 + C/2 */
                u64Temp = C_Integer;
                u64Temp = u64Temp << 8UL; //C_Integer*256 = C×(128+DIV_Fraction)
                u64Temp = u64Temp + (uint64_t)(C >> 1); /*  +(C >> 1) for rounding off */
                DIV_Fraction = (uint32_t)(u64Temp / C) - 128UL;
                if (DIV_Fraction > 0x7F) {
                    DIV_Fraction = 0xFFUL;
                    /* Integer rounding off */
                    DIV_Integer = ((((C * 10UL) / B_OVER) + 5UL) / 10UL) - 1UL; /*  +5UL for rounding off */
                }
            }
        } 

        if ( DIV_Integer <= 0xFF ) {
            /* Set BRR value(integer & fraction) */
            MODIFY_REG32(USARTx->BRR, (USART_BRR_DIV_INTEGER | USART_BRR_DIV_FRACTION), \
                                      (DIV_Fraction | (DIV_Integer << USART_BRR_DIV_INTEGER_POS)));

            if ( DIV_Fraction != 0xFFUL ) {
                /* Enable fraction divider */
                SET_REG32_BIT(USARTx->CR1, USART_CR1_FBME);
            }
            return 1;
        }
    }
    return 0;
}


int32_t uart_initialize(void)
{
    uint32_t u32CR1Value=0, u32CR2Value=0;
    //volatile uint16_t *POSRx;
    volatile uint16_t *PCRx;
    volatile uint16_t *PFSRx;
    volatile uint32_t *DMA_CHCTLx;
    volatile uint32_t *INTC_SELx;

    if( uart_is_initialzed ) { return 1; }

    /* GPIO Peripheral registers write unprotected */
    WRITE_REG16(CM_GPIO->PWPR, GPIO_REG_UNLOCK_KEY);
    /* FCG0 Peripheral registers write unprotected */
    WRITE_REG32(CM_PWC->FCG0PC, PWC_FCG0_REG_UNLOCK_KEY);

    /* Configure USART TX pin. */
    PCRx  = &PCR_REG(CDC_UART_TX_PORT, CDC_UART_TX_PIN_Bits);
    WRITE_REG16(*PCRx, GPIO_PCR_DRV | GPIO_PCR_POUTE);
    PFSRx = &PFSR_REG(CDC_UART_TX_PORT, CDC_UART_TX_PIN_Bits);
    MODIFY_REG16(*PFSRx, GPIO_PFSR_FSEL, GPIO_TXD_FUNCx);
    /* Configure USART RX pin. */
    PCRx  = &PCR_REG(CDC_UART_RX_PORT, CDC_UART_RX_PIN_Bits);
    WRITE_REG16(*PCRx, GPIO_PCR_PUU);
    PFSRx = &PFSR_REG(CDC_UART_RX_PORT, CDC_UART_RX_PIN_Bits);
    MODIFY_REG16(*PFSRx, GPIO_PFSR_FSEL, GPIO_RXD_FUNCx);
    /* Configure USART RTS/CTS pin. */
    PFSRx = &PFSR_REG(CDC_UART_RTS_PORT, CDC_UART_RTS_PIN_Bits);
    MODIFY_REG16(*PFSRx, GPIO_PFSR_FSEL, GPIO_RTS_FUNCx);
    PFSRx = &PFSR_REG(CDC_UART_CTS_PORT, CDC_UART_CTS_PIN_Bits);
    MODIFY_REG16(*PFSRx, GPIO_PFSR_FSEL, GPIO_CTS_FUNCx);

    /* GPIO Peripheral registers write protected */
    WRITE_REG16(CM_GPIO->PWPR, GPIO_REG_LOCK_KEY);

    /* Enable peripheral clock */
    CDC_UART_ENABLE();

    /* Initialize UART */
    // Odd, Even, None Parity
    if(configuration.Parity == UART_PARITY_ODD) {
        u32CR1Value |= USART_CR1_PS | USART_CR1_PCE;
    } else if(configuration.Parity == UART_PARITY_EVEN) {
        u32CR1Value |= USART_CR1_PCE;
        u32CR1Value &= ~USART_CR1_PS;
    } else { //UART_PARITY_NONE
        u32CR1Value &= ~(USART_CR1_PS | USART_CR1_PCE);
    }

    //Only 8 bit support
    u32CR1Value &= ~USART_CR1_M;

    // stop bits
    if(configuration.StopBits == UART_STOP_BITS_2) {
        u32CR2Value |= USART_CR2_STOP;  //Stop_2bit
    } else {
        u32CR2Value &= ~USART_CR2_STOP; //Stop_1bis
    }

    /* Set control register CR1 */
    CDC_USART->CR1 = u32CR1Value;
    /* Set control register CR2 */
    CDC_USART->CR2 = u32CR2Value;
    /* Set control register CR3 */
    CDC_USART->CR3 = 0; //Not hardware flowcontrol

    /* Set baudrate */
    USART_SetBaudrate(CDC_USART, configuration.Baudrate);   

    /* AOS FCG enable */
    CM_PWC->FCG0 &= ~PWC_FCG0_AOS;

    UART_TimeOout_TMR0_Config(USART_TIMEOUT_BITS);

    /* USART_TX DMA FCG enable */
    CDC_TX_DMA_FCG_ENABLE();
    /* USART_TX_DMA, Initialize DMA config structure. Fill each pstcDmaInit with default value */
    /* Source and Dest Address*/
    DMA_CH_REG(CDC_TX_DMA->SAR0, CDC_TX_DMA_CH) = (uint32_t)cdc_uart_tx_buf;
    DMA_CH_REG(CDC_TX_DMA->DAR0, CDC_TX_DMA_CH) = (uint32_t)(&CDC_USART->TDR);
    /* BlockSize and TransCount */
    DMA_CH_REG(CDC_TX_DMA->DTCTL0, CDC_TX_DMA_CH) = ((1UL & DMA_DTCTL_BLKSIZE) | (1UL << DMA_DTCTL_CNT_POS));
    /* DMA_Channel Interrupt Disable, 8Bits , Soucre Address inc, Dst Address fixed */
    DMA_CHCTLx = &DMA_CH_REG(CDC_TX_DMA->CHCTL0, CDC_TX_DMA_CH);
    *DMA_CHCTLx = DMA_CHCTL_IE | DMA_CHCTL_SINC_0;

    /* Set AOS trigger event source : UART_TX empty */
    MODIFY_REG32(CDC_TX_DMA_TRIG_SEL, 0x1FFUL, CDC_TX_DMA_TRIG_EVT_SRC);

    /* USART_RX DMA FCG enable */
    CDC_RX_DMA_FCG_ENABLE();

    /* Initialize DMA Linked List Pointer */
    for( uint8_t k=0; k<UARTRX_LLI_DMA_NUM; k++ )
    {
        stcLlpDesc[k].SARx   = (uint32_t)(&CDC_USART->RDR);
        stcLlpDesc[k].DARx   = (uint32_t)cdc_uart_rx_buf + UARTRX_LLI_DMA_SZIE*k;
        stcLlpDesc[k].CHCTLx = DMA_CHCTL_IE | DMA_CHCTL_LLPEN | DMA_CHCTL_DINC_0;
        if( k == UARTRX_LLI_DMA_NUM-1 ) {
            stcLlpDesc[k].DTCTLx = (1UL & DMA_DTCTL_BLKSIZE) | ((UARTRX_DMA_BUFFER_SIZE-(UARTRX_LLI_DMA_SZIE*k))<<DMA_DTCTL_CNT_POS);
            stcLlpDesc[k].LLPx   = (uint32_t)&stcLlpDesc[0];
        } else {
            stcLlpDesc[k].DTCTLx = (1UL & DMA_DTCTL_BLKSIZE) | (UARTRX_LLI_DMA_SZIE << DMA_DTCTL_CNT_POS);
            stcLlpDesc[k].LLPx   = (uint32_t)&stcLlpDesc[k+1];
        }
    }

    /* USART_RX_DMA, Initialize DMA config structure. Fill each pstcDmaInit with default value */
    /* Source and Dest Address*/
    DMA_CH_REG(CDC_RX_DMA->SAR0, CDC_RX_DMA_CH) = stcLlpDesc[0].SARx;
    DMA_CH_REG(CDC_RX_DMA->DAR0, CDC_RX_DMA_CH) = stcLlpDesc[0].DARx;
    /* BlockSize and TransCount */
    DMA_CH_REG(CDC_RX_DMA->DTCTL0, CDC_RX_DMA_CH) = stcLlpDesc[0].DTCTLx;
    /* DMA_Channel Interrupt Enable, 8Bits , Soucre Address fixed, Dst Address inc , Destination Repeat */
    DMA_CHCTLx = &DMA_CH_REG(CDC_RX_DMA->CHCTL0, CDC_RX_DMA_CH);
    *DMA_CHCTLx = stcLlpDesc[0].CHCTLx;

    /* Set DMA Linked List Pointer Head Addr */
#if (UARTRX_LLI_DMA_NUM > 1)
    DMA_CH_REG(CDC_RX_DMA->LLP0, CDC_RX_DMA_CH) = ((uint32_t)&stcLlpDesc[1])& DMA_LLP_LLP;
#else
    DMA_CH_REG(CDC_RX_DMA->LLP0, CDC_RX_DMA_CH) = ((uint32_t)&stcLlpDesc[0])& DMA_LLP_LLP;
#endif

    /* Set AOS trigger event source : UART_RX not empty */
    MODIFY_REG32(CDC_RX_DMA_TRIG_SEL, 0x1FFUL, CDC_RX_DMA_TRIG_EVT_SRC);

    /* DMA transfer IRQ function config. */
    CLR_REG32_BIT(CDC_RX_DMA->INTMASK1, CDC_RX_DMA_TC_INT_MSK);

    /* DMA channel function Enbale */
    CDC_RX_DMA->CHEN |= (1UL << CDC_RX_DMA_CH) & DMA_CHEN_CHEN;

    /* FCG Peripheral registers write protected */
    WRITE_REG32(CM_PWC->FCG0PC, PWC_FCG0_REG_LOCK_KEY);

    /* INT_SEL000 Register, 0x40051000+0x005C+4*n */
    INTC_SELx = (__IO uint32_t *)(0x4005105C + (4U * (uint32_t)(CDC_RX_DMA_TC_IRQsn)));
    *INTC_SELx = CDC_RX_DMA_TC_INT_SRC;
    /* Clear Pending */
    NVIC_ClearPendingIRQ(CDC_RX_DMA_TC_IRQsn);
    /* Set priority */
    /* Set CDC_RX_DMA_TC_IRQsn priority, Group Priority[3:0], SubPriority None */
    NVIC_SetPriority(CDC_RX_DMA_TC_IRQsn, 3U);
    /* Enable NVIC */
    NVIC_EnableIRQ(CDC_RX_DMA_TC_IRQsn);

    /* INT_SEL001 Register, 0x40051000+0x005C+4*n */
    INTC_SELx = (__IO uint32_t *)(0x4005105C + (4U * (uint32_t)(CDC_TX_DMA_TC_IRQsn)));
    *INTC_SELx = CDC_TX_DMA_TC_INT_SRC;
    /* Clear Pending */
    NVIC_ClearPendingIRQ(CDC_TX_DMA_TC_IRQsn);
    /* Set priority */
    /* Set CDC_RX_DMA_TC_IRQsn priority, Group Priority[3:0], SubPriority None */
    NVIC_SetPriority(CDC_TX_DMA_TC_IRQsn, 5U);
    /* Enable NVIC */
    NVIC_EnableIRQ(CDC_TX_DMA_TC_IRQsn);

#if 1
    /* INT_SEL004 Register, 0x40051000+0x005C+4*n */
    INTC_SELx = (__IO uint32_t *)(0x4005105C + (4U * (uint32_t)(CDC_UART_REI_IRQn)));
    *INTC_SELx = CDC_UART_INT_REI_SRC;
    /* Clear Pending */
    NVIC_ClearPendingIRQ(CDC_UART_REI_IRQn);
    /* Set priority */
    /* Set CDC_RX_DMA_TC_IRQsn priority, Group Priority[3:0], SubPriority None */
    NVIC_SetPriority(CDC_UART_REI_IRQn, 6U);
    /* Enable NVIC */
    NVIC_EnableIRQ(CDC_UART_REI_IRQn);
    /* Enable Rx error intterput. */
    CDC_USART->CR1 |= USART_CR1_RIE;
#endif

    /* Global setting, ENABLE DMA1 */
    CDC_TX_DMA->EN = 1UL;
    /* Global setting, ENABLE DMA1 */
    CDC_RX_DMA->EN = 1U;

    /* Clear Error Flag */
    CDC_USART->CR1 |= USART_CR1_CPE | USART_CR1_CFE | USART_CR1_CORE;
    /* Enable UART TX/RX function */
    CDC_USART->CR1 |= USART_CR1_RE;

    uart_is_initialzed=1;
    return 1;
}

int32_t uart_uninitialize(void)
{
    clear_buffers();
    uart_is_initialzed=0;
    return 1;
}

int32_t uart_reset(void)
{
    clear_buffers();
    return 1;
}

int32_t uart_set_configuration(UART_Configuration *config)
{
    uint32_t u32CR1Value, u32CR2Value;

    // Read USART CR1 register
    u32CR1Value = CDC_USART->CR1;
    // Read USART CR2 register
    u32CR2Value = CDC_USART->CR2;

    // parity
    configuration.Parity = config->Parity;
    if(config->Parity == UART_PARITY_ODD) {
        u32CR1Value |= USART_CR1_PS | USART_CR1_PCE;
    } else if(config->Parity == UART_PARITY_EVEN) {
        u32CR1Value |= USART_CR1_PCE;
        u32CR1Value &= ~USART_CR1_PS;
    } else { //UART_PARITY_NONE
        u32CR1Value &= ~(USART_CR1_PS | USART_CR1_PCE);
    }

    //Only 8 bit support
    configuration.DataBits = UART_DATA_BITS_8;

    // stop bits
    configuration.StopBits = config->StopBits;
    if(config->StopBits == UART_STOP_BITS_2) {
        u32CR2Value |= USART_CR2_STOP;  //Stop_2bit
    } else {
        u32CR2Value &= ~USART_CR2_STOP; //Stop_1bis
    }

    configuration.FlowControl = UART_FLOW_CONTROL_NONE;
    
    // Disable uart and Tx/Rx functions
    CDC_USART->CR1 &= ~(USART_CR1_RE | USART_CR1_TE);

    clear_buffers();

    /* Set baudrate */
    configuration.Baudrate = config->Baudrate;
    USART_SetBaudrate(CDC_USART, configuration.Baudrate);  

    CDC_USART->CR1 = u32CR1Value;
    CDC_USART->CR2 = u32CR2Value;

    /* Clear Error Flag */
    CDC_USART->CR1 |= USART_CR1_CPE | USART_CR1_CFE | USART_CR1_CORE;
    // Enable uart Rx functions
    CDC_USART->CR1 |= USART_CR1_RE;

    return 1;
}

int32_t uart_get_configuration(UART_Configuration *config)
{
    config->Baudrate = configuration.Baudrate;
    config->DataBits = configuration.DataBits;
    config->Parity   = configuration.Parity;
    config->StopBits = configuration.StopBits;
    config->FlowControl = UART_FLOW_CONTROL_NONE;

    return 1;
}

//daplink cdc call funtion, set uart linecoding
void uart_set_control_line_state(uint16_t ctrl_bmp)
{

}

//daplink cdc call funtion, get tx buffer free space
int32_t uart_write_free(void)
{
    return UARTTX_DMA_BUFFER_SIZE - cdc_uart_tx_wptr;
}

//daplink cdc call funtion. write to send buffer
int32_t uart_write_data(uint8_t *data, uint16_t size)
{
    uint16_t remain_bytes = UARTTX_DMA_BUFFER_SIZE - cdc_uart_tx_wptr;
    size = size > remain_bytes ? remain_bytes : size;
    memcpy(cdc_uart_tx_buf + cdc_uart_tx_wptr, data, size);
    cdc_uart_tx_wptr = cdc_uart_tx_wptr + size;
    uart_tx_dma_fulsh();
    return size;
}

void uart_tx_dma_fulsh(void)
{
    if( (CDC_TX_DMA->CHEN & (1UL << CDC_TX_DMA_CH)) == 0 && cdc_uart_tx_wptr > 0 ) { //Channel IDLE
        CDC_USART->CR1 &= ~USART_CR1_TE;
        /* DMA Source Address */
        DMA_CH_REG(CDC_TX_DMA->SAR0, CDC_TX_DMA_CH) = (uint32_t)cdc_uart_tx_buf;
        /* BlockSize and TransCount */
        DMA_CH_REG(CDC_TX_DMA->DTCTL0, CDC_TX_DMA_CH) = ((1UL & DMA_DTCTL_BLKSIZE) | (cdc_uart_tx_wptr << DMA_DTCTL_CNT_POS));
        cdc_uart_tx_wptr = 0;
        //Start DMA TX
        /* DMA channel function Enbale */
        CDC_TX_DMA->CHEN |= (1UL << CDC_TX_DMA_CH) & DMA_CHEN_CHEN;
        /* Triger DMA TX */
        CDC_USART->CR1 |= USART_CR1_TE;

        if( cdc_uart_tx_buf == cdc_uart_tx_buf1 ) {
            cdc_uart_tx_buf = cdc_uart_tx_buf2;
        } else {
            cdc_uart_tx_buf = cdc_uart_tx_buf1;            
        }
    }
}

//daplink cdc call funtion, read data rx circle buffer 
int32_t uart_read_data(uint8_t *data, uint16_t size)
{
    return circ_buf_read(&read_buffer, data, size);
}

void uart_rx_dma_fulsh(void)
{
    uint32_t cdc_uart_rx_wptr;
    uint16_t len;
    uint32_t free = circ_buf_count_free(&read_buffer); /* Read DMA rx buffer data to circle buffer */

    if (free > RX_OVRF_MSG_SIZE) {
        cdc_uart_rx_wptr = DMA_CH_REG(CDC_RX_DMA->MONDAR0, CDC_RX_DMA_CH);
        cdc_uart_rx_wptr = cdc_uart_rx_wptr - (uint32_t)cdc_uart_rx_buf;

        if( cdc_uart_rx_wptr > cdc_uart_rx_rptr ) {
            len = cdc_uart_rx_wptr - cdc_uart_rx_rptr;
            len = circ_buf_write(&read_buffer, cdc_uart_rx_buf + cdc_uart_rx_rptr, len);
            cdc_uart_rx_rptr = ( cdc_uart_rx_rptr + len ) % UARTRX_DMA_BUFFER_SIZE;
        } else if( cdc_uart_rx_wptr < cdc_uart_rx_rptr ) {
            len = UARTRX_DMA_BUFFER_SIZE - cdc_uart_rx_rptr;
            len = circ_buf_write(&read_buffer, cdc_uart_rx_buf + cdc_uart_rx_rptr, len);
            cdc_uart_rx_rptr = ( cdc_uart_rx_rptr + len ) % UARTRX_DMA_BUFFER_SIZE;
            if( cdc_uart_rx_wptr > cdc_uart_rx_rptr ) {
                len = circ_buf_write(&read_buffer, cdc_uart_rx_buf, cdc_uart_rx_wptr);
                cdc_uart_rx_rptr = ( cdc_uart_rx_rptr + len ) % UARTRX_DMA_BUFFER_SIZE;
            }
        }
    } else { //OverFlow buffer or Drop character
        circ_buf_write(&read_buffer, (uint8_t*)RX_OVRF_MSG, RX_OVRF_MSG_SIZE);
    }
}

void CDC_RX_DMA_IRQn_Handler(void)
{
    CDC_RX_DMA->INTCLR1 = CDC_RX_DMA_TC_FLAG;
    uart_rx_dma_fulsh();
}

void CDC_TX_DMA_IRQn_Handler(void)
{
    CDC_TX_DMA->INTCLR1 = CDC_TX_DMA_TC_FLAG;
    uart_tx_dma_fulsh();
}

void CDC_UART_RTO_IRQn_Handler(void) 
{
    uint32_t u32ClrMask;
    uint32_t u32SetMask;

    uart_rx_dma_fulsh();

    /* Stop timeout timer. */
    /* Set: TMR0_BCONR.SYNCLKA<B>=1, TMR0_BCONR.SYNSA<B>=0 */
    u32ClrMask = (TMR0_BCONR_SYNCLKA | TMR0_BCONR_SYNSA) << ( RXTO_TMR0_CH << 4U );
    u32SetMask = TMR0_BCONR_SYNCLKA << ( RXTO_TMR0_CH << 4U );
    MODIFY_REG32(RXTO_TMR0_BCONR, u32ClrMask, u32SetMask);

    /* Set: TMR0_BCONR.CSTA<B>=0, TMR0_BCONR.SYNCLKA<B>=0, TMR0_BCONR.SYNSA<B>=1 */
    u32ClrMask = (TMR0_BCONR_SYNCLKA | TMR0_BCONR_SYNSA | TMR0_BCONR_CSTA) << ( RXTO_TMR0_CH << 4U );
    u32SetMask = TMR0_BCONR_SYNSA << ( RXTO_TMR0_CH << 4U );
    MODIFY_REG32(RXTO_TMR0_BCONR, u32ClrMask, u32SetMask);

    /* Clear UART_RX Timeout flags */
    CDC_USART->CR1 |= USART_CR1_CRTOF;
}

void CDC_UART_REI_IRQn_Handler(void) {
    /* Clear Error Flag */
    CDC_USART->CR1 |= USART_CR1_CPE | USART_CR1_CFE | USART_CR1_CORE;    
}


/**
 * @brief  Configure TMR0.
 * @param  [in] u16TimeoutBits:         Timeout bits
 * @retval None
 */
void UART_TimeOout_TMR0_Config(uint16_t u16TimeoutBits)
{
    volatile uint32_t *INTC_SELx;

    /* Clocks output to USATRTn_CK */
    CDC_USART->CR2 |= USART_CR2_CLKC_0;
    CDC_USART->CR2 &= ~USART_CR2_CLKC_1;

    /* Initialize UART Timeout Timer */
    RXTO_TMR0_FCG_ENABLE();

    #define TIM0_CK_DIV  3U  //Clock divider=2^3=8

    /* TIMR0 Counter vaule register */
    RXTO_TMR0_CNTxR = 0UL;

    /* TIMR0 Counter threshold register */
#if (TIM0_CK_DIV==0) //DIV1, CLK/1
    RXTO_TMR0_CMPxR = ((u16TimeoutBits + ( 1 << TIM0_CK_DIV ) - 1U) / ( 1 << TIM0_CK_DIV )) - 7;
#elif (TIM0_CK_DIV==1) //DIV2, CLK/2
    RXTO_TMR0_CMPxR = ((u16TimeoutBits + ( 1 << TIM0_CK_DIV ) - 1U) / ( 1 << TIM0_CK_DIV )) - 5;
#elif (TIM0_CK_DIV>=2) && (TIM0_CK_DIV<=4) //CLK/4, CLK/8, CLK/16
    RXTO_TMR0_CMPxR = ((u16TimeoutBits + ( 1 << TIM0_CK_DIV ) - 1U) / ( 1 << TIM0_CK_DIV )) - 3;
#elif (TIM0_CK_DIV>=5) && (TIM0_CK_DIV<=10) //>1/32, < 1/1024
    RXTO_TMR0_CMPxR = ((u16TimeoutBits + ( 1 << TIM0_CK_DIV ) - 1U) / ( 1 << TIM0_CK_DIV )) - 2;
#else 
    #error "TIM0_CK_DIV invaild, don't support divider!"
#endif

    /* TIMR0 base control register, XTAL32 (Asynchronous clock) , when uart TIMEOUT enable
     * Clocksource is not XTAL32, become UART tikcs.  */
#if RXTO_TMR0_CH
    RXTO_TMR0_BCONR &= 0x0000FFFF;
#else
    RXTO_TMR0_BCONR &= 0xFFFF0000;
#endif
    RXTO_TMR0_BCONR |= ((TMR0_BCONR_ASYNCLKA | TMR0_BCONR_SYNSA) | 
                        (TIM0_CK_DIV  << TMR0_BCONR_CKDIVA_POS) | RXTO_TMR0_FUNC_CMP ) 
                         << ( RXTO_TMR0_CH << 4U );
    
    /* Enable hardware trigger start function. */
    RXTO_TMR0_BCONR |= TMR0_BCONR_HSTAA << ( RXTO_TMR0_CH << 4U );
    /* Enable hardware trigger clear function. */
    RXTO_TMR0_BCONR |= TMR0_BCONR_HCLEA << ( RXTO_TMR0_CH << 4U );

    /* Config UART Timeout interrupt */
    /* INT_SEL003 Register, 0x40051000+0x005C+4*n = 0x40051068 */
    INTC_SELx = (__IO uint32_t *)(0x4005105C + (4U * (uint32_t)(CDC_UART_RTO_IRQn)));
    *INTC_SELx = CDC_UART_INT_RTO_SRC;
    /* Clear Pending */
    NVIC_ClearPendingIRQ(CDC_UART_RTO_IRQn);
    /* Set priority */
    /* Set CDC_UART_RTO_IRQn priority, Group Priority[3:0], SubPriority None */
    NVIC_SetPriority(CDC_UART_RTO_IRQn, 4U);
    /* Enable NVIC */
    NVIC_EnableIRQ(CDC_UART_RTO_IRQn);

    /* Clear UART Timeout flag */
    CDC_USART->CR1 |= USART_CR1_CRTOF;
    /* UART Timeout interrupt enable */
    CDC_USART->CR1 |= USART_CR1_RTOIE;
    CDC_USART->CR1 |= USART_CR1_RTOE;

    /* Set AOS trigger event source : UART_RX don't empty */
    MODIFY_REG32(TMR0_TRIG_SEL, 0x1FFUL, TMR0_TRIG_EVT_SRC);
}