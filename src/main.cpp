#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <MPU6050_light.h>

#define SDA_PIN 8
#define SCL_PIN 9

U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
MPU6050 mpu(Wire);

float filteredX = 0;
float filteteredY = 0;
const float alpha = 0.4;

void drawArrow(int centerX, int centerY, float angleX, float angleY) {
    const float length = 18.0;

    float endX = centerX + sin(angleX * PI / 180.0) * length;
    float endY = centerY - sin(angleY * PI / 180.0) * length;

    u8g2.drawLine(centerX, centerY, endX, endY);

    float angle = atan2(endY - centerY, endX - centerX);

    const float arrowLength = 6.0;
    const float arrowAngle = 0.5;

    int leftX = endX - arrowLength * cos(angle - arrowAngle);
    int leftY = endY - arrowLength * sin(angle - arrowAngle);

    int rightX = endX - arrowLength * cos(angle + arrowAngle);
    int rightY = endY - arrowLength * sin(angle + arrowAngle);

    u8g2.drawLine(endX, endY, leftX, leftY);
    u8g2.drawLine(endX, endY, rightX, rightY);
}


void setup() {
  Serial.begin(115200);

  Wire.begin(SDA_PIN, SCL_PIN);

  bool monitorStatus = u8g2.begin();

  if(!monitorStatus) {
    Serial.println("OLED initialization failed");
    while(1);
  }

  bool mpuStatus = mpu.begin();

  if(mpuStatus != 0) {
    Serial.println("MPU6050 initialization failed");
    while(1);
  }

  mpu.calcOffsets(true, true);
  Serial.println("All is done");
}

void loop() {
  mpu.update();
  float angleX = mpu.getAngleX();
  float angleY = mpu.getAngleY();

  Serial.printf("Angle X: %.2f, Angle Y: %.2f\n", angleX, angleY);

  filteredX = alpha * angleX + (1 - alpha) * filteredX;
  filteteredY = alpha * angleY + (1 - alpha) * filteteredY;

  int x = map(filteredX, -90, 90, 128, 0);
  int y = map(filteteredY, -90, 90, 0, 64);

  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_ncenB08_tr);
  u8g2.drawStr(0, 10, "Level Meter");

  u8g2.drawFrame(0, 16, 128, 48);
  u8g2.drawHLine(0, 32+10, 128);
  u8g2.drawVLine(64, 16, 48);
  
  drawArrow(64, 40, filteredX, filteteredY);

  u8g2.setCursor(0, 62);
  u8g2.printf("X: %.2f, Y: %.2f", filteredX, filteteredY);

  u8g2.sendBuffer();
  delay(100);
}
