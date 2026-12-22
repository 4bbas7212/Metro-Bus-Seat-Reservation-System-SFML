#include "auth.h"
#include "ui_helpers.h"
#include <cctype>
#include <fstream>
#include <sstream>

// What it does: Shifts each character in a password forward by 3 (legacy encoding format).
// Input:        p - plaintext password string passed by value.
// Output:       string containing the +3 shifted password.
string encodePass(string p) {
  for (size_t i = 0; i < p.size(); i++)
    p[i] = (char)(p[i] + 3);
  return p;
}

// What it does: Hashes a password by converting each character's ASCII code + 7 to dash-separated text.
// Input:        pass - plaintext password string passed by value.
// Output:       string hash like "104-115-112-".
string simpleHash(string pass) {
  string hashed = "";
  for (char c : pass)
    hashed += to_string((int)c + 7) + "-";
  return hashed;
}

// What it does: Reverses the legacy +3 character shift to recover the plaintext password.
// Input:        p - legacy encoded password string passed by value.
// Output:       string with each character shifted back by 3.
static string decodePass(string p) {
  for (size_t i = 0; i < p.size(); i++)
    p[i] = (char)(p[i] - 3);
  return p;
}

// What it does: Strips trailing CR ('\r') and LF ('\n') characters from a line of text.
// Input:        s - input string passed by value.
// Output:       string with trailing line-ending characters removed.
static string stripCR(string s) {
  while (!s.empty() && (s.back() == '\r' || s.back() == '\n'))
    s.pop_back();
  return s;
}

// What it does: Finds all passengers whose name contains the given substring (case-sensitive).
// Input:        list - passenger array; count - array length; query - substring; results, resCount - outputs.
// Output:       None (void); fills results[] and updates resCount in place.
void searchPassengers(Passenger list[], int count, string query,
                      Passenger results[], int &resCount) {
  resCount = 0;
  for (int i = 0; i < count; i++) {
    if (list[i].name.find(query) != string::npos) {
      results[resCount++] = list[i];
    }
  }
}

// What it does: Loads users, routes, and seat grids from text files, skipping bad lines safely.
// Input:        users/uCnt, routes/rCnt, seats - output arrays and counts modified in place.
// Output:       None (void); populates users, routes, seats, uCnt, rCnt and migrates legacy user hashes.
void loadData(Passenger users[], int &uCnt, Route routes[], int &rCnt,
              char seats[MAX_ROUTES][ROWS][COLS]) {
  uCnt = rCnt = 0;
  string line, tok;
  ifstream fu("passengers.txt");
  if (!fu.is_open() || fu.peek() == EOF) {
    fu.close();
    fu.open("users.txt"); // legacy file name, migrated to passengers.txt
  }
  while (getline(fu, line) && uCnt < MAX_USERS) {
    line = stripCR(line);
    if (line.empty())
      continue;
    stringstream ss(line);
    Passenger u;
    if (!getline(ss, tok, '|') || !safeStoi(tok, u.passengerId))
      continue;
    if (!getline(ss, u.name, '|') || !getline(ss, u.username, '|') ||
        !getline(ss, u.password, '|'))
      continue;
    u.password = stripCR(u.password);
    if (!getline(ss, u.cnic, '|') || u.cnic.empty())
      u.cnic = "N/A";
    if (!getline(ss, u.category, '|') || u.category.empty())
      u.category = "Standard";
    u.cnic = stripCR(u.cnic);
    u.category = stripCR(u.category);

    // Older files stored a +3 shift. Migrate them to simpleHash().
    if (u.password.find('-') == string::npos)
      u.password = simpleHash(decodePass(u.password));
    users[uCnt++] = u;
  }
  if (uCnt > 0)
    saveUsers(users, uCnt); // keep passengers.txt in the hashed format
  ifstream fr("routes.txt");
  while (getline(fr, line) && rCnt < MAX_ROUTES) {
    line = stripCR(line);
    if (line.empty())
      continue;
    stringstream ss(line);
    Route rt;
    if (!getline(ss, tok, '|') || !safeStoi(tok, rt.id))
      continue;
    if (!getline(ss, rt.from, '|') || !getline(ss, rt.to, '|') ||
        !getline(ss, rt.time, '|') || !getline(ss, rt.busNo, '|'))
      continue;
    if (!getline(ss, tok, '|') || !safeStoi(tok, rt.seats))
      continue;
    if (!getline(ss, tok, '|') || !safeStoi(tok, rt.fare))
      continue;
    rt.from = stripCR(rt.from);
    rt.to = stripCR(rt.to);
    rt.time = stripCR(rt.time);
    rt.busNo = stripCR(rt.busNo);
    routes[rCnt++] = rt;
  }
  for (int r = 0; r < MAX_ROUTES; r++)
    for (int i = 0; i < ROWS; i++)
      for (int j = 0; j < COLS; j++)
        seats[r][i][j] = 'F';
  ifstream fs("seats.txt");
  for (int r = 0; r < rCnt; r++)
    for (int i = 0; i < ROWS; i++)
      if (fs >> line && line.size() >= COLS)
        for (int j = 0; j < COLS; j++)
          seats[r][i][j] = line[j];
}

