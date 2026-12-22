#ifndef APP_STATE_H
#define APP_STATE_H

#include "admin_ticket.h"
#include "auth.h"
#include "history.h"
#include "seatmap.h"
#include "shared.h"

struct App {
  Screen scr = MAIN, ticketReturn = SEATMAP, routesReturn = DASHBOARD;
  string msg = "Welcome to Metro Bus Reservation.";
  Passenger users[MAX_USERS], cur = {1001, "Guest", "guest", ""};
  Route routes[MAX_ROUTES];
  char seats[MAX_ROUTES][ROWS][COLS];
  Booking *bookings = nullptr;
  int uCnt = 0, rCnt = 0, bCnt = 0, bCap = 200, actBkg = -1;
  AuthState auth;
  MapState map;
  AdminState adm;
  HistoryState history;
};

#endif
