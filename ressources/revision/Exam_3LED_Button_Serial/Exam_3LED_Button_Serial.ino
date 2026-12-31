/*
  EXAMEN - 3 LED + 1 bouton + commandes serie

  Objectif:
  - Code compilable sans bibliotheque externe.
  - Utilise millis(), pas delay().
  - Couvre les cas possibles avec 3 LED:
      1. LED fixe
      2. clignotement / blink
      3. fade / variation progressive
      4. sequence automatique
      5. clic simple
      6. double clic
      7. long press
      8. commandes serie simples
      9. commandes serie avec parametres

  Branchement conseille:
  - LED rouge  -> pin 9
  - LED verte  -> pin 10
  - LED jaune  -> pin 11
  - bouton     -> pin 2 et GND

  Important:
  - Les pins 9, 10, 11 permettent analogWrite(), donc le fade marche.
  - Le bouton utilise INPUT_PULLUP:
      relache = HIGH
      appuye  = LOW
*/

const int LED_ROUGE = 9;
const int LED_VERTE = 10;
const int LED_JAUNE = 11;
const int BOUTON = 2;

/*
  =========================================================
  CAS D'EXAMEN POSSIBLES
  =========================================================

  CAS 1 - On demande seulement ROUGE, VERT, JAUNE:
    Utilise les commandes:
      rouge
      vert
      jaune

  CAS 2 - On demande toutes les combinaisons de 3 LED:
    Utilise:
      off
      rouge
      vert
      jaune
      rv
      rj
      vj
      tout

  CAS 3 - On demande blink:
    Utilise:
      blink
      cfg;blink;500

  CAS 4 - On demande fade:
    Utilise:
      fade
      cfg;fade;20

  CAS 5 - On demande une sequence automatique:
    Utilise:
      sequence
      cfg;sequence;1000

  CAS 6 - On demande le bouton:
    Dans ce code:
      clic simple = prochaine combinaison de LED
      double clic = prochain effet
      long press  = tout allumer / tout eteindre

  CAS 7 - On demande des commandes avec parametres:
    Format utilise:
      commande;arg1;arg2

    Exemples:
      set;rouge;blink
      set;jaune;fade
      cfg;blink;250
      cfg;fade;10
      cfg;sequence;500
*/

enum Effet {
  FIXE,
  BLINK,
  FADE,
  SEQUENCE
};

Effet effet = FIXE;

/*
  ledMask represente les LED allumees.

  bit 0 = rouge
  bit 1 = verte
  bit 2 = jaune

  Valeurs possibles:
    0 = aucune
    1 = rouge
    2 = verte
    3 = rouge + verte
    4 = jaune
    5 = rouge + jaune
    6 = verte + jaune
    7 = toutes
*/
byte ledMask = 1;

unsigned long currentTime = 0;

unsigned long blinkInterval = 500;
unsigned long fadeInterval = 20;
unsigned long sequenceInterval = 1000;

unsigned long previousBlinkTime = 0;
unsigned long previousFadeTime = 0;
unsigned long previousSequenceTime = 0;

bool blinkState = false;

int luminosite = 0;
int directionFade = 5;

byte sequenceStep = 0;

// Variables pour gerer le bouton sans bibliotheque.
bool lastRawButton = HIGH;
bool stableButton = HIGH;
bool previousStableButton = HIGH;

unsigned long lastDebounceTime = 0;
unsigned long buttonPressTime = 0;
unsigned long lastReleaseTime = 0;

int clickCount = 0;
bool longPressDone = false;

const unsigned long debounceDelay = 30;
const unsigned long doubleClickDelay = 300;
const unsigned long longPressDelay = 800;

void setup() {
  Serial.begin(115200);

  pinMode(LED_ROUGE, OUTPUT);
  pinMode(LED_VERTE, OUTPUT);
  pinMode(LED_JAUNE, OUTPUT);
  pinMode(BOUTON, INPUT_PULLUP);

  resetEffets();
  afficherAide();
  afficherEtat();
}

void loop() {
  currentTime = millis();

  lireBouton(currentTime);
  lireCommandeSerie();
  appliquerEffet(currentTime);
}

