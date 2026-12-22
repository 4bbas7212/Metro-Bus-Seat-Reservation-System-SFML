#include "seatmap.h"
#include "admin_ticket.h"
#include "ui_helpers.h"

// Fast animation counter and ring state for the brief seat-click effect.
static int animCounter = 0;
static int ringStartFrame = -1000, ringRow = -1, ringCol = -1;

// What it does: Counts seats marked 'F' (free) on the specified route.
// Input:        seats - read-only 3D seat matrix; rIdx - route index in [0, MAX_ROUTES).
// Output:       int number of free seats on that route.
int countFree(const char seats[MAX_ROUTES][ROWS][COLS], int rIdx) {
  int freeCount = 0;
  for (int i = 0; i < ROWS; i++)
    for (int j = 0; j < COLS; j++)
      if (seats[rIdx][i][j] == 'F')
        freeCount++;
  return freeCount;
}

// What it does: Builds a comma-separated list of selected seat codes (e.g. "B3,B4").
// Input:        sel - read-only 10x4 selection boolean grid.
// Output:       string of comma-separated seat labels, or empty if none selected.
string getSeatLabels(const bool sel[ROWS][COLS]) {
  string out = "", cols = "ABCD";
  for (int i = 0; i < ROWS; i++)
    for (int j = 0; j < COLS; j++)
      if (sel[i][j])
        out += (out.empty() ? "" : ",") + string(1, cols[j]) + to_string(i + 1);
  return out;
}

// What it does: Handles clicks on route "Select Seats" buttons and initializes seat-map state.
// Input:        ev - event; scr, msg, st - modified in place; routes, rCnt, seats - read-only data.
// Output:       None (void); switches scr to SEATMAP and clears st.sel on a valid click.
void handleRoutes(sf::Event &ev, Screen &scr, string &msg, const Route routes[],
                  int rCnt, const char seats[MAX_ROUTES][ROWS][COLS],
                  MapState &st) {
  (void)routes;
  if (ev.type != sf::Event::MouseButtonPressed)
    return;
  int mx = ev.mouseButton.x, my = ev.mouseButton.y;
  for (int i = 0; i < rCnt; i++) {
    float ry = 148.0f + i * 52.0f;
    int freeS = countFree(seats, i);
    if (isClick({822.0f, ry + 6.0f, 130.0f, 34.0f, "", freeS > 0}, mx, my)) {
      st.routeIdx = i;
      st.selCount = 0;
      st.isError = false;
      for (int r = 0; r < ROWS; r++)
        for (int c = 0; c < COLS; c++)
          st.sel[r][c] = false;
      scr = SEATMAP;
      msg = "Select up to 4 seats. Rows 1-2 require Women/Children access.";
      return;
    }
  }
}

// What it does: Draws one horizontal route card with bus badge, stops, time, fare, free seats, and button.
// Input:        win - window; font - UI font; r - route data; freeS - free seat count; y - top Y coord.
// Output:       None (void); draws the route row onto win.
static void renderRouteRow(sf::RenderWindow *win, sf::Font *font,
                           const Route &r, int freeS, float y) {
  drawShadowCard(win, 32.0f, y, 936.0f, 46.0f, 10.0f);
  drawPillBadge(win, font, 48.0f, y + 11.0f, r.busNo,
                sf::Color(68, 24, 34), sf::Color(246, 134, 148), 11);
  drawText(win, font, r.from + " -> " + r.to, 138.0f, y + 13.0f,
           sf::Color(244, 246, 250), 15);
  drawText(win, font, r.time, 456.0f, y + 14.0f, sf::Color(186, 194, 210), 14);
  drawPillBadge(win, font, 574.0f, y + 11.0f, "Rs." + to_string(r.fare),
                sf::Color(70, 52, 24), sf::Color(250, 206, 98), 11);
  sf::Color seatCol = freeS == 0    ? sf::Color(230, 80, 96)
                      : freeS <= 10 ? sf::Color(250, 206, 98)
                                    : sf::Color(110, 224, 168);
  drawText(win, font, to_string(freeS) + "/" + to_string(ROWS * COLS) + " Free",
           684.0f, y + 14.0f, seatCol, 14);
  drawButton(win,
             {822.0f, y + 6.0f, 130.0f, 34.0f,
              freeS > 0 ? "Select Seats" : "Full", freeS > 0},
             font);
}

// What it does: Renders the ROUTES screen header, alert banner, and all route rows (or empty state).
// Input:        win - window; font - UI font; routes, rCnt, seats - route/seat data; msg - banner text.
// Output:       None (void); draws the routes screen onto win.
void renderRoutes(sf::RenderWindow *win, sf::Font *font, const Route routes[],
                  int rCnt, const char seats[MAX_ROUTES][ROWS][COLS],
                  const string &msg) {
  drawText(win, font, "Metro Bus Departures", 32, 92,
           sf::Color(244, 246, 250), 22);
  drawText(win, font, "Choose a route to view seats and book.", 32, 120,
           sf::Color(168, 176, 192), 13);
  drawAlertBanner(win, font, msg, 510, 98, 458, false);
  for (int i = 0; i < rCnt; i++)
    renderRouteRow(win, font, routes[i], countFree(seats, i),
                   148.0f + i * 52.0f);
  if (rCnt == 0) {
    drawShadowCard(win, 32, 160, 936, 120, 14);
    drawText(win, font, "No routes available. Ask an administrator to add one.",
             60, 208, sf::Color(178, 186, 204), 15);
  }
}

