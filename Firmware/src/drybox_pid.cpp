#include <Arduino.h>
#include <esp_task_wdt.h>
#include "config.h"
#include "drybox_pid.hpp"

SKDryBox_PID::SKDryBox_PID(int HeaterCH, int HeaterLED)
{
    _PWM_CH_Heater = HeaterCH;
    _HeaterLED = HeaterLED;
    PID_VAR_KP = PID_DEFAULT_KP;
    PID_VAR_KI = PID_DEFAULT_KI;
    PID_VAR_KD = PID_DEFAULT_KD;
}


void SKDryBox_PID::_safety_tick(void)
{
    /*
    This function will perform various 'safety checks' in firmware.
    Here we will only check if we have a reason to believe something is 'wrong' and
    we should disable the drybox.
    To be on the safe side we will act even on the occasional potential 'false positive' event
    if it means we don't have a 'false negative'.

    Mainly we are focused on when to turn the heater off and disable dry-box to:
    - Avoid overheating/fire
    - Avoid damage
    - Flag misconfiguration or faulty equipment

    ## 1: DryBox has been ON for X minute(s) but the heater has not yet reached max temperature.
    Inside target temperature has _never_ been reached AND
    SAFETY_HEATER_REACH_MAX_TEMP_PERIOD milliseconds has passed since drybox has been turned on
    and the heater has not yet reached the heater (max temperature - SAFETY_HEATER_REACH_MAX_TEMP_TOLERANCE).
    - We assume temperature probe might be faulty, disconnected or not attached to the heater

    ## 2: Heater temperature has not increased by a minimum expected amount after x minutes has passed.
    Inside target temperature has _never_ been reached AND
    SAFETY_HEATER_MIN_TEMP_INCREASE_PERIOD milliseconds has passed since drybox has been turned on
    and the heater temperature has not increased by SAFETY_HEATER_MIN_TEMP_INCREASE

    ## 3: Heater temperature has over-shot the target maximum/limit temperature by x degrees.
    If heater temperature has over-shot by SAFETY_HEATER_OVERSHOOT_LIMIT or more

    ## 4: Heater has been running with high PWM or more for X minute(s) but the heater temperature has not increased.
    If the heater PWM value has been _continuously_ over SAFETY_HEATER_HIGH_PWM_THRESHOLD for more than
    a SAFETY_HEATER_HIGH_PWM_PERIOD milliseconds, and the heater temperature is
    below SAFETY_HEATER_HIGH_PWM_TEMP_INCREASE_THRESHOLD and the heater temperature has not increased by
    at least SAFETY_HEATER_HIGH_PWM_TEMP_INCREASE degrees.

    */

    // ##0: General one-off housekeeping
    // If ever heater temperature is less than 0 degrees, we can assume something is wrong
    // This is only if dry box heater is turned on
    if(temperature_heater < SAFETY_HEATER_DISCONNECTED_TEMPERATURE)
    {
        Serial.println("SAFETY PANIC: #0 Heater temperature is abnormal!");
        this->_panic_disable_drybox();
    }

    // Track if we ever reached target IN temperature
    if ( (!sf_TargetInTemperatureWasReached) &&
        (temperature_in >= (target_temperature_in-SAFETY_INSIDE_TEMPERATURE_REACHED_TOLERANCE)))
    {
        sf_TargetInTemperatureWasReached = true;
        Serial.println("NOTE: Target IN temperature has been approached.");
    }

    // Track if we ever reached max heater temperature limit
    if ( (!sf_HeaterMaxTemperatureReached) &&
        (temperature_heater >= (max_temperature_heater-SAFETY_HEATER_REACH_MAX_TEMP_TOLERANCE)))
    {
        sf_HeaterMaxTemperatureReached = true;
        Serial.println("NOTE: Heater max temperature has been approached.");
    }

    // Heater temperature has increased since start
    if( (!sf_HeaterHasWarmedUp) &&
       (temperature_heater >= (sf_HeaterStartTemperature+SAFETY_HEATER_MIN_TEMP_INCREASE)))
    {
        sf_HeaterHasWarmedUp = true;
        Serial.println("NOTE: Heater temperature has increased since start.");
    }

    // ##1: DryBox has been ON for X minute(s) but the heater has not yet reached max temperature.
    // (Except for a case when target IN temperature has already been reached because)
    if(!sf_TargetInTemperatureWasReached && !sf_HeaterMaxTemperatureReached)
    {
        if (millis() >= (sf_StartTime + SAFETY_HEATER_REACH_MAX_TEMP_PERIOD))
        {
            Serial.println("SAFETY PANIC: #1 Heater failed to reach max temperature!");
            this->_panic_disable_drybox();
        }
    }

    // ## 2: Heater temperature has not increased by a minimum amount after x minutes has passed.
    if(!sf_HeaterHasWarmedUp)
    {
        if (millis() >= (sf_StartTime+SAFETY_HEATER_MIN_TEMP_INCREASE_PERIOD))
        {
            Serial.println("SAFETY PANIC: #2 Heater failed to increase temperature!");
            this->_panic_disable_drybox();
        }
    }

    // ## 3: Heater temperature has over-shot the target maximum/limit temperature by x degrees.
    if (temperature_heater >= (max_temperature_heater + SAFETY_HEATER_OVERSHOOT_LIMIT))
    {
        Serial.println("SAFETY PANIC: #3 Temperature over-shot!");
        this->_panic_disable_drybox();
    }

    // ## 4: Heater has been running with high PWM for more for X minute(s) but the heater temperature has not increased.
    if ((sf_HighPWMIsActive) && (millis() >= (sf_HighPWMStartTime+SAFETY_HEATER_HIGH_PWM_PERIOD)))
    {
        // Only expect heater temperature to rise quickly at 100% PWM if we are below SAFETY_HEATER_HIGH_PWM_TEMP_INCREASE_THRESHOLD temperature
        if(temperature_heater < SAFETY_HEATER_HIGH_PWM_TEMP_INCREASE_THRESHOLD)
        {
            if(temperature_heater < (sf_HighPWMHeaterStartTemp + SAFETY_HEATER_HIGH_PWM_TEMP_INCREASE))
            {
                Serial.println("SAFETY PANIC: #4 Heater running at high PWM but temperature not increasing!");
                this->_panic_disable_drybox();
            }
        }
    }
}

