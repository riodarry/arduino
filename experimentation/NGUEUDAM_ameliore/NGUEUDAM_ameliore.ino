#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

#define BTN_PIN 2
#define X_PIN A2
#define Y_PIN A1

const int led = 8;
const int thermistance = A0;
const String nomFamille = "NGUEUDAM";

const int maxAnalog = 1023;
const int minAnalog = 0;
const int milieuAnalog = maxAnalog / 2;

const unsigned long numeroEtudiant = 2409626;
const int deuxDerniersChiffres = 26;

const int temperatureOn = 25;
const int temperatureOff = 24;

const int positionMin = -100;
const int positionMax = 100;
const int vitesseCmSeconde = 10;

// AMELIORATION 1 : Steinhart-Hart simplifié pour thermistor NTC 10k
// Remplace le map() linéaire inexact
const float RESISTANCE_NOMINALE = 10000.0; // 10k ohm à 25°C
const float TEMPERATURE_NOMINALE = 25.0;   // °C
const float BETA = 3950.0;                 // coefficient B du thermistor
const float RESISTANCE_SERIE = 10000.0;    // résistance en série du diviseur de tension

unsigned long tempsActuel = 0;

int positionX = 0;
int positionY = 0;

bool climAllumee = false;

// AMELIORATION 2 : caches pour éviter lcd.clear() et le scintillement
int derniereTemp = -999;
bool dernierClim = false;
int dernierX = -9999;
int dernierY = -9999;

byte customChar1[8] = {
  0b00100,
  0b01100,
  0b10100,
  0b11111,
  0b00001,
  0b00111,
  0b00001,
  0b00111
};

byte customChar2[8] = {
  0b01110,
  0b11011,
  0b10001,
  0b10001,
  0b10001,
  0b10001,
  0b11111,
  0b11111
};

byte customDegre[8] = {
  0b01110,
  0b10001,
  0b10001,
  0b01110,
  0b00000,
  0b00000,
  0b00000,
  0b00000
};

void affichageDemarrage() {

  unsigned long debut = millis();

  lcd.init();
  lcd.backlight();

  lcd.createChar(0, customChar1);
  lcd.createChar(1, customChar2);
  lcd.createChar(2, customDegre);

  while (millis() - debut < 3000) {

    lcd.setCursor(0, 0);
    lcd.print("                ");
    lcd.setCursor(0, 0);
    lcd.print(nomFamille);

    lcd.setCursor(0, 1);
    lcd.write(1);

    lcd.setCursor(13, 1);
    lcd.write(0);

    lcd.setCursor(14, 1);
    lcd.print(deuxDerniersChiffres);
  }

  lcd.clear();
}

// AMELIORATION 1 : lecture température via formule Steinhart-Hart simplifiée
// Donne une valeur précise pour un NTC au lieu du map() linéaire
float lireTemperature() {

  int valeurBrute = analogRead(thermistance);

  // Calcul de la résistance du thermistor via diviseur de tension
  float resistance = RESISTANCE_SERIE * (1023.0 / valeurBrute - 1.0);

  // Formule Beta pour convertir résistance → température (Kelvin → Celsius)
  float temperatureKelvin = 1.0 / (
    (1.0 / (TEMPERATURE_NOMINALE + 273.15)) +
    (1.0 / BETA) * log(resistance / RESISTANCE_NOMINALE)
  );

  return temperatureKelvin - 273.15;
}

void gererClimatisation(float temperature) {

  if (temperature > temperatureOn) {
    climAllumee = true;
  }

  else if (temperature < temperatureOff) {
    climAllumee = false;
  }

  digitalWrite(led, climAllumee);
}

// AMELIORATION 2 : affichage sans lcd.clear() — on ne réécrit que si la valeur change
// Élimine le scintillement visible à 100ms
void afficherPageTemperature() {

  static unsigned long dernierAffichage = 0;

  if (tempsActuel - dernierAffichage >= 100) {

    dernierAffichage = tempsActuel;

    float temperature = lireTemperature();
    gererClimatisation(temperature);

    int tempInt = (int)temperature;

    if (tempInt != derniereTemp) {
      derniereTemp = tempInt;

      lcd.setCursor(0, 0);
      lcd.print("Temp:     ");   // efface l'ancienne valeur
      lcd.setCursor(6, 0);
      lcd.print(tempInt);
      lcd.write(2);
      lcd.print("C");
    }

    if (climAllumee != dernierClim) {
      dernierClim = climAllumee;

      lcd.setCursor(0, 1);
      lcd.print("AC : ");
      lcd.print(climAllumee ? "ON " : "OFF");
    }
  }
}

