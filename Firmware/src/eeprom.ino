
void eeprom_init(void)
{
   EEPROM.begin(sizeof(eeprom_data_t));
}

bool eeprom_load(void)
{
    bool ret;
    uint32_t calc_crc;

    // Read EEPROM data
    EEPROM.readBytes(0, (void *)&eepromData, sizeof(eeprom_data_t));

    // Calculate CRC
    calc_crc = calcCRC32((uint8_t*)&eepromData, (sizeof(eeprom_data_t)-4) );

    if (eepromData.checksum == calc_crc)
    {
        Serial.println("EEPROM CRC is valid");
        ret = true;
    }
    else
    {
        Serial.println("Calibration in EEPROM is invalid. Resetting!");
        eeprom_reset();
        ret = false;
    }

    return ret;
}

void eeprom_reset(void)
{
    eepromData.pid_kp = PID_DEFAULT_KP;
    eepromData.pid_ki = PID_DEFAULT_KI;
    eepromData.pid_kd = PID_DEFAULT_KD;
    eepromData.in_temp_comp = 0;
    eepromData.out_temp_comp = 0;

    eeprom_save();
}

void eeprom_save(void)
{
    uint32_t calc_crc;

    calc_crc = calcCRC32((uint8_t*)&eepromData, (sizeof(eeprom_data_t)-4) );
    eepromData.checksum = calc_crc;

    EEPROM.writeBytes(0, (void *)&eepromData, sizeof(eeprom_data_t));
    EEPROM.commit();
}
