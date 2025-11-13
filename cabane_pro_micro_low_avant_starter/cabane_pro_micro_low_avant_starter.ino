#include <DFPlayerMini_Fast.h>
#include <avr/power.h>
#include <avr/sleep.h>
#include <avr/interrupt.h>
#include <avr/wdt.h>

#define BUSY_PIN 2
#define PIR_PIN 3
#define VOLUME_LEVEL 30
#define Track_starter 1
#define TRACK_NUMBER 2
#define MOTION_COOLDOWN 3000
#define DEBUG_MODE false

DFPlayerMini_Fast myMP3;

volatile bool motionDetected = false;
volatile bool isPlaying = false;
unsigned long lastMotionTime = 0;

void setup() {
  if (DEBUG_MODE) {
    Serial.begin(115200);
    while (!Serial);
    Serial.println(F("Étape 1 : Initialisation du programme"));
  }

  power_spi_disable();
  power_twi_disable();
  power_timer1_disable();
  power_timer3_disable();
  if (DEBUG_MODE) Serial.println(F("Étape 2 : Périphériques inutiles désactivés"));

  pinMode(BUSY_PIN, INPUT);
  pinMode(PIR_PIN, INPUT_PULLUP);
  pinMode(LED_BUILTIN, OUTPUT);

  Serial1.begin(9600);
  initDFPlayer();

  myMP3.sleep();

  attachInterrupt(digitalPinToInterrupt(PIR_PIN), motionISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(BUSY_PIN), busyISR, CHANGE);

  wdt_enable(WDTO_8S);

  if (DEBUG_MODE) Serial.println(F("Étape 3 : Passage en veille initial"));
  enterSleepMode();
}

void initDFPlayer() {
  int retries = 3;
  while (retries > 0) {
    if (myMP3.begin(Serial1, true)) {
      delay(100); // Attente de la stabilisation
      myMP3.volume(VOLUME_LEVEL);
      if (DEBUG_MODE) Serial.println(F("Étape 4 : DFPlayer initialisé"));
      if (DEBUG_MODE) Serial.println(F("Volume :"));
      if (DEBUG_MODE) Serial.println(VOLUME_LEVEL);
      return;
    }
    retries--;
    delay(1000);
    if (DEBUG_MODE) {
      Serial.print(F("Tentative d'initialisation DFPlayer échouée, tentative restante : "));
      Serial.println(retries);
    }
  }
  if (DEBUG_MODE) Serial.println(F("Erreur : Impossible d'initialiser le DFPlayer"));
  indicateError();
}

void motionISR() {
  unsigned long currentTime = millis();
  if (currentTime - lastMotionTime > MOTION_COOLDOWN) {
    motionDetected = true;
    lastMotionTime = currentTime;
    if (DEBUG_MODE) {
      Serial.print(F("["));
      Serial.print(millis());
      Serial.println(F(" ms] Étape 5 : Mouvement détecté !"));
    }
  }
}

void busyISR() {
  isPlaying = (digitalRead(BUSY_PIN) == LOW);
  if (DEBUG_MODE) {
    if (isPlaying) {
      Serial.print(F("["));
      Serial.print(millis());
      Serial.println(F(" ms] Étape 6 : Lecture audio en cours..."));
    } else {
      Serial.print(F("["));
      Serial.print(millis());
      Serial.println(F(" ms] Étape 7 : Lecture terminée"));
    }
  }
  if (!isPlaying) {
    myMP3.sleep();
    enterSleepMode();
  }
}

void loop() {
  wdt_reset();

  if (motionDetected && !isPlaying) {
    handleMotion();
  }
}

void handleMotion() {
  noInterrupts();
  motionDetected = false;
  interrupts();
  myMP3.wakeUp();
  delay(50);
  
  if (DEBUG_MODE) {
    float solarVoltage = readSolarVoltage();
    Serial.print(F("["));
    Serial.print(millis());
    Serial.print(F(" ms] Étape 8 : Tension panneau solaire : "));
    Serial.println(solarVoltage);
  }

  myMP3.play(TRACK_NUMBER);
  if (DEBUG_MODE) {
    Serial.print(F("["));
    Serial.print(millis());
    Serial.println(F(" ms] Étape 9 : Lecture audio démarrée"));
  }
}

float readSolarVoltage() {
  power_adc_enable();
  delay(10);

  int analogValue = analogRead(A0);
  float voltage = analogValue * (5.0 / 1023.0);

  power_adc_disable();
  return voltage;
}

void enterSleepMode() {
  if (DEBUG_MODE) {
    Serial.print(F("["));
    Serial.print(millis());
    Serial.println(F(" ms] Entrée en mode veille légère"));
  }
  
  set_sleep_mode(SLEEP_MODE_IDLE);
  sleep_enable();
  interrupts();

  sleep_mode();

  sleep_disable();
  
  // Vérifier la raison du réveil et agir en conséquence
  if (motionDetected) {
    if (DEBUG_MODE) {
      Serial.print(F("["));
      Serial.print(millis());
      Serial.println(F(" ms] Sortie de veille - Mouvement détecté"));
    }
    handleMotion();
  } else if (digitalRead(BUSY_PIN) == HIGH && !motionDetected) {
    // Ajout d'un petit délai pour stabiliser la lecture du BUSY_PIN
    delay(50);
    if (digitalRead(BUSY_PIN) == HIGH) {
      if (DEBUG_MODE) {
        Serial.print(F("["));
        Serial.print(millis());
        Serial.println(F(" ms] Sortie de veille - Lecture audio terminée"));
      }
    }
  }
}


void indicateError() {
  while (true) {
    digitalWrite(LED_BUILTIN, HIGH);
    delay(100);
    digitalWrite(LED_BUILTIN, LOW);
    delay(100);
    wdt_reset();
  }
}
