#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_INA219.h>
#include <Adafruit_MCP4725.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SH110X.h>

// ======= Hardware =======
Adafruit_MCP4725 dac;
Adafruit_INA219 ina_pv(0x40);
Adafruit_INA219 ina_batt(0x45);
Adafruit_INA219 ina_load(0x44);

TwoWire I2C_0 = TwoWire(0); // I2C bus 0
TwoWire I2C_1 = TwoWire(1); // I2C bus 1

#define PIN_BUCK_EN 22  // HIGH = OFF, LOW = ON

// ======= Display =======
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_SDA 5
#define OLED_SCL 17
Adafruit_SH1106G display(SCREEN_WIDTH, SCREEN_HEIGHT, &I2C_1, OLED_RESET);

// ======= Charging Parameters (disesuaikan dari referensi) =======
const float MIN_SOL_WATTS = 0.06f;    // Minimum solar power to start charging
const float LOW_SOL_WATTS = 1.0f;    // Low solar power threshold
const float MIN_BATT_VOLTS = 11.0f;  // Minimum battery voltage
const float MAX_BATT_VOLTS = 13.5f;  // Maximum battery voltage
const float BATT_FLOAT = 12.6f;      // Float voltage target
const float FLOAT_HYST = 0.1f;       // Float hysteresis

const float VOUT_MAX = 13.0f;        // Maximum buck output voltage
const float VOUT_MIN = 11.5f;        // Minimum buck output voltage
const float VOUT_START = 12.6f;      // Starting output voltage

// ======= MPPT Parameters =======
float vout_target = VOUT_START;
float delta_vout = 0.07f;            // Voltage step for P&O algorithm
float prevPower = 0.0f;

// ======= OFF Mode Counter =======
const int OFF_NUM = 9;               // Countdown before checking start conditions
int off_count = OFF_NUM;

// ======= Measurements =======
float Vpv = 0.0f, Ipv = 0.0f, Ppv = 0.0f;
float Vbatt = 0.0f, Ibatt = 0.0f, Pbatt = 0.0f;
float Vload = 0.0f, Iload = 0.0f, Pload = 0.0f;

// ======= State Machine =======
enum ChargerMode { OFF_MODE, ON_MODE, BULK, FLOAT_MODE };
ChargerMode mode = OFF_MODE;

SemaphoreHandle_t dataMutex;

// ======= Function Prototypes =======
int vout_to_dac(float vout);
void buck_on();
void buck_off();
void set_vout(float vout);
void run_charger();
void displayTask(void *pvParameters);

int vout_to_dac(float vout) {
  if (vout < 5.0f) vout = 5.0f;
  float Vdac = 2.84228f - 0.2f * vout;
  if (Vdac < 0.0f) Vdac = 0.0f;
  int val = (int)((Vdac / 3.3f) * 4095.0f);
  return constrain(val, 0, 4095);
}

void buck_on()  { 
  digitalWrite(PIN_BUCK_EN, LOW);
  Serial.println("BUCK ON");
}

void buck_off() { 
  digitalWrite(PIN_BUCK_EN, HIGH);
  Serial.println("BUCK OFF");
}

void set_vout(float vout) {
  // Clamp voltage to safe limits
  if (vout > VOUT_MAX) vout = VOUT_MAX;
  else if (vout < VOUT_MIN) vout = VOUT_MIN;
  
  vout_target = vout;
  
  int dac_val = vout_to_dac(vout_target);
  dac.setVoltage(dac_val, false);
}

