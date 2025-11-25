#ifndef INSTRUMENT_H
#define INSTRUMENT_H

#include <Adafruit_PWMServoDriver.h>
#include "settings.h"
#include "stringController.h"

class Instrument {
public:
  Adafruit_PWMServoDriver pca;

  // Allocation statique des StringControllers (évite la fragmentation mémoire)
  // Note: On utilise un tableau de pointeurs car StringController n'a pas de constructeur par défaut
  StringController* strings[NUM_STRINGS];

  // Buffers statiques pour éviter l'allocation dynamique
  // Stockage mémoire pour les StringControllers
  byte stringStorage[NUM_STRINGS][sizeof(StringController)];

  Instrument() : pca(PCA9685_ADDRESS) {
    for (int i = 0; i < NUM_STRINGS; i++) {
      strings[i] = nullptr;
    }
  }

  // Initialisation du PCA9685, création des StringControllers et homing des moteurs.
  // Retourne le nombre de cordes initialisées avec succès
  int initialize() {
    DEBUG_PRINTLN("=== Initialisation de l'instrument ===");

    pca.begin();
    pca.setPWMFreq(PCA9685_PWM_FREQ);

    int successCount = 0;

    for (int i = 0; i < NUM_STRINGS; i++) {
      DEBUG_PRINT("Initialisation corde ");
      DEBUG_PRINTLN(i);

      // Placement new : crée l'objet dans le buffer pré-alloué (pas d'allocation dynamique)
      strings[i] = new (stringStorage[i]) StringController(i, &stringMappings[i], &pca);

      if (strings[i]->initialize()) {
        successCount++;
      } else {
        DEBUG_PRINT("ATTENTION: Corde ");
        DEBUG_PRINT(i);
        DEBUG_PRINTLN(" - homing échoué!");
      }
    }

    DEBUG_PRINT("=== Initialisation terminée: ");
    DEBUG_PRINT(successCount);
    DEBUG_PRINT("/");
    DEBUG_PRINT(NUM_STRINGS);
    DEBUG_PRINTLN(" cordes OK ===");

    return successCount;
  }

  // Joue la note sur la corde disponible qui requiert le moins de déplacement.
  // velocity: intensité de la note (0-127)
  // Si toutes les cordes sont occupées, la note est ignorée.
  void play(byte note, byte velocity = 127) {
    int bestIndex = -1;
    long minDistance = MAX_DISTANCE;

    for (int i = 0; i < NUM_STRINGS; i++) {
      if (strings[i] != nullptr &&
          strings[i]->canPlay(note) &&
          strings[i]->currentNote == -1) {
        long dist = strings[i]->distanceToFret(note);
        if (dist < minDistance) {
          minDistance = dist;
          bestIndex = i;
        }
      }
    }

    if (bestIndex != -1) {
      strings[bestIndex]->play(note, velocity);
      DEBUG_PRINT("Note ");
      DEBUG_PRINT(note);
      DEBUG_PRINT(" assignée à corde ");
      DEBUG_PRINTLN(bestIndex);
    } else {
      DEBUG_PRINT("Note ");
      DEBUG_PRINT(note);
      DEBUG_PRINTLN(" ignorée (pas de corde disponible)");
    }
  }

  // Arrête la note jouée sur la corde correspondante.
  void stop(byte note) {
    for (int i = 0; i < NUM_STRINGS; i++) {
      if (strings[i] != nullptr && strings[i]->isPlaying(note)) {
        strings[i]->stop();
        DEBUG_PRINT("Note ");
        DEBUG_PRINT(note);
        DEBUG_PRINT(" arrêtée sur corde ");
        DEBUG_PRINTLN(i);
        break;
      }
    }
  }

  // Met à jour l'état de toutes les cordes (déplacement des moteurs, action des servos).
  void update() {
    for (int i = 0; i < NUM_STRINGS; i++) {
      if (strings[i] != nullptr) {
        strings[i]->update();
      }
    }
  }

  // Retourne le nombre de cordes actuellement en train de jouer
  int getPlayingCount() {
    int count = 0;
    for (int i = 0; i < NUM_STRINGS; i++) {
      if (strings[i] != nullptr && strings[i]->currentNote != -1) {
        count++;
      }
    }
    return count;
  }

  // Arrête toutes les notes en cours
  void stopAll() {
    DEBUG_PRINTLN("Arrêt de toutes les notes");
    for (int i = 0; i < NUM_STRINGS; i++) {
      if (strings[i] != nullptr && strings[i]->currentNote != -1) {
        strings[i]->stop();
      }
    }
  }
};

#endif // INSTRUMENT_H