// What it does: Writes all passenger records to passengers.txt using '|' delimiters.
// Input:        users - read-only passenger array; uCnt - number of users to write.
// Output:       None (void); overwrites passengers.txt on disk.
void saveUsers(const Passenger users[], int uCnt) {
  ofstream f("passengers.txt");
  for (int i = 0; i < uCnt; i++)
    f << users[i].passengerId << "|" << users[i].name << "|"
      << users[i].username << "|" << users[i].password << "|"
      << users[i].cnic << "|" << users[i].category << "\n";
}

// What it does: Writes all route records to routes.txt using '|' delimiters.
// Input:        routes - read-only route array; rCnt - number of routes to write.
// Output:       None (void); overwrites routes.txt on disk.
void saveRoutes(const Route routes[], int rCnt) {
  ofstream f("routes.txt");
  for (int i = 0; i < rCnt; i++)
    f << routes[i].id << "|" << routes[i].from << "|" << routes[i].to << "|"
      << routes[i].time << "|" << routes[i].busNo << "|" << routes[i].seats
      << "|" << routes[i].fare << "\n";
}

// What it does: Writes the 10x4 seat matrix for each route to seats.txt.
// Input:        seats - read-only 3D seat char array; rCnt - number of routes to write.
// Output:       None (void); overwrites seats.txt on disk.
void saveSeats(const char seats[MAX_ROUTES][ROWS][COLS], int rCnt) {
  ofstream f("seats.txt");
  for (int r = 0; r < rCnt; r++)
    for (int i = 0; i < ROWS; i++) {
      for (int j = 0; j < COLS; j++)
        f << seats[r][i][j];
      f << "\n";
    }
}

// What it does: Recursively searches passengers for a matching passengerId starting at index i.
// Input:        users - read-only array; n - length; id - target ID; i - current index.
// Output:       int index of the matching passenger, or -1 if not found.
int findUserRec(const Passenger users[], int n, int id, int i) {
  if (i >= n)
    return -1;
  return (users[i].passengerId == id) ? i : findUserRec(users, n, id, i + 1);
}

// What it does: Checks that a name has only ASCII letters and spaces with at least one letter.
// Input:        name - full name string to validate.
// Output:       bool true when valid, false otherwise.
static bool isValidName(const string &name) {
  bool hasLetter = false;
  for (size_t i = 0; i < name.size(); i++) {
    unsigned char ch = (unsigned char)name[i];
    if (isalpha(ch))
      hasLetter = true;
    else if (ch != ' ')
      return false;
  }
  return hasLetter;
}

// What it does: Strips dashes from raw CNIC text and checks that exactly 13 digits remain.
// Input:        raw - entered CNIC string; clean - output string modified in place.
// Output:       bool true if clean holds exactly 13 digits, false otherwise.
static bool normalizeCnic(const string &raw, string &clean) {
  clean.clear();
  for (size_t i = 0; i < raw.size(); i++) {
    unsigned char ch = (unsigned char)raw[i];
    if (ch == '-')
      continue;
    if (!isdigit(ch))
      return false;
    clean += (char)ch;
  }
  return clean.size() == 13;
}

