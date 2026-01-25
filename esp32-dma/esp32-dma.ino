// Test sketch for displaying time and date with an ESP32 Wroom

#include <ESP32-HUB75-MatrixPanel-I2S-DMA.h>
 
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

#define LAT 4
#define OE 15
#define CLK 16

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

void setup() {
  matrix.begin();

  matrix.setRotation(0);
  matrix.setTextWrap(false);

  matrix.setTextSize(2);
  matrix.setCursor(3, 3);
  matrix.setTextColor(matrix.color444(15, 0, 0));
  matrix.print("20:12");

  matrix.setTextSize(1);
  matrix.setTextColor(matrix.color444(0, 15, 0));
  matrix.setCursor(3, 21);
  matrix.print("AUG");
  matrix.setTextColor(matrix.color444(15, 0, 15));
  matrix.setCursor(24, 21);
  matrix.print("31");
  matrix.setTextColor(matrix.color444(15, 15, 0));
  matrix.setCursor(38, 21);
  matrix.print("2025");
}

void loop() {}
