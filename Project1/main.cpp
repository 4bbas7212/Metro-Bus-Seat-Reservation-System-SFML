#include "admin_ticket.h"
#include "app_state.h"
#include "app_ui.h"
#include "auth.h"
#include "history.h"
#include "seatmap.h"
#include "shared.h"
#include "ui_helpers.h"

// What it does: Returns a short display label for the currently active screen.
// Input:        a - read-only app state holding the active screen and auth mode.
// Output:       string label shown next to the title in the top header bar.
static string getScreenLabel(const App &a) {
  switch (a.scr) {
  case LOGIN:
    return a.auth.isAdmin ? "Admin Login" : "Passenger Login";
  case REGISTER:
    return "Create Account";
  case DASHBOARD:
    return "Dashboard";
  case ROUTES:
    return "Routes";
  case SEATMAP:
    return "Seat Map";
  case TICKET:
    return "E-Ticket";
  case MY_TICKETS:
    return "My Tickets";
  default:
    return "Admin";
  }
}

// What it does: Draws the top header bar with title, accent stripe, screen label, and Back button.
// Input:        win - render window; font - loaded UI font; a - read-only app state.
// Output:       None (void); draws header graphics onto win.
static void drawHeaderBar(sf::RenderWindow *win, sf::Font *font, const App &a) {
  sf::RectangleShape bar(sf::Vector2f(1000.0f, 64.0f));
  bar.setFillColor(sf::Color(22, 26, 36));
  win->draw(bar);
  sf::RectangleShape stripe(sf::Vector2f(1000.0f, 3.0f));
  stripe.setPosition(0.0f, 61.0f);
  stripe.setFillColor(sf::Color(200, 30, 48));
  win->draw(stripe);
  drawText(win, font, "METRO BUS SEAT RESERVATION", 32, 19,
           sf::Color(244, 246, 250), 18);
  if (a.scr != MAIN) {
    drawText(win, font, "|  " + getScreenLabel(a), 368, 21,
             sf::Color(168, 176, 192), 15);
    drawSecondaryButton(win, {868, 14, 100, 36, "Back", true}, font);
  }
}

// What it does: Navigates to the previous screen and clears error flags when Back is clicked.
// Input:        a - app state modified in place (scr, error flags, and msg).
// Output:       None (void); updates a.scr, error flags, and a.msg.
static void handleBackClick(App &a) {
  switch (a.scr) {
  case SEATMAP:
    a.scr = ROUTES;
    break;
  case TICKET:
    a.scr = a.ticketReturn;
    break;
  case MY_TICKETS:
  case ROUTES:
    a.scr = DASHBOARD;
    break;
  default:
    a.scr = MAIN;
    break;
  }
  a.auth.isError = a.map.isError = a.adm.isError = a.history.isError = false;
  a.msg = "Returned to previous screen.";
}

// What it does: Handles clicks on the four Home screen menu buttons.
// Input:        win - window (closed on Exit); a - app state modified in place; x, y - click coords.
// Output:       None (void); switches a.scr, resets screen state, or closes win.
static void handleMainMenuClick(sf::RenderWindow *win, App &a, int x, int y) {
  if (isClick({634, 226, 302, 48, "", true}, x, y)) {
    a.scr = LOGIN;
    a.auth = {1, "", "", "", false, false};
    a.msg = "Enter your passenger credentials.";
  } else if (isClick({634, 290, 302, 48, "", true}, x, y)) {
    a.scr = REGISTER;
    a.auth = {0, "", "", "", false, false, "", "Standard"};
    a.msg = "Complete passenger registration.";
  } else if (isClick({634, 354, 302, 48, "", true}, x, y)) {
    a.scr = LOGIN;
    a.auth = {1, "", "", "", true, false};
    a.msg = "Enter administrator credentials.";
  } else if (isClick({634, 418, 302, 48, "", true}, x, y)) {
    win->close();
  }
}

