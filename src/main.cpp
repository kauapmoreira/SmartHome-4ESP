#include <Arduino.h>
#include <WiFi.h>
#include <ArduinoJson.h>
#include <PubSubClient.h>
#include "internet.h"
#include <LiquidCrystal_I2C.h>
#include <Wire.h>
#include <VL53L0X.h>
// configura o mqtt
const char *mqtt_server = "broker.emqx.io";
const int mqtt_port = 1883;
const char *mqtt_client_id = "senai134_casa_esp3";

// pub
const char *topico_pub_consumo = "senai134/SmartHome/energia/consumo";
const char *topico_pub_sobrecarga = "senai134/SmartHome/energia/sobrecarga";
const char *topico_pub_status = "senai134/SmartHome/energia/status";
const char *topico_pub_statusGaragem = "senai134/SmartHome/energia/statusGaragem";
// sub
const char *topico_sub_comando = "senai134/SmartHome/energia/comando";
const char *topico_sub_geral = "senai134/SmartHome/geral/comando";

const int pinLed = 2;

// variaveis
void conectaMqtt();
void retornoMqtt(char *topic, byte *payload, unsigned int lenght);
LiquidCrystal_I2C lcd(0x27, 20, 4);
WiFiClient espClient;
PubSubClient client(espClient);

// controle de tempo sem delay
unsigned long tempoAnteriorPot = 0;
const unsigned long intervaloLeitura = 5000;

unsigned long tempoAnteriorTof = 0;
const unsigned long intervaloLeituraTof = 500;

const int pinPot = 34;
bool alertaEnviado = false;
float kwh;
float reais;

String statusgaragem = "LIVRE";
String ultimoStatusGaragem;
int distanciaMm = 0;
VL53L0X sensor;

void setup()
{
  // inicia
  Serial.begin(115200);
  Serial.setTimeout(5000);

  Wire.begin(21, 22);

  // lcd
  lcd.init();
  lcd.backlight();
  sensor.init();
  sensor.setTimeout(500);
  sensor.startContinuous();

  lcd.setCursor(0, 0);
  lcd.print("Casa Inteligente");
  lcd.setCursor(0, 1);
  lcd.print("   Conectando WiFi    ");

  pinMode(pinLed, OUTPUT);
  digitalWrite(pinLed, LOW);

  // conecta o wifi
  conexaoWifi();

  client.setServer(mqtt_server, mqtt_port);
  client.setCallback(retornoMqtt);
}

void loop()
{
  reconexaoWifi();

  client.loop();
  if (!client.connected())
  {
    conectaMqtt();
  }

  unsigned long tempoAtual = millis();

  if (tempoAtual - tempoAnteriorTof >= intervaloLeituraTof)
  {
    tempoAnteriorTof = tempoAtual;
    distanciaMm = sensor.readRangeContinuousMillimeters();

    if (sensor.timeoutOccurred())
    {
      distanciaMm = 1200;
    }
    if (distanciaMm > 250)
    {
      statusgaragem = "LIVRE";
    }
    else if (distanciaMm >= 100 && distanciaMm <= 250)
    {
      statusgaragem = "APROXIMANDO";
    }
    else
    {
      statusgaragem = "OCUPADA";
    }

    if (statusgaragem != ultimoStatusGaragem)
    {
      ultimoStatusGaragem = statusgaragem;
      Serial.print("Garagem: ");
      Serial.print(statusgaragem);
      Serial.print(" (");
      Serial.print(distanciaMm);
      Serial.println(" mm)");
    }
    JsonDocument docGaragem;
    docGaragem["distancia_mm"] = distanciaMm;
    docGaragem["status"] = statusgaragem;

    String jsonGaragem;
    serializeJson(docGaragem, jsonGaragem);
    client.publish(topico_pub_statusGaragem, jsonGaragem.c_str());
  }

  if (tempoAtual - tempoAnteriorPot >= intervaloLeitura)
  {
    tempoAnteriorPot = tempoAtual;
    int leituraPot = analogRead(pinPot);
    int watts = map(leituraPot, 0, 4095, 0, 5000);
    Serial.println(leituraPot);

    // calcula kwh e reais
    kwh = (watts / 1000.0) * 120.0; // 4h/dia por 30 dias
    reais = kwh * 0.85;             // tarifa media R$ 0,85kwh

    // da uma att no display LCD com potencia, status e custo mensal
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(watts);
    if (watts > 3500)
    {
      lcd.print("W SOBRECARGA");
    }
    else
    {
      lcd.print("W NORMAL");
    }

    lcd.setCursor(0, 1);
    lcd.print((int)kwh); // esse int aq serve para tranformar as virgula em inteiro
    lcd.print("kWh R$");
    lcd.print(reais, 2);

    // mnd o consuma a cada 3 segundos no topico_pub_consumo
    JsonDocument doc;
    doc["disp"] = "ESP3_Energia";
    doc["watts"] = watts;
    doc["kwh"] = kwh;
    doc["reais"] = reais;

    String StringJson;
    serializeJson(doc, StringJson);
    client.publish(topico_pub_consumo, StringJson.c_str());

    Serial.print("Enviado: ");
    Serial.println(StringJson);

    // ve a sobrecarga separadamente
    if (watts > 3500 && !alertaEnviado)
    {
      client.publish(topico_pub_sobrecarga, "SIM");
      Serial.println("ALERTA: Sobrecarga detectada!");
      alertaEnviado = true;
    }

    if (watts <= 3500 && alertaEnviado)
    {
      client.publish(topico_pub_sobrecarga, "NAO");
      Serial.println("Consumo normalizado!");
      alertaEnviado = false;
    }
  }
}

void conectaMqtt()
{
  while (!client.connected())
  {
    Serial.println("Conectando ao MQTT");
    // conecta registrando o status OFFLINE caso caia a energia
    if (client.connect(mqtt_client_id, topico_pub_status, 1, true, "OFFLINE"))
    {
      Serial.println("Conectado com Sucesso!");
      client.publish(topico_pub_status, "ONLINE", true);

      // assina os topicos de comando
      client.subscribe(topico_sub_comando);
      client.subscribe(topico_sub_geral);
    }
    else
    {
      Serial.println("Não houve Conexão");
      Serial.println(client.state());
      Serial.println("Tentando fazer a reconexão novamente");
      delay(5000);
    }
  }
}

void retornoMqtt(char *topic, byte *payload, unsigned int lenght)
{
  Serial.print("Mensagem recebida em ");
  Serial.print(topic);
  Serial.print(": ");

  String msgRecebida = "";
  for (int i = 0; i < lenght; i++)
  {
    msgRecebida += (char)payload[i];
  }

  Serial.println(msgRecebida);

  // ----------interpretar o JSON
  JsonDocument doc;
  DeserializationError erro = deserializeJson(doc, msgRecebida);
  if (erro)
  {
    Serial.print("erro ao decodificar o JSON: ");
    Serial.println(erro.c_str());
    return;
  }

  //------------------acessar os campos do JSON
  const char *dispositivo = doc["disp"];
  const char *msg = doc["msg"];
  const char *data_hora = doc["data"];
  Serial.println("dados decodificados");
  Serial.print("esp: ");
  Serial.println(dispositivo);
  Serial.print("mensagem: ");
  Serial.println(msg);
  if (msg)
  {
    String comando = String(msg);
    if (comando == "liga")
    {
      digitalWrite(pinLed, HIGH);
    }
    else if (comando == "desliga")
    {
      digitalWrite(pinLed, LOW);
    }
  }

  Serial.println("-------------------------------");
}