#include <Arduino.h>
#include <SPI.h>
#include <RF24.h>

#include "model1_hybrid_rf_vlc_tinyml.h"
#include "model2_adaptive_fragmentation_tinyml.h"

// =====================================================
// ESP32 + nRF24 + VLC + TinyML
//
// MODEL 1 decides the active link:
//     0 = VLC
//     1 = RF
//
// MODEL 2 decides the application-level RF fragment size:
//     0 = 256 bytes
//     1 = 768 bytes
//     2 = 1500 bytes
//
// IMPORTANT:
// DEMO_MODE uses two deliberately different feature states
// so that the ML model visibly switches between RF and VLC.
// The timer triggers re-inference; it does NOT select RF/VLC.
// =====================================================

// =====================================================
// USER SETTINGS
// =====================================================

#define DEMO_MODE true

// Re-run the ML decision every 5 seconds.
#define ML_INTERVAL_MS 5000UL

// RF transmit interval while RF is selected.
#define RF_INTERVAL_MS 1000UL

// VLC transmit interval while VLC is selected.
#define VLC_INTERVAL_MS 500UL

// =====================================================
// PIN DEFINITIONS
// =====================================================

#define VLC_LED 26

#define NRF_CE   4
#define NRF_CSN  5
#define NRF_SCK  18
#define NRF_MISO 19
#define NRF_MOSI 23

// =====================================================
// NRF24
// =====================================================

RF24 radio(NRF_CE, NRF_CSN);

const byte address[6] = "00001";

// nRF24 physical payload limit is 32 bytes.
const char rfMessage[] = "RF MESSAGE FROM ESP32";

// =====================================================
// VLC
// =====================================================

#define VLC_HALF_BIT 5

// =====================================================
// ML FEATURE STORAGE
// =====================================================

// Model 1 feature order:
// 0  RF modulation
// 1  RF SNR dB
// 2  RF BER
// 3  RF throughput Mbps
// 4  VLC distance m
// 5  VLC irradiance angle deg
// 6  VLC incidence angle deg
// 7  VLC ambient light [0,1]
// 8  VLC blockage 0/1
// 9  VLC SNR dB
// 10 VLC BER
// 11 VLC throughput Mbps
//
// Model 2 feature order:
// 0  modulation
// 1  RF SNR dB
// 2  RF signal power
// 3  RF noise power
// 4  RF BER
// 5  RF throughput Mbps

struct MLFeatures
{
    float rf_modulation;
    float rf_snr_db;
    float rf_ber;
    float rf_throughput_mbps;

    float vlc_distance_m;
    float vlc_irradiance_angle_deg;
    float vlc_incidence_angle_deg;
    float vlc_ambient_light;
    float vlc_blockage;

    float vlc_snr_db;
    float vlc_ber;
    float vlc_throughput_mbps;

    float rf_signal_power;
    float rf_noise_power;
};

MLFeatures features;

// =====================================================
// CURRENT ML STATE
// =====================================================

// 0 = VLC
// 1 = RF
int selectedLink = 0;

int selectedFragmentClass = 0;
int selectedFragmentSize = 256;

unsigned long lastMLDecision = 0;
unsigned long lastRFSend = 0;
unsigned long lastVLCSend = 0;

// =====================================================
// DEMO FEATURE STATES
// =====================================================
//
// These are feature vectors, not direct link commands.
// Model 1 still makes the final decision.
//
// State 0: RF-favorable conditions -> expected RF.
// State 1: VLC-favorable conditions -> expected VLC.
//
// The feature values are based on the feature ordering supplied
// with the trained models.
// =====================================================

void loadDemoRFConditions()
{
    // RF is strong, low BER, high throughput.
    // VLC is degraded by blockage / ambient conditions.

    features.rf_modulation = 1;       // QPSK
    features.rf_snr_db = 8.0;
    features.rf_ber = 0.003;
    features.rf_throughput_mbps = 3.0;

    features.vlc_distance_m = 3.0;
    features.vlc_irradiance_angle_deg = 15.0;
    features.vlc_incidence_angle_deg = 15.0;
    features.vlc_ambient_light = 0.2;
    features.vlc_blockage = 0.0;
    features.vlc_snr_db = 12.0;
    features.vlc_ber = 0.001;
    features.vlc_throughput_mbps = 4.0;

    features.rf_signal_power = 0.00008;
    features.rf_noise_power = 0.00001;
}

void loadDemoVLCConditions()
{
    // RF is degraded while VLC has favorable conditions.
    // This feature vector was checked against the supplied
    // Model 1 header and produces VLC (class 0).

    features.rf_modulation = 1;       // QPSK
    features.rf_snr_db = 5.0;
    features.rf_ber = 0.02;
    features.rf_throughput_mbps = 1.0;

    features.vlc_distance_m = 1.0;
    features.vlc_irradiance_angle_deg = 5.0;
    features.vlc_incidence_angle_deg = 5.0;
    features.vlc_ambient_light = 0.1;
    features.vlc_blockage = 0.0;
    features.vlc_snr_db = 20.0;
    features.vlc_ber = 0.0001;
    features.vlc_throughput_mbps = 8.0;

    features.rf_signal_power = 0.00005;
    features.rf_noise_power = 0.00002;
}

