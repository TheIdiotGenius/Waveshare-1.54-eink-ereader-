#include <SPI.h>
#include <SD_MMC.h>
#include <Preferences.h>
#include <GxEPD2_BW.h>
#include <vector>

#define EPD_CS 11
#define EPD_DC 10
#define EPD_RST 9
#define EPD_BUSY 8
#define EPD_SCK 12
#define EPD_MOSI 13
#define EPD_PWR 6

#define SD_CLK 39
#define SD_D0 40
#define SD_CMD 41

#define BTN_NEXT 0
#define BTN_PREV 18
#define BAT_LATCH 17
#define BAT_ADC 4

GxEPD2_BW<GxEPD2_154_D67, GxEPD2_154_D67::HEIGHT> display(
  GxEPD2_154_D67(EPD_CS, EPD_DC, EPD_RST, EPD_BUSY));

Preferences prefs;
enum State { MENU, READ, CREDITS } state = MENU;
std::vector<String> books;
std::vector<uint32_t> pages;
File book;
String curBook;
int menuIdx = 0, curPage = 0, fontSize = 1;
uint32_t nextOff = 0;

int getBatPct() {
  uint32_t mv = 0;
  for (int i = 0; i < 8; i++) {
    mv += analogReadMilliVolts(BAT_ADC);
    delay(2);
  }
  float v = (mv / 8.0) * 2.0 / 1000.0; // 1/2 voltage divider on GPIO 4
  int pct = (int)((v - 3.30) / (4.18 - 3.30) * 100.0);
  return constrain(pct, 0, 100);
}

String keyFor(const String& s) {
  uint32_t h = 5381;
  for (size_t i = 0; i < s.length(); i++) h = ((h << 5) + h) + s[i];
  return "b_" + String(h, HEX);
}

void scanBooks() {
  books.clear();
  File root = SD_MMC.open("/");
  for (File f = root.openNextFile(); f; f = root.openNextFile()) {
    String n = String(f.name());
    if (!n.startsWith("/")) n = "/" + n;
    String l = n;
    l.toLowerCase();
    if (!f.isDirectory() && l.endsWith(".txt") && !n.substring(n.lastIndexOf('/') + 1).startsWith(".")) {
      books.push_back(n);
    }
    f.close();
  }
  root.close();
}

void drawMenu() {
  int total = books.size() + 2, start = menuIdx >= 10 ? menuIdx - 9 : 0;
  int bat = getBatPct();
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    display.setTextSize(1);
    display.setCursor(4, 5);
    display.print(" INK-E| Hamdan Muhammed");
    display.drawFastHLine(0, 16, 200, GxEPD_BLACK);

    if (books.empty()) {
      display.setCursor(6, 30);
      display.print("No .txt files on SD.");
    }

    for (int i = 0; i < 10 && start + i < total; i++) {
      int idx = start + i, y = 22 + i * 15;
      if (idx == menuIdx) {
        display.fillRect(2, y - 2, 196, 13, GxEPD_BLACK);
        display.setTextColor(GxEPD_WHITE);
      } else {
        display.setTextColor(GxEPD_BLACK);
      }
      display.setCursor(6, y);
      if (idx < (int)books.size()) {
        String lbl = books[idx].substring(1);
        // Fix #2: Cap at 29 chars so text stays cleanly inside the 196px highlight bar
        display.print(lbl.length() > 29 ? lbl.substring(0, 26) + "..." : lbl);
      } else if (idx == (int)books.size()) {
        display.print(fontSize == 1 ? "[ Font Size: Small ]" : "[ Font Size: Large ]");
      } else {
        display.print("[ Credits & Info ]");
      }
    }

    display.setTextColor(GxEPD_BLACK);
    display.drawFastHLine(0, 176, 200, GxEPD_BLACK);
    display.setCursor(4, 184);
    display.print("BOOT:Next PWR:Open");
    display.setCursor(142, 184);
    display.print("Bat:");
    display.print(bat);
    display.print("%");
  } while (display.nextPage());
}

