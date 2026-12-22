#ifndef SHARED_H
#define SHARED_H

#include <SFML/Graphics.hpp>
#include <string>
using namespace std;

const int ROWS = 10, COLS = 4, MAX_ROUTES = 10, MAX_USERS = 100;

enum Screen {
  MAIN,
  REGISTER,
  LOGIN,
  DASHBOARD,
  ROUTES,
  SEATMAP,
  TICKET,
  MY_TICKETS,
  ADMIN
};

struct Button {
  float x, y, w, h;
  string label;
  bool enabled = true;
};

struct Route {
  int id;
  string from, to, time, busNo;
  int seats, fare;
};

struct Passenger {
  int passengerId;
  string name, username, password;
  string cnic, category;
};

struct Booking {
  int ticketNo, passengerId, routeId, seatCount;
  string seatLabels, status;
  double totalFare;
  string date;
};

// Draws a rounded rectangle using four circles and two overlapping rectangles.
void drawRoundRect(sf::RenderWindow *win, float x, float y, float w, float h,
                   float r, sf::Color fill);
// Draws an elevated card with a drop shadow and 1.5px border.
void drawShadowCard(sf::RenderWindow *win, float x, float y, float w, float h,
                    float r = 14);
// Draws a colored status pill badge with centered text.
void drawPillBadge(sf::RenderWindow *win, sf::Font *font, float x, float y,
                   const string &label, sf::Color bg, sf::Color fg,
                   int size = 12);
// Draws a rounded input box with label, placeholder, focus glow, and cursor.
void drawInputBox(sf::RenderWindow *win, sf::Font *font, float x, float y,
                  float w, float h, const string &label, const string &value,
                  const string &placeholder, bool active, bool masked = false);
// Draws a crimson primary button with soft shadow and hover shift.
void drawButton(sf::RenderWindow *win, const Button &b, sf::Font *font);
// Draws a dark-slate secondary button with soft shadow and hover shift.
void drawSecondaryButton(sf::RenderWindow *win, const Button &b,
                         sf::Font *font);
// Checks whether a mouse click falls inside an enabled button.
bool isClick(const Button &b, int mx, int my);
// Draws an inline alert banner inside the active screen panel.
void drawAlertBanner(sf::RenderWindow *win, sf::Font *font, const string &msg,
                     float x, float y, float w, bool isError = false);
// Draws a rounded seat pill with free, booked, selected, and hover states.
void drawSeatPill(sf::RenderWindow *win, sf::Font *font, float x, float y,
                  float w, float h, const string &label, bool booked,
                  bool selected, bool reserved, sf::Color selectedFill);
// Draws white text at the given position and font size.
void drawText(sf::RenderWindow *win, sf::Font *font, const string &msg, float x,
              float y, int size = 18);
// Draws colored text at the given position and font size.
void drawText(sf::RenderWindow *win, sf::Font *font, const string &msg, float x,
              float y, sf::Color color, int size = 18);
// Appends or removes characters from a text input string on TextEntered.
void readTextBox(string &input, sf::Event &ev);
// Retains the legacy status-message API without drawing a bottom status bar.
void showMessage(sf::RenderWindow *win, sf::Font *font, string msg);

#endif
