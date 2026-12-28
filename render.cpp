#include "game.h"
#include "sprites.h"
#include "font3x3.h"

// Textura de terra original (definida em miner.ino na versao ESP32), com header {8, 8} para SpritesB
static const uint8_t sp_dirt[] PROGMEM = {
  8, 8, 0x00, 0x44, 0x00, 0x11, 0x00, 0x44, 0x00, 0x11
};

static void drawText3x3(int16_t x, int16_t y, const char* text) {
  while (*text) {
    const uint8_t index = (uint8_t)(*text - 32);
    if (*text >= 32 && *text <= 122) {
      for (uint8_t row = 0; row < 3; row++) {
        const uint8_t bits = pgm_read_byte(&font3x3[index * 3 + row]);
        for (uint8_t col = 0; col < 3; col++) {
          arduboy.drawPixel(x + col, y + row, (bits & (1 << col)) ? WHITE : BLACK);
        }
      }
    }
    text++;
    x += 4;
  }
}

static void drawText3x3_P(int16_t x, int16_t y, PGM_P text) {
  while (true) {
    const char c = (char)pgm_read_byte(text++);
    if (c == '\0') break;
    if (c >= 32 && c <= 122) {
      const uint8_t index = (uint8_t)(c - 32);
      for (uint8_t row = 0; row < 3; row++) {
        const uint8_t bits = pgm_read_byte(&font3x3[index * 3 + row]);
        for (uint8_t col = 0; col < 3; col++) {
          arduboy.drawPixel(x + col, y + row, (bits & (1 << col)) ? WHITE : BLACK);
        }
      }
    }
    x += 4;
  }
}

static void draw_one_hint(int16_t x, int16_t y, PGM_P lbl, bool is_b) {
  SpritesB::drawSelfMasked(x, y, is_b ? sp_bt_b : sp_bt_a, 0);
  char buf[16];
  uint8_t n = 0;
  while (n < 15) {
    const char c = (char)pgm_read_byte(lbl + n);
    if (c == '\0') break;
    buf[n++] = c;
  }
  buf[n] = '\0';
  arduboy.setCursor((int16_t)(x + 10), y);
  arduboy.print(buf);
}

void draw_button_footer(PGM_P lbl1, bool b1_is_b, PGM_P lbl2, bool b2_is_b) {
  arduboy.setTextColor(WHITE);
  arduboy.setTextBackground(BLACK);
  const int16_t w1 = (int16_t)(10 + strlen_P(lbl1) * 6);
  if (lbl2 == nullptr) {
    const int16_t x1 = (int16_t)((128 - w1) / 2); // 1 indicacao: centralizada (centro x=64)
    draw_one_hint(x1, 55, lbl1, b1_is_b);
  } else {
    const int16_t w2 = (int16_t)(10 + strlen_P(lbl2) * 6);
    draw_one_hint((int16_t)(32 - w1 / 2), 55, lbl1, b1_is_b);
    draw_one_hint((int16_t)(96 - w2 / 2), 55, lbl2, b2_is_b);
  }
}

static const uint8_t* block_sprite(block_type t) {
  if (t == coal) return sp_coal;
  if (t >= ore_copper && t <= ore_mithril) {
    return (const uint8_t*)pgm_read_ptr(&metal_sprites[t - ore_copper]);
  }
  if (t >= gem_quartz && t <= gem_diamond) {
    return (const uint8_t*)pgm_read_ptr(&gem_sprites[t - gem_quartz]);
  }
  return sp_dirt;
}

static block_type inv_index_to_block(uint8_t i) {
  if (i == INV_COAL) return coal;
  if (i < INV_GEM_BASE) return (block_type)(ore_copper + (i - INV_METAL_BASE));
  return (block_type)(gem_quartz + (i - INV_GEM_BASE));
}

void draw_inv_row_sprite(int16_t x, int16_t y, uint8_t inv_idx, bool inverted) {
  const uint8_t* spr = block_sprite(inv_index_to_block(inv_idx));
  if (inverted) SpritesB::drawErase(x, y, spr, 0);       // linha selecionada (fundo branco): icone preto
  else SpritesB::drawSelfMasked(x, y, spr, 0);           // fundo preto: icone branco
}

