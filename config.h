#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <avr/pgmspace.h>

// =============================================================
// TELA E MAPA (port Arduboy: 48 x 160 blocos)
// =============================================================
#define block_size    8
#define screen_width  128
#define screen_height 64
#define map_width     48
#define max_depth     160
#define MINED_BITS_BYTES (map_width * max_depth / 8)

static_assert(map_width % 8 == 0, "map_width precisa ser multiplo de 8 para o bitset");

const uint8_t PORTAL_X   = map_width / 2; // 24
const uint8_t PORTAL_1_Y = 50;            // limite entre as camadas 1 e 2
const uint8_t PORTAL_2_Y = 94;            // limite entre as camadas 3 e 4

// Flags em portal_flags
#define PF_PORTAL_1 0x01
#define PF_PORTAL_2 0x02

// =============================================================
// TIPOS DE BLOCO E INVENTARIO
// 16 tipos coletaveis: indice 0 = carvao, 1..7 = metais, 8..15 = gemas
// =============================================================
enum block_type : uint8_t {
  air = 0, dirt = 1, coal = 2, bedrock = 99,
  ore_copper = 10, ore_bronze, ore_iron, ore_steel, ore_titanium,
  ore_platinum, ore_mithril,
  gem_quartz = 20, gem_amethyst, gem_topaz, gem_opal,
  gem_sapphire, gem_ruby, gem_emerald, gem_diamond
};

#define INV_COAL       0
#define INV_METAL_BASE 1
#define INV_GEM_BASE   8
#define INV_TYPES      16

// Upgrades: indices no array upgrades[5]
#define UP_PICKAXE 0
#define UP_BAG     1
#define UP_OXYGEN  2
#define UP_BOOTS   3
#define UP_SHIP    4
#define UP_COUNT   5

// Numero maximo de niveis comprados por upgrade (nivel inicial = 0, final = 6)
const uint8_t UP_MAX_PICKAXE = 6;
const uint8_t UP_MAX_BAG     = 6;
const uint8_t UP_MAX_OXYGEN  = 6;
const uint8_t UP_MAX_BOOTS   = 2;
const uint8_t UP_MAX_SHIP    = 1;
#define UPGRADE_SHIP_COST 30000UL

// Mascara com os 16 bits de seen_mask (todos os minerios/gemas ja minerados 1x)
#define ALL_MINERALS_MASK ((1UL << INV_TYPES) - 1UL)

// =============================================================
// ESTADOS DO JOGO E MENUS
// =============================================================
enum game_state : uint8_t {
  state_title,
  state_gameplay,
  state_base_interior,
  state_inventory,
  state_shop_sell,
  state_shop_upgrades,
  state_win,
  state_gameover,
  state_prologue
};

enum MenuType : uint8_t { MENU_INVENTORY, MENU_SELL, MENU_UPGRADES };
enum MenuMode : uint8_t { MMODE_BROWSE, MMODE_CONFIRM };

#define MENU_VISIBLE_ROWS 5

// Flags do jogador
#define PF_MOVING 0x01
#define PF_MINING 0x02

struct PlayerData {
  uint16_t x, y;               // posicao em subpixels (8 subpixels = 1 pixel)
  uint16_t target_x, target_y; // destino em subpixels
  uint16_t health;             // vida restante do bloco minerado
  uint16_t oxygen;             // segundos de oxigenio restantes
  uint8_t flags;               // PF_MOVING | PF_MINING
  uint8_t mining_x, mining_y;  // coordenadas do bloco em mineracao
  int8_t shake_x, shake_y;     // deslocamento visual de shake (px)
};

struct MenuState {
  uint8_t type;
  uint8_t mode;
  uint8_t cursor;
  uint8_t scroll;
  uint8_t list_size;
  uint8_t confirm_value;
  uint8_t confirm_max;
};

// =============================================================
// GLOBAIS (definidos em miner_arduboy.ino)
// =============================================================
extern uint8_t  mined_bits[MINED_BITS_BYTES];
extern uint8_t  portal_flags;
extern uint32_t map_seed;
extern int16_t  camera_x, camera_y;
extern uint32_t player_coins;
extern uint16_t day;
extern uint8_t  upgrades[UP_COUNT];
extern uint8_t  inventory[INV_TYPES];
extern uint32_t seen_mask;
extern PlayerData miner;
extern MenuState menu;
extern uint8_t  current_state;
extern uint8_t  base_player_x;
extern uint32_t win_start_time;
extern uint8_t  prologue_step;
extern uint32_t play_time_ms;

// Mascara do feedback de compra falha no shop (pisca o que falta: 2x em passos de 0,3 s)
#define SHOP_BLINK_PRICE 0x01
#define SHOP_BLINK_ORE   0x02
#define SHOP_BLINK_GEM   0x04
extern uint8_t  shop_blink_mask;
extern uint32_t shop_blink_start;