void SKDryBox_PID::TurnOn()
{
    // We don't start if heater temperature is below SAFETY_HEATER_MIN_START_TEMPERATURE
    if(temperature_heater <= SAFETY_HEATER_MIN_START_TEMPERATURE)
    {
        Serial.println("SAFETY: Heater temperature is abnormal!!!");
        Serial.println("SAFETY: DryBox will NOT turn on!");
        return;
    }

    // Update safety values if we just started
    if(!_drybox_is_on)
    {
        sf_StartTime = millis();
        sf_HeaterStartTemperature = temperature_heater;
        _drybox_is_on = true;
        LED_ON(_HeaterLED);
        Serial.println("DryBox heater on");
    }
    else
    {
        Serial.println("DryBox updated");
    }

};

void SKDryBox_PID::TurnOff()
{
    this->_set_heater_pwm(HEATER_PWM_OFF);
    this->SetTargetInTemperature(0);
    this->SetMaxHeaterTemperature(0);
    this->_reset_safety_variables();
    _drybox_is_on = false;
    LED_OFF(_HeaterLED);
    Serial.println("DryBox heater off");
};

void SKDryBox_PID::_reset_safety_variables(void)
{
    uint32_t sf_StartTime = 0;
    bool sf_HeaterMaxTemperatureReached = false;
    bool sf_TargetInTemperatureWasReached = false;
    bool sf_HeaterHasWarmedUp = false;
    float sf_HeaterStartTemperature = 0;
    bool sf_HighPWMIsActive = false;
    uint32_t sf_HighPWMStartTime = 0;
    float sf_HighPWMHeaterStartTemp = 0;
}

void SKDryBox_PID::_panic_disable_drybox(void)
{
    this->_set_heater_pwm(HEATER_PWM_OFF);
    this->SetTargetInTemperature(0);
    this->SetMaxHeaterTemperature(0);
    _drybox_is_on = false;

    LED_ALL_OFF();
    while(1)
    {
        esp_task_wdt_reset();
        digitalWrite(_HeaterLED, LOW);
        delay(100);
        digitalWrite(_HeaterLED, HIGH);
        delay(100);
    }
}

