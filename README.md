# 🐕 Canine Rescue Vital Monitor (IoT)

Sistema IoT para el **monitoreo de signos vitales en perros de rescate durante operaciones de búsqueda en 
sismos**, utilizando sensores biomédicos y Arduino IoT Cloud.

## 🚨 Problema
Durante rescates en estructuras colapsadas, los perros de búsqueda están expuestos a:
- Estrés extremo
- Deshidratación
- Hipotermia / hipertermia
- Fatiga cardíaca

Este sistema permite **monitorear su estado fisiológico en tiempo real** para prevenir riesgos.

---

## 🧠 Funcionalidades
- ❤️ Ritmo cardíaco (BPM)
- 🫁 Saturación de oxígeno (SpO₂)
- 🌡️ Temperatura corporal y ambiental
- 📡 Envío de datos a Arduino IoT Cloud
- 🚨 Alerta sonora automática (buzzer)
- 🧠 Filtrado de señal y validación de datos

---

## 🔧 Hardware utilizado
- ESP8266 / ESP32
- Sensor MAX30105 (ritmo cardíaco y SpO₂)
- Sensor MLX90614 (temperatura infrarroja)
- Buzzer activo
- Arduino IoT Cloud

---

## ☁️ Tecnologías
- Arduino C++
- Arduino IoT Cloud
- I2C (Wire)
- Señal biomédica
- IoT

---

## 📊 Lógica del sistema
- Validación de rangos fisiológicos
- Filtrado de ruido en señal IR
- Detección de presencia (sensor en contacto)
- Promedio ponderado de BPM
- Activación periódica de alertas

---

## 🚀 Aplicación
Proyecto académico / experimental con enfoque en:
- Rescate urbano
- Protección animal
- Tecnología humanitaria

---

## 👨‍💻 Autor
**Juan Angel**  
Ingeniería / Desarrollo de Software  
IoT · Backend · Frontend · PostgreSQL

# canine-rescue-vital-monitor
