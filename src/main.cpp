#include <Arduino.h>
#include <SPI.h>
#include <Wire.h>
#include <TFT_eSPI.h>
#include <Adafruit_FT6206.h>
#include "NanumGothic16.h"
#include "NanumGothic20.h"
#include "NanumGothic32.h"

// ── 핀 ───────────────────────────────────
#define LED_PIN   16

// ── 슬라이더 레이아웃 ────────────────────
#define SL_X      10
#define SL_Y      160
#define SL_W      220
#define SL_H      24
#define SL_KNOB_R 14

// ── 객체 ─────────────────────────────────
TFT_eSPI         tft;
Adafruit_FT6206  ts;

bool ledOn      = false;
int  motorSpeed = 0;

// ════════════════════════════════════════
// 함수 선언
// ════════════════════════════════════════
void drawUI();
void drawLeadButton();
void drawMotorPanel();
void drawSpeedBar();

// ════════════════════════════════════════
// 속도 바
// ════════════════════════════════════════
void drawSpeedBar()
{
    tft.fillRect(SL_X, SL_Y + SL_H + SL_KNOB_R + 4, SL_W, 20, TFT_BLACK);

    int pct = (int)((float)motorSpeed / 255.0f * 100.0f);

    tft.setTextSize(2);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.setCursor(SL_X, SL_Y + SL_H + SL_KNOB_R + 4);
    tft.print("SPEED:");
    tft.setTextColor(TFT_YELLOW, TFT_BLACK);
    tft.print(pct);
    tft.print("%");

    uint32_t badgeColor = (motorSpeed == 0) ? TFT_RED : TFT_GREEN;
    tft.fillRoundRect(SL_X + SL_W - 50, SL_Y + SL_H + SL_KNOB_R + 2,
                      50, 20, 4, badgeColor);
    tft.loadFont(NanumGothic32);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, badgeColor);
    tft.drawString(motorSpeed == 0 ? "정지" : "동작중", 205, 210);
    tft.setTextDatum(TL_DATUM);
}

// ════════════════════════════════════════
// 슬라이더
// ════════════════════════════════════════
void drawMotorPanel()
{
    tft.fillRect(SL_X - SL_KNOB_R, SL_Y - SL_KNOB_R,
                 SL_W + SL_KNOB_R * 2, SL_H + SL_KNOB_R * 2, TFT_BLACK);
    yield();
    tft.fillRoundRect(SL_X, SL_Y, SL_W, SL_H, SL_H / 2, TFT_DARKGREY);

    int filled = (int)((float)motorSpeed / 255.0f * SL_W);
    if (filled > 0)
        tft.fillRoundRect(SL_X, SL_Y, filled, SL_H, SL_H / 2, TFT_CYAN);
    yield();

    int knobX = constrain(
        SL_X + filled,
        SL_X + SL_KNOB_R,
        SL_X + SL_W - SL_KNOB_R);
    tft.fillCircle(knobX, SL_Y + SL_H / 2, SL_KNOB_R, TFT_WHITE);
    tft.drawCircle(knobX, SL_Y + SL_H / 2, SL_KNOB_R, TFT_DARKGREEN);
    yield();

    drawSpeedBar();
}

// ════════════════════════════════════════
// LED 버튼
// ════════════════════════════════════════
void drawLeadButton()
{
    uint32_t color = ledOn ? TFT_GREEN : TFT_RED;
    tft.fillRect(10, 45, 140, 80, TFT_BLACK);
    yield();
    tft.fillRoundRect(10, 45, 140, 80, 10, color);
    tft.drawRoundRect(10, 45, 140, 80, 10, TFT_WHITE);
    tft.fillCircle(10 + 140 - 20, 45 + 18, 10,
                   ledOn ? TFT_YELLOW : TFT_DARKGREY);
    tft.loadFont(NanumGothic20);
    tft.setTextDatum(MC_DATUM);
    tft.setTextColor(TFT_WHITE, color);
    tft.drawString(ledOn ? "켜진당" : "꺼짐", 80, 85);
    tft.loadFont(NanumGothic16);
    tft.setTextDatum(TL_DATUM);
    yield();
}

