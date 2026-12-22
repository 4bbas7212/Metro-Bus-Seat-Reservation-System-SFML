#ifndef UI_HELPERS_H
#define UI_HELPERS_H

#include "shared.h"

// What it does: Linearly blends two SFML RGBA colors by factor t in [0, 1].
// Input:        from - start color; to - end color; t - blend factor.
// Output:       sf::Color interpolated between from and to.
inline sf::Color mixColor(sf::Color from, sf::Color to, float t) {
  return sf::Color((sf::Uint8)(from.r + (to.r - from.r) * t),
                   (sf::Uint8)(from.g + (to.g - from.g) * t),
                   (sf::Uint8)(from.b + (to.b - from.b) * t),
                   (sf::Uint8)(from.a + (to.a - from.a) * t));
}

// What it does: Checks whether the mouse cursor is currently inside the rectangle (x, y, w, h).
// Input:        win - render window; x, y, w, h - rectangle bounds.
// Output:       bool true if the cursor lies inside the rectangle, false otherwise.
inline bool isHover(sf::RenderWindow *win, float x, float y, float w, float h) {
  sf::Vector2i m = sf::Mouse::getPosition(*win);
  return m.x >= x && m.x <= x + w && m.y >= y && m.y <= y + h;
}

// What it does: Draws a filled rounded rectangle using two rects and four corner circles.
// Input:        win - window; x, y, w, h - bounds; r - corner radius; fill - fill color.
// Output:       None (void); draws the rounded rectangle onto win.
inline void drawRoundRect(sf::RenderWindow *win, float x, float y, float w,
                          float h, float r, sf::Color fill) {
  if (w <= 0 || h <= 0)
    return;
  if (r > w / 2.0f)
    r = w / 2.0f;
  if (r > h / 2.0f)
    r = h / 2.0f;
  sf::RectangleShape horiz(sf::Vector2f(w - 2.0f * r, h));
  sf::RectangleShape vert(sf::Vector2f(w, h - 2.0f * r));
  horiz.setPosition(x + r, y);
  vert.setPosition(x, y + r);
  horiz.setFillColor(fill);
  vert.setFillColor(fill);
  win->draw(horiz);
  win->draw(vert);
  sf::CircleShape c(r);
  c.setFillColor(fill);
  c.setPosition(x, y);
  win->draw(c);
  c.setPosition(x + w - 2.0f * r, y);
  win->draw(c);
  c.setPosition(x, y + h - 2.0f * r);
  win->draw(c);
  c.setPosition(x + w - 2.0f * r, y + h - 2.0f * r);
  win->draw(c);
}

// What it does: Draws a dark elevated card with a drop shadow and 1.5px border.
// Input:        win - window; x, y, w, h - bounds; r - corner radius.
// Output:       None (void); draws the card onto win.
inline void drawShadowCard(sf::RenderWindow *win, float x, float y, float w,
                           float h, float r) {
  drawRoundRect(win, x + 3.0f, y + 5.0f, w, h, r, sf::Color(6, 8, 13, 185));
  drawRoundRect(win, x, y, w, h, r, sf::Color(54, 62, 82));
  drawRoundRect(win, x + 1.5f, y + 1.5f, w - 3.0f, h - 3.0f,
                r > 1.5f ? r - 1.5f : r, sf::Color(25, 30, 42));
}

// What it does: Draws light-white text at the specified position and pixel size.
// Input:        win - window; font - UI font; msg - text; x, y - position; size - font size.
// Output:       None (void); draws text onto win.
inline void drawText(sf::RenderWindow *win, sf::Font *font, const string &msg,
                     float x, float y, int size) {
  sf::Text text(msg, *font, size);
  text.setPosition(x, y);
  text.setFillColor(sf::Color(244, 246, 250));
  win->draw(text);
}

// What it does: Draws colored text at the specified position and pixel size (overload of drawText).
// Input:        win - window; font - UI font; msg - text; x, y - pos; color - text color; size - px.
// Output:       None (void); draws colored text onto win.
inline void drawText(sf::RenderWindow *win, sf::Font *font, const string &msg,
                     float x, float y, sf::Color color, int size) {
  sf::Text text(msg, *font, size);
  text.setPosition(x, y);
  text.setFillColor(color);
  win->draw(text);
}

