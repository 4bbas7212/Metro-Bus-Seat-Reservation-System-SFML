#include "history.h"
#include "admin_ticket.h"
#include "auth.h"
#include "seatmap.h"
#include "ui_helpers.h"
#include <cctype>
#include <sstream>

// What it does: Converts every character in a string to lowercase for case-insensitive matching.
// Input:        s - input string passed by value.
// Output:       string containing the lowercase copy of s.
static string toLowerStr(string s) {
  for (size_t i = 0; i < s.size(); i++)
    s[i] = (char)tolower((unsigned char)s[i]);
  return s;
}

// What it does: Checks whether a booking matches query by ticket number, passenger name, or username.
// Input:        b - booking; users, userCount - passenger lookup array; query - search text.
// Output:       bool true if query is empty or matches any field, false otherwise.
bool bookingMatchesSearch(const Booking &b, const Passenger users[],
                          int userCount, const string &query) {
  if (query.empty())
    return true;
  string q = toLowerStr(query);
  if (to_string(b.ticketNo).find(q) != string::npos)
    return true;
  int uIdx = findUserRec(users, userCount, b.passengerId);
  if (uIdx >= 0) {
    if (toLowerStr(users[uIdx].name).find(q) != string::npos)
      return true;
    if (toLowerStr(users[uIdx].username).find(q) != string::npos)
      return true;
  }
  return false;
}

// What it does: Counts bookings belonging to passengerId that also match the search query.
// Input:        bookings, count - booking array; passengerId - owner ID; users, userCount, query - filter.
// Output:       int number of matching bookings.
static int matchingTripCount(const Booking *bookings, int count, int passengerId,
                             const Passenger users[], int userCount,
                             const string &query) {
  int total = 0;
  for (int i = 0; i < count; i++)
    if (bookings[i].passengerId == passengerId &&
        bookingMatchesSearch(bookings[i], users, userCount, query))
      total++;
  return total;
}

// What it does: Counts Active bookings owned by the given passengerId.
// Input:        bookings - read-only booking array; count - length; passengerId - owner ID.
// Output:       int count of Active bookings for that passenger.
int activeTicketCount(const Booking *bookings, int count, int passengerId) {
  int active = 0;
  for (int i = 0; i < count; i++)
    if (bookings[i].passengerId == passengerId &&
        bookings[i].status == "Active")
      active++;
  return active;
}

// What it does: Counts all bookings (Active and Cancelled) owned by the given passengerId.
// Input:        bookings - read-only booking array; count - length; passengerId - owner ID.
// Output:       int total booking count for that passenger.
int totalTripCount(const Booking *bookings, int count, int passengerId) {
  int total = 0;
  for (int i = 0; i < count; i++)
    if (bookings[i].passengerId == passengerId)
      total++;
  return total;
}

// What it does: Handles clicks on Browse Routes, My Bought Tickets, and Logout cards on DASHBOARD.
// Input:        ev - event; screen, msg, state - all modified in place on button click.
// Output:       None (void); switches screen and updates msg/state.
void handleDashboard(sf::Event &ev, Screen &screen, string &msg,
                     HistoryState &state) {
  if (ev.type != sf::Event::MouseButtonPressed)
    return;
  int mx = ev.mouseButton.x, my = ev.mouseButton.y;
  if (isClick({32, 352, 458, 136, "", true}, mx, my)) {
    state.isError = false;
    screen = ROUTES;
    msg = "Choose a bus departure.";
  } else if (isClick({510, 352, 458, 136, "", true}, mx, my)) {
    state.scroll = 0;
    state.isError = false;
    state.searchQuery = "";
    state.searchFocus = true;
    screen = MY_TICKETS;
    msg = "Viewing your ticket history.";
  } else if (isClick({360, 520, 280, 48, "", true}, mx, my)) {
    state.isError = false;
    screen = MAIN;
    msg = "Signed out safely.";
  }
}

