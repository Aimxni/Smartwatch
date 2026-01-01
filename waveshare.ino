#include <Wire.h>
#include "pin_config.h"


static constexpr uint8_t RTC_ADDR = 0x51;

//Register address for time
static constexpr uint8_t REG_SECONDS = 0x04;
static constexpr uint8_t REG_MINUTES = 0x05;
static constexpr uint8_t REG_HOURS   = 0x06;
static constexpr uint8_t REG_DAYS    = 0x07;
static constexpr uint8_t REG_WEEKDAYS = 0x08;
static constexpr uint8_t REG_MONTHS = 0x09;
static constexpr uint8_t REG_YEARS = 0x0A;

struct DateTime{
  uint16_t year;
  uint8_t month;
  uint8_t day;
  uint8_t hour;
  uint8_t minute;
  uint8_t second;
};

//helper function for converting from BCD to integer and vice versa
static uint8_t bcdToDEC(uint8_t b){
  return (b >> 4) * 10 + (b & 0x0F);
}

static uint8_t DECTobcd(uint8_t d){
  return (d / 10) << 4 | (d % 10);
}

//detect RTC
bool detect_RTC(){
  Wire.beginTransmission(RTC_ADDR);
  return (Wire.endTransmission() == 0);
}

//Read from RTC
bool rtc_read_time(DateTime &t){
  Wire.beginTransmission(RTC_ADDR);
  Wire.write(REG_SECONDS);
  if(Wire.endTransmission(false) != 0) return false;

  if(Wire.requestFrom(RTC_ADDR, (uint8_t)7) != 7) return false;

  uint8_t sec = Wire.read();
  uint8_t minute = Wire.read();
  uint8_t hour = Wire.read();
  uint8_t day = Wire.read();
  uint8_t weekday = Wire.read(); (void)weekday;
  uint8_t month = Wire.read();
  uint8_t year = Wire.read();

  sec &= 0x7F;
  minute &= 0x7F;
  hour  &= 0x3F;
  day &= 0x3F;
  month &= 0x1F;

  t.second = bcdToDEC(sec);
  t.minute = bcdToDEC(minute);
  t.hour = bcdToDEC(hour);
  t.day = bcdToDEC(day);
  t.month = bcdToDEC(month);
  t.year = 2000 + bcdToDEC(year);

  return true;
}

bool check_rtc_valid(const DateTime &t){
  if(t.second > 59 || t.minute > 59 || t.hour > 23) return false;
  if(t.month < 1 || t.month > 12) return false;
  if(t.day < 1 || t.day > 31) return false;
  if(t.year < 2000 || t.year > 2099) return false;

  if (t.year == 2000 && t.month == 1 && t.day == 1 &&
      t.hour == 0 && t.minute == 0 && t.second == 0) {
    return false;
  }
  return true;
}

void format_time(const DateTime &t, char *out, size_t n){
  snprintf(out, n, "%02u:%02u:%02u  %02u-%02u-%04u", t.hour, t.minute, t.second, t.day, t.month, t.year);
}

void display_time(const char *s){
  Serial.println(s);
}
void setup() {
  // put your setup code here, to run once:
  Serial.begin(115200);
  Wire.begin(IIC_SDA, IIC_SCL);
  Wire.setClock(400000);

  if (!detect_RTC()) {
    Serial.println("RTC not found on I2C (0x51).");
    while (1) delay(1000);
  }

  DateTime now;
  if (!rtc_read_time(now)) {
    Serial.println("RTC read failed.");
    while (1) delay(1000);
  }
}
uint32_t last_update_ms = 0;


void loop() {
  // put your main code here, to run repeatedly:
  if (millis() - last_update_ms >= 1000) {
    last_update_ms = millis();

    DateTime now;
    if (rtc_read_time(now)) {
      char buf[40];
      format_time(now, buf, sizeof(buf));
      display_time(buf);
    }
  }
}