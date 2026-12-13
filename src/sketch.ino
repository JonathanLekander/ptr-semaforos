#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include "goertzel.h"
#include "ciclo.h"

LiquidCrystal_I2C lcd(0x27, 16, 2);

// Semáforo 1 (Carril A)
const int LED_ROJO_1 = 8;
const int LED_AMARILLO_1 = 9;
const int LED_VERDE_1 = 10;

// Semáforo 2 (Carril B )
const int LED_ROJO_2 = 5;
const int LED_AMARILLO_2 = 6;
const int LED_VERDE_2 = 7;

const int PIN_MIC_A = A0;  
const int PIN_MIC_B = A1; 
const int MISS_PARA_SALIR = 25;

const int AMPLITUD_PISO = 4;


const bool USAR_LCD = true;


struct Canal {
  int pinMic;
  SirenEar oido;
  unsigned long tSenalInicio;
  int missesSirena;
};

Canal canalA = { PIN_MIC_A, { 0, 0 }, 0, 0 };
Canal canalB = { PIN_MIC_B, { 0, 0 }, 0, 0 };

Ciclo ciclo;
unsigned long tRespuestaMs = 0;
unsigned long tUltimoMs = 0;

void reiniciarEscucha() {
  canalA.oido.reset();
  canalA.tSenalInicio = 0;
  canalA.missesSirena = 0;
  canalB.oido.reset();
  canalB.tSenalInicio = 0;
  canalB.missesSirena = 0;
  tRespuestaMs = 0;
}

void apagarSemaforos() {
  digitalWrite(LED_ROJO_1, LOW);
  digitalWrite(LED_AMARILLO_1, LOW);
  digitalWrite(LED_VERDE_1, LOW);
  digitalWrite(LED_ROJO_2, LOW);
  digitalWrite(LED_AMARILLO_2, LOW);
  digitalWrite(LED_VERDE_2, LOW);
}

void encenderTodos() {
  digitalWrite(LED_ROJO_1, HIGH);
  digitalWrite(LED_AMARILLO_1, HIGH);
  digitalWrite(LED_VERDE_1, HIGH);
  digitalWrite(LED_ROJO_2, HIGH);
  digitalWrite(LED_AMARILLO_2, HIGH);
  digitalWrite(LED_VERDE_2, HIGH);
}

void lcdTexto(int col, int fil, const char* texto) {
  if (!USAR_LCD) return;
  lcd.setCursor(col, fil);
  lcd.print(texto);
}

void mostrarNormal() {
  lcdTexto(0, 0, "FUNCIONAMIENTO  ");
  lcdTexto(0, 1, "NORMAL          ");
}

void mostrarAmbulancia(unsigned long respuestaMs, CicloCarril carril) {

  lcdTexto(0, 0, carril == CARRIL_A ? "AMBULANCIA - A  " : "AMBULANCIA - B  ");
  char linea[17];
  if (respuestaMs > 9999UL) {
    unsigned long ms = respuestaMs > 99999UL ? 99999UL : respuestaMs;
    snprintf(linea, sizeof(linea), "RESPUESTA%5lums", ms);
  } else {
    snprintf(linea, sizeof(linea), "RESPUESTA %4lums", respuestaMs);
  }
  lcdTexto(0, 1, linea);
}

void aplicarLuz(CicloLuz luz, int pinRojo, int pinAmarillo, int pinVerde) {
  digitalWrite(pinRojo, luz == CICLO_ROJO ? HIGH : LOW);
  digitalWrite(pinAmarillo, luz == CICLO_AMARILLO ? HIGH : LOW);
  digitalWrite(pinVerde, luz == CICLO_VERDE ? HIGH : LOW);
}

void aplicarSemaforos() {
  aplicarLuz(ciclo_luz_a(&ciclo), LED_ROJO_1, LED_AMARILLO_1, LED_VERDE_1);
  aplicarLuz(ciclo_luz_b(&ciclo), LED_ROJO_2, LED_AMARILLO_2, LED_VERDE_2);
}

bool faseEscuchaSirena(CicloFase fase) {
  return fase == CICLO_AMBULANCIA || fase == CICLO_DESPEJE_ENTRADA;
}

bool fasePrioridad(CicloFase fase) {
  return fase == CICLO_AMBULANCIA
      || fase == CICLO_DESPEJE_ENTRADA
      || fase == CICLO_DESPEJE_SALIDA;
}