// What it does: Checks that a username is 3 to 20 characters long and contains no whitespace.
// Input:        user - username string to validate.
// Output:       bool true when valid, false otherwise.
static bool isValidUsername(const string &user) {
  if (user.size() < 3 || user.size() > 20)
    return false;
  for (size_t i = 0; i < user.size(); i++)
    if (isspace((unsigned char)user[i]))
      return false;
  return true;
}

// What it does: Validates registration fields, creates a new hashed passenger, and switches to LOGIN.
// Input:        scr, msg, st, users, uCnt - all modified in place on success or validation error.
// Output:       None (void); updates users/uCnt, saves passengers.txt, and sets scr/msg/st.
static void submitRegister(Screen &scr, string &msg, AuthState &st,
                           Passenger users[], int &uCnt) {
  if (st.name.empty() || st.user.empty() || st.pass.empty() ||
      st.cnic.empty() || st.category.empty()) {
    st.isError = true;
    msg = "Please complete all registration fields.";
    return;
  }
  if (!isValidName(st.name)) {
    st.isError = true;
    msg = "Name must contain letters and spaces only.";
    return;
  }
  if (!isValidUsername(st.user)) {
    st.isError = true;
    msg = "Username must be 3-20 chars with no spaces.";
    return;
  }
  if (st.pass.size() < 3) {
    st.isError = true;
    msg = "Password must be at least 3 characters.";
    return;
  }
  string cleanCnic;
  if (!normalizeCnic(st.cnic, cleanCnic)) {
    st.isError = true;
    msg = "CNIC must be exactly 13 digits.";
    return;
  }
  if (uCnt >= MAX_USERS) {
    st.isError = true;
    msg = "Passenger registry capacity reached.";
    return;
  }
  for (int i = 0; i < uCnt; i++) {
    if (users[i].username == st.user) {
      st.isError = true;
      msg = "That username is already registered.";
      return;
    }
  }
  int nextId = 1001;
  for (int i = 0; i < uCnt; i++)
    if (users[i].passengerId >= nextId)
      nextId = users[i].passengerId + 1;
  users[uCnt++] = {nextId, st.name, st.user, simpleHash(st.pass), cleanCnic,
                   st.category};
  saveUsers(users, uCnt);
  st.name = st.user = st.pass = st.cnic = "";
  st.category = "Standard";
  st.field = 1;
  st.isAdmin = false;
  st.isError = false;
  scr = LOGIN;
  msg = "Account created (ID #" + to_string(nextId) + "). Please log in.";
}

// What it does: Authenticates an admin or passenger (migrating legacy +3 hashes on login).
// Input:        scr, msg, st, cur - modified in place; users - array (upgraded if legacy); uCnt - length.
// Output:       None (void); sets scr, cur, msg, and st.isError accordingly.
static void submitLogin(Screen &scr, string &msg, AuthState &st,
                        Passenger users[], int uCnt, Passenger &cur) {
  if (st.user.empty() || st.pass.empty()) {
    st.isError = true;
    msg = "Enter both username and password.";
    return;
  }
  if (st.isAdmin) {
    if (st.user == "admin" && st.pass == "admin123") {
      st.user = st.pass = "";
      st.isError = false;
      scr = ADMIN;
      msg = "Administrator session started.";
    } else {
      st.isError = true;
      msg = "Invalid admin credentials.";
    }
    return;
  }
  string hashed = simpleHash(st.pass);
  string legacy = encodePass(st.pass);
  for (int i = 0; i < uCnt; i++) {
    if (users[i].username == st.user &&
        (users[i].password == hashed || users[i].password == legacy)) {
      if (users[i].password != hashed) {
        users[i].password = hashed; // upgrade old +3 files on first login
        saveUsers(users, uCnt);
      }
      cur = users[i];
      st.user = st.pass = "";
      st.isError = false;
      scr = DASHBOARD;
      msg = "Welcome back, " + cur.name + ".";
      return;
    }
  }
  st.isError = true;
  msg = "Incorrect username or password.";
}