// =============================================================
// TABELAS EM FLASH (definidas em data.cpp)
// =============================================================
extern const uint16_t inv_sell_price[INV_TYPES] PROGMEM;
extern const char* const inv_names[INV_TYPES] PROGMEM;
extern const char* const upg_names[UP_COUNT] PROGMEM;

extern const uint16_t upgrade_cost_pickaxe[6] PROGMEM;
extern const uint16_t upgrade_cost_bag[6] PROGMEM;
extern const uint16_t upgrade_cost_oxygen[6] PROGMEM;
extern const uint16_t upgrade_cost_boots[2] PROGMEM;

extern const uint8_t  bag_capacity_table[7] PROGMEM;
extern const uint16_t oxygen_max_table[7] PROGMEM;
extern const uint8_t  speed_sub_table[3] PROGMEM;
extern const uint8_t  pickaxe_power_table[7] PROGMEM;

extern const uint8_t  metal_depths[7] PROGMEM;
extern const uint8_t  gem_depths[8] PROGMEM;     // inicio da faixa (minimo)
extern const uint8_t  gem_max_depths[8] PROGMEM; // fim da faixa (inclusivo)
extern const uint16_t gem_chance_table[8] PROGMEM;
extern const uint16_t metal_hardness[7] PROGMEM;
extern const uint16_t gem_hardness[8] PROGMEM;
extern const uint16_t dirt_hardness_table[7] PROGMEM;

// =============================================================
// FUNCOES INLINE DE INVENTARIO E STATUS DERIVADOS
// Atributos derivados sao lidos direto das tabelas: sem copias
// dessincronizadas de picareta, velocidade, mochila ou oxigenio maximo.
// =============================================================
inline uint8_t backpack_capacity() {
  return pgm_read_byte(&bag_capacity_table[upgrades[UP_BAG]]);
}

inline uint16_t max_oxygen_value() {
  return pgm_read_word(&oxygen_max_table[upgrades[UP_OXYGEN]]);
}

inline uint8_t current_pickaxe_power() {
  return pgm_read_byte(&pickaxe_power_table[upgrades[UP_PICKAXE]]);
}

inline uint16_t inventory_total() {
  uint16_t total = 0;
  for (uint8_t i = 0; i < INV_TYPES; i++) total += inventory[i];
  return total;
}

inline bool inventory_has_space() {
  return inventory_total() < backpack_capacity();
}

inline int8_t block_to_inv_index(uint8_t t) {
  if (t == coal) return INV_COAL;
  if (t >= ore_copper && t <= ore_mithril) return INV_METAL_BASE + (t - ore_copper);
  if (t >= gem_quartz && t <= gem_diamond) return INV_GEM_BASE + (t - gem_quartz);
  return -1;
}

// Indices em inventory[] dos materiais exigidos para o proximo nivel:
// Picareta: Bronze..Mithril e Amethyst..Emerald
// Mochila:  Bronze..Mithril e Quartz..Ruby
// Oxigenio: Copper..Platinum e Quartz..Ruby
// Botas:    Iron+Opal e Platinum+Emerald (inalterado).
inline void upgrade_requirements(uint8_t upg_id, uint8_t& ore_inv, uint8_t& gem_inv) {
  if (upg_id == UP_BOOTS) {
    const bool second = (upgrades[UP_BOOTS] != 0);
    ore_inv = second ? 6 : 3; // Platinum : Iron
    gem_inv = second ? (uint8_t)(INV_GEM_BASE + 6) : (uint8_t)(INV_GEM_BASE + 3); // Emerald : Opal
    return;
  }

  uint8_t lvl = (uint8_t)(upgrades[upg_id] + 1);
  if (lvl > UP_MAX_PICKAXE) lvl = UP_MAX_PICKAXE; // evita indice fora da faixa ao exibir MAX
  if (upg_id == UP_PICKAXE) {
    ore_inv = (uint8_t)(lvl + 1);
    gem_inv = (uint8_t)(INV_GEM_BASE + lvl);
  } else if (upg_id == UP_BAG) {
    ore_inv = (uint8_t)(lvl + 1);
    gem_inv = (uint8_t)(INV_GEM_BASE + lvl - 1);
  } else { // UP_OXYGEN
    ore_inv = lvl;
    gem_inv = (uint8_t)(INV_GEM_BASE + lvl - 1);
  }
}

inline bool upgrade_materials_met(uint8_t upg_id) {
  if (upg_id == UP_SHIP) return (seen_mask & ALL_MINERALS_MASK) == ALL_MINERALS_MASK;
  uint8_t o, g;
  upgrade_requirements(upg_id, o, g);
  return (seen_mask & (1UL << o)) && (seen_mask & (1UL << g));
}

inline uint16_t inventory_remove(uint8_t idx, uint16_t amount) {
  if (idx >= INV_TYPES) return 0;
  uint16_t have = inventory[idx];
  uint16_t removed = amount < have ? amount : have;
  inventory[idx] = (uint8_t)(have - removed);
  return removed;
}

#endif