// What it does: Polls SFML events and dispatches them to the active screen handler.
// Input:        win - render window; a - app state modified in place by handlers and saves.
// Output:       None (void); updates app state, closes win on quit, and persists data changes.
static void handleEvents(sf::RenderWindow *win, App &a) {
  sf::Event ev;
  while (win->pollEvent(ev)) {
    if (ev.type == sf::Event::Closed)
      win->close();
    if (ev.type == sf::Event::MouseButtonPressed) {
      int x = ev.mouseButton.x, y = ev.mouseButton.y;
      if (a.scr != MAIN && isClick({868, 14, 100, 36, "", true}, x, y)) {
        handleBackClick(a);
        continue;
      }
      if (a.scr == MAIN) {
        handleMainMenuClick(win, a, x, y);
        continue;
      }
    }
    switch (a.scr) {
    case REGISTER:
    case LOGIN:
      handleAuth(ev, a.scr, a.msg, a.auth, a.users, a.uCnt, a.cur);
      break;
    case DASHBOARD:
      handleDashboard(ev, a.scr, a.msg, a.history);
      break;
    case MY_TICKETS:
      handleMyTickets(ev, a.scr, a.msg, a.history, a.bookings, a.bCnt,
                      a.cur.passengerId, a.users, a.uCnt, a.routes, a.rCnt,
                      a.seats, a.actBkg);
      if (a.scr == TICKET)
        a.ticketReturn = MY_TICKETS;
      break;
    case ROUTES:
      handleRoutes(ev, a.scr, a.msg, a.routes, a.rCnt, a.seats, a.map);
      if (a.scr == SEATMAP)
        a.map.student = (a.cur.category == "Student");
      break;
    case SEATMAP: {
      bool confirmed = false;
      handleSeatMap(ev, a.scr, a.msg, a.routes, a.seats, a.map,
                    a.bCnt < a.bCap, confirmed);
      if (confirmed && a.bCnt < a.bCap) {
        Route &r = a.routes[a.map.routeIdx];
        a.bookings[a.bCnt] = {nextTicketNo(a.bookings, a.bCnt),
                              a.cur.passengerId, r.id, a.map.selCount,
                              getSeatLabels(a.map.sel), "Active",
                              calcFare(r.fare, a.map.selCount, a.map.student),
                              getCurrentDate()};
        a.actBkg = a.bCnt++;
        a.ticketReturn = SEATMAP;
        saveBookings(a.bookings, a.bCnt);
        saveSeats(a.seats, a.rCnt);
      }
      break;
    }
    case TICKET:
      if (a.actBkg >= 0) {
        if (handleTicket(ev, a.scr, a.msg, a.bookings, a.actBkg, a.routes,
                         a.rCnt, a.seats))
          saveBookings(a.bookings, a.bCnt);
        if (a.scr == MY_TICKETS) {
          loadBookings(a.bookings, a.bCnt, a.bCap);
          a.history.scroll = 0;
          a.history.isError = false;
          a.history.searchQuery = "";
          a.history.searchFocus = true;
        }
      }
      break;
    case ADMIN:
      handleAdmin(ev, a.msg, a.routes, a.rCnt, a.seats, a.bCnt, a.users,
                  a.uCnt, a.adm);
      break;
    default:
      break;
    }
  }
}

// What it does: Clears the window, draws the header and active screen, and displays the frame.
// Input:        win - render window; font - UI font; a - app state; busSprite - home banner sprite.
// Output:       None (void); renders the complete frame to win.
static void renderScreen(sf::RenderWindow *win, sf::Font *font, App &a,
                         sf::Sprite busSprite) {
  win->clear(sf::Color(13, 16, 23));
  drawHeaderBar(win, font, a);
  switch (a.scr) {
  case MAIN:
    renderMainScreen(win, font, a.msg, busSprite);
    break;
  case REGISTER:
  case LOGIN:
    renderAuth(win, font, a.scr, a.auth, a.msg);
    break;
  case DASHBOARD:
    renderDashboard(win, font, a.cur, a.bookings, a.bCnt, a.history, a.msg);
    break;
  case MY_TICKETS:
    renderMyTickets(win, font, a.bookings, a.bCnt, a.cur.passengerId, a.users,
                    a.uCnt, a.routes, a.rCnt, a.history, a.msg);
    break;
  case ROUTES:
    renderRoutes(win, font, a.routes, a.rCnt, a.seats, a.msg);
    break;
  case SEATMAP:
    renderSeatMap(win, font, a.routes[a.map.routeIdx], a.seats, a.map, a.msg);
    break;
  case TICKET:
    if (a.actBkg >= 0 && a.rCnt > 0) {
      int rIdx = 0;
      for (int i = 0; i < a.rCnt; i++)
        if (a.routes[i].id == a.bookings[a.actBkg].routeId)
          rIdx = i;
      renderTicket(win, font, a.bookings[a.actBkg], a.routes[rIdx], a.cur,
                   a.msg);
    }
    break;
  case ADMIN:
    renderAdmin(win, font, a.routes, a.rCnt, a.bookings, a.bCnt, a.adm,
                a.users, a.uCnt, a.msg);
    break;
  }
  win->display();
}

// What it does: Opens the window, loads assets and data files, runs the loop, and frees bookings.
// Input:        None.
// Output:       int exit code (0 on normal close, 1 if arial.ttf fails to load).
int main() {
  sf::RenderWindow win(sf::VideoMode(1000, 680),
                       "Metro Bus Seat Reservation");
  win.setFramerateLimit(60);
  // Load the PNG artwork first so the MAIN screen can render real images.
  sf::Texture busTexture;
  busTexture.loadFromFile("bus_banner.png");
  sf::Sprite busSprite(busTexture);
  sf::Font font;
  if (!font.loadFromFile("arial.ttf"))
    return 1;
  App app;
  app.bookings = new Booking[app.bCap];
  loadData(app.users, app.uCnt, app.routes, app.rCnt, app.seats);
  loadBookings(app.bookings, app.bCnt, app.bCap);
  while (win.isOpen()) {
    handleEvents(&win, app);
    renderScreen(&win, &font, app, busSprite);
  }
  delete[] app.bookings;
  return 0;
}
