/*============================================================================
 * protocol.c  -  Parses commands from the app and builds the replies.
 *
 * Every command that is understood is answered with  ACK:<command>.
 * A command that is not understood is answered with  ERR:<command>
 * (not required by the spec, but it makes debugging with a terminal easy).
 *
 * Commands are made upper-case and trimmed first, so " lamp:1 " also works.
 *
 * No sprintf / no float: numbers are converted by small helper functions,
 * which keeps the code small and predictable.
 *===========================================================================*/
#include <stdbool.h>
#include "config.h"
#include "protocol.h"
#include "uart1.h"
#include "relay.h"
#include "door.h"
#include "alarm.h"

static int32_t s_lastTempTenths = 0;

/*=========================== Small string helpers ==========================*/

static bool StartsWith(const char *s, const char *prefix)
{
    while (*prefix != '\0') {
        if (*s++ != *prefix++) {
            return false;
        }
    }
    return true;
}

static bool Equals(const char *a, const char *b)
{
    while ((*a != '\0') && (*a == *b)) {
        a++;
        b++;
    }
    return (*a == *b);
}

/* Upper-case in place and remove leading / trailing spaces.
 * Returns a pointer to the first non-space character.                      */
static char *Normalize(char *s)
{
    char *start;
    char *end;
    char *p;

    while ((*s == ' ') || (*s == '\t')) {
        s++;
    }
    start = s;
    end   = s;
    for (p = s; *p != '\0'; p++) {
        if ((*p >= 'a') && (*p <= 'z')) {
            *p = (char)(*p - 'a' + 'A');
        }
        if ((*p != ' ') && (*p != '\t')) {
            end = p + 1;
        }
    }
    *end = '\0';
    return start;
}

/* Parses an optional '-' and 1..6 digits. Whole string must be a number. */
static bool ParseInt(const char *s, int32_t *out)
{
    bool     neg = false;
    int32_t  value = 0;
    uint32_t digits = 0;

    if (*s == '-') {
        neg = true;
        s++;
    } else if (*s == '+') {
        s++;
    }
    while ((*s >= '0') && (*s <= '9')) {
        if (digits >= 6U) {
            return false;                       /* too long                */
        }
        value = (value * 10) + (int32_t)(*s - '0');
        digits++;
        s++;
    }
    if ((digits == 0U) || (*s != '\0')) {
        return false;                           /* empty or junk after     */
    }
    *out = neg ? -value : value;
    return true;
}

/* Appends a (possibly negative) integer, returns pointer to the new end.   */
static char *AppendInt(char *dst, int32_t value)
{
    char     tmp[11];
    uint32_t n;
    uint32_t len = 0;

    if (value < 0) {
        *dst++ = '-';
        n = (uint32_t)(-value);
    } else {
        n = (uint32_t)value;
    }
    do {
        tmp[len++] = (char)('0' + (n % 10U));
        n /= 10U;
    } while (n != 0U);
    while (len > 0U) {
        *dst++ = tmp[--len];
    }
    *dst = '\0';
    return dst;
}

static char *AppendStr(char *dst, const char *src)
{
    while (*src != '\0') {
        *dst++ = *src++;
    }
    *dst = '\0';
    return dst;
}

/* 275 -> "27.5",  -5 -> "-0.5",  300 -> "30.0" */
static char *AppendTenths(char *dst, int32_t tenths)
{
    uint32_t mag;

    if (tenths < 0) {
        *dst++ = '-';
        mag = (uint32_t)(-tenths);
    } else {
        mag = (uint32_t)tenths;
    }
    dst = AppendInt(dst, (int32_t)(mag / 10U));
    *dst++ = '.';
    *dst++ = (char)('0' + (mag % 10U));
    *dst   = '\0';
    return dst;
}

static void SendAck(const char *cmd)
{
    UART1_SendString("ACK:");
    UART1_SendLine(cmd);
}

static void SendErr(const char *cmd)
{
    UART1_SendString("ERR:");
    UART1_SendLine(cmd);
}

/*=========================== Messages board -> app ========================*/

void Protocol_SetLastTemp(int32_t tempTenthsC)
{
    s_lastTempTenths = tempTenthsC;
}

int32_t Protocol_GetLastTemp(void)
{
    return s_lastTempTenths;
}

void Protocol_SendTemp(int32_t tempTenthsC)
{
    char buf[20];
    char *p = AppendStr(buf, "TEMP:");
    (void)AppendTenths(p, tempTenthsC);
    UART1_SendLine(buf);
}

void Protocol_SendDoor(void)
{
    UART1_SendLine(Door_IsOpen() ? "DOOR:OPEN" : "DOOR:CLOSED");
}

void Protocol_SendAlarm(void)
{
    UART1_SendLine(Alarm_IsActive() ? "ALARM:1" : "ALARM:0");
}

/* STATUS? reply: one line per item, each in the same KEY:VALUE format the
 * app already understands, so the app can reuse its normal parser.        */
void Protocol_SendStatus(void)
{
    char buf[20];

    UART1_SendLine(Relay_Get(RELAY_LAMP) ? "LAMP:1" : "LAMP:0");
    UART1_SendLine(Relay_Get(RELAY_PLUG) ? "PLUG:1" : "PLUG:0");
    Protocol_SendDoor();
    Protocol_SendTemp(s_lastTempTenths);
    Protocol_SendAlarm();
    (void)AppendInt(AppendStr(buf, "LIMIT:"), Alarm_GetLimit());
    UART1_SendLine(buf);
}

/*=========================== Commands app -> board ========================*/

/* "LAMP:1" / "PLUG:0" -> relay */
static bool HandleRelayCmd(const char *value, Relay_t relay)
{
    if (Equals(value, "1")) {
        Relay_Set(relay, true);
        return true;
    }
    if (Equals(value, "0")) {
        Relay_Set(relay, false);
        return true;
    }
    return false;
}

static bool HandleLimitCmd(const char *value)
{
    int32_t limit;

    if (!ParseInt(value, &limit)) {
        return false;
    }
    Alarm_SetLimit(limit);
    return true;
}

void Protocol_HandleLine(char *line)
{
    char *cmd = Normalize(line);
    bool  ok  = false;
    bool  recheckAlarm = false;

    if (*cmd == '\0') {
        return;                                     /* blank line          */
    }

    if (StartsWith(cmd, "LAMP:")) {
        ok = HandleRelayCmd(cmd + 5, RELAY_LAMP);
    } else if (StartsWith(cmd, "PLUG:")) {
        ok = HandleRelayCmd(cmd + 5, RELAY_PLUG);
    } else if (StartsWith(cmd, "LIMIT:")) {
        ok = HandleLimitCmd(cmd + 6);
        recheckAlarm = ok;
    } else if (Equals(cmd, "STATUS?")) {
        SendAck(cmd);
        Protocol_SendStatus();
        return;
    } else {
        ok = false;
    }

    if (ok) {
        SendAck(cmd);
    } else {
        SendErr(cmd);
    }

    /* New limit: compare the last temperature right away, so the alarm
     * reacts immediately instead of waiting up to 1 s for the next TEMP.  */
    if (recheckAlarm && Alarm_Update(s_lastTempTenths)) {
        Protocol_SendAlarm();
    }
}
