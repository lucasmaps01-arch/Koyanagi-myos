#include <stdint.h>
#include "io.h"
#include "rtc.h"

#define CMOS_INDEX 0x70
#define CMOS_DATA  0x71

static uint8_t cmos_read(uint8_t reg) {
    outb(CMOS_INDEX, reg);
    return inb(CMOS_DATA);
}

static uint8_t from_bcd(uint8_t value) {
    return (uint8_t)((value & 0x0F) + ((value >> 4) * 10));
}

void rtc_read(struct rtc_datetime *datetime) {
    uint8_t seconds, seconds_check, minutes, hours, day, month, year, century;
    uint8_t weekday, status_b;
    do {
        while (cmos_read(0x0A) & 0x80) { }
        seconds = cmos_read(0x00);
        minutes = cmos_read(0x02);
        hours = cmos_read(0x04);
        weekday = cmos_read(0x06);
        day = cmos_read(0x07);
        month = cmos_read(0x08);
        year = cmos_read(0x09);
        century = cmos_read(0x32);
        status_b = cmos_read(0x0B);
        seconds_check = cmos_read(0x00);
    } while (seconds != seconds_check);

    int pm = hours & 0x80;
    hours &= 0x7F;
    if (!(status_b & 0x04)) {
        seconds = from_bcd(seconds);
        minutes = from_bcd(minutes);
        hours = from_bcd(hours);
        weekday = from_bcd(weekday);
        day = from_bcd(day);
        month = from_bcd(month);
        year = from_bcd(year);
        century = from_bcd(century);
    }
    if (!(status_b & 0x02)) {
        hours = (uint8_t)(hours % 12);
        if (pm) hours = (uint8_t)(hours + 12);
    }

    datetime->year = century >= 19 && century <= 99
        ? (uint16_t)(century * 100u + year)
        : (uint16_t)(2000u + year);
    datetime->month = month;
    datetime->day = day;
    datetime->weekday = weekday;
    datetime->hour = hours;
    datetime->minute = minutes;
    datetime->second = seconds;
}
