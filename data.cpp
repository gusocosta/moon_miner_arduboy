#include "config.h"

// Nomes dos 16 itens (todos em PROGMEM)
static const char nm_coal[] PROGMEM = "Coal";
static const char nm_cop[]  PROGMEM = "Copper";
static const char nm_brz[]  PROGMEM = "Bronze";
static const char nm_irn[]  PROGMEM = "Iron";
static const char nm_stl[]  PROGMEM = "Steel";
static const char nm_tit[]  PROGMEM = "Titanium";
static const char nm_plt[]  PROGMEM = "Platinum";
static const char nm_mit[]  PROGMEM = "Mithril";
static const char nm_qtz[]  PROGMEM = "Quartz";
static const char nm_amt[]  PROGMEM = "Amethyst";
static const char nm_top[]  PROGMEM = "Topaz";
static const char nm_opl[]  PROGMEM = "Opal";
static const char nm_sap[]  PROGMEM = "Saphire";
static const char nm_rub[]  PROGMEM = "Ruby";
static const char nm_esm[]  PROGMEM = "Emerald";
static const char nm_dia[]  PROGMEM = "Diamond";

const char* const inv_names[INV_TYPES] PROGMEM = {
  nm_coal, nm_cop, nm_brz, nm_irn, nm_stl, nm_tit, nm_plt, nm_mit,
  nm_qtz, nm_amt, nm_top, nm_opl, nm_sap, nm_rub, nm_esm, nm_dia
};

static const char up_pick[] PROGMEM = "Pickaxe";
static const char up_bag[]  PROGMEM = "Bag";
static const char up_o2[]   PROGMEM = "Oxygen";
static const char up_boot[] PROGMEM = "Boots";
static const char up_ship[] PROGMEM = "Fix Ship";

const char* const upg_names[UP_COUNT] PROGMEM = {
  up_pick, up_bag, up_o2, up_boot, up_ship
};

// Valores calibrados com 64 sementes por camada. A renda mediana sobe de
// $114 no nivel 0 para $25.040 no nivel 6 (rotas com 90% da mochila + retorno).
const uint16_t inv_sell_price[INV_TYPES] PROGMEM = {
  2, 6, 12, 22, 40, 75, 140, 300,
  20, 35, 60, 100, 170, 280, 450, 900
};

// Em uma expedicao mediana da etapa anterior da para comprar os 2 upgrades
// mais baratos, mas nao o trio. O reparo final continua custando $100.000.
const uint16_t upgrade_cost_pickaxe[6] PROGMEM = {
  80, 180, 500, 950, 2200, 6500
};
const uint16_t upgrade_cost_bag[6] PROGMEM = {
  50, 120, 350, 650, 1500, 4500
};
const uint16_t upgrade_cost_oxygen[6] PROGMEM = {
  60, 140, 400, 750, 1700, 5200
};
const uint16_t upgrade_cost_boots[2] PROGMEM = { 700, 7500 };

const uint8_t bag_capacity_table[7] PROGMEM = {
  20, 28, 38, 50, 64, 80, 100
};

// Unidades de O2 para rotas medianas de 90% + retorno, com folga de 8%.
// Duracoes simuladas: 25, 68, 41, 74, 60, 73 e 97 segundos, respectivamente.
// As diferencas nao sao monotonicas porque os portais encurtam algumas rotas.
const uint16_t oxygen_max_table[7] PROGMEM = {
  28, 77, 47, 87, 72, 89, 120
};

// Velocidade em subpixels por frame (30 FPS): 8=1px, 12=1.5px, 16=2px
const uint8_t speed_sub_table[3] PROGMEM = { 8, 12, 16 };

// Sete estagios de equipamento (indices 0..6, seis compras).
const uint8_t pickaxe_power_table[7] PROGMEM = { 1, 2, 4, 7, 12, 20, 32 };

// Sete camadas de 22 blocos (a ultima tem 21 ate a bedrock):
// 5..27, 28..49, 50..71, 72..93, 94..115, 116..137, 138..158.
const uint8_t metal_depths[7] PROGMEM = {
  5, 28, 50, 72, 94, 116, 138
};
// Ruby e Emerald dividem a camada 5; Diamond acompanha Mithril na camada 6.
const uint8_t gem_depths[8] PROGMEM = {
  5, 28, 50, 72, 94, 116, 127, 138
};

// 1,2%; 1,2%; 1,3%; 1,3%; 1,4%; 1,5%; 1,6%; 1,8% por bloco na faixa ativa.
// Mantem as gemas raras sem transformar a descoberta exigida em um longo grind.
const uint16_t gem_chance_table[8] PROGMEM = {
  786, 786, 852, 852, 917, 983, 1049, 1180
};

const uint16_t metal_hardness[7] PROGMEM = {
  15, 30, 60, 105, 180, 300, 480
};
const uint16_t gem_hardness[8] PROGMEM = {
  30, 60, 120, 210, 360, 600, 840, 960
};

// Com a picareta da mesma camada, terra e metal do tier atual levam
// respectivamente 0,40 s e 0,50 s por bloco; gemas do tier levam 1,0 s.
const uint16_t dirt_hardness_table[7] PROGMEM = {
  12, 24, 48, 84, 144, 240, 384
};
