#include "TextPrinter.h"

TextPrinter::TextPrinter(U8G2& display, int startX, int startY)
  : u8g2(display), cursorX(startX), cursorY(startY) 
{
  u8g2.setFont(u8g2_font_6x12_tr); // базовый шрифт
  lineHeight = u8g2.getAscent() - u8g2.getDescent();
}

void TextPrinter::clear() {
  u8g2.clearBuffer();
  cursorY = u8g2.getAscent();
  u8g2.sendBuffer();
}

void TextPrinter::printLine(const String& text) {
  u8g2.setCursor(cursorX, cursorY);
  u8g2.print(text);
  cursorY += lineHeight;

  if (cursorY > 40) { // если дошли до низа экрана
    clear();
  }
  u8g2.sendBuffer();
}
