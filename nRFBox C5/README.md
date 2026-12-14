
<div align="center">

  <img src="https://github.com/user-attachments/assets/1f3df5b3-2d5c-416c-a17d-5b5da61423dd" alt="nRFBOX Banner" width="100%"/>

  <br/>
  <br/>

  <p align="center">
    <a href="https://github.com/cifertech/nrfbox"><img src="https://img.shields.io/static/v1?label=cifertech&message=nrfbox&color=00bcd4&logo=github"/></a>
    <a href="https://github.com/cifertech/nrfbox"><img src="https://img.shields.io/github/stars/cifertech/nrfbox?style=social"/></a>
    <a href="https://github.com/cifertech/nrfbox"><img src="https://img.shields.io/github/forks/cifertech/nrfbox?style=social"/></a>
    <img src="https://img.shields.io/github/downloads/cifertech/nrfbox/total?color=00bcd4&label=downloads&logo=github"/>
    <img src="https://img.shields.io/badge/nRF24-BLE%20%2B%202.4GHz-00bcd4"/>
    <img src="https://img.shields.io/badge/ESP32--C5-TFT-00bcd4"/>
    <img src="https://img.shields.io/badge/license-MIT-00bcd4"/>
  </p>

  <p align="center">
    <a href="https://twitter.com/techcifer"><img src="https://img.shields.io/badge/Twitter-00bcd4?logo=x&logoColor=black"/></a>
    <a href="https://www.instagram.com/cifertech/"><img src="https://img.shields.io/badge/Instagram-00bcd4?logo=instagram&logoColor=black"/></a>
    <a href="https://www.youtube.com/@techcifer"><img src="https://img.shields.io/badge/YouTube-00bcd4?logo=youtube&logoColor=black"/></a>
    <a href="https://cifertech.net/"><img src="https://img.shields.io/badge/Website-00bcd4?logo=googlechrome&logoColor=black"/></a>
    <a href="https://www.patreon.com/cifertech"><img src="https://img.shields.io/badge/Patreon-00bcd4?logo=patreon&logoColor=black"/></a>
  </p>

  <p align="center">
    <a href="https://cifertech.github.io/nrfbox/"><strong>Flash firmware from your browser</strong></a>
  </p>

</div>

## 📖 Explore the nRFBox Wiki