void drawCredits() {
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    display.setTextSize(1);
    display.setCursor(4, 5);
    display.print("CREDITS & ABOUT");
    display.drawFastHLine(0, 16, 200, GxEPD_BLACK);
    display.setCursor(6, 30);
    display.print("Pocket ESP32-S3 Reader");
    display.setCursor(6, 44);
    display.print("By Hamdan Muhammed");
    display.setCursor(6, 66);
    display.print("Waveshare 1.54\" B&W");
    display.setCursor(6, 80);
    display.print("Driver: GxEPD2");
    display.setCursor(6, 110);
    display.print("Hold BOOT 1.5s in a book");
    display.setCursor(6, 122);
    display.print("to return to Menu.");
    display.drawFastHLine(0, 176, 200, GxEPD_BLACK);
    display.setCursor(4, 184);
    display.print("Press any button -> Menu");
  } while (display.nextPage());
}

uint32_t layoutPage(uint32_t off, bool draw) {
  book.seek(off);
  int lines = 0, x = 4;
  int cw = 6 * fontSize, lh = 10 * fontSize;
  // Fix #3: Use 176px vertical text area so fontSize 2 (8 lines = 160px) never touches footer at y=188
  int maxLines = 176 / lh, maxChars = 190 / cw;
  uint32_t endOff = off;

  if (draw) {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    display.setTextSize(fontSize);
    display.setCursor(4, 6);
  }

  while (book.available() && lines < maxLines) {
    uint32_t wStart = book.position();
    String w = "";
    char term = 0;

    while (book.available()) {
      char c = book.read();
      if (c == '\r') continue;
      if (c == ' ' || c == '\n') {
        term = c;
        break;
      }
      w += c;
      if ((int)w.length() >= maxChars) break;
    }

    int px = w.length() * cw;
    if (px > 0 && x + px > 194) {
      if (++lines >= maxLines) {
        book.seek(wStart);
        return wStart;
      }
      x = 4;
      if (draw) display.setCursor(x, 6 + lines * lh);
    }

    if (px > 0) {
      if (draw) display.print(w);
      x += px;
    }

    if (term == '\n') {
      endOff = book.position();
      if (++lines >= maxLines) break;
      x = 4;
      if (draw) display.setCursor(x, 6 + lines * lh);
    } else if (term == ' ') {
      if (x + cw <= 194) {
        if (draw) display.print(' ');
        x += cw;
      }
      endOff = book.position();
    } else {
      endOff = book.position();
    }
  }

  if (draw) {
    int bat = getBatPct();
    display.setTextSize(1);
    display.drawFastHLine(0, 188, 200, GxEPD_BLACK);
    display.setCursor(4, 191);
    display.print("P.");
    display.print(curPage + 1);
    display.setCursor(74, 191);
    display.print(bat);
    display.print("%");
    display.setCursor(116, 191);
    display.print("Hold=Menu");
  }
  return endOff;
}

void drawPage(uint32_t off) {
  display.setFullWindow();
  display.firstPage();
  do {
    nextOff = layoutPage(off, true);
  } while (display.nextPage());
}

void openBook(const String& path) {
  if (book) book.close();
  book = SD_MMC.open(path);
  if (!book) return;
  curBook = path;
  pages.clear();
  pages.push_back(0);
  uint32_t savedOff = prefs.getUInt(keyFor(path).c_str(), 0);
  while (pages.back() < savedOff && pages.back() < book.size()) {
    uint32_t nxt = layoutPage(pages.back(), false);
    if (nxt > pages.back() && nxt <= savedOff) pages.push_back(nxt);
    else break;
  }
  curPage = pages.size() - 1;
  state = READ;
  drawPage(pages[curPage]);
}
void powerOff() {
  if (book) book.close();
  display.setFullWindow();
  display.firstPage();
  do {
    display.fillScreen(GxEPD_WHITE);
    display.setTextColor(GxEPD_BLACK);
    display.setTextSize(2);
    display.setCursor(32, 85);
    display.print("POWERED OFF");
    display.setTextSize(1);
    display.setCursor(34, 115);
    display.print("Hold PWR to turn on");
  } while (display.nextPage());
  display.hibernate();
  digitalWrite(EPD_PWR, HIGH);  // Cut e-Paper power
  digitalWrite(BAT_LATCH, LOW); // Cut battery power
  while (1) delay(100);
}

