#ifndef SEATMAP_H
#define SEATMAP_H

#include "shared.h"

struct MapState {
  int routeIdx = 0, selCount = 0;
  bool sel[ROWS][COLS] = {{false}};
  bool womanChild = false, student = false;
  bool isError = false;
};

// Counts free seats on the specified route index.
int countFree(const char seats[MAX_ROUTES][ROWS][COLS], int rIdx);
// Builds comma-separated seat labels for all currently selected seats.
string getSeatLabels(const bool sel[ROWS][COLS]);
// Handles mouse events on the ROUTES selection screen.
void handleRoutes(sf::Event &ev, Screen &scr, string &msg, const Route routes[],
                  int rCnt, const char seats[MAX_ROUTES][ROWS][COLS],
                  MapState &st);
// Renders the Red Line ROUTES selection screen with availability bars.
void renderRoutes(sf::RenderWindow *win, sf::Font *font, const Route routes[],
                  int rCnt, const char seats[MAX_ROUTES][ROWS][COLS],
                  const string &msg);
// Handles seat toggles, policy toggles, and booking confirmation on SEATMAP.
void handleSeatMap(sf::Event &ev, Screen &scr, string &msg, Route routes[],
                   char seats[MAX_ROUTES][ROWS][COLS], MapState &st,
                   bool canBook, bool &confirm);
// Renders the detailed bus cabin seat map and live fare breakdown card.
void renderSeatMap(sf::RenderWindow *win, sf::Font *font, const Route &r,
                   const char seats[MAX_ROUTES][ROWS][COLS],
                   const MapState &st, const string &msg);

#endif
