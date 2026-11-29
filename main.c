/*============================================================================
 * main.c  -  Home Appliances Control  (CSE322 / CSE411s, Fall 2026)
 * Board   :  TM4C123GH6PM LaunchPad
 *
 * Pin map (fixed by the project description)
 *   PA2  -> lamp relay IN          PB0 <- HC-05 TXD  (U1Rx)
 *   PA3  -> plug relay IN          PB1 -> HC-05 RXD  (U1Tx)
 *   PA4  <- door switch (to GND)   PE3 <- LM35 OUT   (AIN0)
 *
 * Program structure ("super-loop" + two small interrupts)
 *   SysTick ISR : counts milliseconds
 *   UART1 ISR   : moves received bytes into a ring buffer
 *   main loop   : 1) handle any complete command line from the app
 *                 2) debounce the door, send DOOR:xxx on change
 *                 3) every 1 s: read LM35, send TEMP:xx.x, update ALARM
 *===========================================================================*/
#include "config.h"
#include "cpu.h"
#include "clock.h"
#include "systick.h"
#include "uart1.h"
#include "relay.h"
#include "door.h"
#include "temp_sensor.h"
#include "alarm.h"
#include "protocol.h"

/*----------------------------- Prototypes ---------------------------------*/
static void System_Init(void);
static void Task_Commands(void);
static void Task_Door(uint32_t nowMs);
static void Task_Temperature(uint32_t nowMs);

static uint32_t s_lastTempMs = 0;

/*----------------------------- main ---------------------------------------*/
int main(void)
{
    System_Init();

    for (;;) {
        uint32_t now = Millis();

        Task_Commands();
        Task_Door(now);
        Task_Temperature(now);
    }
}

/*----------------------------- Initialisation -----------------------------*/
static void System_Init(void)
{
    int32_t t;

    CPU_DISABLE_IRQ();

    Clock_Init80MHz();          /* must be first: everything uses the clock */
    Relay_Init();               /* relays OFF as early as possible          */
    Door_Init();
    Temp_Init();
    Alarm_Init(DEFAULT_LIMIT_C);
    UART1_Init(BT_BAUD_RATE);
    SysTick_Init1ms();

    CPU_ENABLE_IRQ();

    /* First temperature reading, so STATUS? / LIMIT have a real value      */
    t = Temp_ReadTenthsC();
    Protocol_SetLastTemp(t);
    (void)Alarm_Update(t);

    /* Tell the app the initial state (ignored if nobody is connected yet)  */
    Protocol_SendDoor();
    Protocol_SendAlarm();

    s_lastTempMs = Millis();
}

/*----------------------------- Task 1: commands ---------------------------*/
static void Task_Commands(void)
{
    char line[LINE_MAX_LEN];

    /* Handle every complete line that is waiting */
    while (UART1_ReadLine(line, sizeof(line))) {
        Protocol_HandleLine(line);
    }
}

/*----------------------------- Task 2: door -------------------------------*/
static void Task_Door(uint32_t nowMs)
{
    if (Door_Update(nowMs)) {
        Protocol_SendDoor();    /* app stamps it with the phone's clock     */
    }
}

/*----------------------------- Task 3: temperature ------------------------*/
static void Task_Temperature(uint32_t nowMs)
{
    int32_t t;

    if ((nowMs - s_lastTempMs) < TEMP_PERIOD_MS) {
        return;
    }
    s_lastTempMs += TEMP_PERIOD_MS;           /* fixed rate, no drift       */

    t = Temp_ReadTenthsC();
    Protocol_SetLastTemp(t);
    Protocol_SendTemp(t);

    if (Alarm_Update(t)) {
        Protocol_SendAlarm();                 /* only when it changes       */
    }
}
