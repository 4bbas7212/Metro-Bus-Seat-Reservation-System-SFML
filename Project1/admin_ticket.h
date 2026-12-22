#ifndef ADMIN_TICKET_H
#define ADMIN_TICKET_H

#include "shared.h"

struct AdminState {
  int routeIdx = 0, field = 0, tab = 0, subForm = 0, listOffset = 0;
  string fareStr, timeStr, busNo, from, to, newTime, newFare;
  bool isError = false;
  string searchQuery;
  bool searchFocus = false;
};

// Calculates total fare with an optional 20% student discount.
double calcFare(int fare, int count, bool student);
// Formats the 80% cancellation refund with one decimal place (e.g. "Rs 38.4").
string formatRefund(double totalFare);
// Returns today's date as YYYY-MM-DD using <ctime>.
string getCurrentDate();
// Returns max(existing ticketNo, 5000) + 1 for robust unique ticket numbers.
int nextTicketNo(const Booking *b, int cnt);
// Loads all bookings from bookings.txt into the dynamic Booking array.
void loadBookings(Booking *b, int &cnt, int cap);
// Saves all bookings from the dynamic Booking array to bookings.txt.
void saveBookings(const Booking *b, int cnt);
// Handles mouse events on TICKET; returns true only if a booking was cancelled.
bool handleTicket(sf::Event &ev, Screen &scr, string &msg, Booking *b, int idx,
                  Route routes[], int rCnt, char seats[MAX_ROUTES][ROWS][COLS]);
// Renders the Red Line boarding-pass TICKET screen.
void renderTicket(sf::RenderWindow *win, sf::Font *font, const Booking &b,
                  const Route &r, const Passenger &p, const string &msg);
// Handles tabs, route editing, route creation, passenger search, and scrolling.
void handleAdmin(sf::Event &ev, string &msg, Route routes[], int &rCnt,
                 char seats[MAX_ROUTES][ROWS][COLS], int bCnt,
                 Passenger users[], int uCnt, AdminState &st);
// Renders the ADMIN KPI cards, Manage Routes, All Bookings, and Search tabs.
void renderAdmin(sf::RenderWindow *win, sf::Font *font, const Route routes[],
                 int rCnt, const Booking *b, int bCnt, const AdminState &st,
                 Passenger users[], int uCnt, const string &msg);

#endif