void appliquerEffet(unsigned long ct) {
  switch (effet) {
    case FIXE:
      afficherMask(ledMask, 255);
      break;

    case BLINK:
      effetBlink(ct);
      break;

    case FADE:
      effetFade(ct);
      break;

    case SEQUENCE:
      effetSequence(ct);
      break;
  }
}

void effetBlink(unsigned long ct) {
  if (ct - previousBlinkTime >= blinkInterval) {
    previousBlinkTime = ct;
    blinkState = !blinkState;
  }

  if (blinkState) {
    afficherMask(ledMask, 255);
  } else {
    afficherMask(0, 0);
  }
}

void effetFade(unsigned long ct) {
  if (ct - previousFadeTime >= fadeInterval) {
    previousFadeTime = ct;

    luminosite += directionFade;

    if (luminosite >= 255) {
      luminosite = 255;
      directionFade = -directionFade;
    }

    if (luminosite <= 0) {
      luminosite = 0;
      directionFade = -directionFade;
    }
  }

  afficherMask(ledMask, luminosite);
}

void effetSequence(unsigned long ct) {
  if (ct - previousSequenceTime >= sequenceInterval) {
    previousSequenceTime = ct;
    sequenceStep++;

    if (sequenceStep > 7) {
      sequenceStep = 0;
    }
  }

  afficherMask(sequenceStep, 255);
}

void afficherMask(byte mask, int intensite) {
  analogWrite(LED_ROUGE, (mask & 1) ? intensite : 0);
  analogWrite(LED_VERTE, (mask & 2) ? intensite : 0);
  analogWrite(LED_JAUNE, (mask & 4) ? intensite : 0);
}

void lireBouton(unsigned long ct) {
  bool rawButton = digitalRead(BOUTON);

  if (rawButton != lastRawButton) {
    lastDebounceTime = ct;
  }

  if (ct - lastDebounceTime > debounceDelay) {
    stableButton = rawButton;
  }

  // Debut appui.
  if (previousStableButton == HIGH && stableButton == LOW) {
    buttonPressTime = ct;
    longPressDone = false;
  }

  // Long press.
  if (stableButton == LOW && !longPressDone) {
    if (ct - buttonPressTime >= longPressDelay) {
      longPressDone = true;
      clickCount = 0;
      actionLongPress();
    }
  }

  // Relachement.
  if (previousStableButton == LOW && stableButton == HIGH) {
    if (!longPressDone) {
      clickCount++;
      lastReleaseTime = ct;

      if (clickCount == 2) {
        clickCount = 0;
        actionDoubleClick();
      }
    }
  }

  // Clic simple confirme quand le delai du double clic est passe.
  if (clickCount == 1 && ct - lastReleaseTime > doubleClickDelay) {
    clickCount = 0;
    actionClickSimple();
  }

  previousStableButton = stableButton;
  lastRawButton = rawButton;
}

void actionClickSimple() {
  /*
    SI L'EXAMEN DIT:
      "Un clic simple passe a la LED suivante"
    GARDE CE CODE.

    Il passe dans toutes les combinaisons:
      off -> rouge -> vert -> rouge+vert -> jaune -> ...
  */
  ledMask++;

  if (ledMask > 7) {
    ledMask = 0;
  }

  resetEffets();
  Serial.print("Clic simple: ");
  afficherEtat();
}

void actionDoubleClick() {
  /*
    SI L'EXAMEN DIT:
      "Un double clic change le mode"
    GARDE CE CODE.

    Modes:
      fixe -> blink -> fade -> sequence -> fixe
  */
  if (effet == FIXE) {
    effet = BLINK;
  } else if (effet == BLINK) {
    effet = FADE;
  } else if (effet == FADE) {
    effet = SEQUENCE;
  } else {
    effet = FIXE;
  }

  resetEffets();
  Serial.print("Double clic: ");
  afficherEtat();
}

void actionLongPress() {
  /*
    SI L'EXAMEN DIT:
      "Un appui long allume tout ou eteint tout"
    GARDE CE CODE.

    Variante facile:
      Si le prof dit long press = maintenance,
      remplace le contenu par:
        ledMask = 4;
        effet = BLINK;
  */
  if (ledMask == 7) {
    ledMask = 0;
  } else {
    ledMask = 7;
  }

  effet = FIXE;
  resetEffets();

  Serial.print("Long press: ");
  afficherEtat();
}

