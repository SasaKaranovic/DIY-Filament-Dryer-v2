#ifndef _DIY_DRYBOX_CFG_H_
#define _DIY_DRYBOX_CFG_H_
// clang-format off
#define MDNS_NAME                   "sk-drybox"
#define PIN_HEATER_CTL              4
#define PIN_FAN_PWM                 5
#define PIN_FAN_TACHO
#define PIN_LED_RED                 10
#define PIN_LED_GREEN               7
#define PIN_LED_BLUE                6
#define PIN_I2C_SDA                 0
#define PIN_I2C_SCL                 3
#define PIN_ENCL_I2C_CLK            0
#define PIN_ENCL_I2C_SDA            1
#define I2C_ADDR_SENSOR_EXTERNAL    0x70
#define I2C_ADDR_SENSOR_INTERNAL    0x40
#define I2C_ADDR_ADC                0x4D
#define I2C_READ_MAX_TRIES          2
#define ADC_HEATER_SAMPLES          10
#define ADC_MAX_SAMPLES             64
#define ADC_VDD                     3.3
#define NTC_RESISTANCE              10000
#define NTC_BETA                    4150
#define NTC_ROOM_TEMPERATURE        25
#define NTC_R1_VALUE                100000
#define SHT_SAMPLING_PERIOD         3000

#ifdef ADC_CHIP_IS_MCP3221
    #define ADC_MAX_VAUE            2048
#else
    #define ADC_MAX_VAUE            1024
#endif

#define LED_ON(x)                   do{digitalWrite(x, LOW);}while(0)
#define LED_OFF(x)                  do{digitalWrite(x, HIGH);}while(0)

#define LED_ALL_OFF()               do{digitalWrite(PIN_LED_RED, HIGH);\
                                        digitalWrite(PIN_LED_GREEN, HIGH);\
                                        digitalWrite(PIN_LED_BLUE, HIGH); }while(0)
#define LED_ALL_ON()                do{digitalWrite(PIN_LED_RED, LOW);\
                                        digitalWrite(PIN_LED_GREEN, LOW);\
                                        digitalWrite(PIN_LED_BLUE, LOW); }while(0)
#define LED_STATUS_WIFI             PIN_LED_GREEN
#define LED_STATUS_HEATER           PIN_LED_RED
#define PID_SAMPLES                 100
#define PID_TEMP_PROXIMITY          5
#define PID_DEFAULT_KP              92
#define PID_DEFAULT_KI              81
#define PID_DEFAULT_KD              50
#define PID_MIN_VALUE               0
#define PID_MAX_VALUE               1000

#define PWM_HEATER_INVERT_VALUES    1
#define PWM_FREQ_HEATER             500
#define PWM_FREQ_FAN                25000
#define PWM_FREQ_LED                25000
#define PWM_RESOLUTION              10
#define PWM_MAX_VALUE               1024L
#define HEATER_PWM_OFF              0
#define PWM_CH_HEATER               0
#define PWM_CH_FAN                  2
#define PWM_CH_LED_RED              3
#define PWM_CH_LED_GREEN            4
#define PWM_CH_LED_BLUE             5
#define TEMPERATURE_PRECISION       10
#define LIMIT_TEMP_IN_MIN           20
#define LIMIT_TEMP_IN_MAX           70
#define LIMIT_TEMP_HEATER_MIN       20
#define LIMIT_TEMP_HEATER_MAX       75
#define LIMIT_FAN_SPEED_MIN         0
#define LIMIT_FAN_SPEED_MAX         100
#define WDT_TIMEOUT                 5
#define WIFI_CHECK_CONNECTION_MS    10000

#define DEF_DEBUG_CALIBRATE_ADC     0
#define DEF_DEBUG_PID               1
#define DEF_DEBUG_HETER_SAMPLES     0
#define DEF_DEBUG_SENSOR_SAMPLES    0
#define DEF_DEBUG_PWM_VALUES        0

typedef struct eeprom_data
{
    uint32_t pid_kp;
    uint32_t pid_ki;
    uint32_t pid_kd;
    float out_temp_comp;
    float in_temp_comp;
    uint32_t checksum;
} eeprom_data_t;


// --- Safety features ---
// Do not modify unless you understand what impact your changes will have
#define SAFETY_HEATER_REACH_MAX_TEMP_PERIOD             1800000   // 30 minutes
#define SAFETY_HEATER_REACH_MAX_TEMP_TOLERANCE          5
#define SAFETY_HEATER_MIN_TEMP_INCREASE_PERIOD          60000   // 1 minute
#define SAFETY_HEATER_MIN_TEMP_INCREASE                 2
#define SAFETY_HEATER_OVERSHOOT_LIMIT                   10
#define SAFETY_INSIDE_TEMPERATURE_REACHED_TOLERANCE     5
#define SAFETY_HEATER_HIGH_PWM_THRESHOLD                922 // ~90% of 1024 (PWM_MAX_VALUE)
#define SAFETY_HEATER_HIGH_PWM_PERIOD                   90000  // 1 minute
#define SAFETY_HEATER_HIGH_PWM_TEMP_INCREASE            3
#define SAFETY_HEATER_HIGH_PWM_TEMP_INCREASE_THRESHOLD  35
#define SAFETY_HEATER_MIN_START_TEMPERATURE             5
#define SAFETY_HEATER_DISCONNECTED_TEMPERATURE          -5

// clang-format on
#endif
