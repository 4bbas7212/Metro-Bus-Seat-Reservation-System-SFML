#ifndef HISTORY_H
#define HISTORY_H

#include "shared.h"

struct HistoryState {
  int scroll = 0;
  bool isError = false;
  string searchQuery;
  bool searchFocus = false;
};

// Returns true if a booking matches the search query by ticket number, name, or username.
bool bookingMatchesSearch(const Booking &b, const Passenger users[],
                          int userCount, const string &query);
// Counts active bookings belonging to a specific passenger.
int activeTicketCount(const Booking *bookings, int count, int passengerId);
// Counts all bookings (active and cancelled) for a specific passenger.
int totalTripCount(const Booking *bookings, int count, int passengerId);
// Handles navigation and action-card clicks on the passenger DASHBOARD.
void handleDashboard(sf::Event &ev, Screen &screen, string &msg,
                     HistoryState &state);
// Renders the simplified passenger DASHBOARD with welcome banner and actions.
void renderDashboard(sf::RenderWindow *win, sf::Font *font,
                     const Passenger &passenger, const Booking *bookings,
                     int count, const HistoryState &state, const string &msg);
// Handles scrolling, live search, receipt viewing, and cancellation on MY_TICKETS.
void handleMyTickets(sf::Event &ev, Screen &screen, string &msg,
                     HistoryState &state, Booking *bookings, int count,
                     int passengerId, const Passenger users[], int userCount,
                     Route routes[], int routeCount,
                     char seats[MAX_ROUTES][ROWS][COLS], int &selected);
// Renders the passenger's ticket history with live name and ticket search.
void renderMyTickets(sf::RenderWindow *win, sf::Font *font,
                     const Booking *bookings, int count, int passengerId,
                     const Passenger users[], int userCount,
                     const Route routes[], int routeCount,
                     const HistoryState &state, const string &msg);

#endif