// What it does: Deselects any chosen seats in Rows 1-2 and decrements st.selCount accordingly.
// Input:        st - map state modified in place (sel and selCount).
// Output:       None (void); clears reserved-row selections in st.
static void clearReservedSelection(MapState &st) {
  for (int r = 0; r < 2; r++)
    for (int c = 0; c < COLS; c++)
      if (st.sel[r][c]) {
        st.sel[r][c] = false;
        st.selCount--;
      }
}

// What it does: Handles Women/Children toggle, seat clicks, and booking confirmation (capacity checked first).
// Input:        ev - event; scr, msg, seats, st, confirm - modified in place; routes - route data; canBook - capacity flag.
// Output:       None (void); updates selection, marks seats 'B' when confirmed, or sets an error banner.
void handleSeatMap(sf::Event &ev, Screen &scr, string &msg, Route routes[],
                   char seats[MAX_ROUTES][ROWS][COLS], MapState &st,
                   bool canBook, bool &confirm) {
  if (ev.type != sf::Event::MouseButtonPressed)
    return;
  int mx = ev.mouseButton.x, my = ev.mouseButton.y, rIdx = st.routeIdx;
  if (isClick({550, 232, 394, 40, "", true}, mx, my)) {
    st.womanChild = !st.womanChild;
    if (!st.womanChild)
      clearReservedSelection(st);
    st.isError = false;
    msg = st.womanChild ? "Women/Children rows (1-2) unlocked."
                        : "Women/Children rows (1-2) locked.";
  } else if (isClick({550, 426, 394, 46, "", true}, mx, my)) {
    if (st.selCount < 1) {
      st.isError = true;
      msg = "Please select at least 1 seat before confirming.";
      return;
    }
    if (!canBook) {
      st.isError = true;
      msg = "Booking capacity reached. Cannot confirm.";
      return;
    }
    for (int i = 0; i < ROWS; i++)
      for (int j = 0; j < COLS; j++)
        if (st.sel[i][j])
          seats[rIdx][i][j] = 'B';
    confirm = true;
    st.isError = false;
    scr = TICKET;
    msg = "Booking confirmed and e-ticket issued.";
  } else {
    for (int i = 0; i < ROWS; i++) {
      for (int j = 0; j < COLS; j++) {
        float x = 112.0f + j * 74.0f + (j >= 2 ? 48.0f : 0.0f);
        float y = 186.0f + i * 44.0f;
        if (isClick({x, y, 58.0f, 32.0f, "", true}, mx, my)) {
          if (seats[rIdx][i][j] == 'B') {
            st.isError = true;
            msg = "Seat already booked. Pick an emerald seat.";
          } else if (i < 2 && !st.womanChild) {
            st.isError = true;
            msg = "Rows 1-2 are reserved for Women/Children.";
          } else if (st.sel[i][j]) {
            st.sel[i][j] = false;
            st.selCount--;
            st.isError = false;
            msg = "Seat deselected.";
          } else if (st.selCount >= 4) {
            st.isError = true;
            msg = "Maximum 4 seats allowed per booking.";
          } else {
            st.sel[i][j] = true;
            st.selCount++;
            ringRow = i;
            ringCol = j;
            ringStartFrame = animCounter;
            st.isError = false;
            msg = "Seat added to your reservation.";
          }
          return;
        }
      }
    }
  }
}

