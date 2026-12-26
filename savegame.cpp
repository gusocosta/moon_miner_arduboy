#include "game.h"
#include <EEPROM.h>

// Usa a area livre da EEPROM apos as configuracoes internas da Arduboy2 (0..15).
// Total: 16 + 811 = 827 bytes de 1024 disponiveis.
#define SAVE_BASE     ((uint16_t)EEPROM_STORAGE_SPACE_START)
#define SAVE_MAGIC    0xA5
#define SAVE_VERSION  1

#define SV_MAGIC      0
#define SV_VERSION    1
#define SV_CHECKSUM   2
#define SV_SEED       3   // 4 bytes
#define SV_COINS      7   // 4 bytes
#define SV_DAY        11  // 2 bytes
#define SV_UPGRADES   13  // 5 bytes
#define SV_FLAGS      18  // 1 byte
#define SV_INV        19  // 20 bytes
#define SV_SEEN       39  // 4 bytes
#define SV_BITS       43  // MINED_BITS_BYTES (768)
#define SAVE_SIZE     (SV_BITS + MINED_BITS_BYTES)

static_assert(SAVE_BASE + SAVE_SIZE <= 1024, "Save excede a EEPROM de 1 KB");

static void write_u32_le(uint16_t addr, uint32_t v) {
  EEPROM.update(addr + 0, (uint8_t)(v & 0xFF));
  EEPROM.update(addr + 1, (uint8_t)((v >> 8) & 0xFF));
  EEPROM.update(addr + 2, (uint8_t)((v >> 16) & 0xFF));
  EEPROM.update(addr + 3, (uint8_t)((v >> 24) & 0xFF));
}

static uint32_t read_u32_le(uint16_t addr) {
  return  (uint32_t)EEPROM.read(addr + 0) |
         ((uint32_t)EEPROM.read(addr + 1) << 8) |
         ((uint32_t)EEPROM.read(addr + 2) << 16) |
         ((uint32_t)EEPROM.read(addr + 3) << 24);
}

static uint8_t compute_checksum() {
  uint8_t sum = 0;
  for (uint16_t i = 1; i < SAVE_SIZE - 1; i++) {
    sum = (uint8_t)(sum + EEPROM.read(SAVE_BASE + i));
  }
  return sum;
}

bool check_save_exists() {
  return EEPROM.read(SAVE_BASE + SV_MAGIC) == SAVE_MAGIC;
}

void save_game() {
  // Invalida a assinatura primeiro; grava o magic por ultimo (protecao contra queda no meio do save)
  EEPROM.update(SAVE_BASE + SV_MAGIC, 0);
  EEPROM.update(SAVE_BASE + SV_VERSION, SAVE_VERSION);

  write_u32_le(SAVE_BASE + SV_SEED, map_seed);
  write_u32_le(SAVE_BASE + SV_COINS, player_coins);
  EEPROM.update(SAVE_BASE + SV_DAY + 0, (uint8_t)(day & 0xFF));
  EEPROM.update(SAVE_BASE + SV_DAY + 1, (uint8_t)(day >> 8));

  for (uint8_t i = 0; i < UP_COUNT; i++) {
    EEPROM.update(SAVE_BASE + SV_UPGRADES + i, upgrades[i]);
  }
  EEPROM.update(SAVE_BASE + SV_FLAGS, portal_flags);

  for (uint8_t i = 0; i < INV_TYPES; i++) {
    EEPROM.update(SAVE_BASE + SV_INV + i, inventory[i]);
  }
  write_u32_le(SAVE_BASE + SV_SEEN, seen_mask);

  for (uint16_t i = 0; i < MINED_BITS_BYTES; i++) {
    EEPROM.update(SAVE_BASE + SV_BITS + i, mined_bits[i]);
  }

  EEPROM.update(SAVE_BASE + SV_CHECKSUM, compute_checksum());
  EEPROM.update(SAVE_BASE + SV_MAGIC, SAVE_MAGIC);
}

bool load_game() {
  if (!check_save_exists()) return false;
  if (EEPROM.read(SAVE_BASE + SV_VERSION) != SAVE_VERSION) return false;
  if (compute_checksum() != EEPROM.read(SAVE_BASE + SV_CHECKSUM)) return false;

  map_seed     = read_u32_le(SAVE_BASE + SV_SEED);
  player_coins = read_u32_le(SAVE_BASE + SV_COINS);
  day          = (uint16_t)EEPROM.read(SAVE_BASE + SV_DAY) |
                 ((uint16_t)EEPROM.read(SAVE_BASE + SV_DAY + 1) << 8);

  for (uint8_t i = 0; i < UP_COUNT; i++) {
    upgrades[i] = EEPROM.read(SAVE_BASE + SV_UPGRADES + i);
  }
  portal_flags = EEPROM.read(SAVE_BASE + SV_FLAGS);

  for (uint8_t i = 0; i < INV_TYPES; i++) {
    uint8_t v = EEPROM.read(SAVE_BASE + SV_INV + i);
    inventory[i] = (v > backpack_capacity()) ? backpack_capacity() : v; // protecao basica
  }
  // Garante soma do inventario coerente com a capacidade carregada
  uint16_t total = inventory_total();
  const uint8_t cap = backpack_capacity();
  for (int8_t i = INV_TYPES - 1; i >= 0 && total > cap; i--) {
    while (inventory[i] && total > cap) {
      inventory[i]--;
      total--;
    }
  }

  seen_mask = read_u32_le(SAVE_BASE + SV_SEEN);
  for (uint16_t i = 0; i < MINED_BITS_BYTES; i++) {
    mined_bits[i] = EEPROM.read(SAVE_BASE + SV_BITS + i);
  }

  world_clear_cache();
  miner.flags = 0;
  miner.shake_x = miner.shake_y = 0;
  miner.health = 0;
  miner.x = miner.target_x = (uint16_t)PORTAL_X * 64;
  miner.y = miner.target_y = 4 * 64;
  miner.oxygen = max_oxygen_value();
  base_player_x = 50;
  current_state = state_base_interior;
  return true;
}