// =====================================================
// FEATURE ACQUISITION
// =====================================================

void updateFeatures()
{
#if DEMO_MODE
    // Alternate the environmental conditions.
    // This is intentionally NOT the link-selection logic.
    // The ML model receives the conditions and chooses the link.

    static bool demoState = false;
    demoState = !demoState;

    if (demoState)
    {
        Serial.println();
        Serial.println("[FEATURES] RF-favorable environment");
        loadDemoRFConditions();
    }
    else
    {
        Serial.println();
        Serial.println("[FEATURES] VLC-favorable environment");
        loadDemoVLCConditions();
    }
#else
    // =================================================
    // REAL HARDWARE MODE
    // =================================================
    // Replace this section with actual sensor / link
    // measurements. Do NOT manually set selectedLink here.
    // Model 1 must remain responsible for link selection.
    //
    // Example:
    // features.rf_snr_db = measuredRF_SNR;
    // features.rf_ber = measuredRF_BER;
    // features.vlc_distance_m = measuredDistance;
    // ...
    // =================================================
#endif
}

// =====================================================
// BUILD MODEL 1 INPUT
// =====================================================

void buildModel1Input(float x[12])
{
    x[0]  = features.rf_modulation;
    x[1]  = features.rf_snr_db;
    x[2]  = features.rf_ber;
    x[3]  = features.rf_throughput_mbps;

    x[4]  = features.vlc_distance_m;
    x[5]  = features.vlc_irradiance_angle_deg;
    x[6]  = features.vlc_incidence_angle_deg;
    x[7]  = features.vlc_ambient_light;
    x[8]  = features.vlc_blockage;
    x[9]  = features.vlc_snr_db;
    x[10] = features.vlc_ber;
    x[11] = features.vlc_throughput_mbps;
}

// =====================================================
// BUILD MODEL 2 INPUT
// =====================================================

void buildModel2Input(float x[6])
{
    x[0] = features.rf_modulation;
    x[1] = features.rf_snr_db;
    x[2] = features.rf_signal_power;
    x[3] = features.rf_noise_power;
    x[4] = features.rf_ber;
    x[5] = features.rf_throughput_mbps;
}

// =====================================================
// RUN MODEL 1
// =====================================================

int runModel1()
{
    float x[12];
    buildModel1Input(x);

    return model1_hybrid_rf_vlc_predict_one(x);
}

// =====================================================
// RUN MODEL 2
// =====================================================

void runModel2()
{
    float x[6];
    buildModel2Input(x);

    selectedFragmentClass =
        model2_adaptive_fragmentation_predict_one(x);

    switch (selectedFragmentClass)
    {
        case 0:
            selectedFragmentSize = 256;
            break;

        case 1:
            selectedFragmentSize = 768;
            break;

        case 2:
            selectedFragmentSize = 1500;
            break;

        default:
            selectedFragmentSize = 256;
            break;
    }
}

// =====================================================
// PRINT ML RESULT
// =====================================================

void printMLResult()
{
    Serial.println();
    Serial.println("========================================");
    Serial.println("           TINYML DECISION              ");
    Serial.println("========================================");

    Serial.print("RF SNR       : ");
    Serial.print(features.rf_snr_db, 3);
    Serial.println(" dB");

    Serial.print("RF BER       : ");
    Serial.println(features.rf_ber, 6);

    Serial.print("RF throughput: ");
    Serial.print(features.rf_throughput_mbps, 3);
    Serial.println(" Mbps");

    Serial.print("VLC distance : ");
    Serial.print(features.vlc_distance_m, 3);
    Serial.println(" m");

    Serial.print("VLC SNR      : ");
    Serial.print(features.vlc_snr_db, 3);
    Serial.println(" dB");

    Serial.print("VLC BER      : ");
    Serial.println(features.vlc_ber, 6);

    Serial.print("VLC blockage : ");
    Serial.println(features.vlc_blockage);

    Serial.println();

    Serial.print("MODEL 1      : ");

    if (selectedLink == 1)
    {
        Serial.println("RF");
    }
    else
    {
        Serial.println("VLC");
    }

    if (selectedLink == 1)
    {
        Serial.print("MODEL 2      : class ");
        Serial.println(selectedFragmentClass);

        Serial.print("RF fragment  : ");
        Serial.print(selectedFragmentSize);
        Serial.println(" bytes");
    }
    else
    {
        Serial.println("MODEL 2      : bypassed");
    }

    Serial.println("========================================");
}

// =====================================================
// RUN COMPLETE ML DECISION
// =====================================================