// What it does: Draws one KPI stat card (title, value, and accent stripe) on the DASHBOARD.
// Input:        win - window; font - UI font; x, y - position; title, value - text; accent - bar color.
// Output:       None (void); draws the stat card onto win.
static void renderDashStatCard(sf::RenderWindow *win, sf::Font *font, float x,
                               float y, const string &title,
                               const string &value, sf::Color accent) {
  drawShadowCard(win, x, y, 458.0f, 102.0f, 14.0f);
  drawRoundRect(win, x + 18.0f, y + 20.0f, 5.0f, 62.0f, 2.5f, accent);
  drawText(win, font, title, x + 38.0f, y + 22.0f, sf::Color(168, 176, 192),
           12);
  drawText(win, font, value, x + 38.0f, y + 48.0f, sf::Color(244, 246, 250),
           26);
}

// What it does: Draws one clickable action card with title, description, and Open button on DASHBOARD.
// Input:        win - window; font - UI font; x, y - position; title, desc - text; primary - button style.
// Output:       None (void); draws the action card onto win.
static void renderDashActionCard(sf::RenderWindow *win, sf::Font *font, float x,
                                 float y, const string &title,
                                 const string &desc, bool primary) {
  drawShadowCard(win, x, y, 458.0f, 136.0f, 14.0f);
  if (primary)
    drawRoundRect(win, x + 1.5f, y + 1.5f, 455.0f, 6.0f, 3.0f,
                  sf::Color(200, 30, 48));
  drawText(win, font, title, x + 24.0f, y + 28.0f, sf::Color(244, 246, 250),
           20);
  drawText(win, font, desc, x + 24.0f, y + 62.0f, sf::Color(168, 176, 192), 13);
  if (primary)
    drawButton(win, {x + 24.0f, y + 86.0f, 136.0f, 34.0f, "Open", true}, font);
  else
    drawSecondaryButton(
        win, {x + 24.0f, y + 86.0f, 136.0f, 34.0f, "Open", true}, font);
}

// What it does: Renders the passenger DASHBOARD welcome banner, stats, action cards, and Logout button.
// Input:        win - window; font - UI font; passenger, bookings, count, state, msg - display data.
// Output:       None (void); draws the DASHBOARD screen onto win.
void renderDashboard(sf::RenderWindow *win, sf::Font *font,
                     const Passenger &passenger, const Booking *bookings,
                     int count, const HistoryState &state, const string &msg) {
  drawShadowCard(win, 32, 102, 936, 104, 16);
  drawRoundRect(win, 33.5f, 103.5f, 8.0f, 101.0f, 4.0f, sf::Color(200, 30, 48));
  drawPillBadge(win, font, 58, 120,
                "PASSENGER ID #" + to_string(passenger.passengerId),
                sf::Color(68, 24, 34), sf::Color(246, 134, 148), 11);
  drawText(win, font, "Welcome, " + passenger.name, 58, 154,
           sf::Color(244, 246, 250), 22);
  drawAlertBanner(win, font, msg, 540, 139, 404, state.isError);
  int active = activeTicketCount(bookings, count, passenger.passengerId);
  int total = totalTripCount(bookings, count, passenger.passengerId);
  renderDashStatCard(win, font, 32, 226, "ACTIVE TICKETS", to_string(active),
                     sf::Color(38, 152, 98));
  renderDashStatCard(win, font, 510, 226, "TOTAL TRIPS", to_string(total),
                     sf::Color(228, 166, 40));
  renderDashActionCard(win, font, 32, 352, "Browse Routes & Book",
                       "View bus departures and reserve your seats.", true);
  renderDashActionCard(win, font, 510, 352, "My Bought Tickets",
                       "View receipts or cancel active tickets (80% refund).",
                       false);
  drawSecondaryButton(win, {360, 520, 280, 48, "Logout", true}, font);
}

