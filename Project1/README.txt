CS111L Metro Bus Seat Reservation (SFML 2.x / C++14)
====================================================

Team Division:
- Rehan (Member 1 - Lead, Core UI & History): shared.h, app_state.h, app_ui.h, ui_helpers.h, main.cpp, history.h, history.cpp
- Abbas (Member 2 - Auth & File I/O): auth.h, auth.cpp, passengers.txt, routes.txt, seats.txt
- Dar (Member 3 - Routes & Seat Map): seatmap.h, seatmap.cpp
- Farwa (Member 4 - Ticket & Admin): admin_ticket.h, admin_ticket.cpp, bookings.txt

Data Files (pipe `|` delimiter):
- passengers.txt : id|name|username|passwordHash|cnic|category
                   Passwords are stored with simpleHash() (each char ASCII +7, decimal, '-' separated).
- routes.txt     : id|from|to|time|busNo|capacity|fare
                   capacity is fixed at 40 (ROWS * COLS); free seat counts come from seats.txt.
- seats.txt      : 5 routes x 10 lines, each line 4 chars ('F' = Free, 'B' = Booked).
- bookings.txt   : ticketNo|passengerId|routeId|seatCount|seatLabels|totalFare|status|date
                   Legacy 7-field lines still load safely (date defaults to "N/A").

How to Compile (Linux / Windows MinGW, C++14 + SFML 2.x):
g++ -std=c++14 -Wall -Wextra main.cpp auth.cpp seatmap.cpp admin_ticket.cpp history.cpp -o metro_bus -lsfml-graphics -lsfml-window -lsfml-system

How to Run:
1. Keep arial.ttf, bus_banner.png, passengers.txt, routes.txt, seats.txt, and bookings.txt
   in the same working directory as the executable.
2. Run: ./metro_bus   (or metro_bus.exe on Windows / run from Visual Studio)

Dummy Login Accounts (for testing only):
- Passenger (Student, 20% off): username = ali  | password = ali123
- Passenger (Standard):         username = sara | password = sara123
- Passenger (Student, 20% off): username = demo | password = demo123
- Admin:                        username = admin | password = admin123

DO NOT include these build/IDE files in the submission zip:
- x64/
- Project1/x64/
- *.obj
- *.pdb
- *.ilk
- *.iobj
- *.ipdb
- *.tlog
- *.user
