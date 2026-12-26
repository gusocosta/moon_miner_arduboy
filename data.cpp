#include "config.h"

// Nomes curtos unicos para inventario, venda e upgrades (todos em PROGMEM)
static const char nm_coal[]   PROGMEM = "Coal";
static const char nm_cop[]    PROGMEM = "Copper";
static const char nm_brz[]    PROGMEM = "Bronze";
static const char nm_irn[]    PROGMEM = "Iron";
static const char nm_stl[]    PROGMEM = "Steel";
static const char nm_tit[]    PROGMEM = "Titani";
static const char nm_tng[]    PROGMEM = "Tungst";
static const char nm_plt[]    PROGMEM = "Platin";
static const char nm_mit[]    PROGMEM = "Mithril";
static const char nm_ada[]    PROGMEM = "Adaman";
static const char nm_qtz[]    PROGMEM = "Quartz";
static const char nm_amt[]    PROGMEM = "Ametis";
static const char nm_top[]    PROGMEM = "Topaz";
static const char nm_opl[]    PROGMEM = "Opal";
static const char nm_aqu[]    PROGMEM = "Aquama";
static const char nm_sap[]    PROGMEM = "Saphir";
static const char nm_rub[]    PROGMEM = "Ruby";
static const char nm_esm[]    PROGMEM = "Esmer";
static const char nm_jad[]    PROGMEM = "Jade";
static const char nm_dia[]    PROGMEM = "Diamnd";

const char* const inv_names[INV_TYPES] PROGMEM = {
  nm_coal, nm_cop, nm_brz, nm_irn, nm_stl,
  nm_tit, nm_tng, nm_plt, nm_mit, nm_ada,
  nm_qtz, nm_amt, nm_top, nm_opl, nm_aqu,
  nm_sap, nm_rub, nm_esm, nm_jad, nm_dia
};

static const char up_pick[]  PROGMEM = "Pickaxe";
static const char up_bag[]   PROGMEM = "Bag";
static const char up_o2[]    PROGMEM = "Oxygen";
static const char up_boot[]  PROGMEM = "Boots";
static const char up_ship[]  PROGMEM = "Fix Ship";

const char* const upg_names[UP_COUNT] PROGMEM = {
  up_pick, up_bag, up_o2, up_boot, up_ship
};

// Precos de venda (ate 1000 -> uint16_t)
const uint16_t inv_sell_price[INV_TYPES] PROGMEM = {
  2,
  3, 5, 8, 14, 25, 40, 65, 95, 160,
  10, 30, 50, 80, 120, 160, 280, 420, 650, 1000
};

const uint16_t upgrade_cost_pickaxe[9] PROGMEM = {
  150, 500, 1200, 3000, 4500, 7000, 10000, 12000, 15000
};
const uint16_t upgrade_cost_bag[9] PROGMEM = {
  100, 400, 1000, 2800, 4000, 6000, 9500, 11000, 13000
};
const uint16_t upgrade_cost_oxygen[9] PROGMEM = {
  200, 600, 1500, 3500, 6000, 8500, 11000, 13500, 17000
};
const uint16_t upgrade_cost_boots[2] PROGMEM = { 600, 7500 };

const uint8_t bag_capacity_table[10] PROGMEM = {
  20, 25, 30, 40, 50, 65, 80, 100, 120, 140
};
const uint16_t oxygen_max_table[10] PROGMEM = {
  100, 150, 200, 300, 400, 500, 650, 750, 1000, 1200
};
// Velocidade em subpixels por frame (30 FPS): 8=1px, 12=1.5px, 16=2px (valores originais)
const uint8_t speed_sub_table[3] PROGMEM = { 8, 12, 16 };
// Potencia das 10 brocas (indices 0..9, igual a enum original de 10 tiers)
const uint8_t pickaxe_power_table[10] PROGMEM = { 1, 2, 4, 8, 10, 13, 16, 50, 60, 80 };

// Distribuicao ajustada para max_depth = 160 (y <= 4 e ar na superficie)
const uint8_t metal_depths[9] PROGMEM = {
  14, 24, 36, 50, 66, 82, 98, 118, 136
};
const uint8_t gem_depths[10] PROGMEM = {
  18, 29, 43, 58, 75, 93, 108, 125, 138, 150
};
// Chance por bloco de cada gema na sua faixa: 0.05% ate 0.2% (escala 0..65535)
const uint16_t gem_chance_table[10] PROGMEM = {
  33, 44, 55, 66, 76, 87, 98, 109, 120, 131
};

const uint16_t metal_hardness[9] PROGMEM = {
  30, 45, 70, 110, 180, 280, 420, 650, 1000
};
const uint16_t gem_hardness[10] PROGMEM = {
  60, 90, 140, 220, 350, 500, 750, 1100, 1600, 2500
};
