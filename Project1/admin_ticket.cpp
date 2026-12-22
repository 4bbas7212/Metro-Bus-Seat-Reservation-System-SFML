#include "admin_ticket.h"
#include "auth.h"
#include "seatmap.h"
#include "ui_helpers.h"
#include <cctype>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <sstream>

// What it does: Computes total booking fare with an optional 20% student discount.
// Input:        fare - base fare per seat; count - seat count; student - true for 20% discount.
// Output:       double total fare amount.
double calcFare(int fare, int count, bool student) {
  return fare * count * (student ? 0.80 : 1.0);
}

// What it does: Formats the 80% cancellation refund with one decimal place (e.g. "Rs 38.4").
// Input:        totalFare - original booking total fare.
// Output:       string formatted as "Rs <amount>".
string formatRefund(double totalFare) {
  ostringstream oss;
  oss << "Rs " << fixed << setprecision(1) << (totalFare * 0.80);
  return oss.str();
}

// What it does: Gets today's local date formatted as YYYY-MM-DD using <ctime>.
// Input:        None.
// Output:       string date like "2026-12-19", or "N/A" if localtime/strftime fails.
string getCurrentDate() {
  time_t now = time(nullptr);
  struct tm localTm;
#ifdef _WIN32
  localtime_s(&localTm, &now);
#else
  struct tm *tmp = localtime(&now);
  if (tmp)
    localTm = *tmp;
  else
    return "N/A";
#endif
  char buf[16];
  if (strftime(buf, sizeof(buf), "%Y-%m-%d", &localTm) == 0)
    return "N/A";
  return string(buf);
}

// What it does: Computes the next unique ticket number as max(existing ticketNo, 5000) + 1.
// Input:        b - read-only bookings array; cnt - number of bookings in b.
// Output:       int next ticket number (at least 5001).
int nextTicketNo(const Booking *b, int cnt) {
  int maxNo = 5000;
  for (int i = 0; i < cnt; i++)
    if (b[i].ticketNo > maxNo)
      maxNo = b[i].ticketNo;
  return maxNo + 1;
}

// What it does: Loads bookings from bookings.txt, skipping bad lines and defaulting missing date to "N/A".
// Input:        b - dynamic Booking array; cnt - count modified in place; cap - max capacity.
// Output:       None (void); fills b[0..cnt-1] and updates cnt.
void loadBookings(Booking *b, int &cnt, int cap) {
  cnt = 0;
  ifstream f("bookings.txt");
  string line, tok;
  while (getline(f, line) && cnt < cap) {
    while (!line.empty() && (line.back() == '\r' || line.back() == '\n'))
      line.pop_back();
    if (line.empty()) continue;
    stringstream ss(line);
    Booking bk;
    if (!getline(ss, tok, '|') || !safeStoi(tok, bk.ticketNo)) continue;
    if (!getline(ss, tok, '|') || !safeStoi(tok, bk.passengerId)) continue;
    if (!getline(ss, tok, '|') || !safeStoi(tok, bk.routeId)) continue;
    if (!getline(ss, tok, '|') || !safeStoi(tok, bk.seatCount)) continue;
    if (!getline(ss, bk.seatLabels, '|')) continue;
    if (!getline(ss, tok, '|') || !safeStod(tok, bk.totalFare)) continue;
    if (!getline(ss, bk.status, '|')) continue;
    while (!bk.status.empty() && (bk.status.back() == '\r' || bk.status.back() == '\n'))
      bk.status.pop_back();
    if (!getline(ss, bk.date, '|') || bk.date.empty())
      bk.date = "N/A";
    while (!bk.date.empty() && (bk.date.back() == '\r' || bk.date.back() == '\n'))
      bk.date.pop_back();
    if (bk.date.empty())
      bk.date = "N/A";
    b[cnt++] = bk;
  }
}

// What it does: Writes all bookings to bookings.txt as 8 '|'-separated fields including date.
// Input:        b - read-only dynamic Booking array; cnt - number of bookings to write.
// Output:       None (void); overwrites bookings.txt on disk.
void saveBookings(const Booking *b, int cnt) {
  ofstream f("bookings.txt");
  for (int i = 0; i < cnt; i++)
    f << b[i].ticketNo << "|" << b[i].passengerId << "|" << b[i].routeId << "|"
      << b[i].seatCount << "|" << b[i].seatLabels << "|" << b[i].totalFare
      << "|" << b[i].status << "|" << (b[i].date.empty() ? "N/A" : b[i].date)
      << "\n";
}

