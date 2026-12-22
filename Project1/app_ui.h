#ifndef APP_UI_H
#define APP_UI_H

#include "app_state.h"
#include "ui_helpers.h"

// What it does: Renders the MAIN home screen banner, info card, portal buttons, and alert banner.
// Input:        win - render window; font - UI font; msg - banner text; busSprite - banner image.
// Output:       None (void); draws the home screen onto win.
inline void renderMainScreen(sf::RenderWindow *win, sf::Font *font,
                             const string &msg, sf::Sprite busSprite) {
  // Left card: the bus banner sits inside the card above the title.
  drawShadowCard(win, 32, 102, 548, 548, 16);
  drawRoundRect(win, 33.5f, 103.5f, 545.0f, 8.0f, 4.0f,
                sf::Color(200, 30, 48));
  busSprite.setScale(0.5f, 0.5f);
  busSprite.setPosition(64.0f, 126.0f);
  if (busSprite.getTexture() && busSprite.getTexture()->getSize().x > 0)
    win->draw(busSprite);
  drawText(win, font, "Metro Bus Seat Reservation", 64, 244,
           sf::Color(244, 246, 250), 26);
  drawText(win, font, "Saddar  ->  Pak Secretariat", 64, 284,
           sf::Color(168, 176, 192), 15);

  drawRoundRect(win, 64, 318, 484, 96, 12, sf::Color(19, 23, 33));
  drawText(win, font, "24 Stations  |  40 Seats per Bus", 86, 338,
           sf::Color(250, 206, 98), 16);
  drawText(win, font, "Live seat map  |  Instant e-ticket  |  80% refund", 86,
           370, sf::Color(186, 194, 210), 14);

  drawPillBadge(win, font, 64, 432, "20% STUDENT OFF", sf::Color(26, 74, 52),
                sf::Color(110, 224, 168), 12);
  drawPillBadge(win, font, 246, 432, "WOMEN / CHILDREN: ROWS 1-2",
                sf::Color(86, 34, 58), sf::Color(246, 168, 202), 12);
  drawText(win, font, "Standard Fare: Rs.25 - Rs.30 per seat", 64, 478,
           sf::Color(168, 176, 192), 14);
  drawPillBadge(win, font, 64, 518, "ONLINE METRO BUS", sf::Color(68, 24, 34),
                sf::Color(246, 134, 148), 11);

  // Right card: portal buttons.
  drawShadowCard(win, 602, 102, 366, 548, 16);
  drawRoundRect(win, 603.5f, 103.5f, 363.0f, 8.0f, 4.0f,
                sf::Color(200, 30, 48));
  drawText(win, font, "Passenger Portal", 634, 144, sf::Color(244, 246, 250),
           24);
  drawText(win, font, "Choose an option to continue.", 634, 180,
           sf::Color(168, 176, 192), 13);
  drawButton(win, {634, 226, 302, 48, "Passenger Login", true}, font);
  drawSecondaryButton(win, {634, 290, 302, 48, "Create Account", true}, font);
  drawSecondaryButton(win, {634, 354, 302, 48, "Admin Portal", true}, font);
  drawSecondaryButton(win, {634, 418, 302, 48, "Exit", true}, font);
  drawAlertBanner(win, font, msg, 634, 502, 302, false);
}

#endif