static void draw_hud() {
  arduboy.fillRect(0, 0, 128, 5, BLACK);
  arduboy.drawFastHLine(28, 5, 78, WHITE); // 28..105

  // Caixa de profundidade (linha y do mapa)
  arduboy.fillRect(105, 5, 23, 8, BLACK);
  arduboy.drawRect(105, 5, 23, 8, WHITE);
  drawText3x3_P(107, 7, PSTR("y"));
  char num[6];
  u16_to_str((uint16_t)(miner.y >> 6), num);
  drawText3x3(115, 7, num);

  // Caixa de dias
  arduboy.fillRect(0, 5, 28, 8, BLACK);
  arduboy.drawRect(0, 5, 28, 8, WHITE);
  drawText3x3_P(2, 7, PSTR("day"));
  u16_to_str(day, num);
  drawText3x3(15, 7, num);

  // Barra de mochila
  SpritesB::drawSelfMasked(1, 1, icon_bag, 0);
  uint16_t bag_fill = ((uint32_t)inventory_total() * 53UL) / backpack_capacity();
  if (bag_fill > 53) bag_fill = 53;
  if (bag_fill > 0) arduboy.fillRect(6, 1, (uint8_t)bag_fill, 3, WHITE);

  // Barra de oxigenio
  SpritesB::drawSelfMasked(66, 1, icon_o2, 0);
  const uint16_t max_ox = max_oxygen_value();
  uint16_t ox_fill = max_ox ? (uint16_t)(((uint32_t)miner.oxygen * 53UL) / max_ox) : 0;
  if (ox_fill > 53) ox_fill = 53;
  if (ox_fill > 0) arduboy.fillRect(71, 1, (uint8_t)ox_fill, 3, WHITE);

  // Faixa central de avisos: A to Enter > Oxygen Low > Full.
  // O preenchimento apaga avisos anteriores antes de desenhar o atual.
  if (player_in_entry_zone()) {
    arduboy.fillRect(40, 6, 48, 10, BLACK);
    SpritesB::drawSelfMasked(43, 7, sp_bt_a, 0); // grupo de 42 px, centro ~64
    drawText3x3_P(54, 10, PSTR("to Enter"));    // texto verticalmente centrado no icone
  } else if (miner.oxygen * 5UL <= max_oxygen_value()) {
    arduboy.fillRect(40, 6, 48, 10, BLACK);
    drawText3x3_P(44, 10, PSTR("Oxygen Low")); // 39 px, centro ~64
  } else if (!inventory_has_space()) {
    arduboy.fillRect(40, 6, 48, 10, BLACK);
    drawText3x3_P(56, 10, PSTR("FULL"));       // 15 px, centro ~64
  }
}