// What it does: Handles Cancel, Book Another Seat, and My Tickets clicks on the TICKET screen.
// Input:        ev - event; scr, msg, b, seats - modified in place; idx - active booking; routes, rCnt - routes.
// Output:       bool true only when a booking was actually cancelled, false otherwise.
bool handleTicket(sf::Event &ev, Screen &scr, string &msg, Booking *b, int idx,
                  Route routes[], int rCnt, char seats[MAX_ROUTES][ROWS][COLS]) {
  if (ev.type != sf::Event::MouseButtonPressed) return false;
  int mx = ev.mouseButton.x, my = ev.mouseButton.y;
  if (isClick({150, 502, 230, 44, "", b[idx].status == "Active"}, mx, my)) {
    b[idx].status = "Cancelled";
    int rIdx = -1;
    for (int i = 0; i < rCnt; i++)
      if (routes[i].id == b[idx].routeId) rIdx = i;
    if (rIdx >= 0) {
      stringstream ss(b[idx].seatLabels);
      string tok;
      while (getline(ss, tok, ','))
        if (tok.size() >= 2) {
          int row = -1, col = tok[0] - 'A';
          if (safeStoi(tok.substr(1), row)) {
            row -= 1;
            if (row >= 0 && row < ROWS && col >= 0 && col < COLS)
              seats[rIdx][row][col] = 'F';
          }
        }
      saveSeats(seats, rCnt);
    }
    msg = "Ticket cancelled. 80% Refund: " + formatRefund(b[idx].totalFare);
    return true;
  } else if (isClick({402, 502, 210, 44, "", true}, mx, my)) {
    scr = ROUTES;
    msg = "Select a route for your next seat.";
  } else if (isClick({666, 502, 194, 44, "", true}, mx, my)) {
    scr = MY_TICKETS;
    msg = "Viewing your bought tickets.";
  }
  return false;
}

// What it does: Draws comma-separated seat codes as horizontal pill badges on the ticket.
// Input:        win - window; font - UI font; seatLabels - e.g. "B3,B4"; x, y - start coords.
// Output:       None (void); draws one badge per seat onto win.
static void renderTicketSeatBadges(sf::RenderWindow *win, sf::Font *font,
                                   const string &seatLabels, float x, float y) {
  stringstream ss(seatLabels);
  string code;
  for (float cx = x; getline(ss, code, ','); cx += 56.0f)
    drawPillBadge(win, font, cx, y, code, sf::Color(68, 24, 34), sf::Color(246, 134, 148), 12);
}