// What it does: Moves focus to the next text input field when the Tab key is pressed.
// Input:        ev - SFML event; scr - current screen; st - auth state modified in place (st.field).
// Output:       None (void); cycles st.field for LOGIN or REGISTER.
static void handleAuthKeyNav(sf::Event &ev, Screen scr, AuthState &st) {
  if (ev.type != sf::Event::KeyPressed)
    return;
  if (ev.key.code == sf::Keyboard::Tab) {
    if (scr == LOGIN)
      st.field = (st.field == 1) ? 2 : 1;
    else
      st.field = (st.field + 1) % 4;
  }
}

// What it does: Handles Tab navigation, field focus, category toggles, submits, and typing for auth.
// Input:        ev - event; scr, msg, st, users, uCnt, cur - state modified in place.
// Output:       None (void); updates auth fields, users, cur, scr, and msg.
void handleAuth(sf::Event &ev, Screen &scr, string &msg, AuthState &st,
                Passenger users[], int &uCnt, Passenger &cur) {
  handleAuthKeyNav(ev, scr, st);
  if (ev.type == sf::Event::MouseButtonPressed) {
    int mx = ev.mouseButton.x, my = ev.mouseButton.y;
    bool isReg = (scr == REGISTER);
    float yUser = isReg ? 288.0f : 232.0f;
    float yPass = isReg ? 360.0f : 308.0f;
    float yBtn = isReg ? 502.0f : 382.0f;
    if (isReg && isClick({310, 216, 380, 40, "", true}, mx, my))
      st.field = 0;
    else if (isClick({310, yUser, 380, 40, "", true}, mx, my))
      st.field = 1;
    else if (isClick({310, yPass, 380, 40, "", true}, mx, my))
      st.field = 2;
    else if (isReg && isClick({310, 432, 180, 40, "", true}, mx, my))
      st.field = 3;
    else if (isReg && isClick({506, 432, 92, 36, "", true}, mx, my))
      st.category = "Standard";
    else if (isReg && isClick({602, 432, 88, 36, "", true}, mx, my))
      st.category = "Student";
    else if (isClick({310, yBtn, 380, 44, "", true}, mx, my)) {
      if (isReg)
        submitRegister(scr, msg, st, users, uCnt);
      else
        submitLogin(scr, msg, st, users, uCnt, cur);
      return;
    } else if (scr == LOGIN && !st.isAdmin &&
               isClick({310, 442, 380, 36, "", true}, mx, my)) {
      st.name = st.user = st.pass = st.cnic = "";
      st.category = "Standard";
      st.field = 0;
      st.isError = false;
      scr = REGISTER;
      msg = "Create a new passenger account.";
      return;
    } else if (isReg && isClick({310, 562, 380, 36, "", true}, mx, my)) {
      st.name = st.user = st.pass = st.cnic = "";
      st.category = "Standard";
      st.field = 1;
      st.isAdmin = false;
      st.isError = false;
      scr = LOGIN;
      msg = "Enter your passenger credentials.";
      return;
    }
  }
  if (scr == REGISTER) {
    if (st.field == 0)
      readTextBox(st.name, ev);
    else if (st.field == 1)
      readTextBox(st.user, ev);
    else if (st.field == 2)
      readTextBox(st.pass, ev);
    else if (st.field == 3)
      readTextBox(st.cnic, ev);
  } else {
    if (st.field == 1)
      readTextBox(st.user, ev);
    else if (st.field == 2)
      readTextBox(st.pass, ev);
  }
}

// What it does: Draws a rounded radio-button option pill with a filled dot when selected.
// Input:        win - window; font - UI font; x, y, w - geometry; label - text; selected - active flag.
// Output:       None (void); draws the radio option onto win.
static void drawRadioOption(sf::RenderWindow *win, sf::Font *font, float x,
                            float y, float w, const string &label,
                            bool selected) {
  sf::Color edge = selected ? sf::Color(228, 52, 70) : sf::Color(60, 69, 88);
  sf::Color fill = selected ? sf::Color(44, 24, 34) : sf::Color(19, 23, 32);
  drawRoundRect(win, x, y, w, 36.0f, 8.0f, edge);
  drawRoundRect(win, x + 1.5f, y + 1.5f, w - 3.0f, 33.0f, 6.5f, fill);
  sf::CircleShape outer(7.0f);
  outer.setPosition(x + 9.0f, y + 11.0f);
  outer.setFillColor(sf::Color(19, 23, 32));
  outer.setOutlineThickness(1.5f);
  outer.setOutlineColor(selected ? sf::Color(228, 52, 70)
                                 : sf::Color(120, 130, 150));
  win->draw(outer);
  if (selected) {
    sf::CircleShape dot(3.5f);
    dot.setPosition(x + 12.5f, y + 14.5f);
    dot.setFillColor(sf::Color(228, 52, 70));
    win->draw(dot);
  }
  drawText(win, font, label, x + 28.0f, y + 9.5f,
           selected ? sf::Color(244, 246, 250) : sf::Color(186, 194, 210), 12);
}

