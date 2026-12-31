#include "RGBLed.h"
#include <Arduino.h>


RGBLed::RGBLed(int redPin, int greenPin, int bluePin) {
  _redPin = redPin;
  _greenPin = greenPin;
  _bluePin = bluePin;
  pinMode(_redPin, OUTPUT);
  pinMode(_greenPin, OUTPUT);
  pinMode(_bluePin, OUTPUT);
  turnOff();

  setColorA(255, 127, 0); // Red
  setColorB(0, 0, 255); // Blue

 
  

  _state = OFF;
}

void RGBLed::setBlinkInterval(int interval){
 _blinkInterval = interval;
}

void RGBLed::setFadeDuration(int duree){
  _fadeDuration = duree;
}

void RGBLed::setColorA(int red, int green, int blue) {
  _redA = red;
  _greenA = green;
  _blueA = blue;
}

void RGBLed::setColorB(int red, int green, int blue) {
  _redB = red;
  _greenB = green;
  _blueB = blue;
}

void RGBLed::turnOff() {
  _turnOffFlag = true;
  _turnOnFlag = false;
  _blinkFlag = false;
  _fadeFlag = false;
}

void RGBLed::turnOn() {
  _turnOnFlag = true;
  _turnOffFlag = false;
  _blinkFlag = false;
  _fadeFlag = false;
}

void RGBLed::blink() {
  _blinkFlag = true;
  _turnOffFlag = false;
  _turnOnFlag = false;
  _fadeFlag = false;
}

void RGBLed::fade() {
  _fadeFlag = true;
  _turnOffFlag = false;
  _turnOnFlag = false;
  _blinkFlag = false;
}


void RGBLed::_offState() {
  static bool firstTime = true;

  if (firstTime) {
    firstTime = false;

    digitalWrite(_redPin, LOW);
    digitalWrite(_greenPin, LOW);
    digitalWrite(_bluePin, LOW);

    Serial.println("Entering : OFF");
  }

  // Transition vers l'état ON
  if (_turnOnFlag) {
    firstTime = true;
    _resetStateFlags();
    _state = ON;
  }

  // Transition vers l'état BLINKING
  if (_blinkFlag) {
    firstTime = true;
    _resetStateFlags();
    _state = BLINKING;
  }

  // Transition vers l'état FADING
  if (_fadeFlag) {
    firstTime = true;
    _resetStateFlags();
    _state = FADING;
  }
}

void RGBLed::_onState() {
  static bool firstTime = true;

  if (firstTime) {
    firstTime = false;
    analogWrite(_redPin, _redA);
    analogWrite(_greenPin, _greenA);
    analogWrite(_bluePin, _blueA);

    Serial.println("Entering : ON");
  }

  // Transition vers l'état OFF
  if (_turnOffFlag) {
    firstTime = true;
    _resetStateFlags();
    _state = OFF;
  }

  // Transition vers l'état BLINKING
  if (_blinkFlag) {
    firstTime = true;
    _resetStateFlags();
    _state = BLINKING;
  }

  // Transition vers l'état FADING
  if (_fadeFlag) {
    firstTime = true;
    _resetStateFlags();
    _state = FADING;
  }
}

void RGBLed::_blinkingState() {
  static bool firstTime = true;
  static unsigned long lastTime = 0;
  static bool ledState = false;

  if (firstTime) {
    firstTime = false;
    lastTime = _currentTime;
    Serial.println("Entering : BLINKING");
  }

  if (_currentTime - lastTime <= _blinkInterval) {
    return;
  }

  lastTime = _currentTime;
  ledState = !ledState;

  if (ledState) {
    analogWrite(_redPin, _redA);
    analogWrite(_greenPin, _greenA);
    analogWrite(_bluePin, _blueA);
  } else {
    analogWrite(_redPin, _redB);
    analogWrite(_greenPin, _greenB);
    analogWrite(_bluePin, _blueB);
  }

  // Transition vers l'état OFF
  if (_turnOffFlag) {
    firstTime = true;
    _resetStateFlags();
    _state = OFF;
  }

  // Transition vers l'état ON
  if (_turnOnFlag) {
    firstTime = true;
    _resetStateFlags();
    _state = ON;
  }

  // Transition vers l'état FADING
  if (_fadeFlag) {
    firstTime = true;
    _resetStateFlags();
    _state = FADING;
  }
}

void RGBLed::_fadingState() {
  static bool firstTime = true;
  static unsigned long lastTime = 0;
  static float ratio = 0.0;
  static float step = 0.0;
  static bool forward = true;

  if (firstTime) {
    firstTime = false;
    lastTime = _currentTime;

    // Calculer le pas basé sur la durée totale
    step = 1.0 / (_fadeDuration / 10.0); // Un point toutes les 10 ms

    Serial.println("Entering : FADE");
    Serial.print("Fade Step: ");
    Serial.println(step);
  }

  if (_currentTime - lastTime < 10) {
    return;
  }

  lastTime = _currentTime;

  // Mise à jour du ratio
  if (forward) {
    ratio += step;
    if (ratio >= 1.0) {
      ratio = 1.0;
      forward = false;
    }
  } else {
    ratio -= step;
    if (ratio <= 0.0) {
      ratio = 0.0;
      forward = true;
    }
  }

  // Interpolation des couleurs
  _redCurrent   = _redA   + ratio * (_redB   - _redA);
  _greenCurrent = _greenA + ratio * (_greenB - _greenA);
  _blueCurrent  = _blueA  + ratio * (_blueB  - _blueA);

  analogWrite(_redPin, _redCurrent);
  analogWrite(_greenPin, _greenCurrent);
  analogWrite(_bluePin, _blueCurrent);

  // Serial.print("Ratio: ");
  // Serial.print(ratio, 2);
  // Serial.print(" | R: ");
  // Serial.print(_redCurrent);
  // Serial.print(" G: ");
  // Serial.print(_greenCurrent);
  // Serial.print(" B: ");
  // Serial.println(_blueCurrent);

  // Transitions
  if (_turnOffFlag) {
    firstTime = true;
    _resetStateFlags();
    _state = OFF;
    return;
  }

  if (_turnOnFlag) {
    firstTime = true;
    _resetStateFlags();
    _state = ON;
    return;
  }

  if (_blinkFlag) {
    firstTime = true;
    _resetStateFlags();
    _state = BLINKING;
    return;
  }
}



void RGBLed::update() {
  _currentTime = millis();

  switch (_state) {
    case OFF:
      _offState();
      break;
    case ON:
      _onState();
      break;
    case BLINKING:
      _blinkingState();
      break;
    case FADING:
      _fadingState();
      break;
  }
}

void RGBLed::_resetStateFlags() {
  _turnOnFlag = false;
  _turnOffFlag = false;
  _blinkFlag = false;
  _fadeFlag = false;
}