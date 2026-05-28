#include <Arduino.h>
#include "RGBLed.h"
#include "OneButton.h"

#define R_PIN 10
#define G_PIN 9
#define B_PIN 8

#define BTN_PIN 2

OneButton button(BTN_PIN, true, true);

unsigned long currentTime = 0;

enum State { NORMAL,
             PARTY };
State state = NORMAL;

RGBLed led(R_PIN, G_PIN, B_PIN);



void analyserCommande(const String& input, String& commande, String& arg1, String& arg2) {
  int firstSep = input.indexOf(';');
  int secondSep = input.indexOf(';', firstSep + 1);
  if (firstSep == -1) {
    commande = input;
    return;
  }
  commande = input.substring(0, firstSep);
  if (secondSep != -1) {
    arg1 = input.substring(firstSep + 1, secondSep);
    arg2 = input.substring(secondSep + 1);
  } else {
    arg1 = input.substring(firstSep + 1);
  }
}
// Fonction d'événement de données reçues
// sur le port série
void serialEvent() {
  if (!Serial.available()) return;
  if (state != NORMAL) return;

  String input = Serial.readStringUntil('\n');
  input.trim();
  String commande, arg1, arg2;

  analyserCommande(input, commande, arg1, arg2);

  if (input.equalsIgnoreCase("on")) {
    led.turnOn();
  } else if (input.equalsIgnoreCase("off")) {
    led.turnOff();
  } else if (input.equalsIgnoreCase("blink")) {
    led.blink();
  } else if (input.equalsIgnoreCase("fade")) {
    led.fade();
  } else {
    if (commande == "cfg") {
      if (arg1 == "blink") {
        int interval = arg2.toInt();
        led.setBlinkInterval(interval);
        Serial.print("Interval change :");
        Serial.println(interval);
      } else if (arg1 == "fade") {
        int duree = arg2.toInt();
        led.setFadeDuration(duree);
        Serial.println("duree modifiee");
      }

    } else {
      Serial.println(F("Commande inconnue-2419796"));
    }
  }
}

void serialPrintTask(unsigned long ct) {
  static unsigned long lastTime = 0;
  const int rate = 500;

  if (ct - lastTime < rate) return;

  lastTime = ct;

  Serial.print("led state : ");
  Serial.print(led.getCurrentRed());
  Serial.print(",");
  Serial.print(led.getCurrentGreen());
  Serial.print(",");
  Serial.println(led.getCurrentBlue());
}


// Les pragma region permettent de créer des zones de code fermable
#pragma region setup - loop
void setup() {
  pinMode(R_PIN, OUTPUT);
  pinMode(G_PIN, OUTPUT);
  pinMode(B_PIN, OUTPUT);

  Serial.begin(115200);

  pinMode(BTN_PIN, INPUT_PULLUP);
  button.attachClick(myClickFunction);

  led.fade();
}

void loop() {
  currentTime = millis();
  button.tick();

  switch (state) {
    case NORMAL:
      break;
    case PARTY:
      xState(currentTime);

      break;
  }


  led.update();
}

void xState(unsigned long cT) {
  static unsigned long lastTime = 0;
  const int rate = 500;
  static int compteur = 0;

  // Ligne nécessaire si l'on doit temporiser
  // les appels de cet état
  if (cT - lastTime < rate) {
    return;
  }

  lastTime = cT;

  compteur++;

  if (compteur % 3 == 0 && compteur % 7 == 0) {
    Serial.print("Hey!");
    analogWrite(R_PIN,255);
    analogWrite(G_PIN,0);
    analogWrite(B_PIN,0);

  } else if (compteur % 3 == 0) {
    Serial.print("Yooo!");
    analogWrite(R_PIN,0);
    analogWrite(G_PIN,255);
    analogWrite(B_PIN,0);

  } else if (compteur % 7 == 0) {
    Serial.print("Let's gooo!");
    analogWrite(R_PIN,255);
    analogWrite(G_PIN,0);
    analogWrite(B_PIN,255);

  }

  Serial.print(cT);
  Serial.print(" ");
  Serial.println(compteur);
}


void myClickFunction() {
  if (state == NORMAL)
    state = PARTY;
  else
    state = NORMAL;

  Serial.println("changement etat");
}

#pragma endregion
