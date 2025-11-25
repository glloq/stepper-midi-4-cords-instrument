#ifndef SETTINGS_H
#define SETTINGS_H

#include <AccelStepper.h>
#include <avr/pgmspace.h>

// --- Mode Debug ---
#define DEBUG_ENABLED 1  // Mettre à 0 pour désactiver les messages debug

#if DEBUG_ENABLED
  #define DEBUG_PRINT(x) Serial.print(x)
  #define DEBUG_PRINTLN(x) Serial.println(x)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
#endif

// --- Configuration du microstepping ---
// Utilisation des TMC2209 avec un microstepping de 1/16.
const int MICROSTEPPING = 16;  // 1/16 microstepping

// --- Configuration du PCA9685 ---
const int PCA9685_ADDRESS = 0x40;
const int PCA9685_PWM_FREQ = 50;  // Fréquence pour les servos (Hz)
const int SERVO_PWM_MIN = 150;    // Valeur PWM minimale pour 0°
const int SERVO_PWM_MAX = 600;    // Valeur PWM maximale pour 180°
const int SERVO_ANGLE_STRUM = 20; // Variation d'angle pour le servo de grattage

// --- Paramètres des moteurs pas à pas ---
const int MAX_SPEED = 500;        // Vitesse maximale (en pas/sec)
const int ACCELERATION = 300;     // Accélération (en pas/sec²)
const int STEPS_PER_REV = 200;    // Pas par révolution du moteur (sans microstepping)
const int MM_PER_REV = 8;         // mm par révolution (selon vis sans fin/poulie)
// Calcul: (STEPS_PER_REV * MICROSTEPPING) / MM_PER_REV
const int STEPS_PER_MM = (STEPS_PER_REV * MICROSTEPPING) / MM_PER_REV;  // = 400 pas/mm

// --- Constantes de sécurité ---
const unsigned long HOMING_TIMEOUT_MS = 30000;  // Timeout homing: 30 secondes
const int MAX_DISTANCE = 999999;                // Distance "infinie" pour comparaisons

// --- Délais servo (ms) ---
const unsigned long FINGER_PRESS_DELAY_MS = 50;  // Délai après appui du doigt avant grattage

// --- Nombre de cordes ---
const int NUM_STRINGS = 4;

// --- Nombre de frettes ---
const int NUM_FRETS = 12;

// --- Espacement des frettes en mm (stocké en PROGMEM pour économiser la RAM) ---
const float fretsSpacings[NUM_FRETS] PROGMEM = {20, 38, 55, 92, 97, 104, 117, 130, 142, 155, 163, 175};

// Fonction helper pour lire les fretsSpacings depuis PROGMEM
inline float getFretSpacing(int index) {
  if (index < 0 || index >= NUM_FRETS) return 0;
  float value;
  memcpy_P(&value, &fretsSpacings[index], sizeof(float));
  return value;
}

// --- Configuration de chaque corde ---
struct StringMapping {
  byte firstNote;         // Note MIDI de la corde à vide
  byte fretNbr;           // Nombre de frettes disponibles
  uint8_t pinStep;        // Broche STEP du shield CNC
  uint8_t pinDir;         // Broche DIR du shield CNC
  uint8_t pinEndStop;     // Broche de l'endstop pour le homing
  int homeOffset;         // Décalage (en pas ou mm) entre l'endstop et la position corde à vide
  bool reverseDirection;  // Inverse le sens du moteur (true pour inverser)
  uint8_t servoFingerPin; // Canal PCA9685 pour le servo "doigt"
  uint8_t servoPluckPin;  // Canal PCA9685 pour le servo "grattage"
  int angleServoPluck;       // Angle de base pour le servo de grattage
  int angleServoFingerOpen;  // Angle pour l'état "ouvert" du servo doigt
  int angleServoFingerClose; // Angle pour l'état "fermé" du servo doigt
};

// Exemple de configuration pour 4 cordes
const StringMapping stringMappings[NUM_STRINGS] = {
  {40, 12, 2, 3, 4, 0, false, 0, 1, 90, 90, 70},  // Corde 1 : sens normal
  {45, 12, 5, 6, 7, 0, true,  2, 3, 90, 90, 70},   // Corde 2 : inversion activée
  {50, 12, 8, 9, 10, 0, false, 4, 5, 90, 90, 70},   // Corde 3 : sens normal
  {55, 12, 11, 12, 13, 0, false, 6, 7, 90, 90, 70}   // Corde 4 : sens normal
};

#endif // SETTINGS_H
