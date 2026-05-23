#pragma once
#include <U8g2lib.h>

class TextPrinter {
public:
  TextPrinter(U8G2& display, int startX = 0, int startY = 0);

  void clear();
  void printLine(const String& text);

private:
  U8G2& u8g2;
  int cursorX;
  int cursorY;
  int lineHeight;
};