static void draw_map_view() {
  const int16_t cam_x = camera_x;
  const int16_t cam_y = camera_y;
  world_sync_cache(cam_x, cam_y);
  const uint8_t sbx = (uint8_t)(cam_x >> 3);
  const uint8_t sby = (uint8_t)(cam_y >> 3);
  const uint8_t pox = (uint8_t)(cam_x & 7);
  const uint8_t poy = (uint8_t)(cam_y & 7);

  // Nave na superficie (y <= 4 e ar); a linha da terra e desenhada depois dos tiles
  if (sby <= 6) {
    const int16_t cy = (5 * block_size) - cam_y;
    const int16_t ship_x = (int16_t)PORTAL_X * block_size - 16 - cam_x;
    SpritesB::drawSelfMasked(ship_x, cy - 24, sp_ship, 0);
  }

  for (uint8_t sy = 0; sy < 9; sy++) {
    const uint8_t my = sby + sy;
    if (my >= max_depth) continue;
    if (my < 5) continue;

    for (uint8_t sx = 0; sx < 17; sx++) {
      const uint16_t mx16 = (uint16_t)sbx + sx;
      if (mx16 >= map_width) continue;
      const uint8_t mx = (uint8_t)mx16;

      const block_type t = get_active_block(mx, my);
      if (t == air) continue;

      const int16_t dx = (int16_t)sx * block_size - pox;
      const int16_t dy = (int16_t)sy * block_size - poy;

      if (t == bedrock) {
        arduboy.fillRect(dx, dy, block_size, block_size, WHITE);
      } else if (t == dirt) {
        SpritesB::drawOverwrite(dx, dy, sp_dirt, 0);
      } else {
        SpritesB::drawOverwrite(dx, dy, block_sprite(t), 0);
      }
    }
  }

  // Linha da terra desenhada DEPOIS dos tiles para ficar continua e visivel
  if (sby <= 6) {
    const int16_t cy = (5 * block_size) - cam_y;
    if (cy >= 0 && cy < 64) arduboy.drawLine(0, cy, 127, cy, WHITE);
  }

  // Portal 1
  {
    const int16_t sp_x = (int16_t)PORTAL_X * block_size - cam_x;
    const int16_t sp_y = (int16_t)PORTAL_1_Y * block_size - cam_y;
    if (sp_y >= -24 && sp_y <= 64) {
      arduboy.drawLine(sp_x - 8, sp_y + 15, sp_x + 14, sp_y + 15, WHITE);
      SpritesB::drawSelfMasked(sp_x - 4, sp_y + 2, sp_portal, 0);
      drawText3x3_P(sp_x + 2, sp_y - 4, PSTR(">>"));
    }
  }

  // Portal 2
  {
    const int16_t sp_x = (int16_t)PORTAL_X * block_size - cam_x;
    const int16_t sp_y = (int16_t)PORTAL_2_Y * block_size - cam_y;
    if (sp_y >= -24 && sp_y <= 64) {
      arduboy.drawLine(sp_x - 8, sp_y + 15, sp_x + 16, sp_y + 15, WHITE);
      SpritesB::drawSelfMasked(sp_x - 4, sp_y + 2, sp_portal, 0);
      drawText3x3_P(sp_x + 2, sp_y - 4, PSTR(">>>"));
    }
  }
}

static void draw_player() {
  const int16_t px = (int16_t)(miner.x >> 3) - camera_x + miner.shake_x;
  const int16_t py = (int16_t)(miner.y >> 3) - camera_y + miner.shake_y;
  // Contorno de 1 px pre-calculado em PROGMEM (apaga so o contorno, sem caixa preta)
  SpritesB::drawErase(px - 1, py - 1, sp_player_outline, 0);
  SpritesB::drawSelfMasked(px, py, sp_player, 0);
}

static void draw_game() {
  arduboy.clear();
  draw_map_view();
  draw_player();
  draw_hud();
}

static void draw_ore_frames() {
  // 16 minerais em duas fileiras de 8, centralizados acima do balcao
  for (uint8_t i = 0; i < INV_TYPES; i++) {
    const uint8_t col = i % 8;
    const uint8_t row = i / 8;
    const uint8_t x = (uint8_t)(17 + col * 12);
    const uint8_t y = (uint8_t)(11 + row * 12);

    arduboy.drawRect(x, y, 10, 10, WHITE);
    if (seen_mask & (1UL << i)) {
      SpritesB::drawOverwrite(x + 1, y + 1, block_sprite(inv_index_to_block(i)), 0);
    }
  }
}

