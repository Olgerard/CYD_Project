#include <Arduino.h>
#include <SPI.h>
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>

TFT_eSPI tft;
XPT2046_Touchscreen ts(T_CS, T_IRQ);

const uint8_t BAR_TIMES[] = {10, 13, 17, 23, 27, 32, 42};
const int MAX_BARS = 7;

// ---------- Dranken ----------
struct Step {
  const char* name;   // nullptr = alleen "x streepjes" tonen
  uint8_t bars;       // > 0: aantal streepjes
  uint8_t seconds;    // gebruikt als bars == 0
  uint16_t duration() const {
    return bars ? BAR_TIMES[constrain(bars, 1, MAX_BARS) - 1] : seconds;
  }
};

struct Drink {
  const char* name;
  uint8_t stepCount;
  Step steps[MAX_BARS];
};

const Drink drinks[] = {
  {"Lungo",                   1, {{"Koffie", 4, 0}}},
  {"Karamel Latte Macchiato", 2, {{"Schuim", 5, 0}, {"Koffie", 2, 0}}},
  {"Cappuccino",              2, {{"Melk", 0, 30},  {"Koffie", 0, 10}}},
  {"Espresso",                1, {{"Koffie", 0, 15}}},
  {"Grande / Americano",      1, {{"Koffie", 0, 45}}},
  {"Streepjes",               7, {{nullptr, 1, 0}, {nullptr, 2, 0}, {nullptr, 3, 0},
                                  {nullptr, 4, 0}, {nullptr, 5, 0}, {nullptr, 6, 0},
                                  {nullptr, 7, 0}}},
};
const int DRINK_COUNT = sizeof(drinks) / sizeof(drinks[0]);

struct Button {
  int x, y, width, height;
  const char* label;
  uint16_t color;

  bool contains(int tx, int ty) const {
    return tx >= x && tx <= x + width && ty >= y && ty <= y + height;
  }

  void draw() const {
    tft.fillRoundRect(x, y, width, height, 6, color);
    tft.setTextColor(TFT_WHITE, color);
    tft.setTextDatum(MC_DATUM);
    tft.drawString(label, x + width / 2, y + height / 2, 4);
  }
};

class Selector {
  private:
    int y;
    int h;
    int count;
    int index = 0;

  public:
    Button left, right;

    Selector(int y, int h, int count)
      : y(y), h(h), count(count),
        left {10,  y, 50, h, "<", TFT_DARKGREY},
        right{260, y, 50, h, ">", TFT_DARKGREY} {}

    int  get() const     { return index; }
    void setCount(int c) { count = c; index = 0; }

    bool handleTouch(int tx, int ty) {
      if (left.contains(tx, ty))  { index = (index - 1 + count) % count; return true; }
      if (right.contains(tx, ty)) { index = (index + 1) % count;         return true; }
      return false;
    }

    void draw(const char* text, bool arrows = true) {
      tft.fillRect(0, y, 320, h, TFT_BLACK);
      if (arrows) { 
        left.draw(); right.draw(); 
        tft.setTextColor(TFT_WHITE, TFT_BLACK);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(text, 160, y + h / 2, 2);
      }
    }
};

// ---------- Schermindeling ----------
Selector drinkSel(40, 36, DRINK_COUNT);
Selector stepSel(80, 36, drinks[0].stepCount);
Button startBtn = {20,  182, 130, 48, "START", TFT_DARKGREEN};
Button stopBtn  = {170, 182, 130, 48, "STOP",  TFT_RED};

#define TIME_Y   135          // midden van de timertekst
#define BAR_X    20
#define BAR_Y    165
#define BAR_W    280
#define BAR_H    12

// ---------- Timer-status ----------
bool running = false;
unsigned long startMs = 0;
uint32_t durationMs = 0;
int shownSec = -1;
int lastBarW = -1;
int lastCupLevel = -1;

const Drink& drink() { return drinks[drinkSel.get()]; }
const Step&  step()  { return drink().steps[stepSel.get()]; }

void drawCupLevel(float fraction) {
  int level = constrain((int)(CUP_IN_H * fraction + 0.5f), 0, CUP_IN_H);
  if (level == lastCupLevel) return;
  tft.fillRect(CUP_IN_X, CUP_IN_Y,                    CUP_IN_W, CUP_IN_H - level, TFT_BLACK);
  tft.fillRect(CUP_IN_X, CUP_IN_Y + CUP_IN_H - level, CUP_IN_W, level,            COFFEE);
  lastCupLevel = level;
}

