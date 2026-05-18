#include <Arduino.h>
#include <esp_task_wdt.h>
#include <ESPmDNS.h>
#include <EEPROM.h>
#include <WiFiManager.h>
#include <AsyncTCP.h>
#include "ESPAsyncWebServer.h"
#include "WiFi.h"
#include <Wire.h>
#include "SHTSensor.h"
#include "config.h"
#include "CRC.h"
#include "version.h"
#include "drybox_pid.hpp"

WiFiManager wifiManager;
AsyncWebServer server(80);
int WiFi_status = WL_IDLE_STATUS;
// SHTSensor sensor_in(SHTSensor::SHT3X_ALT);   // SK
SHTSensor sensor_in(SHTSensor::SHT3X);   // DryBox
// SHTSensor sensor_in(SHTSensor::SHT2X);          // Generic
SHTSensor sensor_out(SHTSensor::SHTC3);
uint32_t sht_next_sample = 0;
float temperature_in = 0;
float temperature_out = 0;
float temperature_heater = 0;
uint8_t box_status = 0;
unsigned long wifi_tick_previous = 0;
eeprom_data_t eepromData = {0};
uint8_t i2c_device_list[10] = {0};
float humidity_in = 0;
uint8_t humidity_out = 0;
uint8_t fan_duty = 0;

SKDryBox_PID SKDryBox(PWM_CH_HEATER, LED_STATUS_HEATER);

void setup()
{
    // Immediately setup and turn off heater
    pinMode(PIN_HEATER_CTL, OUTPUT);
    pinMode(PIN_FAN_PWM, OUTPUT);
    // Heater PWM -- Make sure heater is initially OFF
    ledcSetup(PWM_CH_HEATER, PWM_FREQ_HEATER, PWM_RESOLUTION);
    ledcAttachPin(PIN_HEATER_CTL, PWM_CH_HEATER);
    // ledcWrite(PWM_CH_HEATER, HEATER_PWM_OFF);
    SKDryBox.TurnOff();

    // Setup LEDs
    pinMode(PIN_LED_RED, OUTPUT);
    pinMode(PIN_LED_GREEN, OUTPUT);
    pinMode(PIN_LED_BLUE, OUTPUT);

    LED_OFF(PIN_LED_RED);
    LED_OFF(PIN_LED_GREEN);
    LED_ON(PIN_LED_BLUE);

    // Configure Serial communication
    Serial.begin(115200);
    delay(2000);
    Serial.setDebugOutput(true);
    Serial.println("Sasa Karanovic's DIY DryBox v2");
    Serial.println("https://sasakaranovic.com");
    Serial.println("Version: " + String(VERSION_MAJOR) + "-" + String(VERSION_MINOR) + "-" + String(VERSION_PATCH) );

    WiFi.mode(WIFI_STA);
    WiFi.setHostname(MDNS_NAME);
    WiFi.setTxPower(WIFI_POWER_8_5dBm);
    int txPower = WiFi.getTxPower();
    Serial.print("TX power: ");
    Serial.println(txPower);

    delay(1000);
    // FAN PW -- Make sure FAN PWM is set to maximum (fan OFF)
    ledcSetup(PWM_CH_FAN, PWM_FREQ_FAN, PWM_RESOLUTION);
    ledcAttachPin(PIN_FAN_PWM, PWM_CH_FAN);
    ledcWrite(PWM_CH_FAN, PWM_MAX_VALUE);

    eeprom_init();
    if (eeprom_load())
    {
        Serial.println("PID values loaded from EEPROM.");
        SKDryBox.SetPID(eepromData.pid_kp, eepromData.pid_ki, eepromData.pid_kd);
    }
    else
    {
        Serial.println("FAILED to load PID values from EEPROM! Using defaults.");
    }

    // Setup WiFi
    bool res;
    res = wifiManager.autoConnect("SK-DryBox");

    wifiManager.setHostname(MDNS_NAME);
    wifiManager.setTitle("DryBox v2 WiFi Setup");
    wifiManager.setConnectRetries(4);

    if(!res) {
        Serial.println("Failed to connect or hit timeout");
        ESP.restart();
    }
    else {
        //if you get here you have connected to the WiFi
        Serial.println("Connected.");
    }

    // Setup WDT
    esp_task_wdt_init(WDT_TIMEOUT, true); //enable panic so ESP32 restarts
    esp_task_wdt_add(NULL); //add current thread to WDT watch

    // Setup temperature and humidity oneWireSensors
    Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
    i2c_scan();
    adc_init();
    sensor_in.init();
    sensor_out.init();
    sensor_in.setAccuracy(SHTSensor::SHT_ACCURACY_MEDIUM);
    sensor_out.setAccuracy(SHTSensor::SHT_ACCURACY_MEDIUM);

    Serial.println("");

    if (!MDNS.begin(MDNS_NAME))
    {
        Serial.println("Error starting mDNS");
    }
    else
    {
        Serial.println((String) "mDNS http://" + MDNS_NAME + ".local");
        MDNS.addService("http", "tcp", 80);
    }

    Serial.print("WiFi IP: ");
    Serial.println(WiFi.localIP());

    setupWebServer();
    server.begin();

    Serial.println("Ready to go.");
    // LED_OFF(PIN_LED_BLUE);
}