static void draw_base() {
  arduboy.clear();
  draw_ore_frames();
  arduboy.drawRect(0, 0, 128, 64, WHITE);
  arduboy.fillRect(0, 56, 128, 8, WHITE); // piso branco

  // Balcao de venda e loja de upgrades
  drawText3x3_P(5, 41, PSTR("Sell"));
  SpritesB::drawSelfMasked(5, 46, sp_portal, 0);
  drawText3x3_P(23, 41, PSTR("Upg"));
  SpritesB::drawSelfMasked(21, 46, sp_portal, 0);

  // Portas de expedicao (superficie, portal 1 e portal 2)
  drawText3x3_P(77, 41, PSTR(">"));
  SpritesB::drawSelfMasked(70, 46, sp_portal, 0);
  drawText3x3_P(95, 41, PSTR(">>"));
  SpritesB::drawSelfMasked(90, 46, sp_portal, 0);
  drawText3x3_P(113, 41, PSTR(">>>"));
  SpritesB::drawSelfMasked(110, 46, sp_portal, 0);

  if (!(portal_flags & PF_PORTAL_1)) drawText3x3_P(97, 51, PSTR("X"));
  if (!(portal_flags & PF_PORTAL_2)) drawText3x3_P(117, 51, PSTR("X"));

  // Moedas no topo (com separador de milhar)
  char cbuf[16];
  cbuf[0] = '$';
  u32_to_sep_str(player_coins, cbuf + 1);
  const int16_t tw = (int16_t)strlen(cbuf) * 6;
  arduboy.setCursor((int16_t)((128 - tw) / 2), 1);
  arduboy.print(cbuf);

  // Jogador com contorno (tambem recorta o contorno sobre o piso branco)
  const int16_t px = (int16_t)base_player_x;
  SpritesB::drawErase(px - 1, 47, sp_player_outline, 0);
  SpritesB::drawSelfMasked(px, 48, sp_player, 0);
}

// "Press [icone A] to ..." centralizado: conjunto de 92 px (x=18..109, centro ~64)
static void draw_press_a_prompt(int16_t y, const __FlashStringHelper* tail) {
  arduboy.setTextColor(WHITE);
  arduboy.setTextBackground(BLACK);
  arduboy.setCursor(18, y);
  arduboy.print(F("Press"));
  SpritesB::drawSelfMasked(51, y, sp_bt_a, 0);
  arduboy.setCursor(62, y);
  arduboy.print(tail);
}

static void draw_title() {
  arduboy.clear();

  // Cinco estrelas fixas no fundo, todas acima do rodape (y < 56)
  arduboy.drawPixel(29, 7, WHITE);
  arduboy.drawPixel(115, 40, WHITE);
  arduboy.drawPixel(122, 20, WHITE);
  arduboy.drawPixel(28, 48, WHITE);
  // Estrela em '+' do lado esquerdo, centrada em (12,18): 010 / 111 / 010
  arduboy.drawPixel(12, 17, WHITE);
  arduboy.drawPixel(11, 18, WHITE);
  arduboy.drawPixel(12, 18, WHITE);
  arduboy.drawPixel(13, 18, WHITE);
  arduboy.drawPixel(12, 19, WHITE);

  SpritesB::drawSelfMasked(50, 0, sp_prologue_2, 0); // lua 59x35 no canto superior direito
  SpritesB::drawErase(43, 23, sp_logo_outline, 0);  // contorno preto recorta o fundo da lua
  SpritesB::drawSelfMasked(44, 24, sp_logo, 0);      // logo Moon Miner 40x24 centralizado
  draw_press_a_prompt(56, F("to start")); // linha inferior (y = 56..63)
}

static void draw_gameover() {
  arduboy.clear();
  // Terceiro desenho do prologo (66x39), centralizado no topo
  SpritesB::drawSelfMasked(31, 0, sp_prologue_3, 0);
  arduboy.setTextSize(1);
  arduboy.setCursor(25, 42); // "Out of Oxygen" = 13 * 6 = 78 px, centralizado
  arduboy.print(F("Out of Oxygen"));

  // "Press [icone B] to Title" centralizado na ultima linha
  arduboy.setCursor(18, 56);
  arduboy.print(F("Press"));
  SpritesB::drawSelfMasked(51, 56, sp_bt_b, 0);
  arduboy.setCursor(62, 56);
  arduboy.print(F("to Title"));
}