// What it does: Draws an auto-sized pill-shaped badge with centered label text.
// Input:        win - window; font - UI font; x, y - pos; label - text; bg, fg - colors; size - px.
// Output:       None (void); draws the pill badge onto win.
inline void drawPillBadge(sf::RenderWindow *win, sf::Font *font, float x,
                          float y, const string &label, sf::Color bg,
                          sf::Color fg, int size) {
  sf::Text text(label, *font, size);
  sf::FloatRect b = text.getLocalBounds();
  float padX = 12.0f, h = (float)size + 12.0f;
  float w = b.width + padX * 2.0f;
  drawRoundRect(win, x, y, w, h, h / 2.0f, bg);
  text.setPosition(x + (w - b.width) / 2.0f - b.left,
                   y + (h - b.height) / 2.0f - b.top);
  text.setFillColor(fg);
  win->draw(text);
}

// What it does: Draws a labeled input box with focus glow, optional '*' masking, and blinking cursor.
// Input:        win, font, x, y, w, h, label, value, placeholder, active, masked.
// Output:       None (void); draws the input box onto win.
inline void drawInputBox(sf::RenderWindow *win, sf::Font *font, float x,
                         float y, float w, float h, const string &label,
                         const string &value, const string &placeholder,
                         bool active, bool masked) {
  static sf::Clock cursorClock;
  if (!label.empty())
    drawText(win, font, label, x + 2.0f, y - 20.0f, sf::Color(186, 194, 210),
             12);
  if (active)
    drawRoundRect(win, x - 2.0f, y - 2.0f, w + 4.0f, h + 4.0f, 10.0f,
                  sf::Color(220, 42, 62, 95));
  drawRoundRect(win, x, y, w, h, 8.0f,
                active ? sf::Color(228, 52, 70) : sf::Color(60, 69, 88));
  drawRoundRect(win, x + 1.5f, y + 1.5f, w - 3.0f, h - 3.0f, 6.5f,
                active ? sf::Color(32, 38, 52) : sf::Color(19, 23, 32));
  string shown = masked ? string(value.size(), '*') : value;
  bool showBlink = active && ((int)(cursorClock.getElapsedTime().asSeconds() *
                                    2.0f) %
                                  2 ==
                              0);
  if (shown.empty() && !active) {
    drawText(win, font, placeholder, x + 12.0f, y + (h - 15.0f) / 2.0f - 2.0f,
             sf::Color(108, 117, 136), 14);
  } else {
    string disp = shown + (showBlink ? "|" : "");
    drawText(win, font, disp, x + 12.0f, y + (h - 15.0f) / 2.0f - 2.0f,
             sf::Color(244, 246, 250), 14);
  }
}

