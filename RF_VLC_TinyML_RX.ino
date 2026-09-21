#include <SPI.h>
#include <RF24.h>

#include "model1_hybrid_rf_vlc_tinyml.h"
#include "model2_adaptive_fragmentation_tinyml.h"

// ============================================================
// RF24 CONFIGURATION
// ============================================================

#define RF_CE    4
#define RF_CSN   5
#define RF_SCK   18
#define RF_MISO  19
#define RF_MOSI  23

#define RF_CHANNEL 76

RF24 radio(RF_CE, RF_CSN);

const byte address[6] = "00001";

// ============================================================
// VLC CONFIGURATION
// ============================================================

#define VLC_PIN 27

#define VLC_HALF_BIT_US 5000

// ============================================================
// TINYML CONFIGURATION
// ============================================================

#define ML_INTERVAL 5000

// true  = test ML using simulated RF/VLC conditions
// false = use real measured feature values
#define DEMO_MODE true

unsigned long lastMLRun = 0;

// ============================================================
// MODEL 1 FEATURES
//
// 0  RF modulation
// 1  RF SNR
// 2  RF BER
// 3  RF throughput
// 4  VLC distance
// 5  VLC irradiance angle
// 6  VLC incidence angle
// 7  VLC ambient light
// 8  VLC blockage
// 9  VLC SNR
// 10 VLC BER
// 11 VLC throughput
// ============================================================

float model1_features[12];

// 0 = RF
// 1 = VLC
int selectedLink = 0;

// ============================================================
// MODEL 2 FEATURES
//
// 0 RF modulation
// 1 RF SNR
// 2 RF signal power
// 3 RF noise power
// 4 RF BER
// 5 RF throughput
// ============================================================

float model2_features[6];


// ============================================================
// DEMO FEATURE GENERATION
// ============================================================

void updateDemoFeatures()
{
    static bool rfCondition = true;

    rfCondition = !rfCondition;

    if (rfCondition)
    {
        // ----------------------------------------------------
        // RF-FAVORABLE CONDITION
        // ----------------------------------------------------

        model1_features[0]  = 1.0;       // RF modulation
        model1_features[1]  = 18.0;      // RF SNR
        model1_features[2]  = 0.001;     // RF BER
        model1_features[3]  = 900.0;     // RF throughput

        model1_features[4]  = 5.0;       // VLC distance
        model1_features[5]  = 70.0;      // VLC irradiance angle
        model1_features[6]  = 70.0;      // VLC incidence angle
        model1_features[7]  = 800.0;     // VLC ambient light
        model1_features[8]  = 1.0;       // VLC blockage
        model1_features[9]  = 4.0;       // VLC SNR
        model1_features[10] = 0.15;      // VLC BER
        model1_features[11] = 150.0;     // VLC throughput
    }
    else
    {
        // ----------------------------------------------------
        // VLC-FAVORABLE CONDITION
        // ----------------------------------------------------

        model1_features[0]  = 1.0;       // RF modulation
        model1_features[1]  = 3.0;       // RF SNR
        model1_features[2]  = 0.2;       // RF BER
        model1_features[3]  = 100.0;     // RF throughput

        model1_features[4]  = 2.0;       // VLC distance
        model1_features[5]  = 10.0;      // VLC irradiance angle
        model1_features[6]  = 10.0;      // VLC incidence angle
        model1_features[7]  = 100.0;     // VLC ambient light
        model1_features[8]  = 0.0;       // VLC blockage
        model1_features[9]  = 20.0;      // VLC SNR
        model1_features[10] = 0.001;     // VLC BER
        model1_features[11] = 950.0;     // VLC throughput
    }
}


// ============================================================
// REAL FEATURE VALUES
//
// Replace these values with actual measurements later.
// ============================================================

void updateRealFeatures()
{
    // RF
    model1_features[0] = 1.0;
    model1_features[1] = 10.0;
    model1_features[2] = 0.01;
    model1_features[3] = 500.0;

    // VLC
    model1_features[4] = 2.0;
    model1_features[5] = 20.0;
    model1_features[6] = 20.0;
    model1_features[7] = 100.0;
    model1_features[8] = 0.0;
    model1_features[9] = 15.0;
    model1_features[10] = 0.01;
    model1_features[11] = 700.0;
}