// ════════════════════════════════════════
// 전체 UI
// ════════════════════════════════════════
void drawUI()
{
    tft.fillScreen(TFT_BLACK);  yield();

    tft.setTextDatum(TL_DATUM);
    tft.setTextColor(TFT_WHITE, TFT_BLACK);
    tft.drawString("ESP32 제어보드", 10, 10);
    tft.drawFastHLine(0, 35, 240, TFT_DARKGREY);
    yield();

    tft.setTextColor(TFT_DARKGREY, TFT_BLACK);
    tft.setCursor(10, 36);
    tft.print("LED");
    tft.drawString("모터 속도", SL_X, SL_Y - 17);
    yield();

    tft.drawFastHLine(0, 306, 240, TFT_DARKGREY);
    yield();

    drawLeadButton();   yield();
    drawMotorPanel();   yield();
}

// ════════════════════════════════════════
// 터치 처리  (FT6206: 좌표가 이미 스크린 좌표)
// ════════════════════════════════════════
void handleTouch()
{
    if (!ts.touched()) return;

    TS_Point p = ts.getPoint();
    int tx = 239 - p.x;
    int ty = 319 - p.y;

    Serial.print("[TOUCH] X="); Serial.print(tx);
    Serial.print(" Y=");        Serial.println(ty);

    // LED 버튼 (x: 10~150, y: 45~125)
    if (tx >= 10 && tx <= 150 && ty >= 45 && ty <= 125) {
        ledOn = !ledOn;
        digitalWrite(LED_PIN, ledOn ? HIGH : LOW);
        drawLeadButton();
        Serial.print("[LED] "); Serial.println(ledOn ? "ON" : "OFF");
        while (ts.touched()) delay(10);
        delay(200);
        return;
    }

    // 슬라이더 (x: SL_X~SL_X+SL_W, y: SL_Y±SL_KNOB_R)
    if (tx >= SL_X && tx <= SL_X + SL_W &&
        ty >= SL_Y - SL_KNOB_R && ty <= SL_Y + SL_H + SL_KNOB_R)
    {
        motorSpeed = constrain(
            (int)((float)(tx - SL_X) / SL_W * 255.0f), 0, 255);
        drawMotorPanel();
        Serial.print("[MOTOR] Speed="); Serial.print(motorSpeed);
        Serial.print(" (");
        Serial.print((int)(motorSpeed / 255.0f * 100));
        Serial.println("%)");
        while (ts.touched()) delay(10);
        delay(100);
    }
}

// ════════════════════════════════════════
void setup()
{
    pinMode(TFT_CS, OUTPUT); digitalWrite(TFT_CS, HIGH);
    pinMode(LED_PIN, OUTPUT); digitalWrite(LED_PIN, LOW);

    Serial.begin(115200);
    delay(200);
    Serial.println("\n===== ESP32 FT6206 TFT_eSPI Control =====");

    Wire.begin();   // SDA=21, SCL=22 (ESP32 기본 I2C)
    SPI.begin();

    tft.init();
    tft.setRotation(0);
    tft.loadFont(NanumGothic16);
    tft.setTextDatum(TL_DATUM);
    Serial.println("TFT 초기화 완료");

    tft.fillScreen(TFT_RED);   delay(300);
    tft.fillScreen(TFT_GREEN); delay(300);
    tft.fillScreen(TFT_BLUE);  delay(300);

    if (!ts.begin(40)) {
        Serial.println("FT6206 초기화 실패 — 터치 없이 진행");
    } else {
        Serial.println("FT6206 터치 초기화 완료");
    }

    drawUI();
    Serial.println("UI 완료!");
}

void loop()
{
    handleTouch();
    delay(30);
}