// What it does: Draws a primary or secondary rounded button with shadow and smooth hover transition.
// Input:        win - window; b - button struct; font - UI font; primary - true for crimson style.
// Output:       None (void); draws the button onto win and updates static hover state.
inline void drawStyledButton(sf::RenderWindow *win, const Button &b,
                             sf::Font *font, bool primary) {
  static float bx[96] = {}, by[96] = {}, bw[96] = {}, bh[96] = {},
               hover[96] = {};
  static int count = 0;
  int idx = 0;
  while (idx < count && (bx[idx] != b.x || by[idx] != b.y || bw[idx] != b.w ||
                         bh[idx] != b.h))
    idx++;
  if (idx == count && count < 96) {
    bx[idx] = b.x;
    by[idx] = b.y;
    bw[idx] = b.w;
    bh[idx] = b.h;
    count++;
  }
  if (idx >= 96)
    idx = 95;
  bool over = b.enabled && isHover(win, b.x, b.y, b.w, b.h);
  hover[idx] += over ? 0.14f : -0.14f;
  if (hover[idx] < 0.0f)
    hover[idx] = 0.0f;
  if (hover[idx] > 1.0f)
    hover[idx] = 1.0f;
  float r = b.h > 44.0f ? 12.0f : b.h / 2.0f;
  drawRoundRect(win, b.x + 1.5f, b.y + 3.0f, b.w, b.h, r,
                sf::Color(5, 7, 11, 150));
  sf::Color base = primary ? sf::Color(198, 30, 48) : sf::Color(36, 42, 56);
  sf::Color hi = primary ? sf::Color(232, 52, 72) : sf::Color(54, 62, 80);
  if (!b.enabled)
    base = hi = sf::Color(58, 63, 76);
  sf::Color fill = mixColor(base, hi, hover[idx]);
  sf::Color edge = mixColor(
      primary ? sf::Color(225, 65, 82) : sf::Color(66, 75, 96),
      primary ? sf::Color(250, 105, 120) : sf::Color(220, 48, 66), hover[idx]);
  if (!b.enabled)
    edge = sf::Color(70, 76, 90);
  drawRoundRect(win, b.x, b.y, b.w, b.h, r, edge);
  drawRoundRect(win, b.x + 1.2f, b.y + 1.2f, b.w - 2.4f, b.h - 2.4f,
                r > 1.2f ? r - 1.2f : r, fill);
  sf::Text text(b.label, *font, 14);
  sf::FloatRect bounds = text.getLocalBounds();
  text.setPosition(b.x + (b.w - bounds.width) / 2.0f - bounds.left,
                   b.y + (b.h - bounds.height) / 2.0f - bounds.top);
  text.setFillColor(b.enabled ? sf::Color(246, 247, 250)
                              : sf::Color(140, 146, 160));
  win->draw(text);
}

// What it does: Draws a crimson primary button by delegating to drawStyledButton.
// Input:        win - window; b - button struct; font - UI font.
// Output:       None (void); draws the primary button onto win.
inline void drawButton(sf::RenderWindow *win, const Button &b, sf::Font *font) {
  drawStyledButton(win, b, font, true);
}

// What it does: Draws a dark-slate secondary button by delegating to drawStyledButton.
// Input:        win - window; b - button struct; font - UI font.
// Output:       None (void); draws the secondary button onto win.
inline void drawSecondaryButton(sf::RenderWindow *win, const Button &b,
                                sf::Font *font) {
  drawStyledButton(win, b, font, false);
}

// What it does: Checks whether a mouse click at (mx, my) lands inside an enabled button.
// Input:        b - button bounds and enabled flag; mx, my - mouse click coordinates.
// Output:       bool true when b is enabled and (mx, my) is inside b.
inline bool isClick(const Button &b, int mx, int my) {
  return b.enabled && mx >= b.x && mx <= b.x + b.w && my >= b.y &&
         my <= b.y + b.h;
}

// What it does: Draws an inline alert banner pill with a red (error) or green (info) indicator dot.
// Input:        win - window; font - UI font; msg - text; x, y, w - geometry; isError - style flag.
// Output:       None (void); draws nothing if msg is empty, otherwise draws banner onto win.
inline void drawAlertBanner(sf::RenderWindow *win, sf::Font *font,
                            const string &msg, float x, float y, float w,
                            bool isError) {
  if (msg.empty())
    return;
  sf::Color bg = isError ? sf::Color(68, 26, 34) : sf::Color(30, 40, 56);
  sf::Color dot = isError ? sf::Color(238, 68, 84) : sf::Color(110, 224, 168);
  drawRoundRect(win, x, y, w, 30.0f, 15.0f, bg);
  sf::CircleShape c(4.5f);
  c.setPosition(x + 12.0f, y + 10.5f);
  c.setFillColor(dot);
  win->draw(c);
  drawText(win, font, msg, x + 28.0f, y + 6.5f, sf::Color(230, 234, 242), 13);
}