static void draw_win() {
  arduboy.clear();

  // Scroll infinito das estrelas: 1 frame a cada 1 s (2 px por passo, ciclo de 64 s)
  static const uint8_t star_x[20] PROGMEM = {
    3, 15, 27, 39, 51, 63, 75, 87, 99, 111,
    122, 9, 33, 57, 69, 93, 117, 21, 45, 105
  };
  static const uint8_t star_y[20] PROGMEM = {
    4, 12, 7, 18, 3, 10, 15, 6, 20, 9,
    14, 25, 31, 38, 29, 35, 24, 41, 22, 33
  };
  const uint16_t shift = (uint16_t)(((millis() / 1000UL) % 64UL) * 2UL);
  for (uint8_t i = 0; i < 20; i++) {
    int16_t sx = (int16_t)pgm_read_byte(&star_x[i]) - (int16_t)shift;
    if (sx < 0) sx += 128;
    arduboy.drawPixel(sx, pgm_read_byte(&star_y[i]), WHITE);
  }

  // Swing da nave: tabela senoidal de 8 passos, 1 frame a cada 0,3 s (ciclo de 2,4 s)
  static const int8_t swing_table[8] PROGMEM = {0, -1, -2, -1, 0, 1, 2, 1};
  const int16_t swing = (int16_t)(int8_t)pgm_read_byte(&swing_table[(millis() / 300UL) % 8UL]);
  SpritesB::drawSelfMasked(48, (int16_t)(16 + swing), sp_ship_fly, 0);

  // Primeira linha da tela, acima da nave
  arduboy.setCursor(7, 0); // "Thanks for playing!" = 19 * 6 = 114 px
  arduboy.print(F("Thanks for playing!"));

  // Tempo total da partida: "Play time: HH:MM:SS" centralizado na parte de baixo
  const uint32_t total_s = play_time_ms / 1000UL;
  uint32_t hh = total_s / 3600UL;
  if (hh > 99) hh = 99;
  const uint8_t mm = (uint8_t)((total_s / 60UL) % 60UL);
  const uint8_t ss = (uint8_t)(total_s % 60UL);

  static const char prefix[] PROGMEM = "Play time: ";
  char tbuf[22];
  uint8_t n = 0;
  for (uint8_t i = 0; i < 11; i++) tbuf[n++] = (char)pgm_read_byte(prefix + i);
  tbuf[n++] = (char)('0' + (uint8_t)(hh / 10));
  tbuf[n++] = (char)('0' + (uint8_t)(hh % 10));
  tbuf[n++] = ':';
  tbuf[n++] = (char)('0' + (mm / 10));
  tbuf[n++] = (char)('0' + (mm % 10));
  tbuf[n++] = ':';
  tbuf[n++] = (char)('0' + (ss / 10));
  tbuf[n++] = (char)('0' + (ss % 10));
  tbuf[n] = '\0';
  const int16_t tw = (int16_t)n * 6;
  arduboy.setCursor((int16_t)((128 - tw) / 2), 55);
  arduboy.print(tbuf);
}

// Textos do prologo (verbatim, quebrados em ate 20 caracteres por linha).
// Caixa tem 4 linhas: slide 1 = passo 1, slide 2 = passo 2,
// slide 3 = passos 3 e 4 (sub-pagina), slide 4 = passo 5.
static const char pr_0_0[] PROGMEM = "During my mission to";
static const char pr_0_1[] PROGMEM = "explore the galaxy,";
static const char pr_0_2[] PROGMEM = "my ship took";
static const char pr_0_3[] PROGMEM = "critical damage.";

static const char pr_1_0[] PROGMEM = "With great effort,";
static const char pr_1_1[] PROGMEM = "my scanners located";
static const char pr_1_2[] PROGMEM = "this unmapped, rich";
static const char pr_1_3[] PROGMEM = "moon.";

// Terceira frase, sub-pagina 1: termina exatamente em "outpost,"
static const char pr_2_0[] PROGMEM = "I believe that by";
static const char pr_2_1[] PROGMEM = "trading these raw";
static const char pr_2_2[] PROGMEM = "resources with the";
static const char pr_2_3[] PROGMEM = "outpost,";

// Sub-pagina 2: comeca com "I can raise"
static const char pr_3_0[] PROGMEM = "I can raise the";
static const char pr_3_1[] PROGMEM = "funds needed to";
static const char pr_3_2[] PROGMEM = "repair my ship and";
static const char pr_3_3[] PROGMEM = "continue my journey.";

