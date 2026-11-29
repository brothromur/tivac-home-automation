/*============================================================================
 * uart1.c  -  Interrupt-driven receive, blocking transmit.
 *
 * RECEIVE PATH
 *   HC-05 TXD -> PB0 -> UART1 RX FIFO -> UART1_Handler() -> ring buffer
 *   main loop -> UART1_ReadLine() pulls bytes out and builds one text line.
 *
 *   Why an interrupt + ring buffer?  The hardware FIFO is only 16 bytes.
 *   If the main loop is busy (e.g. sending TEMP) bytes could be lost.
 *   The ISR empties the FIFO immediately into a 128-byte software buffer.
 *
 * TRANSMIT PATH
 *   UART1_SendChar() waits while the TX FIFO is full, then writes DR.
 *
 * BAUD RATE
 *   BRD = SysClk / (16 * baud) = 80e6 / (16*9600) = 520.8333
 *   IBRD = 520,  FBRD = round(0.8333 * 64) = 53
 *===========================================================================*/
#include "tm4c123gh6pm.h"
#include "config.h"
#include "uart1.h"

/* Register bits */
#define UART_FR_TXFF    0x00000020U    /* TX FIFO full                      */
#define UART_FR_RXFE    0x00000010U    /* RX FIFO empty                     */
#define UART_LCRH_WLEN8 0x00000060U    /* 8 data bits                       */
#define UART_LCRH_FEN   0x00000010U    /* enable FIFOs                      */
#define UART_CTL_EN     0x00000001U
#define UART_CTL_TXE    0x00000100U
#define UART_CTL_RXE    0x00000200U
#define UART_INT_RX     0x00000010U    /* RX FIFO level interrupt           */
#define UART_INT_RT     0x00000040U    /* RX timeout interrupt              */
#define UART_DR_ERRORS  0x00000F00U    /* overrun/break/parity/framing      */
#define UART1_IRQ_NUM   6U             /* UART1 vector number - 16          */

/*------------------------------ Ring buffer -------------------------------*/
static volatile uint8_t  s_rxBuf[UART_RX_BUF_SIZE];
static volatile uint32_t s_rxHead = 0;     /* written only by the ISR       */
static volatile uint32_t s_rxTail = 0;     /* written only by main loop     */

static bool RxBuf_Get(char *c)
{
    if (s_rxTail == s_rxHead) {
        return false;                       /* empty                         */
    }
    *c = (char)s_rxBuf[s_rxTail];
    s_rxTail = (s_rxTail + 1U) & (UART_RX_BUF_SIZE - 1U);
    return true;
}

static void RxBuf_Put(uint8_t b)          /* called from the ISR only      */
{
    uint32_t next = (s_rxHead + 1U) & (UART_RX_BUF_SIZE - 1U);
    if (next != s_rxTail) {                 /* drop byte if buffer is full   */
        s_rxBuf[s_rxHead] = b;
        s_rxHead = next;
    }
}

/*------------------------------ Init --------------------------------------*/
void UART1_Init(uint32_t baud)
{
    uint32_t div64;

    /* 1) Clocks for UART1 and GPIO port B, wait until ready */
    SYSCTL_RCGCUART_R |= (1U << 1);
    SYSCTL_RCGCGPIO_R |= (1U << 1);
    while ((SYSCTL_PRUART_R & (1U << 1)) == 0U) { }
    while ((SYSCTL_PRGPIO_R & (1U << 1)) == 0U) { }

    /* 2) Disable UART while configuring */
    UART1_CTL_R &= ~UART_CTL_EN;

    /* 3) Baud rate divisor, rounded to the nearest 1/64:
     *    div64 = SysClk*64 / (16*baud) = SysClk*4 / baud                  */
    div64 = (uint32_t)(((SYS_CLOCK_HZ * 8U) / baud + 1U) / 2U);
    UART1_IBRD_R = div64 >> 6;              /* integer part   (520)         */
    UART1_FBRD_R = div64 & 0x3FU;           /* fraction part  (53)          */

    /* 4) 8 data bits, no parity, 1 stop bit, FIFOs on. Clock = SysClk.     */
    UART1_LCRH_R = UART_LCRH_WLEN8 | UART_LCRH_FEN;  /* writing LCRH latches
                                                        IBRD/FBRD           */
    UART1_CC_R   = 0;

    /* 5) PB0, PB1 -> alternate function U1Rx / U1Tx (PCTL value 1)         */
    GPIO_PORTB_AFSEL_R |=  (BT_RX_PIN | BT_TX_PIN);
    GPIO_PORTB_PCTL_R   = (GPIO_PORTB_PCTL_R & ~0x000000FFU) | 0x00000011U;
    GPIO_PORTB_AMSEL_R &= ~(BT_RX_PIN | BT_TX_PIN);
    GPIO_PORTB_DEN_R   |=  (BT_RX_PIN | BT_TX_PIN);

    /* 8) Enable UART, TX and RX */
    UART1_CTL_R |= UART_CTL_EN | UART_CTL_TXE | UART_CTL_RXE;
}

/*------------------------------ ISR ---------------------------------------*/
void UART1_Handler(void)
{
    uint32_t data;

    UART1_ICR_R = UART_INT_RX | UART_INT_RT;         /* acknowledge         */

    while ((UART1_FR_R & UART_FR_RXFE) == 0U) {      /* drain the FIFO      */
        data = UART1_DR_R;
        if ((data & UART_DR_ERRORS) == 0U) {         /* ignore bad bytes    */
            RxBuf_Put((uint8_t)(data & 0xFFU));
        }
    }
}

/*------------------------------ Transmit ----------------------------------*/
void UART1_SendChar(char c)
{
    while ((UART1_FR_R & UART_FR_TXFF) != 0U) { }    /* wait for space      */
    UART1_DR_R = (uint32_t)(uint8_t)c;
}

void UART1_SendString(const char *s)
{
    while (*s != '\0') {
        UART1_SendChar(*s++);
    }
}

void UART1_SendLine(const char *s)
{
    UART1_SendString(s);
    UART1_SendChar('\n');
}

/*------------------------------ Line reader -------------------------------*/
/* Collects characters until '\n' or '\r'. Handles "\r\n" from phone apps
 * (the empty line between them is ignored). Lines longer than maxLen-1 are
 * thrown away completely so a garbage line cannot be misread as a command. */
static char     s_line[LINE_MAX_LEN];
static uint32_t s_lineLen  = 0;
static bool     s_overflow = false;

bool UART1_ReadLine(char *line, uint32_t maxLen)
{
    uint32_t i;

    while ((UART1_FR_R & UART_FR_RXFE) == 0U) {
        uint32_t data = UART1_DR_R;
        char c;

        if ((data & UART_DR_ERRORS) != 0U) {
            continue;
        }
        c = (char)(data & 0xFFU);

        if ((c == '\n') || (c == '\r')) {
            bool ok = (!s_overflow) && (s_lineLen > 0U) && (s_lineLen < maxLen);
            if (ok) {
                for (i = 0; i < s_lineLen; i++) {
                    line[i] = s_line[i];
                }
                line[s_lineLen] = '\0';
            }
            s_lineLen  = 0;
            s_overflow = false;
            if (ok) {
                return true;
            }
        } else if (s_lineLen < (LINE_MAX_LEN - 1U)) {
            s_line[s_lineLen++] = c;
        } else {
            s_overflow = true;
        }
    }
    return false;
}
