# ESP-NOW Elevator — P2P Link with MAC Whitelist (Master/Slave)

Peer-to-peer ESP-NOW link that pairs two ESP devices by **MAC whitelist**, so only the authorized nodes communicate. The **master** (emitter) sends elevator commands; the **slave** (receiver) drives relays/PLC inputs locally. Designed for **low latency**, **no AP/Internet**, and a clear **failsafe** story.

> Your files can be named either like this repo suggests (`Elevador.ino` = master, `Receptor.ino` = slave), or the older names (`Control_Elevador_Ave.ino` = master, `Elevador_Ave.ino` = slave). Functionally they are the same roles.

---

## Why this matters (OT/IoT)
- Deterministic field link without an access point.
- MAC-bound pairing: traffic is ignored unless it comes from the whitelisted peer.
- Works in RF-noisy areas; simple retries and channel selection.
- Safety posture: remote link only **requests**; local logic enforces **interlocks** and **STOP** on link loss.

---

## Architecture

```mermaid
flowchart LR
  MASTER[ESP-NOW Master] --> SLAVE[ESP-NOW Slave]
  SLAVE --> MASTER
  SLAVE --> IO[Elevator IO (relays / PLC inputs)]
```
*(Two arrows show bidirectional messaging for acks/pongs.)*

---

## Folder layout (recommended)

```
/firmware
  Elevador.ino        # master (emitter) -> set SLAVE MAC here
  Receptor.ino        # slave (receiver) -> can also whitelist MASTER MAC
/docs
  wiring.md           # add relay/PLC wiring notes
mac_config.example.h  # template for your MACs and channel
.gitignore
README.md
LICENSE
```

> Tip: copy `mac_config.example.h` to **`mac_config.h`** and fill your MAC addresses. `mac_config.h` is **git-ignored** so you don't publish device IDs by accident.

---

## How MAC pairing works

**Whitelist:** we add the peer's 6-byte MAC to ESP-NOW. Frames from other senders are dropped.  
**Channel:** both devices must use the **same Wi-Fi channel**.  
**Acks:** the master expects a send callback result and (optionally) a `PONG` from the slave.

### Minimal ESP8266-style setup (master)

```cpp
#include <ESP8266WiFi.h>
#include <espnow.h>
#include "mac_config.h"  // defines SLAVE_MAC[6], ESPNOW_CHANNEL

typedef struct {
  uint8_t version;
  uint8_t cmd;   // 0=STOP,1=UP,2=DOWN,3=DOOR_OPEN,4=DOOR_CLOSE,10=PING
  uint32_t seq;
} packet_t;

void onSend(uint8_t* mac, uint8_t status) {
  // status == 0 means delivered to radio; app-level PONG is separate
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

### Minimal ESP8266-style receive (slave)

```cpp
#include <ESP8266WiFi.h>
#include <espnow.h>
#include "mac_config.h"  // optional: MASTER_MAC[6], ESPNOW_CHANNEL

void onRecv(uint8_t* mac, uint8_t* data, uint8_t len) {
  // parse packet and drive local IO safely (interlocks first)
}

void setup() {
  WiFi.mode(WIFI_STA);
  wifi_set_channel(ESPNOW_CHANNEL);
  if (esp_now_init() != 0) { /* handle error */ }
  esp_now_set_self_role(ESP_NOW_ROLE_SLAVE);
  esp_now_register_recv_cb(onRecv);
  // optional: whitelist only the master
  // esp_now_add_peer(MASTER_MAC, ESP_NOW_ROLE_CONTROLLER, ESPNOW_CHANNEL, NULL, 0);
}
```

> ESP32 uses `esp_now_init()` and `esp_now_peer_info_t` with `esp_now_add_peer(&peer)`. The idea is identical: set STA mode, pick a channel, add peer by MAC, send/receive callbacks.

---

## Build & Flash (step-by-step)

1. **Get both MACs** (Serial print `WiFi.macAddress()` on each board).  
2. Copy `mac_config.example.h` to `mac_config.h` and fill:
   - `SLAVE_MAC` (on the master) and optional `MASTER_MAC` (on the slave).
   - `ESPNOW_CHANNEL` (same on both, e.g., 3 or 6).  
3. Open **`Elevador.ino`** (master) and **`Receptor.ino`** (slave).  
4. Flash slave first, then master.  
5. Serial monitor: master should log `PING -> PONG`.  
6. Verify relays/PLC inputs toggle only when valid commands arrive.

---

## Command set (suggested)

| ID | Name        | Description                            |
|---:|-------------|----------------------------------------|
|  0 | STOP        | Immediately drop outputs to safe state |
|  1 | UP          | Request upward motion                   |
|  2 | DOWN        | Request downward motion                 |
|  3 | DOOR_OPEN   | Request door open                       |
|  4 | DOOR_CLOSE  | Request door close                      |
| 10 | PING        | Link test; slave may respond with PONG  |

---

## Failsafe and safety

- **Link loss -> STOP.** If no frames for N ms, force a safe stop.  
- **Local interlocks first.** Limit switches and door sensors must be hard-wired and take precedence.  
- **Edge validation.** The slave validates state before energizing any output.  
- **Watchdog.** Enable both WDTs (MCU and app-level timeouts).

> ESP-NOW MAC filtering is helpful but **not cryptographic**. For critical systems, add an HMAC over the payload and a rolling sequence number to defeat replay.

---

## Metrics to report (fill during a test)

- Command latency (master to physical relay): `__ ms`  
- Packet loss over 2 minutes: `__ %`  
- RSSI typical at install location: `__ dBm`  
- Recovery time after link drop: `__ ms`

---

## Troubleshooting

- Not pairing? Ensure both are in **WIFI_STA** and on the **same channel**.  
- `esp_now_add_peer` fails: clear or reflash peers; MAC must be 6 bytes in hex.  
- Random stops: check power supply and add retries with sequence numbers.

---

## License
MIT — see [LICENSE](LICENSE).