# RF + VLC + TinyML ESP32 Deployment Package

## What this does

This sketch integrates the supplied TinyML Random Forest models with the original ESP32 + nRF24 + Manchester VLC transmitter.

The important behavior is:

    Feature measurements
            |
            v
       Model 1 (ML)
            |
       +----+----+
       |         |
      RF        VLC
       |
       v
    Model 2
       |
    256/768/1500 B

The 5-second interval is ONLY the re-inference interval. It does NOT alternate RF and VLC.

Model 1 itself chooses the active link:

    0 = VLC
    1 = RF

Model 2 is evaluated only when RF is selected:

    0 = 256 B
    1 = 768 B
    2 = 1500 B

## Files

- `RF_VLC_TinyML_ESP32.ino` - complete transmitter sketch
- `model1_hybrid_rf_vlc_tinyml.h` - Model 1 Random Forest
- `model2_adaptive_fragmentation_tinyml.h` - Model 2 Random Forest
- `tinyml_features.h` - official feature ordering from the supplied package

## Important fix

The original two generated headers both declared a global type named `TinyMLNode`. Including both in one Arduino sketch causes a C++ redefinition error.

This deployment package renames them to:

- `Model1TinyMLNode`
- `Model2TinyMLNode`

The tree parameters and prediction logic are otherwise unchanged.

## Demo mode

`DEMO_MODE` is set to `true` by default.

Every 5 seconds the sketch alternates between two environmental feature vectors:

1. RF-favorable conditions
2. VLC-favorable conditions

Those feature vectors are passed to Model 1. The sketch does NOT force the resulting link. The prediction returned by Model 1 becomes `selectedLink`, and the transmitter then uses that link.

This is useful for demonstrating the ML switching behavior without needing all of the physical RF/VLC measurement sensors connected.

Expected behavior is approximately:

    RF-favorable features
        -> Model 1
        -> RF
        -> nRF24 transmits

    VLC-favorable features
        -> Model 1
        -> VLC
        -> LED transmits Manchester-coded data

The serial monitor explicitly prints `>>> ML LINK SWITCH <<<` when the predicted link changes.

## Real hardware mode

Set:

    #define DEMO_MODE false

Then replace `updateFeatures()` with your real feature-acquisition code.

The official feature order is:

### Model 1

0. RF modulation
1. RF SNR dB
2. RF BER
3. RF throughput Mbps
4. VLC distance m
5. VLC irradiance angle deg
6. VLC incidence angle deg
7. VLC ambient light [0,1]
8. VLC blockage 0/1
9. VLC SNR dB
10. VLC BER
11. VLC throughput Mbps

### Model 2

0. RF modulation
1. RF SNR dB
2. RF signal power
3. RF noise power
4. RF BER
5. RF throughput Mbps

Do not manually assign RF/VLC based on the measurements. Feed the measurements to Model 1 and let its output select the link.

## nRF24 packet-size note

Model 2's 256/768/1500-byte output is an application-level fragmentation decision. An nRF24L01+ cannot place 256, 768, or 1500 bytes into one physical radio payload because its maximum payload is 32 bytes.

A production implementation therefore needs an additional packetization layer that splits each application fragment into <=32-byte nRF24 payloads.

The supplied demo retains the original short `RF MESSAGE FROM ESP32` transmission so the RF/VLC switching can be tested without introducing a second packet-reassembly system.

## Arduino IDE

Install the RF24 library, select your ESP32 board, and place all three `.h` files in the same sketch folder as the `.ino` file.

Baud rate:

    115200

## Research limitation

The supplied README states that Model 1 was trained using synthetic/reconstructed RF conditions because the original RML2016.10a dataset was not supplied. Therefore, the ML switching demonstration is a hardware proof-of-concept, not evidence of final real-world generalization.