Complete project story, tutorials, and feature guides live in the [Wiki](https://github.com/cifertech/nRFBox/wiki).

<div>&nbsp;</div>

## ⚡ Web programmer

Flash nRFBox from Chrome or Edge with no toolchain:

**[cifertech.github.io/nrfbox](https://cifertech.github.io/nrfbox/)**

| Board | Hardware | Releases |
| --- | --- | --- |
| **nRFBox Classic** | ESP32 + 0.96″ OLED + 3× nRF24 | ≤ **v2.7.2** |
| **nRFBox C5** | ESP32-C5 + ST7789 TFT + 3× nRF24 | **v2.8.0+** |

The site reads the latest GitHub Release assets automatically. Attach board firmware when you publish:

- Classic: `nRFBox-oled-vX.Y.Z-merged.bin` (or historic `nRFBox_V2.ino.node32s.bin`)
- C5: `nRFBox-c5-vX.Y.Z-merged.bin`

<div>&nbsp;</div>

<h2>🛠 Functionality Status and Reliability</h2>

<table>
  <thead>
    <tr>
      <th>Feature</th>
      <th>Status</th>
      <th>Reliability</th>
      <th>Notes</th>
    </tr>
  </thead>
  <tbody>
    <tr>
      <td><strong>Scanner</strong></td>
      <td>Stable</td>
      <td>High</td>
      <td>Scans the 2.4 GHz band for channel activity. Occasional misses in high-interference environments.</td>
    </tr>
    <tr>
      <td><strong>Analyzer</strong></td>
      <td>Stable</td>
      <td>High</td>
      <td>Live spectrum view with peak markers on the display.</td>
    </tr>
    <tr>
      <td><strong>WLAN Jammer</strong></td>
      <td>Stable</td>
      <td>High</td>
      <td>Targeted Wi-Fi channel jamming. Effectiveness varies by range and device.</td>
    </tr>
    <tr>
      <td><strong>Proto Kill</strong></td>
      <td>Stable</td>
      <td>Medium</td>
      <td>Multi-protocol RF mode hop (Wi-Fi, BLE, Zigbee, RC, and more).</td>
    </tr>
    <tr>
      <td><strong>BLE Jammer</strong></td>
      <td>Stable</td>
      <td>High</td>
      <td>Disrupts BLE traffic; results vary across devices.</td>
    </tr>
    <tr>
      <td><strong>BLE Spoofer</strong></td>
      <td>Stable</td>
      <td>Low</td>
      <td>Simulates BLE advertising for testing. Best in controlled setups.</td>
    </tr>
    <tr>
      <td><strong>Sour Apple</strong></td>
      <td>Stable</td>
      <td>Low</td>
      <td>Specialized BLE test mode. Effective only under specific conditions.</td>
    </tr>
    <tr>
      <td><strong>BLE / Wi-Fi Scan</strong></td>
      <td>Stable</td>
      <td>High</td>
      <td>List nearby BLE devices and Wi-Fi networks with RSSI detail.</td>
    </tr>
    <tr>
      <td><strong>Packet Monitor</strong></td>
      <td>Stable</td>
      <td>Medium</td>
      <td>Wi-Fi activity visualization on the TFT.</td>
    </tr>
    <tr>
      <td><strong>Deauth Detect</strong></td>
      <td>Stable</td>
      <td>Medium</td>
      <td>Detect deauthentication frames on networks you own.</td>
    </tr>
    <tr>
      <td><strong>Deauther</strong></td>
      <td>In progress</td>
      <td>Low (C5)</td>
      <td>Not working correctly on the ESP32-C5 build yet. Fix in progress.</td>
    </tr>
  </tbody>
</table>

> [!WARNING]
> **Deauther on ESP32-C5:** the Deauther tool does not work correctly on the C5 / TFT line yet. This is a known issue and a fix is in progress. Classic ESP32 builds are unaffected.

> [!NOTE]
> - When using **multiple NRF24** modules, power draw can exceed a weak supply. Three modules at once may brown out the board.
> - **Range**: jammer and related RF tools work best at short range.
> - **Device variability**: different targets react differently.
> - Use only on networks and devices you own or have permission to test.

<div>&nbsp;</div>

## :star2: About the Project

nRFBox is an open-source 2.4 GHz wireless toolkit by CiferTech. It combines ESP32 hardware, multiple nRF24 radios, and a handheld UI for scanning, analysis, BLE/Wi-Fi tools, and protocol testing.

**Current mainline (v2.8.0+)** runs on **ESP32-C5** with an **ST7789 240×240 TFT**, shared SPI for display + radios, NeoPixels, and six navigation buttons.

**Classic line (≤ v2.7.2)** uses **ESP32-WROOM-32U** with a **0.96″ OLED**.

<div align="center">
  <img src="https://github.com/user-attachments/assets/1d49f15d-45be-4ed4-b92a-842d628c8695" alt="screenshot" width="Auto" height="Auto" />
</div>

### 🎯 Features

- **Scanner** - 2.4 GHz channel activity history
- **Analyzer** - Live spectrum bars on the display
- **WLAN Jammer** - Targeted Wi-Fi channel jamming
- **Proto Kill** - Multi-protocol RF disruption modes
- **BLE Jammer / Spoofer / Sour Apple** - BLE test tools
- **BLE Scan / Wi-Fi Scan** - Nearby device and network lists with RSSI
- **Packet Monitor** - Wi-Fi traffic visualization
- **Deauth Detect / Deauther** - Deauthentication detect and test tools (Deauther on C5 is broken for now; fix in progress)
- **Settings** - Brightness and system options

> More detail: [nRFBox Wiki / Features](https://github.com/cifertech/nRFBox/wiki/Features)

<div>&nbsp;</div>

## :eyes: nRFBox Versions: Then and Now

<table>
  <tr>
    <td style="text-align: center;">
      <img src="https://github.com/user-attachments/assets/b121fe84-c789-409a-85f5-21f6d5854347" alt="nRFBOX V1" style="width: 400px; border: 1px solid #ccc; border-radius: 5px;">
      <p style="font-style: italic; font-size: 14px; margin-top: 5px;">nRFBox-v1 based on Arduino</p>
    </td>
    <td style="text-align: center;">
      <img src="https://github.com/user-attachments/assets/a044ab5e-346c-415f-b1fb-f65aa04c520a" alt="nRFBOX V2" style="width: 400px; border: 1px solid #ccc; border-radius: 5px;">
      <p style="font-style: italic; font-size: 14px; margin-top: 5px;">nRFBox-v2 / v3 based on ESP32 + OLED</p>
    </td>
    <td style="text-align: center;">
      <img src="https://github.com/user-attachments/assets/bee71205-64b0-4f40-bf15-2675d3468bc1" alt="nRFBOX V3" style="width: 400px; border: 1px solid #ccc; border-radius: 5px;">
      <p style="font-style: italic; font-size: 14px; margin-top: 5px;">Classic ESP32 line (through v2.7.2)</p>
    </td>
  </tr>
</table>

| Line | MCU | Display | Firmware |
| --- | --- | --- | --- |
| Classic | ESP32-WROOM-32U | 0.96″ OLED | ≤ v2.7.2 |
| **C5 (current)** | ESP32-C5 | ST7789 240×240 TFT | v2.8.0+ |

<div>&nbsp;</div>

## :hammer_and_wrench: Build from source (C5)

1. Install Arduino IDE 2.x and the **esp32 by Espressif Systems** core with ESP32-C5 support
2. Open `nRFBox.ino` from this repo
3. Board: **ESP32C5 Dev Module** (or your C5 variant)
4. Upload over the **UART** USB port

Or use the [web programmer](https://cifertech.github.io/nrfbox/) for a merged image.

<div>&nbsp;</div>

## :warning: License

Distributed under the MIT License. See LICENSE.txt for more information.

<div>&nbsp;</div>

## :handshake: Contact

▶ Support me on Patreon [patreon.com/cifertech](https://www.patreon.com/cifertech)

CiferTech - [@twitter](https://twitter.com/techcifer) - CiferTech@gmali.com

Project Link: [https://github.com/cifertech/nRFBOX](https://github.com/cifertech/nrfbox)

<div>&nbsp;</div>

## :gem: Acknowledgements

**Libraries and projects used in nRFBox:**
 - [Poor Man’s 2.4 GHz Scanner](https://forum.arduino.cc/t/poor-mans-2-4-ghz-scanner/54846)
 - [arduino_oled_menu](https://github.com/upiir/arduino_oled_menu)
 - [nRF24L01-WiFi-Jammer](https://github.com/hugorezende/nRF24L01-WiFi-Jammer)
 - [Universal-RC-system](https://github.com/alexbeliaev/Universal-RC-system/tree/master)
 - [AppleJuice](https://github.com/ECTO-1A/AppleJuice)
 - [ESP32-Sour-Apple](https://github.com/RapierXbox/ESP32-Sour-Apple)

**Community Contributors**: Thanks to everyone who helped improve nRFBox!
