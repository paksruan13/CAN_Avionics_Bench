# CAN Avionics Bench

A desktop embedded systems bench in the style of a rocket avionics stack.\
2 ESP32 Dev boards running FreeRTOS and a Jetson Orin Nano running linux will share one CAN bus.\

Nothing here flies :( It serves as a bench for learning firmware, bus protocols, and mimic hardware-in-the-loop testing (HITL).\

## Architecture (targets)
| Jetson Orin Nano | C++17 | Flight Simulation, heartbeat, frame logger with sequence gap counting (SocketCAN) |\
| Controller Node (ESP32) | C | Receives Altitude data, detects apogee, commands the actuator |\
| Acturator Node (ESP32) | C | Drives a servo, falls back to a SAFE state when the Jetson heartbeat is lost |\

## Repository Hierarchy (Update Frequently)

```
common/ CAN message definitions and pack/unpack (C, shared)
  test/ host-side unit tests
host/   Jetson-side C++ code (gap counter)
  test/ host-side unit tests
main/   ESP-IDF firmware (CAN loopback node)
```

## Latest Achievements
| FreeRTOS basics: tasks, queue, buttonISR, 1kHz tick |\
| Heartbeat message pack/unpack |\
| ESP32 CAN node: 100ms heartbeat task, ISR -> Queue -> Task receive | (Success in single node loopback, integrating to real bus...)\
| C++17 sequeuce-gap counter |\


## CAN message set (heartbeats implemented)
Classic CAN, 11-bit identifiers, 500 kbit/s. CAN Arbitration

| ID | Name | Sender | Period | Payload |\
| --------------------------------------|\
| 0x080 | HB_JETSON | Jetson | 100ms | seq(u8), state(u8) |\
| 0x081 | HB_CONTROLLER | Controller | 100ms | seq(u8), state(u8), fault_flags(u8) |\
| 0x082 | HB_ACTUATOR | Actuator | 100ms | seq(u8), state(u8), fault_flags(u8) |\

Fields are packed byte by byte. Unpack rejects a frame with wrong ID or length and leaves its output untouched.