void lireCommandeSerie() {
  if (!Serial.available()) return;

  String input = Serial.readStringUntil('\n');
  input.trim();

  String commande = "";
  String arg1 = "";
  String arg2 = "";

  analyserCommande(input, commande, arg1, arg2);

  commande.toLowerCase();
  arg1.toLowerCase();
  arg2.toLowerCase();

  /*
    COMMANDES SIMPLES

    SI L'EXAMEN DIT:
      "Quand je tape rouge, la LED rouge allume"
    C'EST ICI.
  */
  if (commande == "off") {
    ledMask = 0;
    effet = FIXE;
  }
  else if (commande == "rouge" || commande == "r") {
    ledMask = 1;
    effet = FIXE;
  }
  else if (commande == "vert" || commande == "verte" || commande == "v") {
    ledMask = 2;
    effet = FIXE;
  }
  else if (commande == "jaune" || commande == "j") {
    ledMask = 4;
    effet = FIXE;
  }
  else if (commande == "rv") {
    ledMask = 3;
    effet = FIXE;
  }
  else if (commande == "rj") {
    ledMask = 5;
    effet = FIXE;
  }
  else if (commande == "vj" || commande == "jv") {
    ledMask = 6;
    effet = FIXE;
  }
  else if (commande == "tout" || commande == "all") {
    ledMask = 7;
    effet = FIXE;
  }

  /*
    COMMANDES D'EFFETS

    SI L'EXAMEN DIT:
      "on", "off", "blink", "fade"
    C'EST ICI.
  */
  else if (commande == "fixe" || commande == "on") {
    effet = FIXE;
  }
  else if (commande == "blink" || commande == "clignote") {
    effet = BLINK;
  }
  else if (commande == "fade") {
    effet = FADE;
  }
  else if (commande == "sequence" || commande == "auto") {
    effet = SEQUENCE;
  }

  /*
    COMMANDES QUI SIMULENT LE BOUTON
  */
  else if (commande == "next") {
    actionClickSimple();
    return;
  }
  else if (commande == "effet") {
    actionDoubleClick();
    return;
  }
  else if (commande == "long") {
    actionLongPress();
    return;
  }

  /*
    COMMANDES AVEC PARAMETRES

    Exemples:
      cfg;blink;250
      cfg;fade;10
      cfg;sequence;500
      set;rouge;blink
      set;jaune;fade
      set;tout;fixe
  */
  else if (commande == "cfg") {
    configurer(arg1, arg2);
    return;
  }
  else if (commande == "set") {
    executerSet(arg1, arg2);
    return;
  }

  /*
    COMMANDES D'AIDE
  */
  else if (commande == "etat?") {
    afficherEtat();
    return;
  }
  else if (commande == "help" || commande == "aide") {
    afficherAide();
    return;
  }
  else {
    Serial.println("Commande inconnue");
    return;
  }

  resetEffets();
  afficherEtat();
}

