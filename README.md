# RF + VLC TinyML ESP32 Receiver

## Hardware

ESP32 + nRF24L01 + VLC receiver input.

### nRF24 pins

- CE  -> GPIO 4
- CSN -> GPIO 5
- SCK -> GPIO 18
- MISO -> GPIO 19
- MOSI -> GPIO 23
- VCC -> 3.3 V
- GND -> GND

### VLC input

- VLC receiver output -> GPIO 27

## Model 1

The supplied Model 1 is a 12-feature RF/VLC link classifier.

Feature order:

0. RF modulation
1. RF SNR
2. RF BER
3. RF throughput
4. VLC distance
5. VLC irradiance angle
6. VLC incidence angle
7. VLC ambient light
8. VLC blockage
9. VLC SNR
10. VLC BER
11. VLC throughput

The model result is interpreted as:

- 0 -> VLC
- 1 -> RF

## Demo mode

`DEMO_MODE` is `true` by default.

The sketch alternates between controlled RF-favorable and VLC-favorable feature states every 5 seconds. The timer only causes a new inference. It does NOT directly choose the communication protocol.

The Model 1 result controls:

- RF -> nRF24 receiver active
- VLC -> nRF24 stopped, VLC input active

This is intended to demonstrate ML-controlled link switching.

## Real deployment

Set:

```cpp
#define DEMO_MODE false
```

Then replace `updateRealFeatures()` with actual RF/VLC measurements.

Do not claim the model is using real measured conditions until those feature values are actually measured.

## RF settings

Both transmitter and receiver must use:

```cpp
radio.setChannel(76);
radio.setDataRate(RF24_1MBPS);
radio.setPALevel(RF24_PA_LOW);
```

and:

```cpp
const byte address[6] = "00001";
```

## VLC format

The receiver expects the existing transmitter's Manchester convention:

- 0 = HIGH -> LOW
- 1 = LOW -> HIGH
- half-bit = 5 ms

The current transmitter sends the three-byte message:

`VLC`

This receiver is part of a hybrid RF/VLC communication system 

## Important

Model 2 is included because it is part of the supplied TinyML deployment package, but this receiver does not use Model 2 for link selection. Model 2 is intended for RF adaptive fragmentation on the transmitter/application side.

nRF24L01 hardware has a maximum physical payload of 32 bytes, so a Model-2 application fragment of 256, 768, or 1500 bytes must be fragmented into multiple nRF24 packets.
