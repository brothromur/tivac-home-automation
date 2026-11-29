/*============================================================================
 * config.h  -  Every setting of the project in one place
 *
 * CSE322 / CSE411s  -  Home Appliances Control  (TM4C123GH6PM)
 *
 * If something behaves "inverted" on your hardware (relay ON when it should
 * be OFF, door OPEN when it is closed), you only change a line HERE.
 *===========================================================================*/
#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include <stdbool.h>

/*---------------------------- System clock --------------------------------*/
/* clock.c sets the PLL to 80 MHz from the 16 MHz crystal on the LaunchPad.  */
#define SYS_CLOCK_HZ        80000000UL

/*---------------------------- Bluetooth (UART1) ---------------------------*/
#define BT_BAUD_RATE        9600UL      /* HC-05 default data-mode baud     */
#define UART_RX_BUF_SIZE    128U        /* ring buffer, MUST be power of 2  */
#define LINE_MAX_LEN        32U         /* longest command line we accept   */

/*---------------------------- Pin map (from the project PDF) --------------*/
/* Port A */
#define LAMP_PIN            (1U << 2)   /* PA2 -> lamp relay IN             */
#define PLUG_PIN            (1U << 3)   /* PA3 -> plug relay IN             */
#define DOOR_PIN            (1U << 4)   /* PA4 <- door switch (other to GND)*/
/* Port E */
#define LM35_PIN            (1U << 3)   /* PE3 = AIN0                       */
/* Port B */
#define BT_RX_PIN           (1U << 0)   /* PB0 = U1Rx  <- HC-05 TXD         */
#define BT_TX_PIN           (1U << 1)   /* PB1 = U1Tx  -> HC-05 RXD         */

/*---------------------------- Relay module polarity -----------------------*/
/* Most blue 2-channel "SRD-05VDC-SL-C" modules are ACTIVE LOW:
 *     IN = 0 V  -> relay ON,   IN = high -> relay OFF.
 * With RELAY_ACTIVE_LOW = 1 the pins are also put in OPEN-DRAIN mode, so for
 * "OFF" the pin floats and the module's own pull-up (to its 5 V) turns the
 * opto-coupler fully off. This avoids the classic "relay never turns off
 * because 3.3 V is not high enough" problem.
 * If your module is ACTIVE HIGH (IN = high -> ON), set this to 0.          */
#define RELAY_ACTIVE_LOW    1

/*---------------------------- Door switch ---------------------------------*/
/* Reed switch wired PA4 -> switch -> GND, internal pull-up enabled.
 *   magnet near (door closed)  -> switch closed -> PA4 = 0
 *   magnet away (door open)    -> switch open   -> PA4 = 1 (pull-up)
 * If your sensor is the opposite type, set DOOR_OPEN_LEVEL to 0.           */
#define DOOR_OPEN_LEVEL     1
#define DOOR_DEBOUNCE_MS    50U         /* must be stable this long         */
#define DOOR_SAMPLE_MS      5U          /* how often the pin is sampled     */

/*---------------------------- Temperature ---------------------------------*/
#define TEMP_PERIOD_MS      1000U       /* send TEMP:xx.x every second      */
#define ADC_VREF_MV         3300U       /* ADC full scale = 3.3 V           */
#define ADC_MAX_COUNT       4095U       /* 12-bit ADC                       */
#define TEMP_SW_AVERAGE     8U          /* extra software averaging         */
#define DEFAULT_LIMIT_C     30          /* limit used until the app sets one*/

#endif /* CONFIG_H */
