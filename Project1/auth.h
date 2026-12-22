#ifndef AUTH_H
#define AUTH_H

#include "shared.h"

struct AuthState {
  int field = 0; // register: 0=name,1=user,2=pass,3=cnic,4=category; login: 1=user,2=pass
  string name, user, pass;
  bool isAdmin = false;
  bool isError = false;
  string cnic, category = "Standard";
};

// Encodes/decodes a password string by shifting each character by 3 (legacy files).
string encodePass(string p);
// Simple educational password hash: each char shifted by +7 as decimal text.
string simpleHash(string pass);
// Searches passengers by name substring and fills results/resCount (FR14).
void searchPassengers(Passenger list[], int count, string query,
                      Passenger results[], int &resCount);
// Loads users, routes, and seat matrices from persistent text files.
void loadData(Passenger users[], int &uCnt, Route routes[], int &rCnt,
              char seats[MAX_ROUTES][ROWS][COLS]);
// Saves all registered passengers to passengers.txt.
void saveUsers(const Passenger users[], int uCnt);
// Saves all bus routes to routes.txt.
void saveRoutes(const Route routes[], int rCnt);
// Saves all route seat matrices to seats.txt.
void saveSeats(const char seats[MAX_ROUTES][ROWS][COLS], int rCnt);
// Recursively searches for a passenger by ID and returns index or -1.
int findUserRec(const Passenger users[], int n, int id, int i = 0);
// Handles mouse and keyboard events for REGISTER and LOGIN.
void handleAuth(sf::Event &ev, Screen &scr, string &msg, AuthState &st,
                Passenger users[], int &uCnt, Passenger &cur);
// Renders the REGISTER or LOGIN screen card.
void renderAuth(sf::RenderWindow *win, sf::Font *font, Screen scr,
                const AuthState &st, const string &msg);

#endif
