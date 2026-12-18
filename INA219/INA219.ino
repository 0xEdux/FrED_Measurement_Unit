#include <Wire.h>
#include <Adafruit_INA219.h>

// Definición de las 4 direcciones I2C distintas
// (Asegúrate de configurar los puentes A0/A1 en las placas)
#define NUM_SENSORES 5
// const uint8_t direccionesINA[NUM_SENSORES] = {0x40, 0x41, 0x43, 0x44, 0x45};
const uint8_t direccionesINA[NUM_SENSORES] = {0x40, 0x41, 0x42, 0x43, 0x44};

// Arreglo de objetos Adafruit_INA219
Adafruit_INA219 ina219[NUM_SENSORES] = {
  Adafruit_INA219(direccionesINA[0]),
  Adafruit_INA219(direccionesINA[1]),
  //Adafruit_INA219(direccionesINA[2]),
  //Adafruit_INA219(direccionesINA[3]),
  //Adafruit_INA219(direccionesINA[4]),
};

void setup() {
  Serial.begin(115200);
  while (!Serial) { delay(10); } // Esperar conexión Serial si es necesario

  Serial.println("Inicializando mediciones con sensores INA219...");

  // Inicializar cada sensor mediante un ciclo
  for (int i = 0; i < NUM_SENSORES; i++) {
    if (!ina219[i].begin()) {
      Serial.print("Error: No se encontro el sensor INA219 #");
      Serial.print(i + 1);
      Serial.print(" en la direccion 0x");
      Serial.println(direccionesINA[i], HEX);
      while (1) { delay(10); } // Detener ejecución si falla algún sensor
    }
    
    // Opcional: Calibración individual para mayor precisión
    // ina219[i].setCalibration_16V_400mA();
  }

  Serial.println("Todos los sensores INA219 detectados correctamente.");
}

void loop() {
  // Recorrer los sensores y desplegar sus mediciones
  for (int i = 0; i < NUM_SENSORES; i++) {
    float shuntvoltage = ina219[i].getShuntVoltage_mV();
    float busvoltage = ina219[i].getBusVoltage_V();
    float current_mA = ina219[i].getCurrent_mA();
    float power_mW = ina219[i].getPower_mW();
    float loadvoltage = busvoltage + (shuntvoltage / 1000.0);

    Serial.print("--- SENSOR ");
    Serial.print(i + 1);
    Serial.print(" (0x");
    Serial.print(direccionesINA[i], HEX);
    Serial.println(") ---");

    Serial.print("Voltaje de la fuente: "); Serial.print(busvoltage); Serial.println(" V");
    Serial.print("Voltaje Shunt:        "); Serial.print(shuntvoltage); Serial.println(" mV");
    Serial.print("Voltaje en la carga:  "); Serial.print(loadvoltage); Serial.println(" V");
    Serial.print("Corriente:            "); Serial.print(current_mA); Serial.println(" mA");
    Serial.print("Potencia:             "); Serial.print(power_mW); Serial.println(" mW");
    Serial.println();
  }

  Serial.println("========================================\n");
  delay(1000);
}