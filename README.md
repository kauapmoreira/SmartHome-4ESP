# 🏠 SmartHome-4ESP — Módulo de Energia e Garagem Inteligente (ESP 3)

Projeto desenvolvido em **ESP32 (C++ / PlatformIO)** como parte do sistema **Casa Inteligente (SENAI 134)**. Este módulo (**ESP 3**) é responsável pelo monitoramento de consumo elétrico em tempo real, detecção de sobrecarga (*Load Shedding*), telemetria a laser da garagem e comunicação bidirecional via **MQTT** com tolerância a falhas (**LWT**).

---

## 🚀 Funcionalidades

- **Monitoramento Energético (0 W a 5.000 W):** Leitura analógica via potenciômetro simulando a demanda elétrica residencial, com cálculo automático de consumo mensal estimado em kWh e custo em Reais (R$).
- **Alerta de Sobrecarga (*Load Shedding*):** Dispara alertas automáticos (`"SIM"` / `"NAO"`) quando o consumo ultrapassa **3.500 W**, utilizando trava lógica para evitar envio repetitivo de mensagens.
- **Garagem Inteligente a Laser (VL53L0X ToF):** Medição contínua de distância em milímetros a cada **500 ms**, classificando a vaga em tempo real:
  - `> 250 mm` → **LIVRE**
  - `100 mm a 250 mm` → **APROXIMANDO**
  - `< 100 mm` → **OCUPADA**
- **Display LCD I2C Local:** Exibe em tempo real a potência atual (W), status (`NORMAL` ou `SOBRECARGA`), consumo mensal (`kWh`) e estimativa de fatura (`R$`).
- **Atuação Remota (Disjuntor Digital):** Recebe comandos JSON via MQTT (`"liga"` / `"desliga"`) para acionar ou desligar a carga conectada ao GPIO 2.
- **Monitoramento de Disponibilidade (LWT — *Last Will and Testament*):** Publica `"ONLINE"` ao conectar e registra `"OFFLINE"` automaticamente no broker caso ocorra queda de energia ou perda de conexão.
- **Execução Não-Bloqueante (`millis()`):** Dois temporizadores independentes garantem leitura rápida da garagem (500 ms) e telemetria de energia (5.000 ms) sem travar o loop do MQTT.

---

## 🛠️ Hardware e Pinagem

O projeto utiliza o barramento **I2C compartilhado** nos pinos `GPIO 21` e `GPIO 22` para o Display LCD e o sensor laser VL53L0X (endereços distintos).

| Componente | Pino no ESP32 | Observação |
| :--- | :---: | :--- |
| **Potenciômetro (Simulador de Carga)** | `GPIO 34` | Entrada analógica (ADC 12 bits: 0 a 4095) |
| **Display LCD I2C** | `GPIO 21` (SDA) / `GPIO 22` (SCL) | Endereço I2C `0x27` |
| **Sensor Laser VL53L0X (ToF)** | `GPIO 21` (SDA) / `GPIO 22` (SCL) | Endereço I2C `0x29` (Alimentação `3V3`) |
| **LED / Disjuntor Digital** | `GPIO 2` | Saída digital acionada via comando MQTT |

---

## 📐 Cálculos de Consumo

A estimativa mensal considera um uso médio de **4 horas por dia durante 30 dias** (120 horas/mês) e tarifa média de **R$ 0,85 por kWh**:

$$\text{kWh} = \left(\frac{\text{Watts}}{1000}\right) \times 120$$

$$\text{Custo (R\$)} = \text{kWh} \times 0,85$$

---

## 📡 Contrato de Comunicação MQTT

- **Broker:** `broker.emqx.io`
- **Porta:** `1883`
- **Client ID:** `senai134_casa_esp3`

### Tópicos Publicados (PUB)

| Tópico | Intervalo / Evento | Formato do Payload |
| :--- | :--- | :--- |
| `senai134/SmartHome/energia/consumo` | A cada 5 segundos | `{"disp":"ESP3_Energia","watts":1200,"kwh":144.0,"reais":122.4}` |
| `senai134/SmartHome/energia/sobrecarga` | Na mudança (> 3500 W) | `"SIM"` ou `"NAO"` |
| `senai134/SmartHome/energia/status` | Conexão / Queda (LWT) | `"ONLINE"` ou `"OFFLINE"` *(Retained)* |
| `senai134/SmartHome/energia/statusGaragem` | A cada 500 ms | `{"distancia_mm":145,"status":"APROXIMANDO"}` |

### Tópicos Assinados (SUB)

| Tópico | Formato Esperado (JSON) | Ação |
| :--- | :--- | :--- |
| `senai134/SmartHome/energia/comando` | `{"disp":"Painel","msg":"liga"}` | Liga o LED/carga no `GPIO 2` |
| `senai134/SmartHome/geral/comando` | `{"disp":"Painel","msg":"desliga"}` | Desliga o LED/carga no `GPIO 2` |

---

## 📦 Bibliotecas Utilizadas

Configuradas via **PlatformIO** (`platformio.ini`):

- `PubSubClient` — Cliente MQTT
- `ArduinoJson` — Serialização e desserialização de pacotes JSON
- `LiquidCrystal_I2C` — Controle do display LCD via I2C
- `VL53L0X` (Pololu) — Leitura de distância a laser *Time-of-Flight*
- `WiFi` e `Wire` — Bibliotecas nativas do framework Arduino para ESP32

---

## 📂 Estrutura do Projeto

```text
SmartHome-4ESP/
├── include/
│   └── internet.h        # Declarações de conexão e reconexão Wi-Fi
├── src/
│   ├── main.cpp          # Código principal (MQTT, Energia, LCD e VL53L0X)
│   └── internet.cpp      # Implementação da conexão Wi-Fi
├── lib/                  # Bibliotecas locais
├── platformio.ini        # Configurações da placa e dependências
└── README.md             # Documentação do projeto
```

---

## ⚙️ Como Executar

1. Clone este repositório:
   ```bash
   git clone https://github.com/kauapmoreira/SmartHome-4ESP.git
   ```
2. Abra a pasta do projeto no **VS Code** com a extensão **PlatformIO** instalada.
3. Configure o SSID e a senha da sua rede Wi-Fi no arquivo de credenciais (`internet.h` / `senha.h`).
4. Conecte o ESP32 via USB, compile e faça o upload do firmware.
5. Abra o **Serial Monitor** em `115200 baud` para acompanhar os logs de conexão, leituras da garagem e telemetria enviada.

---

## 👤 Autor

Desenvolvido por **Kauã Moreira** (`@kauapmoreira`) — Projeto Integrador **SENAI 134**.
