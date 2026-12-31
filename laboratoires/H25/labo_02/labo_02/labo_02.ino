unsigned long currentTime = 0;
int pinBouton = 2;
int pinLeds[] = {8, 9, 10, 11};
int pinPotentiometre = A1;
int nbreLeds = 4;
int mapmin = 0;
int mapmax = 1023;
int map2 = 20;

void setup() {
  Serial.begin(9600);
  pinMode(pinBouton, INPUT_PULLUP);
  for (int i = 0; i < nbreLeds; i++) {
    pinMode(pinLeds[i], OUTPUT);
  }
}

void loop() {
  currentTime = millis();
  int valeur = lirevalpotentiometre();
  allumerleds(valeur);
  clic();
}

int lirevalpotentiometre() {
  int valeurPotentiometre = analogRead(pinPotentiometre);
  return map(valeurPotentiometre, mapmin, mapmax, mapmin, map2);
}

void allumerleds(int valeur) {
  for (int i = 0; i < nbreLeds; i++) {
    if ((i * 5) < valeur) {
      digitalWrite(pinLeds[i], HIGH);
    } else {
      digitalWrite(pinLeds[i], LOW);
    }
  }
}

void clic() {  
  static int etatPrecedent = HIGH;
  static unsigned long dernierChangement = 0;
  const int delai = 50;

  int etatBouton = digitalRead(pinBouton);

  if (etatBouton != etatPrecedent) { 
    dernierChangement = millis();
  }

  if ((millis() - dernierChangement) > delai && etatBouton == LOW) {
    etatPrecedent = etatBouton;
    int valeur = analogRead(pinPotentiometre);
    afficherProgression(valeur);
  }

  etatPrecedent = etatBouton;
}

void afficherProgression(int valeurPotentiometre) {
  int pourcentage = map(valeurPotentiometre, mapmin, mapmax, 0, 100);
  Serial.print("[");

  for (int i = 0; i <= 20; i++) {
    if (i < pourcentage / 5) {  
      Serial.print("#");
    } else {
      Serial.print(".");
  
  }

  Serial.print("] ");
  Serial.print(pourcentage);
  Serial.println("%");
}
