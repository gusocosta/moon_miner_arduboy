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

// Precos de venda com reducao de 10% sobre a tabela anterior (inteiro truncado: v*9/10)
const uint16_t inv_sell_price[INV_TYPES] PROGMEM = {
  2,
  5, 9, 14, 25, 40, 67, 108, 171, 270,
  18, 31, 49, 76, 117, 171, 270, 405, 630, 900
};

// Custos calibrados por simulacao de progressao (~48-50 min ate a nave):
// picareta soma $73.900, mochila $67.660, oxigenio $79.540; botas inalteradas.
const uint16_t upgrade_cost_pickaxe[9] PROGMEM = {
  150, 350, 800, 1800, 3800, 7000, 12500, 19500, 28000
};
const uint16_t upgrade_cost_bag[9] PROGMEM = {
  90, 220, 550, 1200, 2600, 5500, 11000, 18500, 28000
};
const uint16_t upgrade_cost_oxygen[9] PROGMEM = {
  110, 280, 650, 1500, 3200, 6800, 13000, 22000, 32000
};
const uint16_t upgrade_cost_boots[2] PROGMEM = { 600, 7500 };

const uint8_t bag_capacity_table[10] PROGMEM = {
  20, 25, 30, 40, 50, 65, 80, 100, 120, 140
};
// Tanques de oxigenio com reducao de 15% de tempo em todos os niveis (-15% aplicado a tabela)
const uint16_t oxygen_max_table[10] PROGMEM = {
  85, 128, 170, 255, 340, 425, 553, 638, 850, 1020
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
// Chance por bloco de cada gema na sua faixa: ~1.0% ate ~2.2% (escala 0..65535).
// Necessario porque gemas especificas (Amethyst..Diamond) sao requisito de upgrade:
// com 0.05%-0.2% uma gema exigida poderia levar 15-30 min sozinha para aparecer.
const uint16_t gem_chance_table[10] PROGMEM = {
  655, 983, 983, 983, 983, 1049, 1049, 1114, 1180, 1442
};

const uint16_t metal_hardness[9] PROGMEM = {
  30, 45, 70, 110, 180, 280, 420, 650, 1000
};
const uint16_t gem_hardness[10] PROGMEM = {
  60, 90, 140, 220, 350, 500, 750, 1100, 1600, 2500
};

// Dureza da terra por camada (10 camadas delimitadas por metal_depths):
//   L1: y < 14 (5..13)          HP 12   (pow 1  -> 12 frames = 0,40 s)
//   L2: y 14..23                HP 22
//   L3: y 24..35                HP 40   (pow 1  -> 40 frames = 1,33 s  <-- referencia lvl 1 layer 3)
//   L4: y 36..49                HP 70
//   L5: y 50..65                HP 120
//   L6: y 66..81                HP 200
//   L7: y 82..97                HP 340
//   L8: y 98..117               HP 600
//   L9: y 118..135              HP 1300
//   L10: y 136..159 (ultimo)    HP 3200 (pow 80 -> 40 frames = 1,33 s  <-- mesma velocidade)
const uint16_t dirt_hardness_table[10] PROGMEM = {
  12, 22, 40, 70, 120, 200, 340, 600, 1300, 3200
};