void drawCup() {
  for (int k = -1; k <= 1; k++) {                       // stoom
    for (int i = 0; i < 9; i++) {
      int x = CUP_X + k * 7 + (int)round(2 * sin(i * 0.7 + k));
      tft.fillRect(x, CUP_Y + i, 2, 1, TFT_LIGHTGREY);
    }
  }
  tft.drawCircle(CUP_X + 16, CUP_Y + 20, 5, TFT_WHITE);  // oor
  tft.drawCircle(CUP_X + 16, CUP_Y + 20, 4, TFT_WHITE);
  tft.fillRect(CUP_X - 13, CUP_Y + 11, 27, 19, TFT_BLACK);
  tft.drawRoundRect(CUP_X - 13, CUP_Y + 11, 27, 19, 3, TFT_WHITE);  // kopje
  tft.drawRoundRect(CUP_X - 12, CUP_Y + 12, 25, 17, 2, TFT_WHITE);
  tft.fillRoundRect(CUP_X - 20, CUP_Y + 30, 41, 4, 2, TFT_WHITE);   // schoteltje

  lastCupLevel = -1;
  drawCupLevel(0);
}

// ---------- Tekenen ----------
void clearTimeArea() {
  tft.fillRect(BAR_X, TIME_Y - 15, BAR_W, 30, TFT_BLACK);
}

void drawTime(int sec) {
  char buf[6];
  snprintf(buf, sizeof(buf), "%02d:%02d", sec / 60, sec % 60);
  tft.setTextColor(TFT_WHITE, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.setTextPadding(tft.textWidth("88:88", 4));
  tft.drawString(buf, 160, TIME_Y, 4);
  tft.setTextPadding(0);
}

void drawProgress(uint32_t elapsed) {
  int inner = BAR_W - 2;
  int w = durationMs ? min<uint32_t>(inner, (uint64_t)inner * elapsed / durationMs) : 0;
  if (w == lastBarW) return;
  tft.fillRect(BAR_X + 1,     BAR_Y + 1, w,         BAR_H - 2, TFT_ORANGE);
  tft.fillRect(BAR_X + 1 + w, BAR_Y + 1, inner - w, BAR_H - 2, TFT_BLACK);
  lastBarW = w;
  drawCupLevel((float)w / inner);
}

void drawStep() {
  char buf[40];
  const Step& s = step();
  const char* word = (s.bars == 1) ? "streepje" : "streepjes";

  if (!s.name)       snprintf(buf, sizeof(buf), "%d %s", s.bars, word);
  else                snprintf(buf, sizeof(buf), "%s", s.name);

  stepSel.draw(buf, drink().stepCount > 1);
}

void showDone() {
  clearTimeArea();
  tft.setTextColor(TFT_GREEN, TFT_BLACK);
  tft.setTextDatum(MC_DATUM);
  tft.drawString("KLAAR", 160, TIME_Y, 4);
}

// ---------- Timer ----------
void resetTimer() {
  running = false;
  durationMs = step().duration() * 1000UL;
  lastBarW = -1;
  clearTimeArea();
  drawTime(step().duration());
  drawProgress(0);
}

void startTimer() {
  durationMs = step().duration() * 1000UL;
  startMs = millis();
  shownSec = -1;
  lastBarW = -1;
  clearTimeArea();
  running = true;
}

void updateTimer() {
  if (!running) return;

  uint32_t elapsed = millis() - startMs;
  if (elapsed >= durationMs) {
    running = false;
    drawProgress(durationMs);
    showDone();
    return;
  }

  int remaining = (durationMs - elapsed + 999) / 1000;
  if (remaining != shownSec) {
    shownSec = remaining;
    drawTime(remaining);
  }
  drawProgress(elapsed);
}

// ---------- Touch ----------
void onTouch(int x, int y) {
  if (running) {                          // tijdens het lopen werkt alleen STOP
    if (stopBtn.contains(x, y)) resetTimer();
    return;
  }

  if (drinkSel.handleTouch(x, y)) {
    stepSel.setCount(drink().stepCount);
    drinkSel.draw(drink().name);
    drawStep();
    resetTimer();
  } else if (drink().stepCount > 1 && stepSel.handleTouch(x, y)) {
    drawStep();
    resetTimer();
  } else if (startBtn.contains(x, y)) {
    startTimer();
  } else if (stopBtn.contains(x, y)) {
    resetTimer();
  }
}

void drawAll() {
  tft.fillScreen(TFT_BLACK);
  drinkSel.draw(drink().name);
  drawStep();
  tft.drawRect(BAR_X, BAR_Y, BAR_W, BAR_H, TFT_WHITE);
    drawCup();
  resetTimer();
  startBtn.draw();
  stopBtn.draw();
}

void setup() {
  Serial.begin(115200);

  tft.init();
  tft.setRotation(1);

  SPI.begin(T_CLK, T_MISO, T_MOSI, T_CS);
  ts.begin();
  ts.setRotation(1);

  drawAll();
}

void loop() {
  if (ts.touched()) {
    TS_Point p = ts.getPoint();
    int x = constrain(map(p.x, TS_MINX, TS_MAXX, 0, tft.width()),  0, tft.width()  - 1);
    int y = constrain(map(p.y, TS_MINY, TS_MAXY, 0, tft.height()), 0, tft.height() - 1);

    onTouch(x, y);

    while (ts.touched()) {   // wachten op loslaten, timer loopt door
      updateTimer();
      delay(10);
    }
  }
  updateTimer();
  delay(10);
}