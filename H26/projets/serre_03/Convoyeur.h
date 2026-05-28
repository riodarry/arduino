#pragma once

// Utiliser comme ceci: ConvState::MANUEL, ConvState::CONSTANT...
enum class ConvState { MANUEL, CONSTANT, ACTIF, INACTIF };

#include <Arduino.h>
#include <OneButton.h>
#include <U8g2lib.h>

class Convoyeur {
public:
  Convoyeur(byte motPin1, byte motPin2, byte manette, byte btnPin, byte affCLK, byte affDIN, byte affCS);

  void begin();
  void update();

  bool estEnFonction();
  int getVitesse();
  ConvState getState();
  void setNumeroEtudiantPair(bool estPair);

private:
  enum DisplaySymbol { DISPLAY_INACTIF, DISPLAY_ACTIF, DISPLAY_AVANCE, DISPLAY_RECULE };

  byte _moteur_pin_1 = 0;
  byte _moteur_pin_2 = 0;
  byte _manette = 0;
  byte _btn_pin = 0;
  byte _aff_CLK = 0;
  byte _aff_DIN = 0;
  byte _aff_CS = 0;

  int _joystickDeadZone = 6;
  int _vitesse = 0;
  int _vitesseConstante = 0;
  int _dernierAffichage = -1;
  bool _numeroEtudiantPair = true;

  OneButton _button;
  bool _buttonPressed = false;
  bool _longPress = false;

  U8G2_MAX7219_8X8_F_4W_SW_SPI _u8g2;
  ConvState _state = ConvState::INACTIF;

  static void buttonClick(void *context);
  static void longPress(void *context);

  void manuelState();
  void constantState();
  void actifState();
  void inactifState();

  void changerEtat(ConvState nouvelEtat);
  int lireVitesseJoystick();
  void setMoteurVitesse(int vitesse);
  void setAffichage(DisplaySymbol symbole);
  DisplaySymbol symboleSelonEtat();
};