bool SKDryBox_PID::RecordTemperatures(float in, float heater)
{
    // Debug
    #if DEF_DEBUG_HETER_SAMPLES
        Serial.println((String)in + "\t" + heater + "\t" +
                       target_temperature_in);
    #endif

    if (_ready_for_recalc)
    {
        Serial.println("Record temp was called while recalc was pending! Ignoring record temp request.");
        return false;
    }

    // Update 'current' values
    temperature_in = in;
    temperature_heater = heater;

    // Log 'historic' values
    temperature_samples_in[ts_pos] = in;
    temperature_samples_heater[ts_pos] = heater;

    if (ts_pos == 0)
    {
        // Record milliseconds of our first sample
        pid_first_millis = millis();
    }

    ts_pos++;

    if (ts_pos >= PID_SAMPLES)
    {
        pid_last_millis = millis();
        ts_pos = 0;
        _ready_for_recalc = true;
        return true;
    }

    return false;
}

bool SKDryBox_PID::SetTargetInTemperature(float val)
{
    target_temperature_in = val;
    return true;
}

bool SKDryBox_PID::SetMaxHeaterTemperature(float val)
{
    max_temperature_heater = val;
    return true;
}

bool SKDryBox_PID::SetPID(uint32_t kp, uint32_t ki, uint32_t kd)
{
    if( (kp<PID_MIN_VALUE) || (kp>PID_MAX_VALUE) ||
        (ki<PID_MIN_VALUE) || (ki>PID_MAX_VALUE) ||
        (kd<PID_MIN_VALUE) || (kd>PID_MAX_VALUE) )
    {
        Serial.println("Invalid new PID values. Aborting.");
        return false;
    }

    PID_VAR_KP = kp;
    PID_VAR_KI = ki;
    PID_VAR_KD = kd;

#if DEF_DEBUG_PID
    Serial.println((String) "PID P:" + PID_VAR_KP);
    Serial.println((String) "PID I:" + PID_VAR_KI);
    Serial.println((String) "PID D:" + PID_VAR_KD);
#endif

    return true;
}

void SKDryBox_PID::PeriodicTick(void)
{
    // If DryBox is off.. just abort, we don't have anything to do.
    if (!_drybox_is_on)
    {
        _ready_for_recalc = false;
        return;
    }

    // First run safety check
    this->_safety_tick();

    // If we have enough samples for PWM recalc
    if(_ready_for_recalc)
    {
        this->_heater_recalc_pwm();
        _ready_for_recalc = false;
    }
}

// --- Private functions
void SKDryBox_PID::_set_heater_pwm(uint32_t pwm)
{
    if (pwm > PWM_MAX_VALUE)
    {
        pwm = PWM_MAX_VALUE;
    }

    // Mark HighPWM event
    if (pwm >= SAFETY_HEATER_HIGH_PWM_THRESHOLD)
    {
        // Don't re-activate if already active
        if (!sf_HighPWMIsActive)
        {
            sf_HighPWMIsActive = true;
            sf_HighPWMStartTime = millis();
            sf_HighPWMHeaterStartTemp = temperature_heater;
            // Serial.println("HighPWM ON");
        }
    }
    // Otherwise clear HighPWM event
    else
    {
        // Serial.println("HighPWM OFF");
        sf_HighPWMIsActive = false;
    }

#if PWM_HEATER_INVERT_VALUES
    pwm = PWM_MAX_VALUE - pwm; // Driver signal is inverted
#endif

    heater_power = 100 - ((float)pwm /  (float)PWM_MAX_VALUE) * 100.0;

#if DEF_DEBUG_PWM_VALUES
    Serial.println((String) "set_heater_pwm: " + pwm + "/" + PWM_MAX_VALUE);
#endif
    ledcWrite(_PWM_CH_Heater, pwm);
}

