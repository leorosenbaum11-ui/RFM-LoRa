# RFM LoRa, an ultimate long range communication and network user endpoint device
-in progress
Long range telemetry and communication through LoRa chip WIO-LR2021. Acts as a user interface with a wide-area or mesh network.
Supports S-Band/LEO satellite communication for global range

custom PCB that includes a LoRa transceiver, a GPS module, temperature, altitude/air pressure, magnetometer, and humidity sensors, a keyboard/screen

Part Models (more detailed BOM in files):
Microcontroller: Adafruit Feather ESP32-S3
Pin Extender: MCU23S17
Transceiver: Seeed WIO-LR2021
Keyboard Driver: STM32F042CFU(x)
Keyboard: Solderparty Keebdeck Keyboard_6R13C
GPS: Adafruit Ultimate GPS MTK3339
Sensors: TI TMP-100 Temperature, MAX17048 Battery, BME280 Pressure Humidity
Compass: LSM303AGR Compass Accelerometer
Screen: ILI9341 Non-Touch


How to flash firmware:
Hold boot button 
