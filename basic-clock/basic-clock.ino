#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
#include <WiFi.h>
#include <sntp.h>
#include <time.h>

#define R1 25
#define G1 26
#define B1 27
#define R2 14
#define G2 12
#define B2 13

#define ADDR_A 23
#define ADDR_B 19
#define ADDR_C 5
#define ADDR_D 17
#define ADDR_E -1

#define CLK 16
#define LAT 4
#define OE 15

HUB75_I2S_CFG mxconfig(/* w= */ 64, /*h= */ 32, /* chain= */ 1,
                       {R1, G1, B1, R2, G2, B2, ADDR_A, ADDR_B, ADDR_C, ADDR_D,
                        ADDR_E, LAT, OE, CLK},
                       HUB75_I2S_CFG::SHIFTREG, HUB75_I2S_CFG::TYPE138,
                       /* doublebuffer= */ false,
                       /* i2sspeed= */ HUB75_I2S_CFG::HZ_8M,
                       /* latblank= */ 2, /* clockphase= */ false,
                       /* min_refresh_rate= */ 60,
                       /* color_depth_bits= */ 8);

MatrixPanel_I2S_DMA matrix(mxconfig);

/**
 * WiFi setup
 */
#include "wifi_info.h"

/**
 * NTP server and timezone setup
 */
const char* ntpServer = "north-america.pool.ntp.org";
const char* timeZone = "PST8PDT,M3.2.0,M11.1.0";

/**
 * Timer setup
 */
hw_timer_t* timer = NULL;
volatile SemaphoreHandle_t timerSemaphore;
void ARDUINO_ISR_ATTR onTimer() { xSemaphoreGiveFromISR(timerSemaphore, NULL); }

void setup() {
  Serial.begin(115200);

  matrix.setRotation(2);
  matrix.begin();

  // TODO: display the following info on the panel.

  // Connect to WiFi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("Connecting to WiFi...");

  // Wait for the connection to be established.
  while (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.print("\nWiFi connected: ");
  Serial.println(WiFi.localIP());

  // Sync time with NTP server
  configTzTime(timeZone, ntpServer);

  // Wait for the sync to be completed.
  Serial.println("Waiting for NTP time synchronization...");
  while (sntp_get_sync_status() != SNTP_SYNC_STATUS_COMPLETED) {
    delay(1000);
    Serial.print(".");
  }
  Serial.print("\nTime synchronized: ");
  Serial.println(time(nullptr));

  // Set up timer to trigger an update every second
  timerSemaphore = xSemaphoreCreateBinary();
  // Set timer resolution to 1Mhz; trigger the timer ervery 1M cycles (1s).
  timer = timerBegin(/* frequency = */ 1000000);
  timerAttachInterrupt(timer, &onTimer);
  timerAlarm(timer, /* alarm_value = */
             1000000, /* autoreload = */ true,
             /* reload_count = */ 0);
}

void loop() {
  // We only update once per second.
  if (xSemaphoreTake(timerSemaphore, 0) != pdTRUE) {
    return;
  }

  time_t now = time(nullptr);
  struct tm* timeinfo = localtime(&now);

  // Update time display every second
  updateTimeDisplay(timeinfo);

  // Update the date display when the day changes and on the first run.
  static int day = 0;
  if (timeinfo->tm_mday != day) {
    updateDateDisplay(timeinfo);
    if (day != 0) {
      // Resync with NTP server once a day
      configTzTime(timeZone, ntpServer);
    }
    day = timeinfo->tm_mday;
  }

  sntp_sync_status_t syncStatus = sntp_get_sync_status();
  if (syncStatus == SNTP_SYNC_STATUS_COMPLETED) {
    // TODO: display a notification on the panel
    Serial.println("Time synchronized.");
  }
}

void updateTimeDisplay(tm* timeinfo) {
  matrix.setTextSize(2);
  matrix.setTextColor(color555(31, 31, 31), 0);

  // We want the colon to be a little narrow. So print it first and let hour
  // and minute overlap with its left and right a little, which is blank anyway.
  static bool colon = true;
  matrix.setCursor(27, 2);
  matrix.print(colon ? ":" : " ");
  colon = !colon;

  matrix.setCursor(5, 2);
  matrix.printf("%02d", timeinfo->tm_hour);

  matrix.setCursor(37, 2);
  matrix.printf("%02d", timeinfo->tm_min);

  // Draw a seconds bar under the time. 0 seconds is full.
  int width = 1 + (59 + timeinfo->tm_sec) % 60;
  matrix.fillRect(2, 17, width, 2, color555(0, 0, 31));
  matrix.fillRect(2 + width, 17, 60 - width, 2, color555(0, 0, 1));
}

void updateDateDisplay(tm* timeinfo) {
  // Day of the week indicator
  for (int i = 0; i < 7; i++) {
    uint16_t color;
    if (i == timeinfo->tm_wday) {
      color = i == 0 ? color555(31, 0, 0) : color555(0, 31, 0);
    } else {
      color = i == 0 ? color555(3, 0, 0) : color555(0, 3, 0);
    }

    matrix.fillRect(/* x= */ 2 + i * 9, /* y= */ 20, /* w= */ 6,
                    /* height= */ 2, color);
  }

  // Month, day, year
  matrix.setTextSize(1);

  const char* monthNames[12] = {"JAN", "FEB", "MAR", "APR", "MAY", "JUN",
                                "JUL", "AUG", "SEP", "OCT", "NOV", "DEV"};
  matrix.setTextColor(color555(16, 16, 0), 0);
  matrix.setCursor(3, 23);
  matrix.print(monthNames[timeinfo->tm_mon]);

  matrix.setTextColor(color555(0, 16, 16), 0);
  matrix.setCursor(23, 23);
  matrix.printf("%02d", timeinfo->tm_mday);

  matrix.setTextColor(color555(16, 0, 16), 0);
  matrix.setCursor(38, 23);
  matrix.printf("%d", timeinfo->tm_year + 1900);
}

inline uint16_t color555(uint8_t r, uint8_t g, uint8_t b) {
  return ((r & 0x1F) << 11) | ((g & 0x1F) << 6) | (b & 0x1F);
}