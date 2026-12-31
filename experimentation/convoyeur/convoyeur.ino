#include "Convoyeur.h"

const byte MOTEUR_PIN_1 = 5;
const byte MOTEUR_PIN_2 = 6;
const byte MANETTE_PIN = A0;
const byte BTN_PIN = 4;
const byte AFF_CLK = 10;
const byte AFF_DIN = 11;
const byte AFF_CS = 12;

Convoyeur convoyeur(MOTEUR_PIN_1, MOTEUR_PIN_2, MANETTE_PIN, BTN_PIN, AFF_CLK, AFF_DIN, AFF_CS);

void setup() {
  Serial.begin(9600);
  convoyeur.begin();
}

void loop() {
  convoyeur.update();
}