// What it does: Marks a booking Cancelled, frees its seats safely, persists seats/bookings, and sets refund msg.
// Input:        b, bookings, seats, msg, state - modified in place; count, routes, routeCount - context.
// Output:       None (void); updates b.status, seats[][][], files on disk, and msg.
static void cancelPassengerBooking(Booking &b, Booking *bookings, int count,
                                   Route routes[], int routeCount,
                                   char seats[MAX_ROUTES][ROWS][COLS],
                                   string &msg, HistoryState &state) {
  b.status = "Cancelled";
  int rIdx = -1;
  for (int r = 0; r < routeCount; r++)
    if (routes[r].id == b.routeId)
      rIdx = r;
  if (rIdx >= 0) {
    stringstream labels(b.seatLabels);
    string code;
    while (getline(labels, code, ','))
      if (code.size() >= 2) {
        int row = -1;
        int col = code[0] - 'A';
        if (safeStoi(code.substr(1), row)) {
          row -= 1;
          if (row >= 0 && row < ROWS && col >= 0 && col < COLS)
            seats[rIdx][row][col] = 'F';
        }
      }
    saveSeats(seats, routeCount);
  }
  saveBookings(bookings, count);
  state.isError = false;
  msg = "Ticket #" + to_string(b.ticketNo) + " cancelled. 80% refund: " +
        formatRefund(b.totalFare);
}

// What it does: Handles wheel scrolling, live search, Clear, Prev/Next, View Receipt, and Cancel on MY_TICKETS.
// Input:        ev - event; screen, msg, state, bookings, seats, selected - modified in place; others read-only.
// Output:       None (void); updates search/scroll state, cancels bookings, or opens TICKET.
void handleMyTickets(sf::Event &ev, Screen &screen, string &msg,
                     HistoryState &state, Booking *bookings, int count,
                     int passengerId, const Passenger users[], int userCount,
                     Route routes[], int routeCount,
                     char seats[MAX_ROUTES][ROWS][COLS], int &selected) {
  int total = matchingTripCount(bookings, count, passengerId, users, userCount,
                                state.searchQuery);
  int maxScroll = total > 5 ? total - 5 : 0;
  if (ev.type == sf::Event::MouseWheelScrolled) {
    state.scroll -= (int)ev.mouseWheelScroll.delta;
    if (state.scroll < 0)
      state.scroll = 0;
    if (state.scroll > maxScroll)
      state.scroll = maxScroll;
    return;
  }
  if (ev.type == sf::Event::TextEntered && state.searchFocus) {
    readTextBox(state.searchQuery, ev);
    state.scroll = 0;
    int matches = matchingTripCount(bookings, count, passengerId, users,
                                    userCount, state.searchQuery);
    state.isError = (matches == 0 && !state.searchQuery.empty());
    msg = state.isError ? "No matching booking found."
                        : "Showing " + to_string(matches) +
                              " matching booking(s).";
    return;
  }
  if (ev.type != sf::Event::MouseButtonPressed)
    return;
  int mx = ev.mouseButton.x, my = ev.mouseButton.y;
  if (isClick({48, 178, 420, 34, "", true}, mx, my)) {
    state.searchFocus = true;
    return;
  }
  if (isClick({480, 178, 90, 34, "", !state.searchQuery.empty()}, mx, my)) {
    state.searchQuery = "";
    state.scroll = 0;
    state.isError = false;
    state.searchFocus = true;
    msg = "Search cleared.";
    return;
  }
  state.searchFocus = false;
  if (isClick({790, 100, 82, 32, "", state.scroll > 0}, mx, my)) {
    state.scroll--;
    return;
  }
  if (isClick({884, 100, 84, 32, "", state.scroll < maxScroll}, mx, my)) {
    state.scroll++;
    return;
  }
  int visible = 0;
  for (int i = 0; i < count; i++) {
    if (bookings[i].passengerId != passengerId ||
        !bookingMatchesSearch(bookings[i], users, userCount, state.searchQuery))
      continue;
    if (visible >= state.scroll && visible < state.scroll + 5) {
      float ry = 226.0f + (visible - state.scroll) * 76.0f;
      if (isClick({630, ry + 16.0f, 134, 34, "", true}, mx, my)) {
        selected = i;
        state.isError = false;
        screen = TICKET;
        msg = "Viewing e-ticket #" + to_string(bookings[i].ticketNo) + ".";
        return;
      }
      if (bookings[i].status == "Active" &&
          isClick({776, ry + 16.0f, 166, 34, "", true}, mx, my)) {
        cancelPassengerBooking(bookings[i], bookings, count, routes, routeCount,
                               seats, msg, state);
        return;
      }
    }
    visible++;
  }
}

