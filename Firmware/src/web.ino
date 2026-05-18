// Helper function that allows us to replace template variable in .html file
// with a value from our code.
const String template_const_processor(const String& var)
{
    if (var == "BUILD_DATE")
    {
        return String(__DATE__);

    }
    else if (var == "BUILD_TIME")
    {
        return String(__TIME__);

    }
    else if (var == "DEVICE_NAME")
    {
        return String(MDNS_NAME);

    }
    else if (var == "STATUS")
    {
        return String(box_status);
    }
    else if (var == "TEMP_IN")
    {
        return String((int)SKDryBox.GetInTemperature());
    }
    else if (var == "TEMP_OUT")
    {
        return String((int)temperature_out);
    }
    else if (var == "HUMIDITY_IN")
    {
        return String((int)humidity_in);
    }
    else if (var == "HUMIDITY_OUT")
    {
        return String((int)humidity_out);
    }
    else if (var == "HEATER_TEMPERATURE")
    {
        return String((int)SKDryBox.GetHeaterTemperature());
    }
    else if (var == "TARGET_HEATER_TEMPERATURE")
    {
        return String((int)SKDryBox.GetHeaterMaxTemperature());
    }
    else if (var == "TARGET_INSIDE_TEMPERATURE")
    {
        return String((int)SKDryBox.GetTargetTemperatureIn());
    }
    else if (var == "FAN_POWER")
    {
        return String(fan_duty);
    }
    else if (var == "HEATER_POWER")
    {
        return String(SKDryBox.GetHeaterPower());
    }
    // PID values
    else if (var == "PID_KP")
    {
        return String(SKDryBox.GetPID_KP());
    }
    else if (var == "PID_KI")
    {
        return String(SKDryBox.GetPID_KI());
    }
    else if (var == "PID_KD")
    {
        return String(SKDryBox.GetPID_KD());
    }
    else if (var == "PWM_HEATER_INVERT_VALUES")
    {
        return String(PWM_HEATER_INVERT_VALUES);
    }
    else if (var == "PWM_FREQ_HEATER")
    {
        return String(PWM_FREQ_HEATER);
    }
    else if (var == "PWM_FREQ_FAN")
    {
        return String(PWM_FREQ_FAN);
    }
    else if (var == "PWM_MAX_VALUE")
    {
        return String(PWM_MAX_VALUE);
    }
    else if (var == "ADC_HEATER_SAMPLES")
    {
        return String(ADC_HEATER_SAMPLES);
    }
    else if (var == "PWM_CH_HEATER")
    {
        return String(PWM_CH_HEATER);
    }
    else if (var == "PWM_CH_FAN")
    {
        return String(PWM_CH_FAN);
    }
    else if (var == "LIMIT_TEMP_IN_MAX")
    {
        return String(LIMIT_TEMP_IN_MAX);
    }
    else if (var == "LIMIT_TEMP_HEATER_MAX")
    {
        return String(LIMIT_TEMP_HEATER_MAX);
    }
    else if (var == "ADC_MAX_VAUE")
    {
        return String(ADC_MAX_VAUE);
    }
    else if (var == "WIFI_CHECK_CONNECTION_MS")
    {
        return String(WIFI_CHECK_CONNECTION_MS);
    }
    else if (var == "ADC_CHIP")
    {
        return adc_get_chip();
    }
    else if (var == "NTC_RESISTANCE")
    {
        return String(NTC_RESISTANCE);
    }
    else if (var == "NTC_BETA")
    {
        return String(NTC_BETA);
    }
    else if (var == "NTC_R1_VALUE")
    {
        return String(NTC_R1_VALUE);
    }
    else if (var == "ADC_MAX_SAMPLES")
    {
        return String(ADC_MAX_SAMPLES);
    }
    else if (var == "PID_MIN_VALUE")
    {
        return String(PID_MIN_VALUE);
    }
    else if (var == "PID_MAX_VALUE")
    {
        return String(PID_MAX_VALUE);
    }
    else if (var == "DEF_DEBUG_PID")
    {
        return String(DEF_DEBUG_PID);
    }
    else if (var == "BUILD_TIME")
    {
        return String(__TIME__);
    }
    else if (var == "BUILD_DATE")
    {
        return String(__DATE__);
    }
    else if (var == "VERSION_MAJOR")
    {
        return String(VERSION_MAJOR);
    }
    else if (var == "VERSION_MINOR")
    {
        return String(VERSION_MINOR);
    }
    else if (var == "VERSION_PATCH")
    {
        return String(VERSION_PATCH);
    }
    else if (var == "COMPENSATE_TEMP_IN")
    {
        return String(eepromData.in_temp_comp);
    }
    else if (var == "COMPENSATE_TEMP_OUT")
    {
        return String(eepromData.out_temp_comp);
    }
    else if(var == "I2C_DEVICE_LIST")
    {
        char buff[50] = {0};
        int len;
        len = snprintf(buff, 400,
                     "0x%02X 0x%02X 0x%02X 0x%02X 0x%02X",
                     i2c_device_list[0],
                     i2c_device_list[1],
                     i2c_device_list[2],
                     i2c_device_list[3],
                     i2c_device_list[4]);
        return String(buff);
    }
    else if(var == "FW_INT_TEMP_LIB_STYPE")
    {
        uint8_t sht_type = sensor_in.getSensorType();
        switch(sht_type)
        {
            case 0:
                return String("AUTO_DETECT");
            break;

            case 1:
                return String("SHT3X");
            break;

            case 2:
                return String("SHT85");
            break;

            case 3:
                return String("SHT3X_ALT");
            break;

            case 4:
                return String("SHTC1");
            break;

            case 5:
                return String("SHTC3");
            break;

            case 6:
                return String("SHTW1");
            break;

            case 7:
                return String("SHTW2");
            break;

            case 8:
                return String("SHT4X");
            break;

            case 9:
                return String("SHT2X");
            break;
        }
    }
    else if(var == "BUILD_HASH")
    {
        return String(GITH_SHORT_HASH);
    }


    Serial.print("Unknown template variable: ");
    Serial.println(var);
    return String("__MISSING_VAR__");
}