// ============================================================
// MODEL 1 INFERENCE
//
// Actual function inside:
// model1_hybrid_rf_vlc_tinyml.h
//
// Function:
// model1_predict()
// ============================================================

int runModel1()
{
    return model1_predict(model1_features);
}


// ============================================================
// MODEL 2 INFERENCE
//
// Actual function inside:
// model2_adaptive_fragmentation_tinyml.h
//
// Function:
// model2_predict()
// ============================================================

int runModel2()
{
    return model2_predict(model2_features);
}


// ============================================================
// SWITCH LINK ACCORDING TO MODEL 1
//
// Model 1 output:
// 0 = RF
// 1 = VLC
// ============================================================

void switchLink(int prediction)
{
    if (prediction == 0)
    {
        selectedLink = 0;

        // Enable RF receiver
        radio.startListening();

        Serial.println();
        Serial.println("================================");
        Serial.println("TINYML DECISION : RF");
        Serial.println("================================");
    }
    else
    {
        selectedLink = 1;

        // Disable RF while VLC is selected
        radio.stopListening();

        Serial.println();
        Serial.println("================================");
        Serial.println("TINYML DECISION : VLC");
        Serial.println("================================");
    }
}


// ============================================================
// RF RECEIVE
// ============================================================

void receiveRF()
{
    if (!radio.available())
        return;

    char message[32] = {0};

    radio.read(message, sizeof(message));

    Serial.print("RF RX: ");
    Serial.println(message);
}


// ============================================================
// READ MANCHESTER BIT
//
// TX convention:
//
// Bit 0:
// HIGH -> LOW
//
// Bit 1:
// LOW -> HIGH
// ============================================================

bool readManchesterBit(bool &bit)
{
    unsigned long timeoutStart = micros();

    // Wait for HIGH transition
    while (digitalRead(VLC_PIN) == LOW)
    {
        if ((micros() - timeoutStart) > 20000)
        {
            return false;
        }
    }

    delayMicroseconds(VLC_HALF_BIT_US / 2);

    bool firstHalf = digitalRead(VLC_PIN);

    delayMicroseconds(VLC_HALF_BIT_US);

    bool secondHalf = digitalRead(VLC_PIN);

    // 0 = HIGH -> LOW
    if (firstHalf == HIGH && secondHalf == LOW)
    {
        bit = 0;
        return true;
    }

    // 1 = LOW -> HIGH
    if (firstHalf == LOW && secondHalf == HIGH)
    {
        bit = 1;
        return true;
    }

    return false;
}


// ============================================================
// DECODE VLC BYTE
// ============================================================

bool decodeVLCByte(byte &value)
{
    value = 0;

    for (int i = 7; i >= 0; i--)
    {
        bool bit;

        if (!readManchesterBit(bit))
        {
            return false;
        }

        if (bit)
        {
            value |= (1 << i);
        }
    }

    return true;
}


// ============================================================
// VLC RECEIVE
//
// Current TX sends:
//
// "VLC"
//
// 3 bytes
// ============================================================

void receiveVLC()
{
    byte data[3] = {0};

    for (int i = 0; i < 3; i++)
    {
        if (!decodeVLCByte(data[i]))
        {
            return;
        }
    }

    Serial.print("VLC RX: ");

    for (int i = 0; i < 3; i++)
    {
        Serial.print((char)data[i]);
    }

    Serial.println();
}


// ============================================================
// PRINT MODEL 1 FEATURES
// ============================================================