static const char pr_4_0[] PROGMEM = "May luck be on my";
static const char pr_4_1[] PROGMEM = "side.";
static const char pr_empty[] PROGMEM = "";

static const char* const prologue_text[5][4] PROGMEM = {
  { pr_0_0, pr_0_1, pr_0_2, pr_0_3 },
  { pr_1_0, pr_1_1, pr_1_2, pr_1_3 },
  { pr_2_0, pr_2_1, pr_2_2, pr_2_3 },
  { pr_3_0, pr_3_1, pr_3_2, pr_3_3 },
  { pr_4_0, pr_4_1, pr_empty, pr_empty }
};

static void draw_prologue() {
  arduboy.clear();
  if (prologue_step == 0 || prologue_step == 6) return; // 0,3 s de tela preta (inicio e fim do prologo)

  if (prologue_step == 1) {
    static const uint8_t sx[12] PROGMEM = {3, 14, 28, 38, 89, 103, 118, 123, 96, 9, 112, 34};
    static const uint8_t sy[12] PROGMEM = {5, 21, 4, 22, 5, 18, 9, 2, 25, 24, 3, 15};
    for (uint8_t i = 0; i < 12; i++) {
      arduboy.drawPixel(pgm_read_byte(&sx[i]), pgm_read_byte(&sy[i]), WHITE);
    }
    // Nave sem pezinhos (32x22) centralizada horizontalmente; explosao relativa (-31, -9)
    const int16_t ship_x = (128 - 32) / 2; // 48
    const int16_t ship_y = 8;
    SpritesB::drawSelfMasked(ship_x, ship_y, sp_ship_fly, 0);
    SpritesB::drawSelfMasked(ship_x - 31, ship_y - 9, sp_prologue_1, 0);
  } else if (prologue_step == 2) {
    static const uint8_t sx[10] PROGMEM = {4, 15, 27, 42, 52, 9, 22, 35, 47, 3};
    static const uint8_t sy[10] PROGMEM = {4, 15, 6, 19, 3, 24, 25, 12, 10, 14};
    for (uint8_t i = 0; i < 10; i++) {
      arduboy.drawPixel(pgm_read_byte(&sx[i]), pgm_read_byte(&sy[i]), WHITE);
    }
    // Lua (59x35) iniciando em x=60
    SpritesB::drawSelfMasked(60, -4, sp_prologue_2, 0);
  } else if (prologue_step == 3 || prologue_step == 4) {
    // Picareta/rocha (66x39) centralizada horizontalmente: (128-66)/2 = 31
    SpritesB::drawSelfMasked(31, -8, sp_prologue_3, 0);
  } else if (prologue_step == 5) {
    // Jogador (8x8) centralizado na area livre acima da caixa (y = 0..27)
    SpritesB::drawSelfMasked((128 - 8) / 2, (28 - 8) / 2, sp_player, 0);
  }

  // Caixa de dialogo de 4 linhas com borda simples (y = 28..63)
  arduboy.fillRect(0, 28, 128, 36, BLACK);
  arduboy.drawRect(0, 28, 128, 36, WHITE);

  const uint8_t page = (uint8_t)(prologue_step - 1);
  char lbuf[22];
  for (uint8_t line = 0; line < 4; line++) {
    PGM_P lp = (PGM_P)pgm_read_ptr(&prologue_text[page][line]);
    uint8_t n = 0;
    while (n < 20) {
      const char c = (char)pgm_read_byte(lp + n);
      if (c == '\0') break;
      lbuf[n++] = c;
    }
    lbuf[n] = '\0';
    if (n > 0) {
      arduboy.setCursor(4, (int16_t)(30 + line * 8));
      arduboy.print(lbuf);
    }
  }

  // Marcador discreto indicando que o slide 3 tem continuacao na proxima tela
  if (prologue_step == 3) {
    arduboy.drawLine(121, 59, 121, 61, WHITE);
    arduboy.drawPixel(122, 60, WHITE);
  }
}