void setup() {
  pinMode(BAT_LATCH, OUTPUT);
  digitalWrite(BAT_LATCH, HIGH);
  pinMode(EPD_PWR, OUTPUT);
  digitalWrite(EPD_PWR, LOW);
  delay(20);
  pinMode(BTN_NEXT, INPUT_PULLUP);
  pinMode(BTN_PREV, INPUT_PULLUP);
  analogReadResolution(12);

  SPI.begin(EPD_SCK, -1, EPD_MOSI, EPD_CS);
  display.init(115200, true, 2, false);

  SD_MMC.setPins(SD_CLK, SD_CMD, SD_D0);
  if (!SD_MMC.begin("/sdcard", true)) {
    display.firstPage();
    do {
      display.fillScreen(GxEPD_WHITE);
      display.setTextColor(GxEPD_BLACK);
      display.setCursor(10, 90);
      display.print("SD Error! Use FAT32.");
    } while (display.nextPage());
    while (1) delay(1000);
  }

  prefs.begin("ereader", false);
  fontSize = prefs.getInt("fsize", 1);
  scanBooks();
  drawMenu();
}

void loop() {
  if (digitalRead(BTN_NEXT) == LOW) {
    delay(40);
    if (digitalRead(BTN_NEXT) == LOW) {
      unsigned long t = millis();
      bool hold = false;
      while (digitalRead(BTN_NEXT) == LOW) {
        if (millis() - t >= 1500) {
          hold = true;
          break;
        }
        delay(10);
      }

      if (state == MENU) {
        menuIdx = (menuIdx + (hold ? 5 : 1)) % (books.size() + 2);
        drawMenu();
      } else if (state == CREDITS) {
        state = MENU;
        drawMenu();
      } else if (state == READ) {
        if (hold) {
          book.close();
          state = MENU;
          drawMenu();
        } else if (nextOff > pages[curPage] && nextOff < book.size()) {
          if (++curPage >= (int)pages.size()) pages.push_back(nextOff);
          prefs.putUInt(keyFor(curBook).c_str(), pages[curPage]);
          drawPage(pages[curPage]);
        }
      }
      while (digitalRead(BTN_NEXT) == LOW) delay(10);
    }
  }

  if (digitalRead(BTN_PREV) == LOW) {
  delay(40);
  if (digitalRead(BTN_PREV) == LOW) {
    unsigned long t = millis();
    bool hold = false;
    while (digitalRead(BTN_PREV) == LOW) {
      if (millis() - t >= 1500) {
        hold = true;
        break;
      }
      delay(10);
    }
    if (hold) {
      powerOff();
    } else if (state == MENU) {
      if (menuIdx < (int)books.size()) openBook(books[menuIdx]);
      else if (menuIdx == (int)books.size()) {
        fontSize = (fontSize == 1) ? 2 : 1;
        prefs.putInt("fsize", fontSize);
        drawMenu();
      } else {
        state = CREDITS;
        drawCredits();
      }
    } else if (state == CREDITS) {
      state = MENU;
      drawMenu();
    } else if (state == READ && curPage > 0) {
      curPage--;
      prefs.putUInt(keyFor(curBook).c_str(), pages[curPage]);
      drawPage(pages[curPage]);
    }
    while (digitalRead(BTN_PREV) == LOW) delay(10);
  }
  }
  

      if (state == MENU) {
        if (menuIdx < (int)books.size()) openBook(books[menuIdx]);
        else if (menuIdx == (int)books.size()) {
          fontSize = (fontSize == 1) ? 2 : 1;
          prefs.putInt("fsize", fontSize);
          drawMenu();
        } else {
          state = CREDITS;
          drawCredits();
        }
      } else if (state == CREDITS) {
        state = MENU;
        drawMenu();
      } else if (state == READ && curPage > 0) {
        curPage--;
        // Fix #1: Use putUInt to match getUInt and forward-page putUInt
        prefs.putUInt(keyFor(curBook).c_str(), pages[curPage]);
        drawPage(pages[curPage]);
      }
    }
  }
  delay(20);
}