void printModel1Features()
{
    Serial.println();
    Serial.println("----------- MODEL 1 FEATURES -----------");

    Serial.print("RF Modulation    : ");
    Serial.println(model1_features[0]);

    Serial.print("RF SNR            : ");
    Serial.println(model1_features[1]);

    Serial.print("RF BER            : ");
    Serial.println(model1_features[2], 6);

    Serial.print("RF Throughput     : ");
    Serial.println(model1_features[3]);

    Serial.print("VLC Distance      : ");
    Serial.println(model1_features[4]);

    Serial.print("VLC Irradiance    : ");
    Serial.println(model1_features[5]);

    Serial.print("VLC Incidence     : ");
    Serial.println(model1_features[6]);

    Serial.print("VLC Ambient       : ");
    Serial.println(model1_features[7]);

    Serial.print("VLC Blockage      : ");
    Serial.println(model1_features[8]);

    Serial.print("VLC SNR           : ");
    Serial.println(model1_features[9]);

    Serial.print("VLC BER           : ");
    Serial.println(model1_features[10], 6);

    Serial.print("VLC Throughput    : ");
    Serial.println(model1_features[11]);

    Serial.println("----------------------------------------");
}


// ============================================================
// SETUP
// ============================================================

void setup()
{
    Serial.begin(115200);

    delay(1000);

    Serial.println();
    Serial.println("========================================");
    Serial.println("     RF + VLC TinyML RECEIVER");
    Serial.println("========================================");

    // --------------------------------------------------------
    // VLC
    // --------------------------------------------------------

    pinMode(VLC_PIN, INPUT);

    // --------------------------------------------------------
    // SPI
    // --------------------------------------------------------

    SPI.begin(
        RF_SCK,
        RF_MISO,
        RF_MOSI,
        RF_CSN
    );

    // --------------------------------------------------------
    // NRF24 INITIALIZATION
    // --------------------------------------------------------

    if (!radio.begin())
    {
        Serial.println("NRF24 INITIALIZATION FAILED");

        while (1)
        {
            delay(1000);
        }
    }

    radio.setChannel(RF_CHANNEL);

    radio.setDataRate(RF24_1MBPS);

    radio.setPALevel(RF24_PA_LOW);

    radio.setAutoAck(true);

    radio.openReadingPipe(1, address);

    radio.startListening();

    Serial.println("NRF24 INITIALIZED");

    Serial.print("RF CHANNEL : ");
    Serial.println(RF_CHANNEL);

    Serial.println("RF DATA RATE : 1 Mbps");

    // --------------------------------------------------------
    // INITIAL FEATURES
    // --------------------------------------------------------

    if (DEMO_MODE)
    {
        updateDemoFeatures();
    }
    else
    {
        updateRealFeatures();
    }

    // --------------------------------------------------------
    // FIRST ML INFERENCE
    // --------------------------------------------------------

    int prediction = runModel1();

    printModel1Features();

    Serial.print("MODEL 1 OUTPUT : ");
    Serial.println(prediction);

    if (prediction == 0)
    {
        Serial.println("MODEL DECISION : RF");
    }
    else
    {
        Serial.println("MODEL DECISION : VLC");
    }

    // --------------------------------------------------------
    // APPLY ML DECISION
    // --------------------------------------------------------

    switchLink(prediction);

    lastMLRun = millis();
}


// ============================================================
// MAIN LOOP
// ============================================================

void loop()
{
    // ========================================================
    // PERIODIC ML INFERENCE
    // ========================================================

    if (millis() - lastMLRun >= ML_INTERVAL)
    {
        lastMLRun = millis();

        // ----------------------------------------------------
        // Update input features
        // ----------------------------------------------------

        if (DEMO_MODE)
        {
            updateDemoFeatures();
        }
        else
        {
            updateRealFeatures();
        }

        // ----------------------------------------------------
        // Run Model 1
        // ----------------------------------------------------

        int prediction = runModel1();

        printModel1Features();

        Serial.print("MODEL 1 OUTPUT : ");
        Serial.println(prediction);

        // ----------------------------------------------------
        // Apply new decision
        // ----------------------------------------------------

        switchLink(prediction);
    }

    // ========================================================
    // RECEIVE USING SELECTED LINK
    // ========================================================

    if (selectedLink == 0)
    {
        // RF selected by TinyML
        receiveRF();
    }
    else
    {
        // VLC selected by TinyML
        receiveVLC();
    }
}