// =============================================================
// NOVO SHOP: carrossel horizontal infinito + requisitos de descoberta
// =============================================================
static const uint8_t* const shop_icons[UP_COUNT] PROGMEM = {
  sp_shop_pickaxe, // UP_PICKAXE
  sp_shop_bag,     // UP_BAG
  sp_shop_o2,      // UP_OXYGEN
  sp_shop_boots,   // UP_BOOTS
  sp_shop_fix      // UP_SHIP
};

static uint8_t shop_max_level(uint8_t id) {
  switch (id) {
    case UP_PICKAXE: return UP_MAX_PICKAXE;
    case UP_BAG:     return UP_MAX_BAG;
    case UP_OXYGEN:  return UP_MAX_OXYGEN;
    case UP_BOOTS:   return UP_MAX_BOOTS;
    default:         return UP_MAX_SHIP;
  }
}

static uint32_t shop_upgrade_cost(uint8_t id) {
  switch (id) {
    case UP_PICKAXE: return pgm_read_word(&upgrade_cost_pickaxe[upgrades[UP_PICKAXE]]);
    case UP_BAG:     return pgm_read_word(&upgrade_cost_bag[upgrades[UP_BAG]]);
    case UP_OXYGEN:  return pgm_read_word(&upgrade_cost_oxygen[upgrades[UP_OXYGEN]]);
    case UP_BOOTS:   return pgm_read_word(&upgrade_cost_boots[upgrades[UP_BOOTS]]);
    default:         return UPGRADE_SHIP_COST;
  }
}

// Slot 10x10 em (bx, by): icone do minerio dentro; quando ja minerado (seen_mask),
// ganha moldura dupla (borda de 2 px, extensao 12x12) indicando requisito cumprido.
static void draw_req_slot(int16_t bx, int16_t by, uint8_t inv_idx) {
  arduboy.drawRect(bx, by, 10, 10, WHITE);
  SpritesB::drawSelfMasked(bx + 1, by + 1, block_sprite(inv_index_to_block(inv_idx)), 0);
  if (seen_mask & (1UL << inv_idx)) {
    arduboy.drawRect(bx - 1, by - 1, 12, 12, WHITE);
  }
}

