#include <M5EPD.h>
#include <WiFi.h>
#include <time.h>

#include "calendar.h"

#if __has_include("m5paper_calendar_config.h")
#include "m5paper_calendar_config.h"
#else
#define WIFI_SSID ""
#define WIFI_PASSWORD ""
#define TIME_ZONE "JST-9"
#define NTP_SERVER "ntp.nict.jp"
#endif

namespace {
constexpr int screenWidth = 540;
constexpr int clockHeight = 220;
constexpr int calendarHeight = 740;
constexpr uint32_t syncRetryMs = 5 * 60 * 1000UL;
const char *const weekdays[] = {"SUN", "MON", "TUE", "WED", "THU", "FRI", "SAT"};
const char *const months[] = {"JANUARY", "FEBRUARY", "MARCH", "APRIL", "MAY", "JUNE", "JULY", "AUGUST", "SEPTEMBER", "OCTOBER", "NOVEMBER", "DECEMBER"};

M5EPD_Canvas canvas(&M5.EPD);
rtc_date_t displayedDate;
int displayedHour = -1;
int displayedMinute = -1;
bool showingError = false;
uint32_t lastSyncAttempt = 0;

bool validDateTime(const rtc_date_t &date, const rtc_time_t &clock) {
    return date.year >= 2020 && date.year <= 2099 &&
           calendar::weekday(date.year, date.mon, date.day) >= 0 &&
           clock.hour >= 0 && clock.hour < 24 && clock.min >= 0 && clock.min < 60 &&
           clock.sec >= 0 && clock.sec < 60;
}

bool readClock(rtc_date_t &date, rtc_time_t &clock) {
    if (M5.RTC.readReg(0x02) & 0x80) return false;
    rtc_date_t after;
    M5.RTC.getDate(&date);
    M5.RTC.getTime(&clock);
    M5.RTC.getDate(&after);
    if (date.year != after.year || date.mon != after.mon || date.day != after.day) {
        date = after;
        M5.RTC.getTime(&clock);
    }
    return validDateTime(date, clock);
}

bool syncTime() {
    lastSyncAttempt = millis();
    if (WIFI_SSID[0] == '\0') return false;

    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    const uint32_t started = millis();
    while (WiFi.status() != WL_CONNECTED && millis() - started < 15000) delay(100);

    bool synced = false;
    if (WiFi.status() == WL_CONNECTED) {
        configTzTime(TIME_ZONE, NTP_SERVER);
        struct tm now;
        if (getLocalTime(&now, 10000) && now.tm_year + 1900 >= 2020 && now.tm_year + 1900 <= 2099) {
            rtc_date_t date(now.tm_wday, now.tm_mon + 1, now.tm_mday, now.tm_year + 1900);
            rtc_time_t clock(now.tm_hour, now.tm_min, now.tm_sec);
            M5.RTC.setDate(&date);
            M5.RTC.setTime(&clock);
            synced = true;
        }
    }
    WiFi.disconnect(true);
    WiFi.mode(WIFI_OFF);
    return synced;
}

bool beginCanvas(int height) {
    if (canvas.createCanvas(screenWidth, height) == nullptr) {
        Serial.println("Unable to allocate display canvas");
        return false;
    }
    canvas.fillCanvas(0);
    canvas.setTextColor(15);
    canvas.setTextFont(1);
    return true;
}

bool drawClock(const rtc_time_t &clock) {
    if (!beginCanvas(clockHeight)) return false;
    char text[6];
    snprintf(text, sizeof(text), "%02d:%02d", clock.hour, clock.min);
    canvas.setTextSize(12);
    canvas.drawCentreString(text, screenWidth / 2, 48, 1);
    canvas.setTextSize(2);
    canvas.drawCentreString("LOCAL TIME", screenWidth / 2, 166, 1);
    canvas.drawFastHLine(24, 215, 492, 15);
    canvas.pushCanvas(0, 0, UPDATE_MODE_GC16);
    canvas.deleteCanvas();
    return true;
}

bool drawCalendar(const rtc_date_t &date) {
    if (!beginCanvas(calendarHeight)) return false;
    const int weekday = calendar::weekday(date.year, date.mon, date.day);
    char text[32];
    snprintf(text, sizeof(text), "%s  %d", months[date.mon - 1], date.year);
    canvas.setTextSize(4);
    canvas.drawCentreString(text, screenWidth / 2, 34, 1);
    snprintf(text, sizeof(text), "%s  %04d-%02d-%02d", weekdays[weekday], date.year, date.mon, date.day);
    canvas.setTextSize(3);
    canvas.drawCentreString(text, screenWidth / 2, 95, 1);

    constexpr int gridLeft = 18;
    constexpr int columnWidth = 72;
    constexpr int firstRow = 206;
    constexpr int rowHeight = 84;
    canvas.setTextSize(2);
    for (int column = 0; column < 7; ++column) {
        canvas.drawCentreString(weekdays[column], gridLeft + column * columnWidth + columnWidth / 2, 161, 1);
    }
    canvas.drawFastHLine(gridLeft, 190, columnWidth * 7, 15);
    const int offset = calendar::weekday(date.year, date.mon, 1);
    for (int day = 1; day <= calendar::daysInMonth(date.year, date.mon); ++day) {
        const int position = offset + day - 1;
        const int center = gridLeft + (position % 7) * columnWidth + columnWidth / 2;
        const int top = firstRow + (position / 7) * rowHeight;
        if (day == date.day) {
            canvas.fillCircle(center, top + 20, 31, 15);
            canvas.setTextColor(0, 15);
        }
        canvas.setTextSize(4);
        snprintf(text, sizeof(text), "%d", day);
        canvas.drawCentreString(text, center, top + 4, 1);
        canvas.setTextColor(15, 0);
    }
    canvas.pushCanvas(0, clockHeight, UPDATE_MODE_GC16);
    canvas.deleteCanvas();
    return true;
}

void drawError() {
    if (!beginCanvas(clockHeight)) return;
    canvas.setTextSize(3);
    canvas.drawCentreString("TIME NOT SET", screenWidth / 2, 55, 1);
    canvas.setTextSize(2);
    canvas.drawCentreString("Check Wi-Fi and NTP settings", screenWidth / 2, 112, 1);
    canvas.pushCanvas(0, 0, UPDATE_MODE_GC16);
    canvas.deleteCanvas();
    showingError = true;
}

void updateDisplay() {
    rtc_date_t date;
    rtc_time_t clock;
    if (!readClock(date, clock)) {
        if (!showingError) {
            M5.EPD.Clear(true);
            drawError();
            displayedDate = rtc_date_t();
            displayedHour = displayedMinute = -1;
        }
        return;
    }

    const bool dateChanged = date.year != displayedDate.year || date.mon != displayedDate.mon || date.day != displayedDate.day;
    if (dateChanged && drawCalendar(date)) displayedDate = date;
    if ((dateChanged || clock.hour != displayedHour || clock.min != displayedMinute || showingError) && drawClock(clock)) {
        displayedHour = clock.hour;
        displayedMinute = clock.min;
        showingError = false;
    }
}
}

void setup() {
    M5.begin(false, false, true, false, true);
    M5.EPD.SetRotation(90);
    M5.RTC.begin();
    M5.EPD.Clear(true);
    syncTime();
    updateDisplay();
}

void loop() {
    rtc_date_t date;
    rtc_time_t clock;
    if (!readClock(date, clock) && millis() - lastSyncAttempt >= syncRetryMs) syncTime();
    updateDisplay();
    delay(500);
}