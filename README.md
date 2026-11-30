# Snap-On-Smart-Guardian

# Snap-On Smart Guardian

**A Smart Battery and Environmental Protection System for Field Electronics in Extreme Cold Conditions**

## 📌 Project Overview

Snap-On Smart Guardian is a dual-ESP32-based system designed to protect electronic devices and battery systems operating in harsh environments, particularly at high altitudes and in sub-zero temperatures.

The system monitors environmental conditions, manages battery charging, controls heating, and supports emergency communication to improve the reliability and safety of field electronics.

## 🎯 Objectives

- Monitor temperature, pressure, and environmental conditions.
- Protect batteries from unsafe charging temperatures.
- Automatically control a heating system in cold conditions.
- Monitor user movement and posture for possible emergency situations.
- Enable emergency SOS communication with GPS location information.
- Prioritise essential operations through intelligent load management.

## 🏗️ System Architecture

The project uses two ESP32-based units:

### 1. Worker / Mission Core

Responsible for user monitoring and emergency communication.

**Main components:**
- ESP32
- MPU6050 – Motion and orientation sensing
- GPS module – Location tracking
- SIM800L – GSM communication
- NRF24L01 – Wireless communication

**Main functions:**
- Motion and posture monitoring
- Detection of possible falls or fainting events
- GPS-based location information
- Emergency SMS alerts
- Wireless transmission of sensor data

### 2. Guardian

Responsible for environmental monitoring and battery protection.

**Main components:**
- ESP32
- BMP280 – Temperature and pressure sensing
- OLED display
- Relay module
- MOSFET-based heater control

**Main functions:**
- Environmental monitoring
- Battery charging control based on temperature conditions
- Automatic heater control
-