void makeMLDecision()
{
    updateFeatures();

    int previousLink = selectedLink;

    // THIS is the actual link switch.
    // No timer decides RF/VLC.
    selectedLink = runModel1();

    if (selectedLink == 1)
    {
        runModel2();
    }
    else
    {
        selectedFragmentClass = -1;
        selectedFragmentSize = 0;
    }

    printMLResult();

    if (previousLink != selectedLink)
    {
        Serial.println();
        Serial.println(">>> ML LINK SWITCH <<<");

        if (selectedLink == 1)
        {
            Serial.println(">>> VLC -> RF <<<");
        }
        else
        {
            Serial.println(">>> RF -> VLC <<<");
        }
    }
}

// =====================================================
// MANCHESTER VLC
// =====================================================

void sendManchesterBit(bool bit)
{
    if (bit == 0)
    {
        digitalWrite(VLC_LED, HIGH);
        delay(VLC_HALF_BIT);

        digitalWrite(VLC_LED, LOW);
        delay(VLC_HALF_BIT);
    }
    else
    {
        digitalWrite(VLC_LED, LOW);
        delay(VLC_HALF_BIT);

        digitalWrite(VLC_LED, HIGH);
        delay(VLC_HALF_BIT);
    }
}

void sendVLCByte(uint8_t data)
{
    for (int i = 7; i >= 0; i--)
    {
        bool bit = (data >> i) & 0x01;
        sendManchesterBit(bit);
    }
}

void sendVLCMessage(const char *msg)
{
    for (int i = 0; msg[i] != '\0'; i++)
    {
        sendVLCByte((uint8_t)msg[i]);
    }

    digitalWrite(VLC_LED, LOW);
}

// =====================================================
// RF TRANSMISSION
// =====================================================

void transmitRF()
{
    bool success = radio.write(
        &rfMessage,
        sizeof(rfMessage)
    );

    Serial.print("RF TX [ML selected] : ");

    if (success)
    {
        Serial.println("SUCCESS");
    }
    else
    {
        Serial.println("FAILED");
    }
}

// =====================================================
// VLC TRANSMISSION
// =====================================================

void transmitVLC()
{
    Serial.println("VLC TX [ML selected] : sending");

    sendVLCMessage("VLC");

    Serial.println("VLC TX [ML selected] : sent");
}

// =====================================================
// SETUP
// =====================================================

void setup()
{
    Serial.begin(115200);

    delay(1000);

    pinMode(VLC_LED, OUTPUT);
    digitalWrite(VLC_LED, LOW);

    SPI.begin(
        NRF_SCK,
        NRF_MISO,
        NRF_MOSI,
        NRF_CSN
    );

    if (!radio.begin())
    {
        Serial.println("NRF24 initialization FAILED");

        while (1)
        {
            digitalWrite(VLC_LED, LOW);
            delay(500);
        }
    }

    radio.setPALevel(RF24_PA_LOW);
    radio.setDataRate(RF24_1MBPS);
    radio.openWritingPipe(address);
    radio.stopListening();

    Serial.println();
    Serial.println("========================================");
    Serial.println(" RF + VLC + TINYML TRANSMITTER");
    Serial.println("========================================");

#if DEMO_MODE
    Serial.println("MODE: ML SWITCH DEMONSTRATION");
#else
    Serial.println("MODE: REAL FEATURE INPUT");
#endif

    Serial.println();
    Serial.println("Model 1: RF/VLC link selection");
    Serial.println("Model 2: RF fragmentation selection");
    Serial.println();

    // Start with a known ML decision.
    updateFeatures();
    selectedLink = runModel1();

    if (selectedLink == 1)
    {
        runModel2();
    }

    printMLResult();

    lastMLDecision = millis();
    lastRFSend = millis();
    lastVLCSend = millis();
}

// =====================================================
// LOOP
// =====================================================

void loop()
{
    unsigned long now = millis();

    // -------------------------------------------------
    // PERIODIC RE-INFERENCE
    // -------------------------------------------------
    //
    // The 5-second interval only says:
    // "measure conditions again and ask the ML model."
    // It does NOT say which link to use.
    // -------------------------------------------------

    if (now - lastMLDecision >= ML_INTERVAL_MS)
    {
        lastMLDecision = now;

        makeMLDecision();

        // Restart the transmission timer when the decision changes.
        lastRFSend = now;
        lastVLCSend = now;
    }

    // -------------------------------------------------
    // TRANSMIT USING CURRENT ML DECISION
    // -------------------------------------------------

    if (selectedLink == 1)
    {
        // RF selected by Model 1.

        if (now - lastRFSend >= RF_INTERVAL_MS)
        {
            lastRFSend = now;
            transmitRF();
        }
    }
    else
    {
        // VLC selected by Model 1.

        if (now - lastVLCSend >= VLC_INTERVAL_MS)
        {
            lastVLCSend = now;
            transmitVLC();
        }
    }

    delay(5);
}
