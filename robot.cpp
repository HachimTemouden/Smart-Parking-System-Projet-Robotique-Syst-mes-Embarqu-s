#include <LiquidCrystal.h>
#include <Servo.h>

// ===== 1. DÉFINITION DES PINS (D'après le schéma Tinkercad) =====
// LCD 16x2 : RS=12, E=11, D4=5, D5=4, D6=3, D7=2
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);

// Servo Moteur (Barrière)
Servo barriere;
const int pinServo = A5;

// Capteur Ultrasonique HC-SR04
const int pinTrig = 9;
const int pinEcho = 10;

// Capteur Infrarouge (Entrée du garage)
const int pinIR = 6;

// Buzzer (Note: pin 12 est prise par LCD RS, donc utilisez pin 7 ou A2)
const int pinBuzzer = 7;

// LEDs (Vérifiez bien sur votre breadboard si elles sont sur D8, D13, A0, A1)
const int ledRouge   = 8;
const int ledJaune   = 13;
const int ledVerte   = A0;
const int ledBlanche = A1; // Éclairage du plafond

// Angles de la barrière
const int ANGLE_FERME  = 0;
const int ANGLE_OUVERT = 90;

// Variable pour gérer l'état de la barrière
bool barriereOuverte = false;
unsigned long tempsOuverture = 0;

void setup() {
  Serial.begin(9600);

  // Configuration des entrées / sorties
  pinMode(pinTrig, OUTPUT);
  pinMode(pinEcho, INPUT);
  pinMode(pinIR, INPUT);
  pinMode(pinBuzzer, OUTPUT);

  pinMode(ledRouge, OUTPUT);
  pinMode(ledJaune, OUTPUT);
  pinMode(ledVerte, OUTPUT);
  pinMode(ledBlanche, OUTPUT);

  // Initialisation du Servo (barrière fermée)
  barriere.attach(pinServo);
  barriere.write(ANGLE_FERME);

  // Initialisation de l'écran LCD
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("SMART PARKING");
  lcd.setCursor(0, 1);
  lcd.print("Pret - Bienvenue");
  delay(2000);

  // Allumer l'éclairage du garage (mode actif)
  digitalWrite(ledBlanche, HIGH);
}

// ===== FONCTION POUR MESURER LA DISTANCE (HC-SR04) =====
long mesurerDistance() {
  digitalWrite(pinTrig, LOW);
  delayMicroseconds(2);
  digitalWrite(pinTrig, HIGH);
  delayMicroseconds(10);
  digitalWrite(pinTrig, LOW);

  long duree = pulseIn(pinEcho, HIGH, 30000); // Timeout 30ms
  if (duree == 0) return 999; // Aucun obstacle détecté
  long distance = duree * 0.034 / 2;
  return distance;
}

void loop() {
  // 1. GESTION DE LA BARRIÈRE AVEC LE CAPTEUR IR
  // (Généralement un capteur FC-51 retourne LOW quand un objet est détecté)
  int etatIR = digitalRead(pinIR);

  if (etatIR == LOW && !barriereOuverte) {
    barriere.write(ANGLE_OUVERT);
    barriereOuverte = true;
    tempsOuverture = millis();

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Voiture detectee");
    lcd.setCursor(0, 1);
    lcd.print("Barriere ouverte");
    delay(500);
  }

  // Refermer la barrière automatiquement après le passage (3 secondes)
  if (barriereOuverte && etatIR == HIGH && (millis() - tempsOuverture > 3000)) {
    barriere.write(ANGLE_FERME);
    barriereOuverte = false;
  }

  // 2. MESURE DE LA DISTANCE ET GESTION DES ZONES (Surface totale = 60 cm)
  long distance = mesurerDistance();

  // Afficher la distance dans le moniteur série pour les tests
  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  // ZONE VERTE : > 40 cm (les 20 premiers cm de la maquette de 60 cm)
  if (distance > 40 && distance <= 70) {
    digitalWrite(ledVerte, HIGH);
    digitalWrite(ledJaune, LOW);
    digitalWrite(ledRouge, LOW);
    noTone(pinBuzzer); // Buzzer silencieux

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Voiture en");
    lcd.setCursor(0, 1);
    lcd.print("zone vert");
  }
  // ZONE JAUNE : 20 cm à 40 cm
  else if (distance > 20 && distance <= 40) {
    digitalWrite(ledVerte, LOW);
    digitalWrite(ledJaune, HIGH);
    digitalWrite(ledRouge, LOW);
    noTone(pinBuzzer); // Buzzer silencieux

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Voiture en");
    lcd.setCursor(0, 1);
    lcd.print("zone jaune");
  }
  // ZONE ROUGE 1 (Hachurée) : 10 cm à 20 cm
  else if (distance > 10 && distance <= 20) {
    digitalWrite(ledVerte, LOW);
    digitalWrite(ledJaune, LOW);
    digitalWrite(ledRouge, HIGH);
    tone(pinBuzzer, 500); // Fréquence basse

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Voiture en");
    lcd.setCursor(0, 1);
    lcd.print("zone rouge 1");
  }
  // ZONE ROUGE 2 (Danger / Fond du garage) : <= 10 cm
  else if (distance > 0 && distance <= 10) {
    digitalWrite(ledVerte, LOW);
    digitalWrite(ledJaune, LOW);
    digitalWrite(ledRouge, HIGH);
    tone(pinBuzzer, 2000); // Fréquence haute et forte

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Voiture en");
    lcd.setCursor(0, 1);
    lcd.print("zone rouge 2");
  }
  // Aucune voiture détectée dans le garage
  else {
    digitalWrite(ledVerte, LOW);
    digitalWrite(ledJaune, LOW);
    digitalWrite(ledRouge, LOW);
    noTone(pinBuzzer);
  }

  delay(250);
}