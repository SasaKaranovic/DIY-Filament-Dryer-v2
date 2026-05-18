#include <Wire.h>

uint32_t adc_samples[ADC_MAX_SAMPLES] = {0};
uint8_t rxBuff[2] = {0};
uint8_t rxPos = 0;
uint32_t nADCTimeoutTick = 0;

void adc_init(void)
{
}


float readHeaterTemperature(void)
{
    uint32_t heater_adc = adc_sample_data(ADC_HEATER_SAMPLES);
    float temperature;
    float v_out;
    float resistance;

    // Output voltage
    v_out = ( (ADC_VDD/(ADC_MAX_VAUE-1) ) * heater_adc);

    // Resistance
    resistance = (NTC_R1_VALUE*(ADC_VDD-v_out))/v_out;

    temperature = resistance / NTC_RESISTANCE;       // (R/Ro)
    temperature = log(temperature);                 // ln(R/Ro)
    temperature /= NTC_BETA;                      // 1/B * ln(R/Ro)
    temperature += 1.0 / (25 + 273.15);           // + (1/To)
    temperature = 1.0 / temperature;                // Invert
    temperature -= 273.15;

    return temperature;
}


// Helper function to indicate (in the UI) which
// algo is used for calculating final ADC value
String adc_get_algo(void)
{
#ifdef ADC_FINAL_ADC_VALUE_USING_MEAN
    return String("MEAN");
#else
    return String("AVERAGE");
#endif
}

String adc_get_chip(void)
{
#ifdef ADC_CHIP_IS_MCP3221
    return String("MCP3221");
#else
    return String("MCP3021");
#endif
}

// This function will take `N` samples and store them into an array
// After that we should use one of the available functions to calculate value
// ie. calculate average, mean, trimmed_mean etc.
uint32_t adc_sample_data(uint8_t nSamples)
{
    if(nSamples > ADC_MAX_SAMPLES)
    {
        Serial.print("Limiting number of samples to ");
        Serial.println(ADC_MAX_SAMPLES);
        nSamples = ADC_MAX_SAMPLES;
    }
    else if (nSamples <= 0)
    {
        Serial.println("Requested invalid number of samples. Aborting.");
        return 0;
    }

    uint32_t accumulator = 0;
    uint32_t sample = 0;
    rxPos = 0;

    while(rxPos++ < nSamples)
    {
        // Request two bytes
        Wire.requestFrom(I2C_ADDR_ADC, 2);
        // // Wait for data to become available
        nADCTimeoutTick = millis() + 10;
        while( (Wire.available() < 2) && (millis()<=nADCTimeoutTick) );

        // Read two bytes
        rxBuff[0] = Wire.read();
        rxBuff[1] = Wire.read();

        // Accumulate value
        #ifdef ADC_CHIP_IS_MCP3221
        // Using MCP3221
        sample = ( (rxBuff[0] << 8 | (rxBuff[1])));
        #else
        // Using MCP3021
        sample = ( (rxBuff[0] << 6 | (rxBuff[1]) >> 2));
        #endif

        adc_samples[rxPos] = sample;
        accumulator += sample;
    }

    // Divide value with number of samples
    return (accumulator/nSamples);
}

int qsort_compare( const void* a, const void* b)
{
   uint32_t int_a = * ( (uint32_t*) a );
   uint32_t int_b = * ( (uint32_t*) b );

   // an easy expression for comparing
   return (int_a > int_b) - (int_a < int_b);
}

uint32_t adc_get_mean(void)
{
    // We want to have 3 or more samples
    if (rxPos <= 2)
    {
        Serial.println("Insufficient number of samples. Returing the first value");
        return adc_samples[0];
    }
    // Sort samples
    qsort(adc_samples, rxPos, sizeof(uint32_t), qsort_compare);

    // Get the "middle" element
    // (we will round up/down on even number of samples, but we can live with that for now)
    return adc_samples[rxPos/2];
}