// What it does: Renders the boarding-pass TICKET card including seats, fare, status, date, and buttons.
// Input:        win - window; font - UI font; b - booking; r - route; p - passenger; msg - banner text.
// Output:       None (void); draws the TICKET screen onto win.
void renderTicket(sf::RenderWindow *win, sf::Font *font, const Booking &b,
                  const Route &r, const Passenger &p, const string &msg) {
  sf::Color dim(168, 176, 192), white(244, 246, 250);
  drawShadowCard(win, 110, 106, 780, 514, 18);
  drawRoundRect(win, 111.5f, 107.5f, 777.0f, 10.0f, 5.0f, sf::Color(200, 30, 48));
  drawPillBadge(win, font, 150, 136, "METRO BUS  /  BOARDING PASS", sf::Color(68, 24, 34), sf::Color(246, 134, 148), 11);
  drawText(win, font, "Ticket #" + to_string(b.ticketNo), 150, 172, white, 26);
  drawText(win, font, "PASSENGER", 150, 224, dim, 11);
  drawText(win, font, p.name + "  (ID #" + to_string(b.passengerId) + ")", 150, 242, white, 17);
  drawText(win, font, "CORRIDOR", 150, 286, dim, 11);
  drawText(win, font, r.from + "  ->  " + r.to, 150, 304, white, 17);
  drawText(win, font, "RESERVED SEATS", 150, 348, dim, 11);
  renderTicketSeatBadges(win, font, b.seatLabels, 150, 368);
  drawText(win, font, "TOTAL FARE PAID", 150, 418, dim, 11);
  drawText(win, font, "Rs." + to_string((int)b.totalFare), 150, 436, sf::Color(250, 206, 98), 24);
  for (float y = 132.0f; y < 584.0f; y += 16.0f) {
    sf::CircleShape hole(3.5f);
    hole.setPosition(636.0f, y);
    hole.setFillColor(sf::Color(13, 16, 23));
    win->draw(hole);
  }
  drawText(win, font, "BUS & DEPARTURE", 666, 148, dim, 11);
  drawPillBadge(win, font, 666, 172, r.busNo, sf::Color(32, 38, 52), white, 14);
  drawText(win, font, "Departure Time", 666, 224, dim, 11);
  drawText(win, font, r.time, 666, 244, white, 18);
  drawText(win, font, "TICKET STATUS", 666, 296, dim, 11);
  bool isAct = (b.status == "Active");
  drawPillBadge(win, font, 666, 320, isAct ? "ACTIVE" : "CANCELLED",
                isAct ? sf::Color(26, 74, 52) : sf::Color(78, 28, 36),
                isAct ? sf::Color(110, 224, 168) : sf::Color(246, 134, 148), 13);
  drawText(win, font, "Refund Policy: 80% before departure", 666, 378, sf::Color(148, 156, 174), 11);
  drawText(win, font, "Booking Date", 666, 412, dim, 11);
  drawText(win, font, b.date.empty() ? "N/A" : b.date, 666, 432, white, 16);
  drawSecondaryButton(win, {150, 502, 230, 44, "Cancel Ticket (80% Refund)", isAct}, font);
  drawButton(win, {402, 502, 210, 44, "Book Another Seat", true}, font);
  drawSecondaryButton(win, {666, 502, 194, 44, "My Tickets", true}, font);
  drawAlertBanner(win, font, msg, 150, 564, 462, false);
}

// What it does: Checks that fareStr contains digits only and parses to a positive integer.
// Input:        fareStr - text to validate; fare - output int modified in place on success.
// Output:       bool true when valid and > 0, false otherwise.
static bool isValidPositiveFare(const string &fareStr, int &fare) {
  if (fareStr.empty())
    return false;
  for (size_t i = 0; i < fareStr.size(); i++)
    if (!isdigit((unsigned char)fareStr[i]))
      return false;
  return safeStoi(fareStr, fare) && fare > 0;
}

// What it does: Checks that t matches HH:MM (24-hour) or HH:MM AM/PM (12-hour).
// Input:        t - departure time string to validate.
// Output:       bool true when the format and hour/minute ranges are valid, false otherwise.
static bool isValidDepartureTime(const string &t) {
  if (t.size() != 5 && t.size() != 8)
    return false;
  if (!isdigit((unsigned char)t[0]) || !isdigit((unsigned char)t[1]) ||
      t[2] != ':' || !isdigit((unsigned char)t[3]) ||
      !isdigit((unsigned char)t[4]))
    return false;
  int hh = (t[0] - '0') * 10 + (t[1] - '0');
  int mm = (t[3] - '0') * 10 + (t[4] - '0');
  if (mm < 0 || mm > 59)
    return false;
  if (t.size() == 5)
    return hh >= 0 && hh <= 23;
  if (t[5] != ' ')
    return false;
  char a = (char)toupper((unsigned char)t[6]);
  char m = (char)toupper((unsigned char)t[7]);
  if (!((a == 'A' || a == 'P') && m == 'M'))
    return false;
  return hh >= 1 && hh <= 12;
}