void setup() {
  pinMode(LED_ROJO_1, OUTPUT);
  pinMode(LED_AMARILLO_1, OUTPUT);
  pinMode(LED_VERDE_1, OUTPUT);

  pinMode(LED_ROJO_2, OUTPUT);
  pinMode(LED_AMARILLO_2, OUTPUT);
  pinMode(LED_VERDE_2, OUTPUT);

  // Prueba: si esto no parpadea, el MCU no corre o los LEDs están mal.
  for (int i = 0; i < 3; i++) {
    encenderTodos();
    delay(300);
    apagarSemaforos();
    delay(300);
  }

  reiniciarEscucha();
  ciclo_init(&ciclo);
  tUltimoMs = millis();

  if (USAR_LCD) {
    lcd.init();
    lcd.backlight();
    lcd.clear();
    mostrarNormal();
  }

  aplicarSemaforos();
}

//  recibe el canal (carril) que tiene que escuchar.
SirenTone leerTono(Canal& canal) {
  int16_t samples[GOERTZEL_N];
  unsigned long t0 = micros();
  long suma = 0;
  for (int i = 0; i < GOERTZEL_N; i++) {
    samples[i] = (int16_t)analogRead(canal.pinMic);
    suma += samples[i];
  }
  unsigned long elapsed = micros() - t0;
  int16_t media = (int16_t)(suma / GOERTZEL_N);
  long energia = 0;
  for (int i = 0; i < GOERTZEL_N; i++) {
    samples[i] = (int16_t)(samples[i] - media);
    energia += abs(samples[i]);
  }

  const int amplitud = (int)(energia / GOERTZEL_N);
  if (amplitud >= AMPLITUD_PISO) {
    if (canal.tSenalInicio == 0) {
      canal.tSenalInicio = millis();
    }
  } else {
    canal.tSenalInicio = 0;
    canal.oido.reset();
  }

  float fs = (elapsed > 0)
      ? (1000000.0f * (float)(GOERTZEL_N - 1) / (float)elapsed)
      : GOERTZEL_FS;
  return siren_tone(samples, GOERTZEL_N, fs);
}

void loop() {
  unsigned long ahora = millis();
  uint32_t dt = (uint32_t)(ahora - tUltimoMs);
  tUltimoMs = ahora;

  const CicloFase faseAntes = ciclo.fase;
  const bool prioridadAntes = fasePrioridad(faseAntes) || ciclo.ambulancia_pendiente;

  const bool escuchaA = !prioridadAntes || ciclo.carril == CARRIL_A;
  const bool escuchaB = !prioridadAntes || ciclo.carril == CARRIL_B;

  SirenTone tonoA = { false, 0.0f };
  SirenTone tonoB = { false, 0.0f };
  bool patronA = false;
  bool patronB = false;
  if (escuchaA) {
    tonoA = leerTono(canalA);
    patronA = canalA.oido.feed(tonoA, ahora);
  }
  if (escuchaB) {
    tonoB = leerTono(canalB);
    patronB = canalB.oido.feed(tonoB, ahora);
  }

  const CicloCarril carril = prioridadAntes
      ? ciclo.carril
      : ((patronB && !patronA) ? CARRIL_B : CARRIL_A);
  Canal& canal = (carril == CARRIL_A) ? canalA : canalB;
  const SirenTone tono = (carril == CARRIL_A) ? tonoA : tonoB;
  const bool patron = (carril == CARRIL_A) ? patronA : patronB;

  if (patron) {
    canal.missesSirena = 0;
  
    if (!ciclo_muestra_ambulancia(&ciclo)) {
      tRespuestaMs = (canal.tSenalInicio != 0) ? (ahora - canal.tSenalInicio) : 0;
    }
  }

  bool sirenaActiva = false;
  if (faseEscuchaSirena(ciclo.fase)) {
    if (!patron) {
      if (tono.present) {
        canal.missesSirena = 0;
      } else {
        canal.missesSirena++;
      }
    }
    sirenaActiva = canal.missesSirena < MISS_PARA_SALIR;
  }

  ciclo_avanzar(&ciclo, dt, patronA, patronB, sirenaActiva);

  if (faseAntes == CICLO_AMBULANCIA && ciclo.fase != CICLO_AMBULANCIA) {
    reiniciarEscucha();
  } else if (prioridadAntes && !fasePrioridad(ciclo.fase) && !ciclo.ambulancia_pendiente) {
    reiniciarEscucha();
  }

  aplicarSemaforos();

  if (ciclo_muestra_ambulancia(&ciclo)) {
    mostrarAmbulancia(tRespuestaMs, ciclo.carril);
  } else {
    mostrarNormal();
  }
}