void draw_shop() {
  arduboy.clear();

  // 1) Barra de topo convencional: "SHOP" a esquerda, "$coins" a direita
  arduboy.fillRect(0, 0, 128, 8, WHITE);
  arduboy.setTextColor(BLACK);
  arduboy.setTextBackground(WHITE);
  arduboy.setCursor(2, 0);
  arduboy.print(F("SHOP"));

  char pbuf[16];
  pbuf[0] = '$';
  u32_to_sep_str(player_coins, pbuf + 1);
  arduboy.setCursor((int16_t)(128 - (int16_t)strlen(pbuf) * 6), 0);
  arduboy.print(pbuf);

  arduboy.setTextColor(WHITE);
  arduboy.setTextBackground(BLACK);

  const uint8_t cur = menu.cursor;

  // 2) Nome do item selecionado centralizado acima do icone central (y=9..15)
  char name_buf[12];
  PGM_P name_p = (PGM_P)pgm_read_ptr(&upg_names[cur]);
  uint8_t nlen = 0;
  while (nlen < 11) {
    const char c = (char)pgm_read_byte(name_p + nlen);
    if (c == '\0') break;
    name_buf[nlen++] = c;
  }
  name_buf[nlen] = '\0';

  // Nome + nivel ATUAL do equipamento (0..6); nunca o nivel que sera comprado.
  char full_name[24];
  strcpy(full_name, name_buf);
  if (cur != UP_SHIP) {
    strcat_P(full_name, PSTR(" lvl "));
    if (upgrades[cur] >= shop_max_level(cur)) {
      strcat_P(full_name, PSTR("max"));
    } else {
      u16_to_str(upgrades[cur], full_name + strlen(full_name));
    }
  }
  const uint8_t full_len = (uint8_t)strlen(full_name);
  arduboy.setCursor((int16_t)((128 - (int16_t)full_len * 6) / 2), 8);
  arduboy.print(full_name);

  // 3) Carrossel infinito: vizinho esquerdo (16), selecionado (56), vizinho direito (96)
  const uint8_t left_i  = (cur == 0) ? (uint8_t)(UP_COUNT - 1) : (uint8_t)(cur - 1);
  const uint8_t right_i = (uint8_t)((cur + 1) % UP_COUNT);
  SpritesB::drawSelfMasked(16, 17, (const uint8_t*)pgm_read_ptr(&shop_icons[left_i]), 0);
  SpritesB::drawSelfMasked(56, 17, (const uint8_t*)pgm_read_ptr(&shop_icons[cur]), 0);
  SpritesB::drawSelfMasked(96, 17, (const uint8_t*)pgm_read_ptr(&shop_icons[right_i]), 0);
  SpritesB::drawSelfMasked(44, 21, sp_shop_arrow_l, 0);
  SpritesB::drawSelfMasked(80, 21, sp_shop_arrow_r, 0);

  // Feedback de compra falha: 2 piscadas em clock de 0,3 s (apaga, mostra, apaga, mostra = 1,2 s)
  uint8_t blink_off = 0;
  if (shop_blink_mask != 0) {
    const uint32_t el = (uint32_t)(millis() - shop_blink_start);
    if (el < 1200UL) {
      const uint8_t phase = (uint8_t)(el / 300UL);
      if (phase == 0 || phase == 2) blink_off = shop_blink_mask;
    }
  }

  // 4) Preco do upgrade centralizado abaixo dos icones (invertido no modo confirmar)
  if (upgrades[cur] >= shop_max_level(cur)) {
    strcpy_P(pbuf, (cur == UP_SHIP) ? PSTR("FIXED") : PSTR("MAX"));
  } else {
    pbuf[0] = '$';
    u32_to_sep_str(shop_upgrade_cost(cur), pbuf + 1);
  }
  if (!(blink_off & SHOP_BLINK_PRICE)) {
    const int16_t pw = (int16_t)strlen(pbuf) * 6;
    const int16_t px = (int16_t)((128 - pw) / 2);
    if (menu.mode == MMODE_CONFIRM) {
      arduboy.fillRect(px - 2, 33, pw + 4, 8, WHITE);
      arduboy.setTextColor(BLACK);
      arduboy.setTextBackground(WHITE);
    }
    arduboy.setCursor(px, 34);
    arduboy.print(pbuf);
    arduboy.setTextColor(WHITE);
    arduboy.setTextBackground(BLACK);
  }

  // 5) "Needs:" + 2 slots (ou a frase especial no Fix Ship) — pisca o que estiver faltando
  if (cur == UP_SHIP) {
    if (!(blink_off & SHOP_BLINK_ORE)) {
      arduboy.setCursor(10, 45); // "Needs all minerals" = 18*6 = 108 px, centralizado
      arduboy.print(F("Needs all minerals"));
    }
  } else {
    uint8_t ore_i, gem_i;
    upgrade_requirements(cur, ore_i, gem_i);
    arduboy.setCursor(17, 45);
    arduboy.print(F("Needs:"));
    if (!(blink_off & SHOP_BLINK_ORE)) draw_req_slot(53, 44, ore_i);
    if (!(blink_off & SHOP_BLINK_GEM)) draw_req_slot(66, 44, gem_i);
  }

  // 6) Rodape com icones de botao (centros x=32 e x=96)
  if (menu.mode == MMODE_BROWSE) draw_button_footer(PSTR("buy"), false, PSTR("close"), true);
  else draw_button_footer(PSTR("yes"), false, PSTR("no"), true);
}

void draw_frame() {
  switch (current_state) {
    case state_title:           draw_title(); break;
    case state_gameplay:        draw_game(); break;
    case state_base_interior:   draw_base(); break;
    case state_gameover:        draw_gameover(); break;
    case state_win:             draw_win(); break;
    case state_prologue:        draw_prologue(); break;
    case state_inventory:
    case state_shop_sell:
    case state_shop_upgrades:   menu_draw(); break;
    default:                    break;
  }
  arduboy.display();
}
