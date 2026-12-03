#define ILI9341_DRIVER

#define TFT_WIDTH  240
#define TFT_HEIGHT 320

#define USE_HSPI_PORT

#define TFT_MISO 12
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_CS   15
#define TFT_DC   2
#define TFT_RST  -1
#define TFT_BL 21
#define TFT_BACKLIGHT_ON HIGH

#define T_CLK  25
#define T_MISO 39
#define T_MOSI 32
#define T_CS 33
#define T_IRQ 36

#define TS_MINX 200
#define TS_MAXX 3700
#define TS_MINY 240
#define TS_MAXY 3800

#define SPI_FREQUENCY 40000000
#define SPI_READ_FREQUENCY 20000000
#define SPI_TOUCH_FREQUENCY 2500000

#define LOAD_GLCD
#define LOAD_FONT2
#define LOAD_FONT4
#define LOAD_FONT6
#define LOAD_FONT7
#define LOAD_FONT8
#define LOAD_GFXFF
#define SMOOTH_FONT

#define TFT_RGB_ORDER TFT_BGR

#define CUP_X    160          // midden van het kopje
#define CUP_Y    4            // bovenkant van de stoom
#define COFFEE   0x6A66       // koffiebruin (RGB 111,78,55)
#define CUP_IN_X  (CUP_X - 11)
#define CUP_IN_Y  (CUP_Y + 13)
#define CUP_IN_W  23
#define CUP_IN_H  15