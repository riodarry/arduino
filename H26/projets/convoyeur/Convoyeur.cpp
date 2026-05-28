#include "Convoyeur.h"

const int SYM_ARRET = 0;
const int SYM_MANUEL = 1;
const int SYM_CONSTANT = 2;
const int SYM_ACTIF = 3;

Convoyeur::Convoyeur(byte motPin1, byte motPin2, byte manette, byte btnPin, byte affCLK, byte affDIN, byte affCS)
  : _moteur_pin_1(motPin1),
    _moteur_pin_2(motPin2),
    _manette(manette),
    _btn_pin(btnPin),
    _aff_CLK(affCLK),
    _aff_DIN(affDIN),
    _aff_CS(affCS),
    _button(btnPin, true),
    _u8g2(U8G2_R0, affCLK, affDIN, affCS, U8X8_PIN_NONE) {
}

void Convoyeur::begin() {
  pinMode(_moteur_pin_1, OUTPUT);
  pinMode(_moteur_pin_2, OUTPUT);
  pinMode(_manette, INPUT);
  pinMode(_btn_pin, INPUT_PULLUP);

  _button.setDebounceMs(30);
  _button.attachClick(buttonClick, this);
  _button.attachLongPressStart(longPress, this);

  _u8g2.begin();
  inactifState();
}

bool Convoyeur::estEnFonction() {
  return _state != ConvState::INACTIF;
}

void Convoyeur::buttonClick(void *context) {
  Convoyeur *self = static_cast<Convoyeur *>(context);
  self->_buttonPressed = true;
}

void Convoyeur::longPress(void *context) {
  Convoyeur *self = static_cast<Convoyeur *>(context);
  self->_longPress = true;
}

void Convoyeur::update() {
  _currentTime = millis();
  _button.tick();

  if (_longPress) {
    _longPress = false;
    _buttonPressed = false;
    _state = ConvState::INACTIF;
  } else if (_buttonPressed) {
    _buttonPressed = false;

    switch (_state) {
      case ConvState::INACTIF:
        _state = ConvState::MANUEL;
        break;
      case ConvState::MANUEL:
        _state = ConvState::CONSTANT;
        break;
      case ConvState::CONSTANT:
      case ConvState::ACTIF:
        _state = ConvState::INACTIF;
        break;
    }
  }

  switch (_state) {
    case ConvState::MANUEL:
      manuelState();
      break;
    case ConvState::CONSTANT:
      constantState();
      break;
    case ConvState::ACTIF:
      actifState();
      break;
    case ConvState::INACTIF:
      inactifState();
      break;
  }
}

void Convoyeur::manuelState() {
  int lecture = analogRead(_manette);
  int ecartCentre = lecture - 512;

  if (abs(ecartCentre) <= _joystickDeadZone) {
    setMoteurVitesse(0);
  } else {
    int vitesse = map(ecartCentre, -512, 511, -255, 255);
    setMoteurVitesse(vitesse);
  }

  setAffichage(SYM_MANUEL);
}

void Convoyeur::constantState() {
  setMoteurVitesse(_vitesseConstante);
  setAffichage(SYM_CONSTANT);
}

void Convoyeur::actifState() {
  setMoteurVitesse(_vitesseConstante);
  setAffichage(SYM_ACTIF);
}

void Convoyeur::inactifState() {
  setMoteurVitesse(0);
  setAffichage(SYM_ARRET);
}

void Convoyeur::setMoteurVitesse(int vitesse) {
  vitesse = constrain(vitesse, -255, 255);

  if (vitesse > 0) {
    analogWrite(_moteur_pin_1, vitesse);
    analogWrite(_moteur_pin_2, 0);
  } else if (vitesse < 0) {
    analogWrite(_moteur_pin_1, 0);
    analogWrite(_moteur_pin_2, -vitesse);
  } else {
    analogWrite(_moteur_pin_1, 0);
    analogWrite(_moteur_pin_2, 0);
  }
}

void Convoyeur::setAffichage(int idSymbole) {
  _u8g2.clearBuffer();

  switch (idSymbole) {
    case SYM_MANUEL:
      _u8g2.drawFrame(0, 0, 8, 8);
      _u8g2.drawLine(2, 5, 5, 2);
      _u8g2.drawPixel(5, 5);
      break;
    case SYM_CONSTANT:
      _u8g2.drawTriangle(1, 1, 1, 6, 6, 3);
      break;
    case SYM_ACTIF:
      _u8g2.drawBox(1, 1, 2, 6);
      _u8g2.drawBox(5, 1, 2, 6);
      break;
    case SYM_ARRET:
    default:
      _u8g2.drawFrame(1, 1, 6, 6);
      break;
  }

  _u8g2.sendBuffer();
}