// What it does: Renders the LOGIN or REGISTER card, inputs, buttons, radio options, and alert banner.
// Input:        win - window; font - UI font; scr - auth screen; st - read-only state; msg - banner text.
// Output:       None (void); draws the active auth screen onto win.
void renderAuth(sf::RenderWindow *win, sf::Font *font, Screen scr,
                const AuthState &st, const string &msg) {
  bool isReg = (scr == REGISTER);
  float cardH = isReg ? 560.0f : 458.0f;
  drawShadowCard(win, 270, 102, 460, cardH, 16);
  drawRoundRect(win, 271.5f, 103.5f, 457.0f, 8.0f, 4.0f,
                sf::Color(200, 30, 48));
  string badge = isReg        ? "NEW PASSENGER"
                 : st.isAdmin ? "ADMIN ACCESS"
                              : "PASSENGER PORTAL";
  sf::Color badgeBg = st.isAdmin ? sf::Color(86, 48, 28) : sf::Color(64, 24, 34);
  sf::Color badgeFg =
      st.isAdmin ? sf::Color(250, 206, 98) : sf::Color(246, 130, 144);
  drawPillBadge(win, font, 310, 126, badge, badgeBg, badgeFg, 11);
  string title = isReg        ? "Create Metro Bus Account"
                 : st.isAdmin ? "Administrator Sign In"
                              : "Passenger Sign In";
  string sub = isReg
                   ? "Register once to book seats and manage e-tickets."
               : st.isAdmin
                   ? "Authorized fleet and route management access."
                   : "Access your bookings, seat maps, and e-tickets.";
  drawText(win, font, title, 310, 156, sf::Color(244, 246, 250), 21);
  drawText(win, font, sub, 310, 184, sf::Color(168, 176, 192), 12);
  float yUser = isReg ? 288.0f : 232.0f;
  float yPass = isReg ? 360.0f : 308.0f;
  float yBtn = isReg ? 502.0f : 382.0f;
  if (isReg) {
    drawInputBox(win, font, 310, 216, 380, 40, "Full Name", st.name,
                 "e.g. Muhammad Rehan", st.field == 0, false);
    drawInputBox(win, font, 310, 432, 180, 40, "CNIC", st.cnic, "35202-...",
                 st.field == 3, false);
    drawText(win, font, "Passenger Type", 508, 412, sf::Color(186, 194, 210),
             12);
    bool isStudent = (st.category == "Student");
    drawRadioOption(win, font, 506, 432, 92, "Standard", !isStudent);
    drawRadioOption(win, font, 602, 432, 88, "Student", isStudent);
    drawText(win, font, "Students get 20% off on every ticket.", 310, 478,
             sf::Color(168, 176, 192), 11);
  }
  drawInputBox(win, font, 310, yUser, 380, 40, "Username", st.user,
               st.isAdmin ? "admin" : "Enter username", st.field == 1, false);
  drawInputBox(win, font, 310, yPass, 380, 40, "Password", st.pass,
               "Minimum 3 characters", st.field == 2, true);
  drawButton(win,
             {310, yBtn, 380, 44, isReg ? "Create Account" : "Sign In", true},
             font);
  if (scr == LOGIN && !st.isAdmin)
    drawSecondaryButton(win, {310, 442, 380, 36, "Create Account", true},
                        font);
  else if (isReg)
    drawSecondaryButton(win, {310, 562, 380, 36, "Back to Sign In", true},
                        font);
  float alertY = isReg ? 612.0f : 494.0f;
  drawAlertBanner(win, font, msg, 310, alertY, 380, st.isError);
}