// What it does: Handles admin Edit Selected and Add New Route clicks with fare/time validation.
// Input:        mx, my - click coords; msg, routes, rCnt, seats, st - modified in place.
// Output:       None (void); updates routes/seats, saves files, and sets status/error msg.
static void handleAdminRouteAction(int mx, int my, string &msg, Route routes[],
                                   int &rCnt, char seats[MAX_ROUTES][ROWS][COLS], AdminState &st) {
  if (st.subForm == 0) {
    if (isClick({536, 324, 404, 38, "", true}, mx, my)) st.field = 0;
    else if (isClick({536, 396, 404, 38, "", true}, mx, my)) st.field = 1;
    else if (isClick({536, 456, 404, 42, "", true}, mx, my) && rCnt > 0) {
      int f = 0;
      if (!isValidPositiveFare(st.fareStr, f)) {
        st.isError = true;
        msg = "Fare must be digits only and greater than 0.";
        return;
      }
      if (!isValidDepartureTime(st.timeStr)) {
        st.isError = true;
        msg = "Time must match HH:MM or HH:MM AM/PM.";
        return;
      }
      routes[st.routeIdx].fare = f;
      routes[st.routeIdx].time = st.timeStr;
      saveRoutes(routes, rCnt);
      st.isError = false;
      msg = "Updated " + routes[st.routeIdx].busNo + " schedule and fare.";
    }
    return;
  }
  for (int i = 0; i < 5; i++)
    if (isClick({536, 314.0f + i * 52.0f, 404, 32, "", true}, mx, my)) st.field = i;
  if (!isClick({536, 578, 404, 40, "", true}, mx, my)) return;
  int fareVal = 0;
  if (rCnt >= MAX_ROUTES) {
    st.isError = true;
    msg = "Maximum 10 routes reached.";
  } else if (st.busNo.empty() || st.from.empty() || st.to.empty() || st.newTime.empty() || st.newFare.empty()) {
    st.isError = true;
    msg = "Complete all 5 fields with a positive fare.";
  } else if (!isValidDepartureTime(st.newTime)) {
    st.isError = true;
    msg = "Time must match HH:MM or HH:MM AM/PM.";
  } else if (!isValidPositiveFare(st.newFare, fareVal)) {
    st.isError = true;
    msg = "Fare must be digits only and greater than 0.";
  } else {
    int nextId = 1;
    for (int i = 0; i < rCnt; i++)
      if (routes[i].id >= nextId) nextId = routes[i].id + 1;
    routes[rCnt] = {nextId, st.from, st.to, st.newTime, st.busNo, ROWS * COLS, fareVal};
    for (int r = 0; r < ROWS; r++)
      for (int c = 0; c < COLS; c++) seats[rCnt][r][c] = 'F';
    rCnt++;
    saveRoutes(routes, rCnt);
    saveSeats(seats, rCnt);
    st.busNo = st.from = st.to = st.newTime = st.newFare = "";
    st.isError = false;
    msg = "New route added with 40 free seats.";
  }
}