//
// 	** Main loop **
//
void loop()
{
    esp_task_wdt_reset();

    // Sample temperature and humidity from all available sensors
    temperature_heater = readHeaterTemperature();

    // Sampling SHT temperature takes long time so we will do it every SHT_SAMPLING_PERIOD miliseconds
    // Also SHT measures IN and OUT ambient temperature which should not be able to make huge jumps
    if(millis() >= sht_next_sample)
    {
        sample_sens_in_and_out();
        sht_next_sample = millis() + SHT_SAMPLING_PERIOD;
    }

    // Run DryBox
    SKDryBox.RecordTemperatures(temperature_in, temperature_heater);
    SKDryBox.PeriodicTick();

    // Check if we have WiFi connection, if not try to reconnect
    check_wifi_connection();
}

void sample_sens_in_and_out(void)
{
    uint8_t tries = I2C_READ_MAX_TRIES;

    // Read internal sensor
    while(tries--)
    {
        if(sensor_in.readSample())
        {
            temperature_in = sensor_in.getTemperature() + eepromData.in_temp_comp;
            humidity_in = sensor_in.getHumidity();
            break;
        }
    }
    if (tries == 0)
    {
        Serial.println("Error reading internal sensor!");
    }

    // Read external sensor
    tries=I2C_READ_MAX_TRIES;
    while(tries--)
    {
        if(sensor_out.readSample())
        {
            temperature_out = sensor_out.getTemperature() + eepromData.out_temp_comp;
            humidity_out = sensor_out.getHumidity();
            break;
        }
    }
    if (tries == 0)
    {
        Serial.println("Error reading external sensor!");
    }
}


void set_fan_duty(uint8_t duty)
{
    if (duty > 100)
    {
        duty = 100;
    }

    fan_duty = duty;
    uint32_t pwm_raw_fan = ((PWM_MAX_VALUE * (100 - duty)) / 100.0);
#if DEF_DEBUG_PWM_VALUES
    Serial.println((String) "Setting fan to " + pwm_raw_fan);
#endif
    ledcWrite(PWM_CH_FAN, pwm_raw_fan);
}

void check_wifi_connection(void)
{
    unsigned long currentMillis = millis();

    // Check WiFi status every WIFI_CHECK_CONNECTION_MS miliseconds
    if ((currentMillis - wifi_tick_previous) >= WIFI_CHECK_CONNECTION_MS)
    {
        if (WiFi.status() == WL_CONNECTED)
        {
            LED_ON(LED_STATUS_WIFI);
            LED_OFF(PIN_LED_BLUE);
        }
        else
        {
            LED_OFF(LED_STATUS_WIFI);
            LED_ON(PIN_LED_BLUE);
            Serial.println("Reconnecting to WiFi...");
            WiFi.reconnect();
        }

        wifi_tick_previous = currentMillis;
    }
}


void i2c_scan(void)
{
    byte error, address;
    int nDevices;

    Serial.println("Scanning...");

    nDevices = 0;
    for(address = 1; address < 127; address++ )
    {
        // The i2c_scanner uses the return value of
        // the Write.endTransmisstion to see if
        // a device did acknowledge to the address.
        Wire.beginTransmission(address);
        error = Wire.endTransmission();

        if (error == 0)
        {
            Serial.print("I2C device found at address 0x");
            if (address<16)
            {
                Serial.print("0");
            }
            Serial.print(address,HEX);
            Serial.println("  !");

            i2c_device_list[nDevices++] = address;
        }
        else if (error==4)
        {
            Serial.print("Unknown error at address 0x");
            if (address<16)
            {
                Serial.print("0");
            }
            Serial.println(address,HEX);
        }
    }
    if (nDevices == 0)
    {
        Serial.println("No I2C devices found\n");
    }
    else
    {
        Serial.println("done\n");
    }
}


bool update_pid_coefficients(uint32_t p, uint32_t i, uint32_t d)
{
    if(SKDryBox.SetPID(p, i, d))
    {
        eepromData.pid_kp = p;
        eepromData.pid_ki = i;
        eepromData.pid_kd = d;
        eeprom_save();
        return true;
    }
    return false;
}
