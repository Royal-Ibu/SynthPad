# SynthPad
A custom MIDI keypad with 6 Kalih Choc switches, an EC11 Rotary Encoder, a Bourns slide potentiometer, capacitive touch keys, and a Waveshare ESP32-S3-ZERO! SynthPad was made as a submission for Hack Club's Half-Life Week 3 Challenge - Music Projects!

## Renders
<img width="900" height="727" alt="Screenshot 2026-10-25 213244" src="https://github.com/user-attachments/assets/a7fbef26-eca1-4d3a-b9a5-1c3233a6e0ee" />

<img width="905" height="807" alt="Screenshot 2026-10-25 213254" src="https://github.com/user-attachments/assets/27dc22e2-3d03-4332-bc3b-d353905cff4e" />

### Schematic
<img width="1484" height="773" alt="Screenshot 2026-10-25 185839" src="https://github.com/user-attachments/assets/9ad0c25d-4558-44d7-b6a9-17788c016cd2" />

<img width="765" height="781" alt="Screenshot 2026-10-25 213311" src="https://github.com/user-attachments/assets/e60e02d7-44cc-42e1-a969-fe1dbe179931" />

## Features

- Six Kailh Choc switches: Six low-profile mechanical keys for tactile input.
- EC11 rotary encoder: Provides rotary input for adjusting the octave. The integrated push-button is not connected in this PCB design.
- Bourns slide potentiometer: Adds a sliding analog control for a MIDI parameter.
- Waveshare ESP32-S3-ZERO: Handles the controller's inputs and runs the MIDI firmware.
- Capacitive touch keys: Electronic touch pad switches for additional inputs.

## Hardware and Bill of Materials

| Component | Quantity | Description | Part / model |
|---|---:|---|---|
| [Kailh Choc switches](https://www.aliexpress.com/item/1005012840262743.html?spm=a2g0o.cart.0.0.356538da7toe49&mp=1&pdp_npi=6%40dis%21CAD%21CAD+7.90%21CAD+7.80%21%21CAD+6.33%21%21%21%4021033b3317982449849005309e107b%2112000059499320560%21ct%21CA%218528309791%21%211%210%21) | 6 | Low-profile mechanical key switches | Kailh Choc |
| [EC11 rotary encoder](https://www.aliexpress.com/item/1005007644083514.html?spm=a2g0o.cart.0.0.356538da7toe49&mp=1&pdp_npi=6%40dis%21CAD%21CAD+2.81%21CAD+2.81%21%21CAD+2.81%21%21%21%4021033b3317982449849005309e107b%2112000041630839412%21ct%21CA%218528309791%21%211%210%21) | 1 | Incremental rotary encoder with integrated push-button | EC11 |
| [Bourns slide potentiometer](https://www.digikey.com/en/products/detail/bourns-inc/PTA1543-2015CPB103/3781165) | 1 | 10 kΩ linear slide potentiometer, 15 mm travel | PTA1543-2015CPB103 |
| [Waveshare ESP32-S3-ZERO](https://www.waveshare.com/esp32-s3-zero.htm?sku=25517) | 1 | Main microcontroller board | ESP32-S3-ZERO |
| [1N4148 signal diodes](https://www.digikey.com/en/products/detail/onsemi/1N4148/458603) | 6 | Switching diodes for the mechanical key inputs | 1N4148 |
| [Custom PCB](https://jlcpcb.com/) | 1 | Custom-designed SynthPad printed circuit board, manufactured through JLCPCB | SynthPad PCB (KiCad Gerber files) |

