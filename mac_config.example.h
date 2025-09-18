#ifndef MAC_CONFIG_EXAMPLE_H
#define MAC_CONFIG_EXAMPLE_H

// Set both devices to the same Wi-Fi channel (1..13).
// Example: 3 or 6 to avoid crowded channels.
#define ESPNOW_CHANNEL 3

// Slave (receiver) MAC address for the master to send to:
static const uint8_t SLAVE_MAC[6]  = { 0xAA, 0xBB, 0xCC, 0x11, 0x22, 0x33 };

// Optional: Master (emitter) MAC address for the slave to whitelist:
static const uint8_t MASTER_MAC[6] = { 0xDE, 0xAD, 0xBE, 0xEF, 0xFE, 0xED };

#endif  // MAC_CONFIG_EXAMPLE_H