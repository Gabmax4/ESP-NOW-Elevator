# ESP‑NOW Elevator — P2P Link with MAC Whitelist (Master / Slave)

Peer‑to‑peer **ESP‑NOW** link that pairs two ESP devices by **MAC whitelist**, so **only the authorized nodes exchange frames**. The **master** (emitter) sends elevator commands; the **slave** (receiver) drives relays or PLC inputs locally. Designed for **low latency**, **no access point**, and a clear **failsafe** path.

> Field tests achieved **~480 m line‑of‑sight** point‑to‑point range with proper antennas and channel selection. Your mileage will vary by country limits, environment, and modules used.

---

## Why this matters (OT / IoT)

- Deterministic **field link** without an AP or Internet.
- **MAC‑bound pairing**: frames from unknown devices are ignored.
- Works in **RF‑noisy** areas; add retries and choose the RF channel.
- **Safety posture**: remote link only **requests**; the local slave enforces **interlocks** and **STOP on link loss**.

---

## Architecture

```mermaid
flowchart LR
  MASTER[ESP-NOW Master] --> SLAVE[ESP-NOW Slave]
  SLAVE --> MASTER
  SLAVE --> IO[Elevator IO - relays and PLC]
```
*(Two arrows between MASTER and SLAVE indicate bidirectional messaging for acks and pongs.)*

---

## Repository layout

```
/firmware
  Elevador.ino      # MASTER (emitter) -> set SLAVE MAC here
  Receptor.ino      # SLAVE  (receiver) -> optional MASTER MAC whitelist
/docs
  wiring.md         # add relay or PLC wiring notes (optional)
mac_config.example.h  # template for MAC addresses and ESP-NOW channel
mac_config.h          # your local copy (ignored by Git)
.gitignore
LICENSE
README.md
```

> Copy `mac_config.example.h` to **`mac_config.h`** and fill your MAC addresses and **same channel** for both devices. `mac_config.h` is **.gitignored** so you never publish device IDs by mistake.

---

## How the MAC pairing works

- **Whitelist**: add the peer's 6‑byte MAC to ESP‑NOW. Frames from other senders are dropped early.  
- **Channel**: both devices must use the **same Wi‑Fi channel** (e.g., 3, 6, or 11).  
- **Acks**: the master checks the radio send callback and can also expect an app‑level **PONG**.  
- **Sequence id**: increment a 32‑bit `seq` to ignore duplicates on the slave.

---

## Minimal setup (ESP8266 style)

### Master (Elevador.ino)
```cpp
#include <ESP8266WiFi.h>
#include <espnow.h>
#include "mac_config.h"  // defines SLAVE_MAC[6], ESPNOW_CHANNEL

typedef struct {
  uint8_t cmd;   // 0 STOP, 1 UP, 2 DOWN, 3 DOOR_OPEN, 4 DOOR_CLOSE, 10 PING
  uint32_t seq;
} pkt_t;

void onSend(uint8_t* mac, uint8_t status) {
  // status == 0 => delivered to radio; app-level PONG is separate
}

void setup() {
  WiFi.mode(WIFI_STA);
  wifi_set_channel(ESPNOW_CHANNEL);
  if (esp_now_init() != 0) { /* handle error */ }
  esp_now_set_self_role(ESP_NOW_ROLE_CONTROLLER);
  esp_now_register_send_cb(onSend);
  esp_now_add_peer(SLAVE_MAC, ESP_NOW_ROLE_SLAVE, ESPNOW_CHANNEL, NULL, 0);
}
```

### Slave (Receptor.ino)
```cpp
#include <ESP8266WiFi.h>
#include <espnow.h>
#include "mac_config.h"  // optional: MASTER_MAC[6]

void onRecv(uint8_t* mac, uint8_t* data, uint8_t len) {
  // parse command, validate interlocks, drive outputs
}

void setup() {
  WiFi.mode(WIFI_STA);
  wifi_set_channel(ESPNOW_CHANNEL);
  if (esp_now_init() != 0) { /* handle error */ }
  esp_now_set_self_role(ESP_NOW_ROLE_SLAVE);
  esp_now_register_recv_cb(onRecv);
  // Optional whitelist on the slave:
  // esp_now_add_peer(MASTER_MAC, ESP_NOW_ROLE_CONTROLLER, ESPNOW_CHANNEL, NULL, 0);
}
```

> **ESP32**: Use `esp_now_init()`, fill `esp_now_peer_info_t`, and call `esp_now_add_peer(&peer)`. The concept is identical (STA mode, same channel, add peer by MAC, callbacks).

---

## Command set (suggested)

| ID | Name        | Description                              |
|---:|-------------|------------------------------------------|
|  0 | STOP        | Drop outputs to safe state immediately   |
|  1 | UP          | Request upward motion                    |
|  2 | DOWN        | Request downward motion                  |
|  3 | DOOR_OPEN   | Request door open                        |
|  4 | DOOR_CLOSE  | Request door close                       |
| 10 | PING        | Link test; slave may respond with PONG   |

---

## Failsafe and safety

- **Link loss ⇒ STOP**: if no frames for *N* ms, force a safe output state.  
- **Local interlocks first**: wire limit switches and door sensors to override any command.  
- **Watchdog**: enable both hardware WDT and app‑level timeouts.  
- **Integrity**: for critical installs, add an HMAC over the payload + rolling `seq` to mitigate spoofing/replay. ESP‑NOW MAC filtering is helpful but **not cryptographic** by itself.

---

## Range and channel tips

- Achieved **~480 m LOS** master↔slave with proper antennas and careful channel choice.  
- Try channels **1 / 6 / 11**; measure **RSSI** and pick the quietest.  
- Keep modules away from metal enclosures; add ground planes and short RF paths.

---

## Build and flash

1. **Get MACs** on both boards (`WiFi.macAddress()` via Serial).  
2. Copy `mac_config.example.h` → `mac_config.h` and fill `SLAVE_MAC`, optional `MASTER_MAC`, and `ESPNOW_CHANNEL`.  
3. Flash **Receptor.ino** (slave) first, then **Elevador.ino** (master).  
4. Verify: master `PING` → slave `PONG`; measure command→relay latency with a scope.

---

## Metrics to log (good for interviews)

- Command latency (master to relay): `__ ms`  
- Packet loss over 2 minutes: `__ %`  
- Typical RSSI at install location: `__ dBm`  
- Recovery time after link drop: `__ ms`

---

## Troubleshooting

- Not pairing? Ensure **WIFI_STA** mode and **same channel** on both.  
- `esp_now_add_peer` fails: MAC must be 6 bytes in hex; clear old peers.  
- Random stops: check power supply, retry settings, and antenna placement.

---

## License

Licensed under the **MIT License**. See [LICENSE](LICENSE).