// What it does: Handles admin tabs, scrolling, route selection/editing, search typing, and field input.
// Input:        ev - event; msg, routes, rCnt, seats, st - modified in place; bCnt, users, uCnt - read data.
// Output:       None (void); updates admin state, route data, and banner msg.
void handleAdmin(sf::Event &ev, string &msg, Route routes[], int &rCnt,
                 char seats[MAX_ROUTES][ROWS][COLS], int bCnt,
                 Passenger users[], int uCnt, AdminState &st) {
  Passenger results[MAX_USERS];
  int resCount = 0;
  if (st.tab == 2) searchPassengers(users, uCnt, st.searchQuery, results, resCount);
  int itemCnt = (st.tab == 1) ? bCnt : (st.tab == 2 ? resCount : rCnt);
  int maxScroll = itemCnt > 6 ? itemCnt - 6 : 0;
  if (ev.type == sf::Event::MouseWheelScrolled) {
    st.listOffset -= (int)ev.mouseWheelScroll.delta;
    if (st.listOffset < 0) st.listOffset = 0;
    if (st.listOffset > maxScroll) st.listOffset = maxScroll;
    return;
  }
  if (ev.type == sf::Event::MouseButtonPressed) {
    int mx = ev.mouseButton.x, my = ev.mouseButton.y;
    if (isClick({32, 206, 200, 36, "", true}, mx, my)) { st.tab = 0; st.listOffset = 0; st.searchFocus = false; return; }
    if (isClick({240, 206, 230, 36, "", true}, mx, my)) { st.tab = 1; st.listOffset = 0; st.searchFocus = false; return; }
    if (isClick({476, 206, 200, 36, "", true}, mx, my)) {
      st.tab = 2; st.listOffset = 0; st.searchFocus = true; st.isError = false;
      msg = "Type a passenger name to search.";
      return;
    }
    if (st.tab == 1 || st.tab == 2) {
      if (isClick({790, 615, 82, 32, "", st.listOffset > 0}, mx, my)) { st.listOffset--; return; }
      if (isClick({884, 615, 84, 32, "", st.listOffset < maxScroll}, mx, my)) { st.listOffset++; return; }
      if (st.tab == 2) {
        if (isClick({54, 294, 420, 40, "", true}, mx, my)) { st.searchFocus = true; st.isError = false; }
        else st.searchFocus = false;
      }
      return;
    }
    if (isClick({536, 266, 196, 32, "", true}, mx, my)) { st.subForm = 0; st.field = 0; return; }
    if (isClick({744, 266, 196, 32, "", true}, mx, my)) { st.subForm = 1; st.field = 0; return; }
    for (int i = st.listOffset; i < rCnt && i < st.listOffset + 6; i++) {
      if (isClick({50, 294.0f + (i - st.listOffset) * 52.0f, 424, 42, "", true}, mx, my)) {
        st.routeIdx = i; st.fareStr = to_string(routes[i].fare); st.timeStr = routes[i].time;
        st.subForm = 0; st.isError = false;
        msg = "Selected " + routes[i].busNo + " for editing.";
        return;
      }
    }
    handleAdminRouteAction(mx, my, msg, routes, rCnt, seats, st);
    return;
  }
  if (st.tab == 2 && st.searchFocus && ev.type == sf::Event::TextEntered) {
    readTextBox(st.searchQuery, ev);
    st.listOffset = 0;
    searchPassengers(users, uCnt, st.searchQuery, results, resCount);
    st.isError = false;
    msg = resCount == 0 ? "No passenger names match your search." : "Found " + to_string(resCount) + " matching passenger(s).";
    return;
  }
  if (st.tab != 0) return;
  if (st.subForm == 0) readTextBox(st.field == 0 ? st.fareStr : st.timeStr, ev);
  else {
    string *fields[5] = {&st.busNo, &st.from, &st.to, &st.newTime, &st.newFare};
    if (st.field >= 0 && st.field < 5) readTextBox(*fields[st.field], ev);
  }
}

// What it does: Draws one KPI summary card at the top of the ADMIN screen.
// Input:        win - window; font - UI font; x - left coord; label, val - text; accent - bar color.
// Output:       None (void); draws the KPI card onto win.
static void renderAdminKpi(sf::RenderWindow *win, sf::Font *font, float x,
                           const string &label, const string &val, sf::Color accent) {
  drawShadowCard(win, x, 94, 298, 94, 14);
  drawRoundRect(win, x + 16, 110, 5, 62, 2.5f, accent);
  drawText(win, font, label, x + 34, 112, sf::Color(168, 176, 192), 12);
  drawText(win, font, val, x + 34, 138, sf::Color(244, 246, 250), 24);
}

