#include "Convoyeur.h"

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
  _button.setPressMs(600);
  _button.attachClick(buttonClick, this);
  _button.attachLongPressStart(longPress, this);

  _u8g2.begin();
  inactifState();
}

void Convoyeur::update() {
  _button.tick();

  if (_longPress) {
    _longPress = false;
    _buttonPressed = false;

    if (_state == ConvState::INACTIF) {
      changerEtat(ConvState::ACTIF);
    } else {
      changerEtat(ConvState::INACTIF);
    }
  }

  if (_buttonPressed) {
    _buttonPressed = false;

    if (_state == ConvState::MANUEL && _vitesse != 0) {
      _vitesseConstante = _vitesse;
      changerEtat(ConvState::CONSTANT);
    } else if (_state == ConvState::CONSTANT) {
      changerEtat(ConvState::ACTIF);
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

bool Convoyeur::estEnFonction() {
  return _state != ConvState::INACTIF;
}

int Convoyeur::getVitesse() {
  return _vitesse;
}

ConvState Convoyeur::getState() {
  return _state;
}

void Convoyeur::setNumeroEtudiantPair(bool estPair) {
  _numeroEtudiantPair = estPair;
  _dernierAffichage = -1;
}

void Convoyeur::buttonClick(void *context) {
  Convoyeur *self = static_cast<Convoyeur *>(context);
  self->_buttonPressed = true;
}

void Convoyeur::longPress(void *context) {
  Convoyeur *self = static_cast<Convoyeur *>(context);
  self->_longPress = true;
}

void Convoyeur::manuelState() {
  int nouvelleVitesse = lireVitesseJoystick();

  if (nouvelleVitesse == 0) {
    changerEtat(ConvState::ACTIF);
    return;
  }

  setMoteurVitesse(nouvelleVitesse);
  setAffichage(symboleSelonEtat());
}

void Convoyeur::constantState() {
  setMoteurVitesse(_vitesseConstante);
  setAffichage(symboleSelonEtat());
}

void Convoyeur::actifState() {
  int vitesseJoystick = lireVitesseJoystick();

  if (vitesseJoystick != 0) {
    changerEtat(ConvState::MANUEL);
    return;
  }

  setMoteurVitesse(0);
  setAffichage(DISPLAY_ACTIF);
}

void Convoyeur::inactifState() {
  setMoteurVitesse(0);
  setAffichage(DISPLAY_INACTIF);
}

void Convoyeur::changerEtat(ConvState nouvelEtat) {
  if (_state == nouvelEtat) {
    return;
  }

  _state = nouvelEtat;

  if (_state == ConvState::ACTIF || _state == ConvState::INACTIF) {
    _vitesseConstante = 0;
  }
}

int Convoyeur::lireVitesseJoystick() {
  int lecture = analogRead(_manette);
  int vitesse = map(lecture, 0, 1023, -100, 100);
  vitesse = constrain(vitesse, -100, 100);

  if (abs(vitesse) <= _joystickDeadZone) {
    return 0;
  }

  return vitesse;
}

void Convoyeur::setMoteurVitesse(int vitesse) {
  _vitesse = constrain(vitesse, -100, 100);
  int pwm = map(abs(_vitesse), 0, 100, 0, 255);

  if (_vitesse > 0) {
    analogWrite(_moteur_pin_1, pwm);
    analogWrite(_moteur_pin_2, 0);
  } else if (_vitesse < 0) {
    analogWrite(_moteur_pin_1, 0);
    analogWrite(_moteur_pin_2, pwm);
  } else {
    analogWrite(_moteur_pin_1, 0);
    analogWrite(_moteur_pin_2, 0);
  }
}

Convoyeur::DisplaySymbol Convoyeur::symboleSelonEtat() {
  if (_state == ConvState::INACTIF) {
    return DISPLAY_INACTIF;
  }

  if (_vitesse > 0) {
    return DISPLAY_AVANCE;
  }

  if (_vitesse < 0) {
    return DISPLAY_RECULE;
  }

  return DISPLAY_ACTIF;
}

void Convoyeur::setAffichage(DisplaySymbol symbole) {
  if (_dernierAffichage == symbole) {
    return;
  }

  _dernierAffichage = symbole;
  _u8g2.clearBuffer();

  switch (symbole) {
    case DISPLAY_INACTIF:
      if (_numeroEtudiantPair) {
        _u8g2.drawLine(1, 1, 6, 6);
        _u8g2.drawLine(6, 1, 1, 6);
      } else {
        _u8g2.drawLine(1, 4, 6, 4);
      }
      break;

    case DISPLAY_ACTIF:
      if (_numeroEtudiantPair) {
        _u8g2.drawBox(2, 1, 1, 5);
        _u8g2.drawPixel(2, 7);
        _u8g2.drawBox(5, 1, 1, 5);
        _u8g2.drawPixel(5, 7);
      } else {
        _u8g2.drawBox(4, 1, 1, 5);
        _u8g2.drawPixel(4, 7);
      }
      break;

    case DISPLAY_AVANCE:
      if (_numeroEtudiantPair) {
        _u8g2.drawTriangle(1, 3, 4, 1, 4, 5);
        _u8g2.drawBox(4, 3, 3, 1);
      } else {
        _u8g2.drawTriangle(3, 1, 1, 4, 5, 4);
        _u8g2.drawBox(3, 4, 1, 3);
      }
      break;

    case DISPLAY_RECULE:
      if (_numeroEtudiantPair) {
        _u8g2.drawTriangle(6, 3, 3, 1, 3, 5);
        _u8g2.drawBox(1, 3, 3, 1);
      } else {
        _u8g2.drawTriangle(3, 6, 1, 3, 5, 3);
        _u8g2.drawBox(3, 1, 1, 3);
      }
      break;
  }

  _u8g2.sendBuffer();
}