void run_charger() {
  switch (mode) {
    
    // ===== OFF MODE =====
    case OFF_MODE:
      buck_off();
      
      // Countdown sebelum cek kondisi start
      if (off_count > 0) {
        off_count--;
      }
      else {
        // Cek apakah bisa mulai charging
        // Kondisi 1: Battery sudah di float voltage dan PV cukup
        if ((Vbatt > BATT_FLOAT) && (Vpv > Vbatt)) {
          mode = FLOAT_MODE;
          off_count = OFF_NUM; // Reset counter
          buck_on();
          Serial.println("OFF -> FLOAT_MODE");
        }
        // Kondisi 2: Battery normal dan PV cukup
        else if ((Vbatt > MIN_BATT_VOLTS) && (Vbatt < BATT_FLOAT) && (Vpv > Vbatt)) {
          mode = BULK;
          off_count = OFF_NUM; // Reset counter
          buck_on();
          Serial.println("OFF -> BULK");
        }
      }
      break;
    
    // ===== ON MODE (Low power mode) =====
    case ON_MODE:
      // Jika daya solar terlalu rendah, matikan
      if (Ppv < MIN_SOL_WATTS) {
        mode = OFF_MODE;
        off_count = OFF_NUM;
        buck_off();
        Serial.println("ON_MODE -> OFF (low power)");
      }
      // Jika battery mencapai float voltage
      else if (Vbatt > (BATT_FLOAT - FLOAT_HYST)) {
        mode = FLOAT_MODE;
        Serial.println("ON_MODE -> FLOAT_MODE");
      }
      // Jika daya solar sangat rendah, set output maksimal
      else if (Ppv < LOW_SOL_WATTS) {
        set_vout(VOUT_MAX);
      }
      // Jika daya cukup, hitung vout berdasarkan ratio tegangan
      else {
        // Approximate boost ratio needed
        float vout_calc = ((Vbatt * 10.0f) / (Vpv / 10.0f)) + 0.5f;
        set_vout(vout_calc);
        mode = BULK;
        Serial.println("ON_MODE -> BULK");
      }
      break;
    
    // ===== BULK MODE (MPPT Perturb & Observe) =====
    case BULK:
      // Jika daya solar terlalu rendah, matikan
      if (Ppv < MIN_SOL_WATTS) {
        mode = OFF_MODE;
        off_count = OFF_NUM;
        buck_off();
        Serial.println("BULK -> OFF (low power)");
      }
      // Jika battery mencapai float voltage
      else if (Vbatt > BATT_FLOAT) {
        mode = FLOAT_MODE;
        Serial.println("BULK -> FLOAT_MODE");
      }
      // Jika daya solar rendah, pindah ke ON mode
      else if (Ppv < LOW_SOL_WATTS) {
        mode = ON_MODE;
        buck_on();
        Serial.println("BULK -> ON_MODE (low power)");
      }
      // Jalankan MPPT algorithm (Perturb & Observe)
      else {
        // Cek apakah daya turun setelah perubahan terakhir
        if (prevPower >= Ppv) {
          // Daya turun, balik arah
          delta_vout = -delta_vout;
        }
        
        // Update target voltage
        vout_target += delta_vout;
        set_vout(vout_target);
        
        prevPower = Ppv;
        
        // Debug MPPT
        Serial.print("MPPT: Ppv=");
        Serial.print(Ppv, 3);
        Serial.print(" vout=");
        Serial.print(vout_target, 3);
        Serial.print(" delta=");
        Serial.println(delta_vout, 3);
      }
      break;
    
    // ===== FLOAT MODE (Maintain float voltage) =====
    case FLOAT_MODE:
      // Jika daya solar terlalu rendah, matikan
      if (Ppv < MIN_SOL_WATTS) {
        mode = OFF_MODE;
        off_count = OFF_NUM;
        buck_off();
        set_vout(VOUT_START);
        Serial.println("FLOAT_MODE -> OFF (low power)");
      }
      // Jika battery di atas float voltage, matikan buck
      else if (Vbatt > BATT_FLOAT) {
        buck_off();
        set_vout(VOUT_MAX);
      }
      // Jika battery di bawah float voltage, nyalakan buck
      else if (Vbatt < BATT_FLOAT) {
        set_vout(VOUT_MAX);
        buck_on();
        
        // Jika turun cukup jauh, kembali ke bulk
        if (Vbatt < (BATT_FLOAT - FLOAT_HYST)) {
          mode = BULK;
          Serial.println("FLOAT_MODE -> BULK");
        }
      }
      break;
    
    default:
      buck_off();
      mode = OFF_MODE;
      break;
  }
}

void displayTask(void *pvParameters) {
  (void) pvParameters;
  while (1) {
    xSemaphoreTake(dataMutex, portMAX_DELAY);
    float dvpv = Vpv;
    float divp = Ipv;
    float dpvp = Ppv;
    float dvb  = Vbatt;
    float dib  = Ibatt;
    float dpb = Pbatt;
    float dvload = Vload;
    float diload = Iload;
    float dpload = Pload;
    float display_vout_target = vout_target;
    ChargerMode display_mode = mode;
    xSemaphoreGive(dataMutex);

    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SH110X_WHITE);

    // Header
    display.setCursor(0, 0);
    display.print("PV");
    display.setCursor(52, 0);
    display.print("BATT");
    display.setCursor(91, 0);
    display.print("LOAD");

    char buf[32];

    // Voltage row
    display.setCursor(0, 10);
    snprintf(buf, sizeof(buf), "V %.2f", dvpv);
    display.print(buf);
    display.setCursor(52, 10);
    snprintf(buf, sizeof(buf), "%.2f", dvb);
    display.print(buf);
    display.setCursor(91, 10);
    snprintf(buf, sizeof(buf), "%.2f", dvload);
    display.print(buf);

    // Current row
    display.setCursor(0, 20);
    snprintf(buf, sizeof(buf), "I %.2f", fabs(divp));
    display.print(buf);
    display.setCursor(52, 20);
    snprintf(buf, sizeof(buf), "%.2f", fabs(dib));
    display.print(buf);
    display.setCursor(91, 20);
    snprintf(buf, sizeof(buf), "%.2f", fabs(diload));
    display.print(buf);

    // Power row
    display.setCursor(0, 30);
    snprintf(buf, sizeof(buf), "P %.2f", fabs(dpvp));
    display.print(buf);
    display.setCursor(52, 30);
    snprintf(buf, sizeof(buf), "%.2f", fabs(dpb));
    display.print(buf);
    display.setCursor(91, 30);
    snprintf(buf, sizeof(buf), "%.2f", fabs(dpload));
    display.print(buf);

    // Mode display
    display.setCursor(0, 43);
    display.print("MODE: ");
    if (display_mode == ON_MODE) display.print("ON");
    else if (display_mode == BULK) display.print("BULK");
    else if (display_mode == FLOAT_MODE) display.print("FLOAT");
    else display.print("OFF");

    // Vout target
    display.setCursor(0, 53);
    snprintf(buf, sizeof(buf), "Vout: %.2fV", display_vout_target);
    display.print(buf);

    display.display();

    vTaskDelay(pdMS_TO_TICKS(300));
  }
}