// What it does: Draws up to 6 scrolled bookings in the ADMIN All Bookings tab.
// Input:        win - window; font - UI font; b, bCnt, routes, rCnt, users, uCnt - data; offset - scroll.
// Output:       None (void); draws the bookings ledger table onto win.
static void renderAdminBookingsTab(sf::RenderWindow *win, sf::Font *font, const Booking *b,
                                   int bCnt, const Route routes[], int rCnt,
                                   const Passenger users[], int uCnt, int offset) {
  drawShadowCard(win, 32, 252, 936, 404, 16);
  const char *hdr[6] = {"TICKET", "PASSENGER", "CORRIDOR", "SEATS", "FARE", "STATUS"};
  const float hx[6] = {54, 148, 342, 594, 726, 834};
  for (int i = 0; i < 6; i++) drawText(win, font, hdr[i], hx[i], 268, sf::Color(168, 176, 192), 11);
  if (bCnt == 0) { drawText(win, font, "No bookings yet.", 54, 320, sf::Color(168, 176, 192), 15); return; }
  for (int i = offset, shown = 0; i < bCnt && shown < 6; i++, shown++) {
    float y = 288.0f + shown * 54.0f;
    drawRoundRect(win, 48, y, 904, 46, 10, sf::Color(19, 23, 33));
    int uIdx = findUserRec(users, uCnt, b[i].passengerId);
    string pName = uIdx >= 0 ? users[uIdx].name : "ID #" + to_string(b[i].passengerId), rName = "-";
    for (int r = 0; r < rCnt; r++)
      if (routes[r].id == b[i].routeId) rName = routes[r].from + " -> " + routes[r].to;
    drawText(win, font, "#" + to_string(b[i].ticketNo), 54, y + 14, 13);
    drawText(win, font, pName, 148, y + 14, 13);
    drawText(win, font, rName, 342, y + 14, sf::Color(206, 212, 224), 13);
    drawText(win, font, b[i].seatLabels, 594, y + 14, 13);
    drawText(win, font, "Rs." + to_string((int)b[i].totalFare), 726, y + 14, sf::Color(250, 206, 98), 13);
    bool act = (b[i].status == "Active");
    drawPillBadge(win, font, 834, y + 10, act ? "ACTIVE" : "CANCELLED",
                  act ? sf::Color(26, 74, 52) : sf::Color(78, 28, 36),
                  act ? sf::Color(110, 224, 168) : sf::Color(246, 134, 148), 11);
  }
}

// What it does: Draws the ADMIN Search Passengers box and up to 6 matching passenger rows.
// Input:        win - window; font - UI font; st - admin state; results, resCount - matched passengers.
// Output:       None (void); draws the passenger search tab onto win.
static void renderAdminSearchTab(sf::RenderWindow *win, sf::Font *font, const AdminState &st,
                                 const Passenger results[], int resCount) {
  drawShadowCard(win, 32, 252, 936, 404, 16);
  drawInputBox(win, font, 54, 294, 420, 40, "Search Passenger by Name:", st.searchQuery, "e.g. Rehan", st.searchFocus, false);
  drawPillBadge(win, font, 500, 304, to_string(resCount) + (resCount == 1 ? " MATCH" : " MATCHES"),
                sf::Color(32, 38, 52), sf::Color(186, 194, 210), 11);
  const char *hdr[4] = {"PASSENGER", "CNIC", "CATEGORY", "USERNAME"};
  const float hx[4] = {62, 310, 470, 630};
  for (int i = 0; i < 4; i++) drawText(win, font, hdr[i], hx[i], 350, sf::Color(168, 176, 192), 11);
  if (resCount == 0) {
    drawText(win, font, st.searchQuery.empty() ? "No registered passengers found." : "No passenger name contains \"" + st.searchQuery + "\".",
             62, 392, sf::Color(168, 176, 192), 15);
    return;
  }
  for (int i = st.listOffset, shown = 0; i < resCount && shown < 6; i++, shown++) {
    float y = 370.0f + shown * 40.0f;
    drawRoundRect(win, 48, y, 904, 36, 9, sf::Color(19, 23, 33));
    drawText(win, font, "#" + to_string(results[i].passengerId), 62, y + 10, sf::Color(250, 206, 98), 13);
    drawText(win, font, results[i].name, 126, y + 10, sf::Color(244, 246, 250), 13);
    drawText(win, font, results[i].cnic, 310, y + 10, sf::Color(206, 212, 224), 13);
    bool sc = (results[i].category == "Student");
    drawPillBadge(win, font, 470, y + 6, results[i].category, sc ? sf::Color(70, 52, 24) : sf::Color(32, 38, 52),
                  sc ? sf::Color(250, 206, 98) : sf::Color(186, 194, 210), 11);
    drawText(win, font, results[i].username, 630, y + 10, sf::Color(206, 212, 224), 13);
  }
}