void analyserCommande(const String& input, String& commande, String& arg1, String& arg2) {
  /*
    SI L'EXAMEN DONNE DES COMMANDES COMME:
      cfg;blink;500
      couleur;rouge;fade

    Cette fonction coupe le texte en morceaux:
      commande = avant le premier ;
      arg1     = entre les deux ;
      arg2     = apres le deuxieme ;
  */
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

void configurer(String arg1, String arg2) {
  /*
    SI L'EXAMEN DIT:
      "La commande cfg change les delais"

    Exemples:
      cfg;blink;500
      cfg;fade;20
      cfg;sequence;1000
  */
  unsigned long valeur = arg2.toInt();

  if (valeur == 0) {
    Serial.println("Valeur invalide");
    return;
  }

  if (arg1 == "blink") {
    blinkInterval = valeur;
    Serial.print("blinkInterval = ");
    Serial.println(blinkInterval);
  }
  else if (arg1 == "fade") {
    fadeInterval = valeur;
    Serial.print("fadeInterval = ");
    Serial.println(fadeInterval);
  }
  else if (arg1 == "sequence") {
    sequenceInterval = valeur;
    Serial.print("sequenceInterval = ");
    Serial.println(sequenceInterval);
  }
  else {
    Serial.println("Configuration inconnue");
  }
}

void executerSet(String couleur, String mode) {
  /*
    SI L'EXAMEN DONNE UNE COMMANDE DU GENRE:
      set;rouge;blink
      set;vert;fade
      set;tout;fixe

    Cette fonction choisit la LED puis l'effet.
  */
  if (couleur == "off") {
    ledMask = 0;
  }
  else if (couleur == "rouge" || couleur == "r") {
    ledMask = 1;
  }
  else if (couleur == "vert" || couleur == "verte" || couleur == "v") {
    ledMask = 2;
  }
  else if (couleur == "jaune" || couleur == "j") {
    ledMask = 4;
  }
  else if (couleur == "rv") {
    ledMask = 3;
  }
  else if (couleur == "rj") {
    ledMask = 5;
  }
  else if (couleur == "vj" || couleur == "jv") {
    ledMask = 6;
  }
  else if (couleur == "tout" || couleur == "all") {
    ledMask = 7;
  }
  else {
    Serial.println("Couleur inconnue");
    return;
  }

  if (mode == "fixe" || mode == "on") {
    effet = FIXE;
  }
  else if (mode == "blink" || mode == "clignote") {
    effet = BLINK;
  }
  else if (mode == "fade") {
    effet = FADE;
  }
  else if (mode == "sequence" || mode == "auto") {
    effet = SEQUENCE;
  }
  else {
    Serial.println("Mode inconnu");
    return;
  }

  resetEffets();
  afficherEtat();
}

void resetEffets() {
  /*
    On remet les chronometres a zero quand on change d'etat.
    Equivalent de previousTime = currentTime.
  */
  previousBlinkTime = currentTime;
  previousFadeTime = currentTime;
  previousSequenceTime = currentTime;

  blinkState = false;
  luminosite = 0;
  directionFade = 5;
  sequenceStep = 0;
}

void afficherEtat() {
  Serial.print("LED = ");
  afficherNomLed(ledMask);
  Serial.print(" | Effet = ");
  afficherNomEffet(effet);
  Serial.println();
}

void afficherNomLed(byte mask) {
  switch (mask) {
    case 0:
      Serial.print("AUCUNE");
      break;
    case 1:
      Serial.print("ROUGE");
      break;
    case 2:
      Serial.print("VERTE");
      break;
    case 3:
      Serial.print("ROUGE + VERTE");
      break;
    case 4:
      Serial.print("JAUNE");
      break;
    case 5:
      Serial.print("ROUGE + JAUNE");
      break;
    case 6:
      Serial.print("VERTE + JAUNE");
      break;
    case 7:
      Serial.print("TOUTES");
      break;
  }
}

void afficherNomEffet(Effet e) {
  switch (e) {
    case FIXE:
      Serial.print("FIXE");
      break;
    case BLINK:
      Serial.print("BLINK");
      break;
    case FADE:
      Serial.print("FADE");
      break;
    case SEQUENCE:
      Serial.print("SEQUENCE");
      break;
  }
}

void afficherAide() {
  Serial.println("========================================");
  Serial.println("3 LED + bouton + commandes serie");
  Serial.println("========================================");
  Serial.println("Bouton:");
  Serial.println("  clic simple  -> prochaine combinaison");
  Serial.println("  double clic  -> prochain effet");
  Serial.println("  long press   -> toutes / aucune");
  Serial.println();
  Serial.println("Commandes LED:");
  Serial.println("  off");
  Serial.println("  rouge | r");
  Serial.println("  vert  | v");
  Serial.println("  jaune | j");
  Serial.println("  rv");
  Serial.println("  rj");
  Serial.println("  vj");
  Serial.println("  tout");
  Serial.println();
  Serial.println("Commandes effet:");
  Serial.println("  fixe | on");
  Serial.println("  blink");
  Serial.println("  fade");
  Serial.println("  sequence | auto");
  Serial.println();
  Serial.println("Commandes bouton par serie:");
  Serial.println("  next");
  Serial.println("  effet");
  Serial.println("  long");
  Serial.println();
  Serial.println("Commandes avec parametres:");
  Serial.println("  cfg;blink;500");
  Serial.println("  cfg;fade;20");
  Serial.println("  cfg;sequence;1000");
  Serial.println("  set;rouge;blink");
  Serial.println("  set;vert;fade");
  Serial.println("  set;tout;fixe");
  Serial.println();
  Serial.println("Autres:");
  Serial.println("  etat?");
  Serial.println("  help");
  Serial.println("========================================");
}
