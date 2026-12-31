#pragma once

enum class ConvState { MANUEL, CONSTANT, ACTIF, INACTIF };

#include <Arduino.h>
#include <OneButton.h>
#include <U8g2lib.h>

class Convoyeur {
public:
  Convoyeur(byte motPin1, byte motPin2, byte manette, byte btnPin, byte affCLK, byte affDIN, byte affCS);

  // Initialise les broches, le bouton et l'affichage.
  void begin();

  // Retourne vrai si le moteur est en fonction.
  bool estEnFonction();

  // Met a jour les etats du convoyeur.
  void update();

private:
  unsigned long _currentTime = 0;

  byte _moteur_pin_1 = 0;
  byte _moteur_pin_2 = 0;
  byte _manette = 0;
  byte _btn_pin = 0;
  byte _aff_CLK = 0;
  byte _aff_DIN = 0;
  byte _aff_CS = 0;

  int _joystickDeadZone = 40;
  int _vitesseConstante = 180;

  OneButton _button;
  bool _buttonPressed = false;
  bool _longPress = false;

  static void buttonClick(void *context);
  static void longPress(void *context);

  ConvState _state = ConvState::INACTIF;

  U8G2_MAX7219_8X8_F_4W_SW_SPI _u8g2;

  void manuelState();
  void constantState();
  void actifState();
  void inactifState();

  void setMoteurVitesse(int vitesse);
  void setAffichage(int idSymbole);
};