void setupWebServer(void)
{
    server.onNotFound([](AsyncWebServerRequest *request) {
        Serial.print("404: ");
        Serial.println(request->url());
        request->send(404);
    });

    server_init_handlers();

    server.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
    {
        request->redirect("/index.html");
    });

    // Get dry box status
    server.on("/api/v0/status", HTTP_GET, [](AsyncWebServerRequest *request) {
        char buff[400] = {0};
        int len;
        len =
            snprintf(buff, 400,
                     "{\"status\":%d,\"target_temp_in\":%4.2f,"
                     "\"max_temp_heater\":%4.2f,"
                     "\"temp_in\":%4.2f,\"temp_heater\":%4.2f,\"humid_in\":%4.2f,"
                     "\"fan_speed\":%d,\"temp_out\":%4.2f,\"humid_out\":%d,\"heater_power\":%d}",
                     SKDryBox.isDryBoxOn(),
                     SKDryBox.GetTargetTemperatureIn(), SKDryBox.GetHeaterMaxTemperature(),
                     SKDryBox.GetInTemperature(), SKDryBox.GetHeaterTemperature(), humidity_in, fan_duty,
                     temperature_out, humidity_out, SKDryBox.GetHeaterPower());

        if (len)
        {
            request->send(200, "text/plain", buff);
        }
        else
        {
            request->send(500, "text/plain",
                          "{\"status\": \"Internal server error\"}");
        }
    });

    // Get dry box status
    server.on("/api/v0/wifi_info", HTTP_GET, [](AsyncWebServerRequest *request) {
        char buff[400] = {0};
        int len;
        len = snprintf(buff, 400, "{\"status\":\"ok\", \"SSID\":\"%s\", \"RSSI\":\"%4d\", \"CH\":\"%2d\"  }", WiFi.SSID().c_str(), WiFi.RSSI(), WiFi.channel());
    });

    // Turn OFF dry box
    server.on("/api/v0/turn_off", HTTP_GET, [](AsyncWebServerRequest *request) {
        box_status = 0;
        SKDryBox.TurnOff();
        set_fan_duty(0);
        request->send(200, "text/plain", "{\"status\": \"OK\"}");
    });

    // Turn ON dry box and set target temperature, max heater temperature and fan speed
    server.on("/api/v0/turn_on", HTTP_GET, [](AsyncWebServerRequest *request) {
        // Check if temperature, heater temperature and fan speed arguments are present
        if (request->hasParam("temperature") && request->hasParam("heater") &&
            request->hasParam("fanspeed"))
        {
            String str_temperature;
            String str_heater;
            String str_fanspeed;
            int32_t temperature = 0;
            int32_t heater = 0;
            int32_t fanspeed = 0;

            str_temperature = request->getParam("temperature")->value();
            temperature = str_temperature.toInt();

            str_heater = request->getParam("heater")->value();
            heater = str_heater.toInt();

            str_fanspeed = request->getParam("fanspeed")->value();
            fanspeed = str_fanspeed.toInt();

#if DEF_DEUG_WEB_API
            Serial.println((String) "Target temp: " + temperature +
                           "C Heater: " + heater + "C Fan Speed: " + fanspeed);
#endif

            // Check drybox temperature and heater temperature limit
            if ( (temperature <= LIMIT_TEMP_IN_MAX) && (heater <= LIMIT_TEMP_HEATER_MAX) )
            {
                SKDryBox.SetTargetInTemperature(temperature);
                SKDryBox.SetMaxHeaterTemperature(heater);
                SKDryBox.TurnOn();
                set_fan_duty(fanspeed);
                box_status = 1;
                request->send(200, "text/plain", "{\"status\": \"OK\"}");
                return;
            }
            // If either of them are out of range, return bad request status
            else
            {
                request->send(400, "text/plain", "{\"status\": \"Bad request. Limit error!\"}");
                return;
            }

        }
        // Not all arguments are present in the request
        else
        {
            request->send(400, "text/plain", "{\"status\": \"Bad request\"}");
            return;
        }
    });


    // Set PID parameters
    server.on("/api/v0/pid/set", HTTP_GET, [](AsyncWebServerRequest *request) {
        // Check if temperature, heater temperature and fan speed arguments are present
        if (request->hasParam("p") && request->hasParam("i") &&
            request->hasParam("d"))
        {
            String str_kp;
            String str_ki;
            String str_kd;
            int32_t kp = 0;
            int32_t ki = 0;
            int32_t kd = 0;

            str_kp = request->getParam("p")->value();
            kp = str_kp.toInt();

            str_ki = request->getParam("i")->value();
            ki = str_ki.toInt();

            str_kd = request->getParam("d")->value();
            kd = str_kd.toInt();

            // Check drybox temperature and heater temperature limit
            if (    int_in_range(kp, PID_MIN_VALUE, PID_MAX_VALUE) &&
                    int_in_range(ki, PID_MIN_VALUE, PID_MAX_VALUE) &&
                    int_in_range(kd, PID_MIN_VALUE, PID_MAX_VALUE)
             )
            {
                SKDryBox.SetPID(kp, ki, kd);
                eepromData.pid_kp = kp;
                eepromData.pid_ki = ki;
                eepromData.pid_kd = kd;
                eeprom_save();

                request->send(200, "text/plain", "{\"status\": \"OK\"}");
                return;
            }
            // If either of them are out of range, return bad request status
            else
            {
                request->send(400, "text/plain", "{\"status\": \"Bad request. Limit error!\"}");
                return;
            }

        }
        // Not all arguments are present in the request
        else
        {
            request->send(400, "text/plain", "{\"status\": \"Bad request\"}");
            return;
        }
    });

    // Set Temperature compensation values
    server.on("/api/v0/compensation/temperature/set", HTTP_GET, [](AsyncWebServerRequest *request) {
        // Check if temperature, heater temperature and fan speed arguments are present
        if (request->hasParam("temperatureIn") && request->hasParam("temperatureOut"))
        {

            String str_temp_in;
            String str_temp_out;
            float comp_in = 0;
            float comp_out = 0;

            str_temp_in = request->getParam("temperatureIn")->value();
            comp_in = str_temp_in.toFloat();

            str_temp_out = request->getParam("temperatureOut")->value();
            comp_out = str_temp_out.toFloat();

            // Check drybox temperature and heater temperature limit
            eepromData.in_temp_comp = comp_in;
            eepromData.out_temp_comp = comp_out;
            eeprom_save();

            Serial.println(str_temp_in);
            Serial.println(str_temp_out);

            request->send(200, "text/plain", "{\"status\": \"OK\"}");
            return;

        }
        // Not all arguments are present in the request
        else
        {
            request->send(400, "text/plain", "{\"status\": \"Bad request\"}");
            return;
        }
    });
}

bool int_in_range (int value, int min, int max)
{
    return ( (min<=value) && (value<max) );
}
