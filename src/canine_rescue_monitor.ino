
#include "thingProperties.h"
#include <Wire.h>
#include "MAX30105.h"
#include <Adafruit_MLX90614.h>

// Definición de pines
#define SDA_PIN_MAX30105 D2
#define SCL_PIN_MAX30105 D1
#define SDA_PIN_MLX D6
#define SCL_PIN_MLX D7
#define BUZZER_PIN D8

// Variables para el zumbador
unsigned long lastBuzzerTime = 0;
const unsigned long BUZZER_INTERVAL = 5000;
const int BEEP_FREQUENCY = 3500;
const int BEEP_DURATION = 200;
const int BEEP_PAUSE = 200;
const int NUM_BEEPS = 3;

// Variables para mantener la conexión
unsigned long previousMillis = 0;
const long interval = 1000;

// Instancias de los sensores
MAX30105 particleSensor;
Adafruit_MLX90614 mlx;

// Variables mejoradas para el sensor de ritmo cardíaco
const int RATE_SIZE = 10;
byte rates[RATE_SIZE];
byte rateSpot = 0;
long lastBeat = 0;
float beatsPerMinute;
int beatAvg;
const int MIN_VALID_BPM = 40;
const int MAX_VALID_BPM = 220;
const int FINGER_THRESHOLD = 3000;

// Variables para filtrado de señal
const int FILTER_SAMPLES = 5;
long irValueHistory[FILTER_SAMPLES];
int filterIndex = 0;

// Variables para el control de temperatura
const float MIN_VALID_TEMP = 10.0;
const float MAX_VALID_TEMP = 40.0;
const float TEMP_THRESHOLD = 2.0;
float lastValidAmbientTemp = 25.0;

void initializeMAX30105() {
  Wire.begin(SDA_PIN_MAX30105, SCL_PIN_MAX30105);
  if (!particleSensor.begin()) {
    Serial.println("MAX30102 no encontrado. Revisa conexiones.");
    return;
  }
  
  particleSensor.setup(55, 4, 2, 200, 411, 4096);
  particleSensor.setPulseAmplitudeRed(0x0C);
  particleSensor.setPulseAmplitudeGreen(0);
  particleSensor.setPulseAmplitudeIR(0x0C);
  
  Serial.println("MAX30105 inicializado correctamente");
}

void initializeMLX90614() {
  Wire.begin(SDA_PIN_MLX, SCL_PIN_MLX);
  delay(100);
  
  int retries = 3;
  while (retries > 0) {
    if (mlx.begin()) {
      Serial.println("MLX90614 inicializado correctamente");
      return;
    }
    delay(100);
    retries--;
  }
  Serial.println("Error conectando al MLX90614");
}

void setup() {
  Serial.begin(115200);
  
  // Inicializar Arduino IoT Cloud
  initProperties();
  ArduinoCloud.begin(ArduinoIoTPreferredConnection);
  
  ArduinoCloud.addCallback(ArduinoIoTCloudEvent::CONNECT, onConnect);
  ArduinoCloud.addCallback(ArduinoIoTCloudEvent::DISCONNECT, onDisconnect);
  
  setDebugMessageLevel(2);
  ArduinoCloud.printDebugInfo();
  
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);
  
  initializeMAX30105();
  initializeMLX90614();
  
  // Inicializar arrays
  for (byte i = 0; i < RATE_SIZE; i++) {
    rates[i] = 0;
  }
  
  // Inicializar array de filtrado
  for (int i = 0; i < FILTER_SAMPLES; i++) {
    irValueHistory[i] = 0;
  }
  
  Serial.println("Setup completado");
}

void onConnect() {
  Serial.println("Conectado a Arduino IoT Cloud");
}

void onDisconnect() {
  Serial.println("Desconectado de Arduino IoT Cloud");
}

void playBeep() {
  tone(BUZZER_PIN, BEEP_FREQUENCY, BEEP_DURATION);
}

void playBeepSequence() {
  for(int i = 0; i < NUM_BEEPS; i++) {
    tone(BUZZER_PIN, BEEP_FREQUENCY, BEEP_DURATION);
    delay(BEEP_DURATION);
    noTone(BUZZER_PIN);
    if(i < NUM_BEEPS - 1) {
      delay(BEEP_PAUSE);
    }
  }
}

void checkAndActivateBuzzer() {
  unsigned long currentTime = millis();
  if (currentTime - lastBuzzerTime >= BUZZER_INTERVAL) {
    playBeepSequence();
    lastBuzzerTime = currentTime;
  }
}

bool isTemperatureValid(float temp) {
  return !isnan(temp) && temp >= MIN_VALID_TEMP && temp <= MAX_VALID_TEMP;
}

bool isObjectPresent(float ambientTemp, float objectTemp) {
  return isTemperatureValid(objectTemp) &&
         isTemperatureValid(ambientTemp) &&
         abs(objectTemp - ambientTemp) >= TEMP_THRESHOLD;
}

