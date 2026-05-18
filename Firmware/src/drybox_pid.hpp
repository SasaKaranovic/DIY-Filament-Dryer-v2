#ifndef __SK_DRYBOX_INC_HPP__
#define __SK_DRYBOX_INC_HPP__

/*
    Sasa Karanovic's DryBox Class
    Simple abstraction for DryBox functions.
    This class allows us to keep main PID logic and rest of the code separated.
    Hopefully this makes editing and reviewing the 'main' portion of the code easier.

    Before running the class we need to (unless we are OK with default values):
    -> Set PID values
    -> Set target inside temperature
    -> Set maximum heater temperature

    This class expects to periodically:
    -> Get called to receive heater and 'inside' temperature
        -> RecordInTemperature and RecordHeaterTemperature

    -> Run the PID and update the heater PWM output
        -> PeriodicTick
*/
class SKDryBox_PID {
    public:
        SKDryBox_PID(int HeaterCH, int HeaterLED);
        bool RecordTemperatures(float in, float heater);
        void TurnOn(void);
        void TurnOff(void);
        bool SetTargetInTemperature(float val);
        bool SetMaxHeaterTemperature(float val);
        bool SetPID(uint32_t kp, uint32_t ki, uint32_t kd);
        void PeriodicTick(void);
        bool isDryBoxOn(void) { return _drybox_is_on; }
        uint8_t GetHeaterPower(void) { return heater_power; };
        float GetInTemperature(void) { return temperature_in; };
        float GetTargetTemperatureIn(void) { return target_temperature_in; };
        float GetHeaterTemperature(void) { return temperature_heater; };
        float GetHeaterMaxTemperature(void) { return max_temperature_heater; };
        uint32_t GetPID_KP(void) { return PID_VAR_KP; }
        uint32_t GetPID_KI(void) { return PID_VAR_KI; }
        uint32_t GetPID_KD(void) { return PID_VAR_KD; }

    private:
        int _PWM_CH_Heater;
        int _HeaterLED;
        bool _drybox_is_on = false;
        bool _ready_for_recalc = false;
        float temperature_samples_in[PID_SAMPLES] = {0};
        float temperature_samples_heater[PID_SAMPLES] = {0};
        uint8_t ts_pos = 0;
        float target_temperature_in = 25.0;
        float max_temperature_heater = 55.0;
        float temperature_in = 0;
        float temperature_heater = 0;
        uint8_t heater_power = 0;
        unsigned long pid_first_millis = 0;
        unsigned long pid_last_millis = 0;
        unsigned long pid_debug_next = 0;
        uint32_t PID_VAR_KP = PID_DEFAULT_KP;
        uint32_t PID_VAR_KI = PID_DEFAULT_KI;
        uint32_t PID_VAR_KD = PID_DEFAULT_KD;

        uint32_t sf_StartTime = 0;
        bool sf_HeaterMaxTemperatureReached = false;
        bool sf_TargetInTemperatureWasReached = false;
        bool sf_HeaterHasWarmedUp = false;
        float sf_HeaterStartTemperature = 0;
        bool sf_HighPWMIsActive = false;
        uint32_t sf_HighPWMStartTime = 0;
        float sf_HighPWMHeaterStartTemp = 0;

        void _reset_safety_variables(void);
        void _panic_disable_drybox(void);
        void _set_heater_pwm(uint32_t pwm);
        void _safety_tick(void);
        void _heater_recalc_pwm(void);

};

#endif
