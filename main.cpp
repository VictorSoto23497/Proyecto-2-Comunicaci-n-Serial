//-----------------------------------------------------
//Universidad del Valle de Guatemala
//BE3029- Electrónica Digital 2
//Victor Soto 23497 Y Javier Ochoa 23758
//sot23497@uvg.edu.gt
//23/09/2025
//Nombre:Proyecto 2
//Mcu:ESP32 dev kit
//Entradas:Potenciometros y char en el monitor serial
//Salidas:LEDS,Pantalla LCD
//-----------------------------------------------------


//-----------------------------------------------------
//Librerias
#include <Arduino.h>
#include <stdint.h>
#include "driver/ledc.h"

#include <LiquidCrystal.h>
#include "Wire.h"

#include <ESP32SPISlave.h>
//-----------------------------------------------------

void onRequest();
void onReceive(int len);

volatile uint8_t reso;
volatile uint8_t comando;

#define Poten1 15

#define en 13
#define rs 27

#define d4 26
#define d5 25
#define d6 33
#define d7 32


#define LEDRoja 4
#define LEDAmarilla 16
#define LEDVerde 17

#define I2C_DEV_ADDR 0x55

volatile char menu = 0;
volatile char ledn=0;
int32_t tiempo = 0;

LiquidCrystal lcd(rs,en,d4,d5,d6,d7);


volatile float ADC1;
//SPI COMUNICACIÓN
ESP32SPISlave slave;
static constexpr size_t BUFFER_SIZE = 6;
uint8_t spi_slave_tx_buf[BUFFER_SIZE];
uint8_t spi_slave_rx_buf[BUFFER_SIZE];
uint8_t comandospi;
void setup() {
  Serial.begin(115200);
  pinMode(Poten1,INPUT);
  pinMode(LEDRoja,OUTPUT);
  pinMode(LEDAmarilla,OUTPUT);
  pinMode(LEDVerde,OUTPUT);
  lcd.begin(16, 2);
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Pot1:");
  lcd.setCursor(6,0);
  lcd.print("Pot1:");
  lcd.setCursor(12,0);
  lcd.print("Led:");
  digitalWrite(LEDRoja,LOW); digitalWrite(LEDVerde, LOW); digitalWrite(LEDAmarilla, LOW);
  //------I2C-----------------
  Wire.onReceive(onReceive);
  Wire.onRequest(onRequest);
  Wire.begin((uint8_t)I2C_DEV_ADDR);
  Serial.println("ESP32 I2C slave iniciado.");
  //--------------------------

  //------SPI-----------------
  slave.setDataMode(SPI_MODE0);
  slave.setQueueSize(1);
  slave.begin(VSPI);
  slave.queue(spi_slave_tx_buf,spi_slave_rx_buf, BUFFER_SIZE);
  slave.trigger();

  memset(spi_slave_tx_buf,0,BUFFER_SIZE);
  memset(spi_slave_rx_buf,0,BUFFER_SIZE);
  Serial.println("SPI Slave iniciado");
  //--------------------------

}

void loop() {
 if (slave.hasTransactionsCompletedAndAllResultsReady(1)) { Serial.println("Se completaron todas las transacciones"); size_t received_bytes = slave.numBytesReceived(); if (received_bytes >= BUFFER_SIZE) { Serial.print("Bytes recibidos: "); menu=spi_slave_rx_buf[0]; ledn=spi_slave_rx_buf[1]; for(int i=0; i<BUFFER_SIZE; i++){ Serial.print(spi_slave_rx_buf[i]); Serial.print(" "); } Serial.println(); tiempo = 0; tiempo |= ((int32_t)spi_slave_rx_buf[2] << 24); tiempo |= ((int32_t)spi_slave_rx_buf[3] << 16); tiempo |= ((int32_t)spi_slave_rx_buf[4] << 8); tiempo |= ((int32_t)spi_slave_rx_buf[5] << 0); } delay(50); Serial.println(tiempo); Serial.println(ledn); Serial.println(menu); if (menu == 1) { if (ledn == 1) { digitalWrite(LEDRoja, HIGH); digitalWrite(LEDVerde, LOW); digitalWrite(LEDAmarilla, LOW); delay(tiempo); digitalWrite(LEDRoja,LOW); digitalWrite(LEDVerde, LOW); digitalWrite(LEDAmarilla, LOW); } else if (ledn == 2) { digitalWrite(LEDRoja,LOW); digitalWrite(LEDVerde, LOW); digitalWrite(LEDAmarilla,HIGH); delay(tiempo); digitalWrite(LEDRoja,LOW); digitalWrite(LEDVerde, LOW); digitalWrite(LEDAmarilla, LOW); } else if (ledn == 3) { digitalWrite(LEDRoja,LOW); digitalWrite(LEDVerde, HIGH); digitalWrite(LEDAmarilla, LOW); delay(tiempo); digitalWrite(LEDRoja,LOW); digitalWrite(LEDVerde, LOW); digitalWrite(LEDAmarilla, LOW); } menu=0; } } if (slave.hasTransactionsCompletedAndAllResultsHandled()) { slave.queue(spi_slave_tx_buf,spi_slave_rx_buf, BUFFER_SIZE); slave.trigger(); }
//--------Primera parte de LCD 0 a 3.3V---
  ADC1=analogRead(Poten1);
  float voltaje=(ADC1/4095)*3.3;
  voltaje = round(voltaje * 100) / 100.0;
  lcd.setCursor(0, 1); 
  lcd.print("    ");
  lcd.setCursor(0,1);
  lcd.print(voltaje,1);
//--------Segunda parte de LCD 0 a 255---
  reso=(ADC1/4095)*255;
  lcd.setCursor(6,1); 
  lcd.print("    ");
  lcd.setCursor(6,1);
  lcd.print(reso,1);
//--------Tercera parte de LCD LED encendida---
if(ledn==1){
  lcd.setCursor(12,1); 
  lcd.print("    ");
  lcd.setCursor(12,1);
  lcd.print("R");
}
if(ledn==2){
  lcd.setCursor(12,1); 
  lcd.print("    ");
  lcd.setCursor(12,1);
  lcd.print("A");
}
if(ledn==3){
  lcd.setCursor(12,1); 
  lcd.print("    ");
  lcd.setCursor(12,1);
  lcd.print("V");
}
  delay(100);
}
void onRequest() {
    Wire.write(reso);
   Serial.print("Enviando por I2C (0-255): ");
   Serial.println(reso);
}

void onReceive(int len) {
  while (Wire.available()) {
    comando=Wire.read();
    Serial.print("Comando recibido por I2C: ");
    Serial.println((char)comando);
  }
}