void readMLX90614() {
  Wire.begin(SDA_PIN_MLX, SCL_PIN_MLX);
  delay(50);
  
  float tAmbiente = mlx.readAmbientTempC();
  float tObjeto = mlx.readObjectTempC();
  
  if (isTemperatureValid(tAmbiente)) {
    lastValidAmbientTemp = tAmbiente;
    tempAmbiente = tAmbiente;
  } else {
    tempAmbiente = lastValidAmbientTemp;
    Serial.println("Usando último valor válido de temperatura ambiente");
  }
  
  if (isObjectPresent(tempAmbiente, tObjeto)) {
    tempObjeto = tObjeto;
    Serial.println("Objeto detectado");
  } else {
    tempObjeto = NAN;
    Serial.println("No se detecta objeto");
  }
  
  Serial.print("Ambiente: ");
  Serial.print(tempAmbiente);
  Serial.print("°C, Objeto: ");
  if (!isnan(tempObjeto)) {
    Serial.print(tempObjeto);
  } else {
    Serial.print("---");
  }
  Serial.println("°C");
}

bool isFingerPresent() {
  long irValue = particleSensor.getIR();
  return (irValue > FINGER_THRESHOLD);
}

long filterIRValue(long newValue) {
  irValueHistory[filterIndex] = newValue;
  filterIndex = (filterIndex + 1) % FILTER_SAMPLES;
  
  long sum = 0;
  for(int i = 0; i < FILTER_SAMPLES; i++) {
    sum += irValueHistory[i];
  }
  return sum / FILTER_SAMPLES;
}

bool checkForBeat(long irValue) {
  static long prevValue = 0;
  static long threshold = 0;
  static bool isPeak = false;
  static unsigned long lastPeakTime = 0;
  const unsigned long MIN_PEAK_SPACING = 300;
  
  long filteredIR = filterIRValue(irValue);
  
  threshold = (threshold * 3 + filteredIR) / 4;
  
  unsigned long currentTime = millis();
  
  if (filteredIR > threshold && !isPeak &&
      (currentTime - lastPeakTime) > MIN_PEAK_SPACING) {
    isPeak = true;
    lastPeakTime = currentTime;
    prevValue = filteredIR;
    return true;
  } else if (filteredIR < threshold) {
    isPeak = false;
  }
  
  prevValue = filteredIR;
  return false;
}

float calculateSpO2(long redValue, long irValue) {
  if (redValue == 0 || irValue == 0) return 0;
  
  // Calibración mejorada para SpO2
  float ratio = (float)redValue / (float)irValue;
  float spo2 = -45.060 * ratio * ratio + 30.354 * ratio + 94.845;
  return constrain(spo2, 80.0, 100.0);
}

void readMAX30105() {
  Wire.begin(SDA_PIN_MAX30105, SCL_PIN_MAX30105);
  
  long irValue = particleSensor.getIR();
  
  if (isFingerPresent()) {
    if (checkForBeat(irValue)) {
      long delta = millis() - lastBeat;
      lastBeat = millis();
      
      beatsPerMinute = 60 / (delta / 1000.0);
      
      if (beatsPerMinute > MIN_VALID_BPM && beatsPerMinute < MAX_VALID_BPM) {
        if (beatAvg == 0 || abs(beatsPerMinute - beatAvg) < 40) {
          rates[rateSpot++] = (byte)beatsPerMinute;
          rateSpot %= RATE_SIZE;
          
          beatAvg = 0;
          byte validRates = 0;
          for (byte x = 0; x < RATE_SIZE; x++) {
            if (rates[x] > 0) {
              int weight = RATE_SIZE - x;
              beatAvg += rates[x] * weight;
              validRates += weight;
            }
          }
          
          if (validRates > 0) {
            beatAvg = beatAvg / validRates;
            heart_rate = (heart_rate * 2 + beatAvg) / 3;
          }
        }
      }
    }
    
    uint32_t redValue = particleSensor.getRed();
    float spo2_val = calculateSpO2(redValue, irValue);
    blood_oxygen = (blood_oxygen * 3 + spo2_val) / 4;
    
    Serial.print("IR=");
    Serial.print(irValue);
    Serial.print(", BPM=");
    Serial.print(beatsPerMinute);
    Serial.print(", Avg BPM=");
    Serial.print(heart_rate);
    Serial.print(", SpO2=");
    Serial.print(blood_oxygen);
    Serial.println("%");
    
  } else {
    if (heart_rate > 0) heart_rate = heart_rate * 0.8;
    if (blood_oxygen > 0) blood_oxygen = blood_oxygen * 0.8;
    
    if (heart_rate < 1) heart_rate = 0;
    if (blood_oxygen < 1) blood_oxygen = 0;
    
    if (millis() - lastBeat > 10000) {
      for (byte i = 0; i < RATE_SIZE; i++) {
        rates[i] = 0;
      }
      rateSpot = 0;
      lastBeat = 0;
      beatsPerMinute = 0;
      beatAvg = 0;
    }
    
    Serial.println("No se detecta el dedo");
  }
}

void updateSensors() {
  readMLX90614();
  readMAX30105();
}

void loop() {
  ArduinoCloud.update();
  
  unsigned long currentMillis = millis();
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;
    
    updateSensors();
    checkAndActivateBuzzer();
    
    Serial.println("------------------------");
  }
  
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("Reconectando WiFi...");
    WiFi.reconnect();
  }
}

void onHeartRateChange() {
  Serial.println("Cambio en Heart Rate detectado");
}

void onBloodOxygenChange() {
  Serial.println("Cambio en Blood Oxygen detectado");
}

void onTempAmbienteChange() {
  Serial.println("Cambio en Temperatura Ambiente detectado");
}

void onTempObjetoChange() {
  Serial.println("Cambio en Temperatura Objeto detectado");
}