// What it does: Draws a seat pill with free, booked, selected, hover, and reserved-border styling.
// Input:        win, font, x, y, w, h, label, booked, selected, reserved, selectedFill.
// Output:       None (void); draws the seat pill onto win.
inline void drawSeatPill(sf::RenderWindow *win, sf::Font *font, float x,
                         float y, float w, float h, const string &label,
                         bool booked, bool selected, bool reserved,
                         sf::Color selectedFill) {
  bool over = !booked && isHover(win, x, y, w, h);
  if (selected) {
    // Pulsing halo behind the pill; the opaque pill hides inner overlaps.
    drawRoundRect(win, x - 3.0f, y - 3.0f, w + 6.0f, h + 6.0f, 10.0f,
                  selectedFill);
  }
  // Composite the pulsing alpha over the dark card so the pill stays opaque.
  float a = selectedFill.a / 255.0f;
  sf::Color selectedOpaque((sf::Uint8)(25.0f + (selectedFill.r - 25) * a),
                           (sf::Uint8)(30.0f + (selectedFill.g - 30) * a),
                           (sf::Uint8)(42.0f + (selectedFill.b - 42) * a));
  sf::Color fill = booked     ? sf::Color(178, 30, 46)
                   : selected ? selectedOpaque
                              : sf::Color(34, 128, 86);
  if (over && !selected)
    fill = sf::Color(48, 160, 108);
  else if (over && selected)
    fill = sf::Color(58, 142, 246);
  sf::Color edge = reserved   ? sf::Color(232, 134, 174)
                   : selected ? sf::Color(116, 182, 255)
                   : booked   ? sf::Color(220, 68, 84)
                              : sf::Color(72, 176, 124);
  drawRoundRect(win, x - 1.0f, y - 1.0f, w + 2.0f, h + 2.0f, 9.0f, edge);
  drawRoundRect(win, x, y, w, h, 8.0f, fill);
  sf::Text text(label, *font, 12);
  sf::FloatRect b = text.getLocalBounds();
  text.setPosition(x + (w - b.width) / 2.0f - b.left,
                   y + (h - b.height) / 2.0f - b.top);
  text.setFillColor(sf::Color(248, 249, 252));
  win->draw(text);
}

// What it does: Strictly parses an integer from s after trimming spaces/CR/LF without throwing.
// Input:        s - input text; out - int reference modified in place on success.
// Output:       bool true if the entire trimmed string is a valid int, false otherwise.
inline bool safeStoi(const string &s, int &out) {
  string t = s;
  while (!t.empty() && (t.back() == '\r' || t.back() == '\n' || t.back() == ' '))
    t.pop_back();
  size_t start = 0;
  while (start < t.size() && t[start] == ' ')
    start++;
  t = t.substr(start);
  if (t.empty())
    return false;
  try {
    size_t pos = 0;
    int val = stoi(t, &pos);
    if (pos != t.size())
      return false;
    out = val;
    return true;
  } catch (...) {
    return false;
  }
}

// What it does: Strictly parses a double from s after trimming spaces/CR/LF without throwing.
// Input:        s - input text; out - double reference modified in place on success.
// Output:       bool true if the entire trimmed string is a valid double, false otherwise.
inline bool safeStod(const string &s, double &out) {
  string t = s;
  while (!t.empty() && (t.back() == '\r' || t.back() == '\n' || t.back() == ' '))
    t.pop_back();
  size_t start = 0;
  while (start < t.size() && t[start] == ' ')
    start++;
  t = t.substr(start);
  if (t.empty())
    return false;
  try {
    size_t pos = 0;
    double val = stod(t, &pos);
    if (pos != t.size())
      return false;
    out = val;
    return true;
  } catch (...) {
    return false;
  }
}

// What it does: Handles Backspace and printable ASCII input, rejecting '|' and ',' delimiters.
// Input:        input - text buffer modified in place; ev - SFML TextEntered event.
// Output:       None (void); appends or pops a character in input (max length 40).
inline void readTextBox(string &input, sf::Event &ev) {
  if (ev.type != sf::Event::TextEntered)
    return;
  sf::Uint32 ch = ev.text.unicode;
  if (ch == 8 && !input.empty())
    input.pop_back();
  else if (ch >= 32 && ch < 127 && ch != '|' && ch != ',' && input.size() < 40)
    input += (char)ch;
}

// What it does: Keeps the legacy showMessage API as a no-op because screens use inline banners.
// Input:        Three unnamed legacy parameters (window, font, message).
// Output:       None (void).
inline void showMessage(sf::RenderWindow *, sf::Font *, string) {}

#endif