// What it does: Renders the ADMIN KPI cards, tabs, alert banner, and the active tab panel.
// Input:        win - window; font - UI font; routes, rCnt, b, bCnt, st, users, uCnt, msg - state/data.
// Output:       None (void); draws the complete ADMIN screen onto win.
void renderAdmin(sf::RenderWindow *win, sf::Font *font, const Route routes[],
                 int rCnt, const Booking *b, int bCnt, const AdminState &st,
                 Passenger users[], int uCnt, const string &msg) {
  double rev = 0;
  int activeB = 0;
  for (int i = 0; i < bCnt; i++) {
    rev += b[i].status == "Active" ? b[i].totalFare : b[i].totalFare * 0.20;
    if (b[i].status == "Active") activeB++;
  }
  renderAdminKpi(win, font, 32, "TOTAL REVENUE (NET)", "Rs." + to_string((int)rev), sf::Color(38, 152, 98));
  renderAdminKpi(win, font, 351, "ACTIVE BOOKINGS", to_string(activeB), sf::Color(228, 166, 40));
  renderAdminKpi(win, font, 670, "ACTIVE ROUTES", to_string(rCnt), sf::Color(200, 30, 48));
  const Button tabs[3] = {{32, 206, 200, 36, "Manage Routes", true},
                          {240, 206, 230, 36, "All Bookings", true},
                          {476, 206, 200, 36, "Search Passengers", true}};
  for (int i = 0; i < 3; i++)
    if (st.tab == i) drawButton(win, tabs[i], font);
    else drawSecondaryButton(win, tabs[i], font);
  drawAlertBanner(win, font, msg, 688, 209, 280, st.isError);
  if (st.tab == 1 || st.tab == 2) {
    Passenger results[MAX_USERS];
    int resCount = 0;
    if (st.tab == 1) renderAdminBookingsTab(win, font, b, bCnt, routes, rCnt, users, uCnt, st.listOffset);
    else { searchPassengers(users, uCnt, st.searchQuery, results, resCount); renderAdminSearchTab(win, font, st, results, resCount); }
    int maxS = (st.tab == 1 ? bCnt : resCount) > 6 ? (st.tab == 1 ? bCnt : resCount) - 6 : 0;
    drawSecondaryButton(win, {790, 615, 82, 32, "Prev", st.listOffset > 0}, font);
    drawSecondaryButton(win, {884, 615, 84, 32, "Next", st.listOffset < maxS}, font);
    return;
  }
  drawShadowCard(win, 32, 252, 460, 404, 16);
  drawText(win, font, "Fleet Routes (Click to Edit)", 50, 264, 16);
  for (int i = st.listOffset; i < rCnt && i < st.listOffset + 6; i++) {
    int rBkgs = 0;
    for (int j = 0; j < bCnt; j++)
      if (b[j].routeId == routes[i].id && b[j].status == "Active") rBkgs++;
    string lbl = routes[i].busNo + "  " + routes[i].from + " -> " + routes[i].to + "  (" + to_string(rBkgs) + " bkgs, Rs." + to_string(routes[i].fare) + ")";
    Button btn = {50, 294.0f + (i - st.listOffset) * 52.0f, 424, 42, lbl, true};
    if (i == st.routeIdx) drawButton(win, btn, font);
    else drawSecondaryButton(win, btn, font);
  }
  drawShadowCard(win, 510, 252, 458, 404, 16);
  const Button sub[2] = {{536, 266, 196, 32, "Edit Selected", true}, {744, 266, 196, 32, "Add New Route", true}};
  for (int i = 0; i < 2; i++)
    if (st.subForm == i) drawButton(win, sub[i], font);
    else drawSecondaryButton(win, sub[i], font);
  if (st.subForm == 0) {
    drawInputBox(win, font, 536, 324, 404, 38, "Fare (Rs.)", st.fareStr, "e.g. 50", st.field == 0, false);
    drawInputBox(win, font, 536, 396, 404, 38, "Departure Time", st.timeStr, "e.g. 08:00 AM", st.field == 1, false);
    drawButton(win, {536, 456, 404, 42, "Save Route Changes", true}, font);
  } else {
    const string lbls[5] = {"Bus No", "Origin", "Destination", "Time", "Fare"};
    const string vals[5] = {st.busNo, st.from, st.to, st.newTime, st.newFare};
    for (int i = 0; i < 5; i++)
      drawInputBox(win, font, 536, 314.0f + i * 52.0f, 404, 32, lbls[i], vals[i], lbls[i], st.field == i, false);
    drawButton(win, {536, 578, 404, 40, "Add New Route", true}, font);
  }
}
