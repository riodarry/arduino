
#include <HCSR04.h>
#include <LCD_I2C.h>
#include <U8g2lib.h>
#include "Alarm.h"
#include "PorteAutomatique.h"

#define BROCHE_DECLENCHEUR 12
#define BROCHE_ECHO 13
#define BROCHE_BUZZER 8
#define BROCHE_ROUGE 11
#define BROCHE_VERT 10
#define BROCHE_BLEU 9
#define BROCHE_IN1 41
#define BROCHE_IN2 37
#define BROCHE_IN3 35
#define BROCHE_IN4 39
#define BROCHE_CLK 29
#define BROCHE_DIN 25
#define BROCHE_CS 27

HCSR04 capteurUltrason(BROCHE_DECLENCHEUR, BROCHE_ECHO);
LCD_I2C ecranLcd(0x27, 16, 2);
U8G2_MAX7219_8X8_F_4W_SW_SPI matriceLed(U8G2_R0, BROCHE_CLK, BROCHE_DIN, BROCHE_CS, U8X8_PIN_NONE, U8X8_PIN_NONE);

float distanceDetectee = 0.0;
unsigned long momentActuel = 0;
const char* numeroDA = "2409626";

enum EtatAffichage {
  AUCUN,
  CONFIRMATION,
  ERREUR,
  INCONNU
};
EtatAffichage etatAffichageU8g2 = AUCUN;

Alarm alarme(BROCHE_ROUGE, BROCHE_VERT, BROCHE_BLEU, BROCHE_BUZZER, &distanceDetectee);
PorteAutomatique porteAutomatique(BROCHE_IN1, BROCHE_IN2, BROCHE_IN3, BROCHE_IN4, distanceDetectee);

unsigned long instantDebutAffichage = 0;
const unsigned long dureeAffichageU8g2 = 3000;
const int intervalleAffichage = 100;
const int intervalleDistance = 50;
const int intervalleSerie = 100;
const int tempsInitialAffichage = 3000;
const int zero = 0;
int limiteInferieure = 20;
int limiteSuperieure = 30;

void setup() {
  Serial.begin(115200);
  ecranLcd.begin();
  ecranLcd.backlight();

  matriceLed.begin();
  matriceLed.setFont(u8g2_font_4x6_tr);
  matriceLed.setContrast(5);

  porteAutomatique.setAngleFerme(10);
  porteAutomatique.setAngleOuvert(170);

  alarme.setColourA(255, 0, 0);
  alarme.setColourB(0, 0, 255);
  alarme.setDistance(15);
  alarme.setTimeout(2000);
  alarme.setVariationTiming(150);

  afficherDemarrage();
}

void loop() {
  momentActuel = millis();
  mettreAJourDistance();
  porteAutomatique.update();
  alarme.update();
  afficherLCD();
  traiterCommandesSerie();
  gererAffichageU8g2();
}

void gererAffichageU8g2() {
  if (etatAffichageU8g2 == AUCUN) return;

  if (millis() - instantDebutAffichage > dureeAffichageU8g2) {
    matriceLed.clearDisplay();
    etatAffichageU8g2 = AUCUN;
    return;
  }

  matriceLed.clearBuffer();
  switch (etatAffichageU8g2) {
    case CONFIRMATION:
      matriceLed.drawLine(1, 5, 3, 7);
      matriceLed.drawLine(3, 7, 7, 1);
      matriceLed.sendBuffer();
      break;
    case ERREUR:
      matriceLed.drawCircle(3, 3, 3);
      matriceLed.drawLine(0, 0, 7, 7);
      matriceLed.sendBuffer();
      break;
    case INCONNU:
      matriceLed.drawLine(7, 7, 0, 0);
      matriceLed.drawLine(0, 7, 7, 0);
      matriceLed.sendBuffer();
      break;
    default:
      break;
  }
  matriceLed.sendBuffer();
}

void afficherDemarrage() {
  ecranLcd.clear();
  ecranLcd.setCursor(0, 0);
  ecranLcd.print(numeroDA);
  ecranLcd.setCursor(0, 1);
  ecranLcd.print("Labo 07");
  delay(2000);
  ecranLcd.clear();
}

void mettreAJourDistance() {
  static unsigned long dernierInstant = 0;
  if (millis() - dernierInstant >= intervalleDistance) {
    distanceDetectee = capteurUltrason.dist();
    dernierInstant = millis();
  }
}

void afficherLCD() {
  static unsigned long dernierInstant = 0;
  if (millis() - dernierInstant >= intervalleAffichage) {
    ecranLcd.clear();
    ecranLcd.setCursor(0, 0);
    ecranLcd.print("Dist: ");
    ecranLcd.print(distanceDetectee);
    ecranLcd.print(" cm");

    ecranLcd.setCursor(0, 1);
    ecranLcd.print("Porte: ");
    ecranLcd.print(porteAutomatique.getEtatTexte());

    dernierInstant = millis();
  }
}

void afficherConfirmationU8g2() {
  etatAffichageU8g2 = CONFIRMATION;
  instantDebutAffichage = millis();
}

void afficherErreurU8g2() {
  etatAffichageU8g2 = ERREUR;
  instantDebutAffichage = millis();
}

void afficherInconnuU8g2() {
  etatAffichageU8g2 = INCONNU;
  instantDebutAffichage = millis();
}

void traiterCommandesSerie() {
  if (!Serial.available()) return;
  String commande = Serial.readStringUntil('\n');
  commande.trim();
  commande.toLowerCase();

  if (commande == "g_dist") {
    Serial.print("Arduino: ");
    Serial.println(distanceDetectee);
    afficherConfirmationU8g2();
  } else if (commande.startsWith("cfg;alm;")) {
    int val = commande.substring(8).toInt();
    if (val > zero) {
      alarme.setDistance(val);
      Serial.print("Distance alarme config: ");
      Serial.println(val);
      afficherConfirmationU8g2();
    } else afficherErreurU8g2();
  } else if (commande.startsWith("cfg;lim_inf;")) {
    int val = commande.substring(12).toInt();
    if (val < limiteSuperieure && val > zero) {
      limiteInferieure = val;
      porteAutomatique.setDistanceOuverture(limiteInferieure);
      afficherConfirmationU8g2();
    } else afficherErreurU8g2();
  } else if (commande.startsWith("cfg;lim_sup;")) {
    int val = commande.substring(12).toInt();
    if (val > limiteInferieure) {
      limiteSuperieure = val;
      porteAutomatique.setDistanceFermeture(limiteSuperieure);
      afficherConfirmationU8g2();
    } else afficherErreurU8g2();
  } else {
    afficherInconnuU8g2();
  }
}