void SKDryBox_PID::_heater_recalc_pwm(void)
{
    // We are using a simple PID-like control loop to calculate PWM value for a
    // heater Heater is heating up our box to a target temperature and keeping
    // it steady after/if that temperature is reached. At the same time we have
    // to ensure heater does not go beyond our "safe" temperature and start
    // damaging itself/fillament/cables/enclosure etc.
    //
    // As a simple solution, we will use the following flow
    // 1. Check if heater temperature is higher or equal to the maximum set
    // heater temperature
    //      - if True, use heater max temperature as the target for our PID
    // controller
    //      - if False, use enclosure maximum temperature as the target for
    // our PID controller

    float average = 0;
    float pid_del_p;
    float pid_del_i;
    float pid_del_d;
    int32_t pid_val_p;
    int32_t pid_val_i;
    int32_t pid_val_d;
    int32_t calc_pwm;
    int32_t pwm_val;
    float pid_target_temperature = 0.0;
    float pid_temperature = 0.0;
    float pid_temperature_previous = 0.0;
    unsigned long pid_time_diff;

    // Make sure values are valid
    if (isnan(temperature_heater))
    {
        Serial.println("Invalid temperature values");
        Serial.println((String) "temp_heater:" + temperature_heater);
        Serial.println((String) "target_temperature_in:" +
                       target_temperature_in);
        this->_set_heater_pwm(HEATER_PWM_OFF);
        return;
    }

    // Inside temperature has NOT reached the target temperature
    // However, heater temperature is approaching it's maximum allowed
    // temperature. Then, regulate heater max temperature
    if ((temperature_heater >= (max_temperature_heater - PID_TEMP_PROXIMITY)) &&
        (temperature_in < target_temperature_in))
    {
        // Serial.println("Using HEATER temperature as the limit.");
        for (uint8_t i = 0; i < PID_SAMPLES; i++)
        {
            average += temperature_samples_heater[i];
        }
        average = average / PID_SAMPLES;

        pid_target_temperature = max_temperature_heater;
        pid_temperature = temperature_heater;
        // pid_temperature_previous = temperature_samples_heater[PID_SAMPLES - 1]; // This should be index 0??
        pid_temperature_previous = temperature_samples_heater[0];
    }
    // Heater is not close to it's maximum allowed temperature
    // Or, inside temperature has already reached the target value
    else
    {
        // Serial.println("Using IN temperature as the limit.");
        for (uint8_t i = 0; i < PID_SAMPLES; i++)
        {
            average += temperature_samples_in[i];
        }
        average = average / PID_SAMPLES;

        pid_target_temperature = target_temperature_in;
        pid_temperature = temperature_in;
        // pid_temperature_previous = temperature_samples_in[PID_SAMPLES - 1]; // This should be index 0??
        pid_temperature_previous = temperature_samples_in[0];
    }

    // P
    pid_del_p = pid_target_temperature - pid_temperature;
    pid_val_p = (int32_t)((float)(pid_del_p)*PID_VAR_KP);

    // I
    pid_del_i = pid_target_temperature - average;
    pid_val_i = (int32_t)((float)(pid_del_i)*PID_VAR_KI);

    // D
    pid_del_d = pid_temperature_previous - pid_temperature;
    pid_time_diff = pid_last_millis - pid_first_millis;
    if (pid_time_diff > 0)
    {
        float time_elapsed = pid_time_diff / 1000.f;
        float fval = 0.0;
        fval = (pid_del_d / time_elapsed) * (float)PID_VAR_KD;
        pid_val_d = (int32_t)fval;
    }
    else
    {
        pid_val_d = 0;
    }

    // P + I + D
    pwm_val = pid_val_p + pid_val_i + pid_val_d;
    calc_pwm = pwm_val;

    if (pwm_val > PWM_MAX_VALUE)
    {
        pwm_val = PWM_MAX_VALUE;
    }
    else if (pwm_val < 0)
    {
        pwm_val = 0;
    }


    // Serial debug
#if DEF_DEBUG_PID
    if (millis() >= pid_debug_next)
    {
        Serial.printf("Delta     P: %4.4f    I: %4.4f    D: %4.4f    T:%dms\r\n",
                      pid_del_p, pid_del_i, pid_del_d, pid_last_millis - pid_first_millis);

        Serial.printf("PWM Val   P: %4ld    I: %4ld    D:%4ld\r\n",
                      pid_val_p, pid_val_i, pid_val_d);

        Serial.printf("PWM        : %4d\r\n\r\n",
                      pwm_val);
        pid_debug_next = millis() + 500;
    }
#endif

    // Finally update the heater
    this->_set_heater_pwm(pwm_val);
}
