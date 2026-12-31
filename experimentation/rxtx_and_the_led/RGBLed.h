#pragma once

enum RGBLedState {
    OFF,
    ON,
    BLINKING,
    FADING
};

class RGBLed {
public:
    RGBLed(int redPin, int greenPin, int bluePin);
    void setColorA(int red, int green, int blue);
    void setColorB(int red, int green, int blue);

    // Méthodes pour changer l'état de la LED
    void turnOff();
    void turnOn();
    void blink();
    void fade();

    void setBlinkInterval(int interval); // Intervalle de temps entre les clignotements (en millisecondes)
    
    void setFadeDuration(int duration); // Durée totale du fondu (en millisecondes)

    int getCurrentRed() const { return _redCurrent; }
    int getCurrentGreen() const { return _greenCurrent; }
    int getCurrentBlue() const { return _blueCurrent; }
    
    int getCurrentState() const {return _state; }
    
    void update(); // Call this in loop() to handle blinking and fading
private:
    unsigned long _currentTime;

    int _redPin;
    int _greenPin;
    int _bluePin;
    int _redA;
    int _greenA;
    int _blueA;
    int _redB;
    int _greenB;
    int _blueB;
    int _redCurrent;
    int _greenCurrent;
    int _blueCurrent;

    bool _turnOffFlag; // Drapeau pour éteindre la LED
    bool _turnOnFlag; // Drapeau pour allumer la LED
    bool _blinkFlag; // Drapeau pour faire clignoter la LED
    bool _fadeFlag; // Drapeau pour faire fondre la LED

    int _fadeDuration; // Durée totale du fondu (en millisecondes)

    int _blinkInterval; // Intervalle de temps entre les clignotements

    RGBLedState _state;

    void _offState();
    void _onState();
    void _blinkingState();
    void _fadingState();
    
    void _resetStateFlags();

};