void setup() {
  Serial.begin(115200);

  I2C_0.begin(19, 18);
  I2C_1.begin(OLED_SDA, OLED_SCL, 400000);

  pinMode(PIN_BUCK_EN, OUTPUT);
  buck_off();

  dac.begin(0x60, &I2C_0);
  if (!ina_pv.begin(&I2C_0)) {
    Serial.println("INA PV init failed");
  }
  if (!ina_batt.begin(&I2C_0)) {
    Serial.println("INA BATT init failed");
  }
  if (!ina_load.begin(&I2C_0)) {
    Serial.println("INA LOAD init failed");
  }

  display.begin(0x3C, true);
  display.clearDisplay();
  display.setRotation(2);
  display.setTextColor(SH110X_WHITE);
  display.setTextSize(1);

  dataMutex = xSemaphoreCreateMutex();
  if (dataMutex == NULL) {
    Serial.println("Failed to create mutex");
  }

  // Initialize state
  mode = OFF_MODE;
  off_count = OFF_NUM;
  vout_target = VOUT_START;

  xTaskCreatePinnedToCore(displayTask, "Display Task", 4096, NULL, 1, NULL, 1);
  
  Serial.println("MPPT Charge Controller Started");
  Serial.println("Initial State: OFF_MODE");
}

void loop() {
  // Read sensors
  float raw_Vpv   = ina_pv.getBusVoltage_V() + ina_pv.getShuntVoltage_mV()/1000.0f;
  float raw_Ipv   = ina_pv.getCurrent_mA() / 1000.0f;
  float raw_Vbatt = ina_batt.getBusVoltage_V() + ina_batt.getShuntVoltage_mV()/1000.0f;
  float raw_Ibatt = ina_batt.getCurrent_mA() / 1000.0f;
  float raw_Vload = ina_load.getBusVoltage_V() + ina_load.getShuntVoltage_mV()/1000.0f;
  float raw_Iload = ina_load.getCurrent_mA() / 1000.0f;

  // Update shared variables
  xSemaphoreTake(dataMutex, portMAX_DELAY);
  Vpv   = raw_Vpv;
  Ipv   = raw_Ipv;
  Vbatt = raw_Vbatt;
  Ibatt = raw_Ibatt;
  Vload = raw_Vload;
  Iload = raw_Iload;
  Ppv   = Vpv * Ipv;
  Pbatt = Vbatt * Ibatt;
  Pload = Vload * Iload;
  xSemaphoreGive(dataMutex);

  // Run charging state machine
  run_charger();

  // Debug output
  Serial.print("Mode: ");
  if (mode == OFF_MODE) Serial.print("OFF");
  else if (mode == ON_MODE) Serial.print("ON");
  else if (mode == BULK) Serial.print("BULK");
  else if (mode == FLOAT_MODE) Serial.print("FLOAT");
  
  Serial.print(" | Vbatt="); Serial.print(Vbatt, 3);
  Serial.print("V Ibatt="); Serial.print(Ibatt, 3);
  Serial.print("A | Vpv="); Serial.print(Vpv, 3);
  Serial.print("V Ppv="); Serial.print(Ppv, 3);
  Serial.print("W | Vout="); Serial.print(vout_target, 3);
  Serial.print("V | Buck="); Serial.println(digitalRead(PIN_BUCK_EN) ? "OFF" : "ON");

  vTaskDelay(pdMS_TO_TICKS(100));
}