// What it does: Renders the MY_TICKETS screen with search box, pagination, and up to 5 booking rows.
// Input:        win - window; font - UI font; bookings, count, passengerId, users, routes, state, msg - data.
// Output:       None (void); draws the MY_TICKETS screen onto win.
void renderMyTickets(sf::RenderWindow *win, sf::Font *font,
                     const Booking *bookings, int count, int passengerId,
                     const Passenger users[], int userCount,
                     const Route routes[], int routeCount,
                     const HistoryState &state, const string &msg) {
  int total = matchingTripCount(bookings, count, passengerId, users, userCount,
                                state.searchQuery);
  int maxScroll = total > 5 ? total - 5 : 0;
  drawText(win, font, "My Bought Tickets", 32, 92, sf::Color(244, 246, 250), 22);
  drawText(win, font,
           "Showing " + to_string(total) + " booking(s) for Passenger #" +
               to_string(passengerId),
           32, 120, sf::Color(168, 176, 192), 13);
  drawAlertBanner(win, font, msg, 360, 100, 412, state.isError);
  drawSecondaryButton(win, {790, 100, 82, 32, "Prev", state.scroll > 0}, font);
  drawSecondaryButton(win, {884, 100, 84, 32, "Next", state.scroll < maxScroll},
                      font);
  drawShadowCard(win, 32, 146, 936, 488, 16);
  drawInputBox(win, font, 48, 178, 420, 34, "Search by Name / Ticket #",
               state.searchQuery, "e.g. Ali or 5001", state.searchFocus, false);
  drawSecondaryButton(
      win, {480, 178, 90, 34, "Clear", !state.searchQuery.empty()}, font);
  int visible = 0, shown = 0;
  for (int i = 0; i < count && shown < 5; i++) {
    if (bookings[i].passengerId != passengerId ||
        !bookingMatchesSearch(bookings[i], users, userCount, state.searchQuery))
      continue;
    if (visible++ < state.scroll)
      continue;
    float ry = 226.0f + shown * 76.0f;
    drawRoundRect(win, 48, ry, 904, 66, 12, sf::Color(19, 23, 33));
    string routeStr = "Route #" + to_string(bookings[i].routeId), busNo = "-";
    for (int r = 0; r < routeCount; r++) {
      if (routes[r].id == bookings[i].routeId) {
        routeStr = routes[r].from + " -> " + routes[r].to;
        busNo = routes[r].busNo;
      }
    }
    drawText(win, font, "#" + to_string(bookings[i].ticketNo), 64, ry + 12,
             sf::Color(244, 246, 250), 15);
    drawText(win, font, busNo, 64, ry + 36, sf::Color(168, 176, 192), 12);
    drawText(win, font, routeStr, 152, ry + 12, sf::Color(244, 246, 250), 15);
    drawText(win, font, "Seats: " + bookings[i].seatLabels, 152, ry + 36,
             sf::Color(168, 176, 192), 12);
    drawText(win, font, "Rs." + to_string((int)bookings[i].totalFare), 430,
             ry + 21, sf::Color(250, 206, 98), 16);
    bool isAct = (bookings[i].status == "Active");
    drawPillBadge(win, font, 524, ry + 19, isAct ? "ACTIVE" : "CANCELLED",
                  isAct ? sf::Color(26, 74, 52) : sf::Color(78, 28, 36),
                  isAct ? sf::Color(110, 224, 168) : sf::Color(246, 134, 148),
                  11);
    drawSecondaryButton(win, {630, ry + 16, 134, 34, "View Receipt", true},
                        font);
    drawButton(win, {776, ry + 16, 166, 34, "Cancel (80% Refund)", isAct}, font);
    shown++;
  }
  if (shown == 0)
    drawText(win, font,
             state.searchQuery.empty()
                 ? "No tickets found for your account yet. Browse routes to book."
                 : "No matching booking found.",
             64, 248, sf::Color(168, 176, 192), 15);
}
