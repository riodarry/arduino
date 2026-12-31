# Arduino

Mes projets et laboratoires Arduino, faits au Cégep de Shawinigan (hiver 2025 et hiver 2026).

## Où trouver quoi

| Dossier | Contenu |
| --- | --- |
| [`projets/`](projets) | Projets complets : serre connectée et maison intelligente |
| [`laboratoires/`](laboratoires) | Laboratoires du cours, classés par session (H25, H26) |
| [`experimentation/`](experimentation) | Essais, prototypes et autres versions des laboratoires |
| [`ressources/`](ressources) | Exercices de révision |

## Projets

| Projet | Description |
| --- | --- |
| [`serre_final`](projets/serre_final) | Serre connectée : irrigation, convoyeur, capteurs, écran LCD et envoi de données par Wi-Fi et MQTT |
| [`maison_intelligente`](projets/maison_intelligente) | Maison intelligente : alarme et porte automatique commandées par un capteur de distance |
| [`maison_IntelligenteMQTT`](projets/maison_IntelligenteMQTT) | Version de la maison intelligente avec Wi-Fi et MQTT |

## Chercher par fonction

| Fonction | Exemples |
| --- | --- |
| Mesurer une distance (HC-SR04) | [`labo_04` H25](laboratoires/H25/labo_04), [`labo_04` H26](laboratoires/H26/labo_04) |
| Lire la température (thermistance) | [`labo_03` H25](laboratoires/H25/labo_03), [`labo_03` H26](laboratoires/H26/labo_03) |
| Lire un capteur DHT | [`labo_04` H26](laboratoires/H26/labo_04), [`labo_05` H26](laboratoires/H26/labo_05) |
| Utiliser un joystick | [`labo_03` H26](laboratoires/H26/labo_03), [`convoyeur`](experimentation/convoyeur) |
| Commander un moteur pas-à-pas | [`labo_05` H25](laboratoires/H25/labo_05), [`labo_05` H26](laboratoires/H26/labo_05) |
| Afficher sur un écran LCD | [`labo_03` H25](laboratoires/H25/labo_03), [`labo_04` H26](laboratoires/H26/labo_04) |
| Commander une DEL par le port série | [`rxtx_and_the_led`](experimentation/rxtx_and_the_led) |
| Se connecter en Wi-Fi | [`wifi_test`](experimentation/wifi_test) |
| Échanger des données en MQTT | [`labo_06` H26](laboratoires/H26/labo_06), [`serre_final`](projets/serre_final) |

## Mots de passe

Les mots de passe Wi-Fi et MQTT ne sont pas dans ce dépôt : le code contient des valeurs d'exemple.
Pour tester sur une carte, mettre les vraies valeurs dans un fichier local `arduino_secrets.h`, qui est ignoré par Git.