// AMELIORATION 3 : mettreAJourPosition() déplacée dans loop()
// La position se met à jour même quand on est sur la page température
void mettreAJourPosition() {

  static unsigned long dernierTemps = 0;

  if (tempsActuel - dernierTemps >= 1000) {

    dernierTemps = tempsActuel;

    int valeurX = analogRead(X_PIN);
    int valeurY = analogRead(Y_PIN);

    if (valeurX < 400) positionX -= vitesseCmSeconde;
    else if (valeurX > 600) positionX += vitesseCmSeconde;

    if (valeurY < 400) positionY -= vitesseCmSeconde;
    else if (valeurY > 600) positionY += vitesseCmSeconde;

    if (positionX < positionMin) positionX = positionMin;
    if (positionX > positionMax) positionX = positionMax;

    if (positionY < positionMin) positionY = positionMin;
    if (positionY > positionMax) positionY = positionMax;
  }
}

// AMELIORATION 2 : même logique sans lcd.clear()
void afficherPagePosition() {

  static unsigned long dernierAffichage = 0;

  if (tempsActuel - dernierAffichage >= 100) {

    dernierAffichage = tempsActuel;

    if (positionX != dernierX) {
      dernierX = positionX;

      lcd.setCursor(0, 0);
      lcd.print("X :      ");   // efface l'ancienne valeur
      lcd.setCursor(4, 0);
      lcd.print(positionX);
    }

    if (positionY != dernierY) {
      dernierY = positionY;

      lcd.setCursor(0, 1);
      lcd.print("Y :      ");
      lcd.setCursor(4, 1);
      lcd.print(positionY);
    }
  }
}

bool boutonAppuye(unsigned long now) {

  static int etatPrecedent = 0;
  static unsigned long dernierTemps = 0;

  const int debounce = 50;

  int etatPresent = !digitalRead(BTN_PIN);

  if (now - dernierTemps < debounce) return false;

  if (etatPresent != etatPrecedent) {

    dernierTemps = now;

    etatPrecedent = etatPresent;

    if (etatPresent == 1) return true;
  }

  return false;
}

void affichageSerie() {

  static unsigned long dernierEnvoi = 0;

  if (tempsActuel - dernierEnvoi >= 100) {

    dernierEnvoi = tempsActuel;

    int valX = analogRead(X_PIN);
    int valY = analogRead(Y_PIN);

    int valSys = climAllumee ? 1 : 0;

    Serial.print("etd:");
    Serial.print(numeroEtudiant);
    Serial.print(",x:");
    Serial.print(valX);
    Serial.print(",y:");
    Serial.print(valY);
    Serial.print(",sys:");
    Serial.println(valSys);
  }
}

void setup() {

  pinMode(led, OUTPUT);
  pinMode(BTN_PIN, INPUT_PULLUP);

  Serial.begin(115200);

  affichageDemarrage();

  // Initialise l'affichage LCD proprement après le démarrage
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Temp:     ");
  lcd.setCursor(0, 1);
  lcd.print("AC : OFF");
}

void loop() {

  tempsActuel = millis();

  static bool pageTemperature = true;

  // AMELIORATION 3 : position toujours mise à jour, peu importe la page active
  mettreAJourPosition();

  if (boutonAppuye(tempsActuel)) {

    pageTemperature = !pageTemperature;

    // Reset des caches lors du changement de page pour forcer un rafraîchissement complet
    lcd.clear();
    derniereTemp = -999;
    dernierClim = !climAllumee;
    dernierX = -9999;
    dernierY = -9999;
  }

  if (pageTemperature) afficherPageTemperature();
  else afficherPagePosition();

  affichageSerie();
}
