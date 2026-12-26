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

static const uint8_t* block_sprite(block_type t) {
  if (t == coal) return sp_coal;
  if (t >= ore_copper && t <= ore_adamantine) {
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

  // Aviso discreto de mochila cheia, centralizado na tela ("FULL" = 15 px)
  if (!inventory_has_space()) {
    arduboy.fillRect(54, 7, 20, 6, BLACK);
    drawText3x3_P(57, 8, PSTR("FULL"));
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
  for (uint8_t i = 0; i < INV_TYPES; i++) {
    const uint8_t col = i % 10;
    const uint8_t row = i / 10;
    const uint8_t x = (uint8_t)(5 + col * 12);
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

  // Moedas no topo
  char cbuf[11];
  u32_to_str(player_coins, cbuf);
  const int16_t tw = (int16_t)(strlen(cbuf) + 1) * 6;
  arduboy.setCursor((128 - tw) / 2, 1);
  arduboy.print('$');
  arduboy.print(cbuf);

  // Jogador com contorno (tambem recorta o contorno sobre o piso branco)
  const int16_t px = (int16_t)base_player_x;
  SpritesB::drawErase(px - 1, 47, sp_player_outline, 0);
  SpritesB::drawSelfMasked(px, 48, sp_player, 0);
}

static void draw_title() {
  arduboy.clear();
  SpritesB::drawSelfMasked(44, 14, sp_logo, 0);
  arduboy.setCursor(16, 44);
  arduboy.print(F("Press A to start"));

  // Diagnostico opcional: segurar UP+DOWN na tela de titulo mostra a menor margem de pilha medida
  if (arduboy.pressed(UP_BUTTON) && arduboy.pressed(DOWN_BUTTON)) {
    char sbuf[12];
    char* p = u16_to_str(min_stack_free_bytes(), sbuf);
    *p++ = 'B';
    *p = '\0';
    arduboy.setCursor(2, 2);
    arduboy.print(F("Stack "));
    arduboy.print(sbuf);
  }
}

static void draw_gameover() {
  arduboy.clear();
  arduboy.setTextSize(2);
  arduboy.setCursor(28, 12); // "R.I.P." = 6 chars * 12 px = 72 px
  arduboy.print(F("R.I.P."));
  arduboy.setTextSize(1);
  arduboy.setCursor(25, 32); // "Out of Oxygen" = 13 * 6 = 78 px
  arduboy.print(F("Out of Oxygen"));
  arduboy.setCursor(16, 50); // "Press A to Title" = 16 * 6 = 96 px
  arduboy.print(F("Press A to Title"));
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

  arduboy.setCursor(7, 44); // "Thanks for playing!" = 19 * 6 = 114 px
  arduboy.print(F("Thanks for playing!"));

  if (millis() - win_start_time >= 3000UL) {
    arduboy.setCursor(37, 55); // "[B] Title" = 9 * 6 = 54 px, centralizado
    arduboy.print(F("[B] Title"));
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

  char pbuf[12];
  pbuf[0] = '$';
  u32_to_str(player_coins, pbuf + 1);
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
  arduboy.setCursor((int16_t)((128 - (int16_t)nlen * 6) / 2), 8);
  arduboy.print(name_buf);

  // 3) Carrossel infinito: vizinho esquerdo (16), selecionado (56), vizinho direito (96)
  const uint8_t left_i  = (cur == 0) ? (uint8_t)(UP_COUNT - 1) : (uint8_t)(cur - 1);
  const uint8_t right_i = (uint8_t)((cur + 1) % UP_COUNT);
  SpritesB::drawSelfMasked(16, 17, (const uint8_t*)pgm_read_ptr(&shop_icons[left_i]), 0);
  SpritesB::drawSelfMasked(56, 17, (const uint8_t*)pgm_read_ptr(&shop_icons[cur]), 0);
  SpritesB::drawSelfMasked(96, 17, (const uint8_t*)pgm_read_ptr(&shop_icons[right_i]), 0);
  SpritesB::drawSelfMasked(44, 21, sp_shop_arrow_l, 0);
  SpritesB::drawSelfMasked(80, 21, sp_shop_arrow_r, 0);

  // 4) Preco do upgrade centralizado abaixo dos icones (invertido no modo confirmar)
  if (upgrades[cur] >= shop_max_level(cur)) {
    strcpy_P(pbuf, (cur == UP_SHIP) ? PSTR("FIXED") : PSTR("MAX"));
  } else {
    pbuf[0] = '$';
    u32_to_str(shop_upgrade_cost(cur), pbuf + 1);
  }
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

  // 5) "Needs:" + 2 slots (ou a frase especial no Fix Ship)
  if (cur == UP_SHIP) {
    arduboy.setCursor(10, 45); // "Needs all minerals" = 18*6 = 108 px, centralizado
    arduboy.print(F("Needs all minerals"));
  } else {
    uint8_t ore_i, gem_i;
    upgrade_requirements(cur, ore_i, gem_i);
    arduboy.setCursor(28, 45);
    arduboy.print(F("Needs:"));
    draw_req_slot(73, 44, ore_i);
    draw_req_slot(90, 44, gem_i);
  }

  // 6) Rodape convencional
  arduboy.setCursor(0, 56);
  if (menu.mode == MMODE_BROWSE) arduboy.print(F("[A]buy   [B]close"));
  else arduboy.print(F("[A]yes  [B]no"));
}

void draw_frame() {
  switch (current_state) {
    case state_title:           draw_title(); break;
    case state_gameplay:        draw_game(); break;
    case state_base_interior:   draw_base(); break;
    case state_gameover:        draw_gameover(); break;
    case state_win:             draw_win(); break;
    case state_inventory:
    case state_shop_sell:
    case state_shop_upgrades:   menu_draw(); break;
    default:                    break;
  }
  arduboy.display();
}