// What it does: Draws the 10x4 bus seat grid, Women/Children highlight, and click halo animation.
// Input:        win - window; font - UI font; seats - seat matrix; st - read-only map state.
// Output:       None (void); draws the cabin seat grid onto win and advances animCounter.
static void renderBusCabin(sf::RenderWindow *win, sf::Font *font,
                           const char seats[MAX_ROUTES][ROWS][COLS],
                           const MapState &st) {
  sf::Color selectionColor(36, 118, 224);
  animCounter++;
  drawShadowCard(win, 32, 92, 474, 560, 16);
  drawText(win, font, "Select Seats", 56, 112, sf::Color(244, 246, 250), 18);
  drawText(win, font, "Pink border: Women/Children (R1-R2)", 236, 117,
           sf::Color(232, 134, 174), 12);
  string cols = "ABCD";
  for (int j = 0; j < COLS; j++) {
    float x = 112.0f + j * 74.0f + (j >= 2 ? 48.0f : 0.0f);
    drawText(win, font, string(1, cols[j]), x + 23.0f, 156.0f,
             sf::Color(168, 176, 192), 12);
  }
  drawRoundRect(win, 48.0f, 178.0f, 412.0f, 92.0f, 12.0f,
                sf::Color(168, 72, 118, 95));
  drawRoundRect(win, 49.5f, 179.5f, 409.0f, 89.0f, 10.5f,
                sf::Color(62, 26, 48));
  for (int i = 0; i < ROWS; i++) {
    float y = 186.0f + i * 44.0f;
    drawText(win, font, "R" + to_string(i + 1), 60.0f, y + 8.0f,
             i < 2 ? sf::Color(232, 134, 174) : sf::Color(148, 156, 174), 12);
    for (int j = 0; j < COLS; j++) {
      float x = 112.0f + j * 74.0f + (j >= 2 ? 48.0f : 0.0f);
      string label = string(1, cols[j]) + to_string(i + 1);
      drawSeatPill(win, font, x, y, 58.0f, 32.0f, label,
                   seats[st.routeIdx][i][j] == 'B', st.sel[i][j], i < 2,
                   selectionColor);
    }
  }
  // Brief expanding glow/ring on the most recently clicked seat (one tick per
  // rendered frame at ~60 FPS, so the effect lasts about 0.3 seconds).
  if (ringRow >= 0) {
    int age = animCounter - ringStartFrame;
    if (age > 18) {
      ringRow = ringCol = -1;
    } else {
      float grow = age / 18.0f;
      float radius = 12.0f + grow * 24.0f;
      float cx =
          112.0f + ringCol * 74.0f + (ringCol >= 2 ? 48.0f : 0.0f) + 29.0f;
      float cy = 186.0f + ringRow * 44.0f + 16.0f;
      sf::CircleShape halo(radius);
      halo.setOrigin(radius, radius);
      halo.setPosition(cx, cy);
      halo.setFillColor(
          sf::Color(250, 206, 98, (sf::Uint8)(55.0f * (1.0f - grow))));
      halo.setOutlineThickness(2.5f);
      halo.setOutlineColor(
          sf::Color(250, 206, 98, (sf::Uint8)(235.0f * (1.0f - grow))));
      win->draw(halo);
    }
  }
}

// What it does: Renders the bus cabin alongside the route summary, fare box, legend, and alert banner.
// Input:        win - window; font - UI font; r - selected route; seats - matrix; st - state; msg - banner.
// Output:       None (void); draws the complete SEATMAP screen onto win.
void renderSeatMap(sf::RenderWindow *win, sf::Font *font, const Route &r,
                   const char seats[MAX_ROUTES][ROWS][COLS],
                   const MapState &st, const string &msg) {
  renderBusCabin(win, font, seats, st);
  drawShadowCard(win, 526, 92, 442, 560, 16);
  drawText(win, font, r.from + " -> " + r.to, 550, 114,
           sf::Color(244, 246, 250), 20);
  drawText(win, font, r.busNo + "  |  " + r.time + "  |  Rs." + to_string(r.fare),
           550, 144, sf::Color(168, 176, 192), 13);
  string labels = getSeatLabels(st.sel);
  drawText(win, font,
           "Selected (" + to_string(st.selCount) + "/4): " +
               (labels.empty() ? "None" : labels),
           550, 186, sf::Color(220, 224, 234), 14);
  drawSecondaryButton(
      win,
      {550, 232, 394, 40,
       st.womanChild ? "Women/Children (R1-R2): ON"
                     : "Women/Children (R1-R2): OFF",
       true},
      font);
  drawText(win, font,
           st.student ? "Category: Student (20% off)"
                      : "Category: Standard",
           550, 296,
           st.student ? sf::Color(110, 224, 168) : sf::Color(186, 194, 210),
           14);
  int total = (int)calcFare(r.fare, st.selCount, st.student);
  drawRoundRect(win, 550, 346, 394, 62, 12, sf::Color(18, 22, 32));
  drawText(win, font, "Total Fare", 568, 366, sf::Color(186, 194, 210), 15);
  drawText(win, font, "Rs." + to_string(total), 840, 362,
           sf::Color(250, 206, 98), 22);
  drawButton(win, {550, 426, 394, 46, "Confirm Booking", true}, font);
  drawRoundRect(win, 550, 496, 12, 12, 6, sf::Color(34, 128, 86));
  drawText(win, font, "Free", 568, 494, sf::Color(186, 194, 210), 12);
  drawRoundRect(win, 616, 496, 12, 12, 6, sf::Color(178, 30, 46));
  drawText(win, font, "Booked", 634, 494, sf::Color(186, 194, 210), 12);
  drawRoundRect(win, 696, 496, 12, 12, 6, sf::Color(36, 118, 224));
  drawText(win, font, "Selected", 714, 494, sf::Color(186, 194, 210), 12);
  drawRoundRect(win, 782, 495, 14, 14, 5, sf::Color(168, 72, 118));
  drawRoundRect(win, 783.5f, 496.5f, 11, 11, 4, sf::Color(62, 26, 48));
  drawText(win, font, "Women/Child", 802, 494, sf::Color(232, 134, 174), 12);
  drawAlertBanner(win, font, msg, 550, 540, 394, st.isError);
}
