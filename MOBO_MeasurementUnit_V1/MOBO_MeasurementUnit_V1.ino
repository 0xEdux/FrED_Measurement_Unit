
#include <Wire.h>
#include <Adafruit_INA219.h>
#include <math.h>

// --------------------------------------------------
// Configuración
// --------------------------------------------------

#define NUM_SENSORES 6
#define NUM_CANALES 3

const uint8_t direccionesINA[NUM_SENSORES] = {
  0x40, 0x41, 0x42, 0x43, 0x44, 0x45
};

// Los tres primeros sensores se asignan a:
const uint8_t sensorCanal[NUM_CANALES] = {0, 1, 2};

// Orden: Heater, Spooler, Extruder
Adafruit_INA219 ina219[NUM_SENSORES] = {
  Adafruit_INA219(0x40),
  Adafruit_INA219(0x41),
  Adafruit_INA219(0x42),
  Adafruit_INA219(0x43),
  Adafruit_INA219(0x44),
  Adafruit_INA219(0x45)
};

bool sensorOK[NUM_SENSORES] = {false};

const unsigned long INTERVALO_MS = 100;

// Acumuladores por canal
double sumaVoltaje[NUM_CANALES] = {0};
double sumaCorriente[NUM_CANALES] = {0};
unsigned long muestras[NUM_CANALES] = {0};

unsigned long inicioLogger;
unsigned long inicioIntervalo;

bool runActiva = false;
String eventoPendiente = "";

// --------------------------------------------------
// Imprimir decimal con coma y sin unidades
// --------------------------------------------------

void imprimirDecimal(double valor, int decimales = 3) {
  char buffer[24];
  dtostrf(valor, 1, decimales, buffer);

  for (int i = 0; buffer[i] != '\0'; i++) {
    if (buffer[i] == '.') {
      buffer[i] = ',';
    }
  }

  Serial.print(buffer);
}

// --------------------------------------------------
// Limpiar acumuladores del intervalo
// --------------------------------------------------

void limpiarAcumuladores() {
  for (int i = 0; i < NUM_CANALES; i++) {
    sumaVoltaje[i] = 0;
    sumaCorriente[i] = 0;
    muestras[i] = 0;
  }
}

// --------------------------------------------------
// Leer comandos enviados desde Python
// Enviar M para alternar RUN_START / RUN_STOP
// --------------------------------------------------

void procesarSerial() {
  while (Serial.available() > 0) {
    char comando = Serial.read();

    if (comando == 'M' || comando == 'm') {
      if (!runActiva) {
        eventoPendiente = "RUN_START";
        runActiva = true;
      } else {
        eventoPendiente = "RUN_STOP";
        runActiva = false;
      }
    }
  }
}

// --------------------------------------------------
// Inicialización
// --------------------------------------------------

void setup() {
  Serial.begin(115200);
  Wire.begin();

  // Detectar los seis sensores sin bloquear el logger
  for (int i = 0; i < NUM_SENSORES; i++) {
    sensorOK[i] = ina219[i].begin();
  }

  inicioLogger = millis();
  inicioIntervalo = inicioLogger;

  // No enviar mensajes de diagnóstico por Serial:
  // contaminarían el flujo CSV.
  Serial.println(
    "Time (s);Heater voltage (V);Heater current (A);"
    "Spooler voltage (V);Spooler current (A);"
    "Extruder voltage (V);Extruder current (A);Event"
  );
}

// --------------------------------------------------
// Adquisición y transmisión
// --------------------------------------------------

void loop() {
  procesarSerial();

  // Adquirir lecturas continuamente.
  // Se acumulan para calcular la media de cada intervalo.
  for (int canal = 0; canal < NUM_CANALES; canal++) {
    int s = sensorCanal[canal];

    if (!sensorOK[s]) {
      continue;
    }

    float busV = ina219[s].getBusVoltage_V();
    float shuntmV = ina219[s].getShuntVoltage_mV();
    float corrienteA = ina219[s].getCurrent_mA() / 1000.0f;

    // Voltaje en la carga
    float cargaV = busV + shuntmV / 1000.0f;

    if (isfinite(cargaV) && isfinite(corrienteA)) {
      sumaVoltaje[canal] += cargaV;
      sumaCorriente[canal] += corrienteA;
      muestras[canal]++;
    }
  }

  unsigned long ahora = millis();

  if (ahora - inicioIntervalo >= INTERVALO_MS) {
    // Tiempo desde que inició el logger
    imprimirDecimal((ahora - inicioLogger) / 1000.0, 3);

    // Heater, Spooler y Extruder
    for (int canal = 0; canal < NUM_CANALES; canal++) {
      Serial.print(';');

      if (muestras[canal] > 0) {
        imprimirDecimal(
          sumaVoltaje[canal] / muestras[canal], 3
        );

        Serial.print(';');

        imprimirDecimal(
          sumaCorriente[canal] / muestras[canal], 3
        );
      } else {
        // Dos campos vacíos si no hay lecturas válidas
        Serial.print(';');
      }
    }

    // Columna Event
    Serial.print(';');
    Serial.println(eventoPendiente);

    eventoPendiente = "";

    limpiarAcumuladores();

    // Evitar acumular el retraso de impresión
    inicioIntervalo = ahora;
  }
}