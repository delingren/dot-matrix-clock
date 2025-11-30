#include <Adafruit_Protomatter.h>

uint8_t rgbPins[] = {25, 26, 27, 14, 12, 13};
uint8_t addrPins[] = {23, 19, 5, 17};
uint8_t clockPin = 16;
uint8_t latchPin = 4;
uint8_t oePin = 15;

Adafruit_Protomatter
    matrix(128,         // Width of matrix (or matrix chain) in pixels
           1,           // Bit depth, 1-6
           1, rgbPins,  // # of matrix chains, array of 6 RGB pins for each
           4, addrPins, // # of address pins (height is inferred), array of pins
           clockPin, latchPin, oePin, // Other matrix control pins
           false,                     // No double-buffering
           -2);                       // Tiling (2 rows, snake)

void setup(void) {
  Serial.begin(9600);

  // Initialize the panel ...
  ProtomatterStatus status = matrix.begin();
  Serial.print("Protomatter begin() status: ");
  Serial.println((int)status);
  if (status != PROTOMATTER_OK) {
    while (true)
      ;
  }

  matrix.setRotation(2);
  matrix.setTextWrap(false);

  // Let's display a fake time and date
  matrix.setTextSize(4);
  matrix.setCursor(3, 3);
  matrix.setTextColor(matrix.color565(255, 0, 0));
  matrix.print("20:12");

  matrix.setTextSize(2);
  matrix.setTextColor(matrix.color565(0, 255, 0));
  matrix.setCursor(6, 42);
  matrix.print("AUG");
  matrix.setTextColor(matrix.color565(255, 0, 255));
  matrix.setCursor(48, 42);
  matrix.print("31");
  matrix.setTextColor(matrix.color565(255, 255, 0));
  matrix.setCursor(76, 42);
  matrix.print("2025");

  matrix.show(); // Copy data to matrix buffers
}

void loop(void) {
  Serial.print("Refresh FPS = ~");
  Serial.println(matrix.getFrameCount());
  delay(1000);
}
