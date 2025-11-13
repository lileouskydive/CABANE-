#include <Arduino.h>
#include <DFPlayerMini_Fast.h> 

DFPlayerMini_Fast myMP3; 

// --- Configuration de la Piste ---
#define TARGET_FOLDER     1   // Le dossier à lire (Doit être nommé "02")
#define TARGET_TRACK      1   // Le fichier à lire (Doit être "001.mp3")
#define VOLUME_LEVEL      10

void setup() {
  Serial.begin(115200);
  Serial.println(F("Démarrage de la lecture simple : /02/001.mp3"));

  // Initialisation du lien Hardware Serial (Serial1)
  Serial1.begin(9600);
  
  // Initialisation du module DFPlayer
  if (!myMP3.begin(Serial1, true)) {
    Serial.println(F("ERREUR : DFPlayer non détecté."));
    while(true); 
  }
  
  // Délai de stabilisation
  delay(2500); 
  Serial.println(F("DFPlayer Mini initialisé."));

  // 1. Régler le volume
  myMP3.volume(VOLUME_LEVEL); 
  
  // 2. Jouer la piste spécifiée
  Serial.print(F("Lancement de la piste : /"));
  Serial.print(TARGET_FOLDER);
  Serial.print(F("/"));
  Serial.println(TARGET_TRACK);
  
  myMP3.playFolder(TARGET_FOLDER, TARGET_TRACK); 
  
  Serial.println(F("Commande de lecture envoyée."));
}

void loop() {
  // Le loop() reste vide. Le programme ne fait plus rien.
  // La lecture se poursuit en arrière-plan.
}