#include "game.h"

// Menus sem array de MenuItem: guarda apenas cursor, scroll, modo e confirmacao.
// Nomes vem de tabelas PROGMEM e strings de valores sao montadas na hora do desenho.



char* u32_to_str(uint32_t v, char* buf) {
  char tmp[10];
  uint8_t n = 0;
  do {
    tmp[n++] = (char)('0' + (uint8_t)(v % 10UL));
    v /= 10UL;
  } while (v != 0 && n < 10);
  char* out = buf;
  while (n > 0) *out++ = tmp[--n];
  *out = '\0';
  return out;
}

char* u16_to_str(uint16_t v, char* buf) {
  return u32_to_str((uint32_t)v, buf);
}

char* u32_to_sep_str(uint32_t v, char* buf) {
  char tmp[10];
  uint8_t n = 0;
  do {
    tmp[n++] = (char)('0' + (uint8_t)(v % 10UL));
    v /= 10UL;
  } while (v != 0 && n < 10);
  char* out = buf;
  for (uint8_t i = 0; i < n; i++) {
    const uint8_t idx = n - 1 - i; // digito mais significativo primeiro
    if (i > 0 && (n - i) % 3 == 0) *out++ = '.';
    *out++ = tmp[idx];
  }
  *out = '\0';
  return out;
}

static uint8_t copy_pgm_trunc(PGM_P src, char* dst, uint8_t max_chars) {
  uint8_t n = 0;
  while (n < max_chars) {
    char c = (char)pgm_read_byte(src + n);
    if (c == '\0') break;
    dst[n++] = c;
  }
  dst[n] = '\0';
  return n;
}

static uint8_t nth_non_empty_inv(uint8_t n) {
  for (uint8_t i = 0; i < INV_TYPES; i++) {
    if (inventory[i] > 0) {
      if (n == 0) return i;
      n--;
    }
  }
  return 0xFF;
}

static uint8_t count_non_empty_inv() {
  uint8_t count = 0;
  for (uint8_t i = 0; i < INV_TYPES; i++) {
    if (inventory[i] > 0) count++;
  }
  return count;
}

static void clamp_menu() {
  if (menu.list_size == 0) {
    menu.cursor = 0;
    menu.scroll = 0;
    return;
  }
  if (menu.cursor >= menu.list_size) menu.cursor = menu.list_size - 1;
  if (menu.cursor < menu.scroll) menu.scroll = menu.cursor;
  if (menu.cursor >= menu.scroll + MENU_VISIBLE_ROWS) {
    menu.scroll = menu.cursor - MENU_VISIBLE_ROWS + 1;
  }
  if (menu.list_size <= MENU_VISIBLE_ROWS) {
    menu.scroll = 0;
  } else if (menu.scroll > menu.list_size - MENU_VISIBLE_ROWS) {
    menu.scroll = menu.list_size - MENU_VISIBLE_ROWS;
  }
}

static void menu_recount_inv() {
  menu.list_size = count_non_empty_inv();
  clamp_menu();
}

void menu_build_inventory() {
  menu.type = MENU_INVENTORY;
  menu.mode = MMODE_BROWSE;
  menu.cursor = 0;
  menu.scroll = 0;
  menu.list_size = count_non_empty_inv();
}

void menu_build_sell() {
  menu.type = MENU_SELL;
  menu.mode = MMODE_BROWSE;
  menu.cursor = 0;
  menu.scroll = 0;
  menu.list_size = count_non_empty_inv();
}

void menu_build_upgrades() {
  menu.type = MENU_UPGRADES;
  menu.mode = MMODE_BROWSE;
  menu.cursor = 0;
  menu.scroll = 0;
  menu.list_size = UP_COUNT;
  shop_blink_mask = 0;
}

static uint8_t max_level_for(uint8_t id) {
  switch (id) {
    case UP_PICKAXE: return UP_MAX_PICKAXE;
    case UP_BAG:     return UP_MAX_BAG;
    case UP_OXYGEN:  return UP_MAX_OXYGEN;
    case UP_BOOTS:   return UP_MAX_BOOTS;
    default:         return UP_MAX_SHIP;
  }
}

static uint32_t upgrade_cost_for(uint8_t id) {
  switch (id) {
    case UP_PICKAXE:
      return upgrades[UP_PICKAXE] < UP_MAX_PICKAXE
        ? pgm_read_word(&upgrade_cost_pickaxe[upgrades[UP_PICKAXE]]) : 0;
    case UP_BAG:
      return upgrades[UP_BAG] < UP_MAX_BAG
        ? pgm_read_word(&upgrade_cost_bag[upgrades[UP_BAG]]) : 0;
    case UP_OXYGEN:
      return upgrades[UP_OXYGEN] < UP_MAX_OXYGEN
        ? pgm_read_word(&upgrade_cost_oxygen[upgrades[UP_OXYGEN]]) : 0;
    case UP_BOOTS:
      return upgrades[UP_BOOTS] < UP_MAX_BOOTS
        ? pgm_read_word(&upgrade_cost_boots[upgrades[UP_BOOTS]]) : 0;
    default:
      return UPGRADE_SHIP_COST;
  }
}

static bool cursor_item_enabled() {
  if (menu.list_size == 0) return false;
  if (menu.type != MENU_UPGRADES) return true;
  const uint8_t id = menu.cursor;
  if (upgrades[id] >= max_level_for(id)) return false;
  if (!upgrade_materials_met(id)) return false;
  return player_coins >= upgrade_cost_for(id);
}

static void apply_current_upgrade() {
  const uint8_t id = menu.cursor;
  if (id >= UP_COUNT || upgrades[id] >= max_level_for(id)) return;
  const uint32_t cost = upgrade_cost_for(id);
  if (player_coins < cost) return;

  player_coins -= cost;
  upgrades[id]++;

  if (id == UP_OXYGEN) {
    miner.oxygen = max_oxygen_value(); // recarrega tanque ao melhorar
  } else if (id == UP_SHIP) {
    win_start_time = millis();
    current_state = state_win;
  }
}

void menu_update() {
  const bool bU = arduboy.justPressed(UP_BUTTON);
  const bool bD = arduboy.justPressed(DOWN_BUTTON);
  const bool bL = arduboy.justPressed(LEFT_BUTTON);
  const bool bR = arduboy.justPressed(RIGHT_BUTTON);
  const bool bA = arduboy.justPressed(A_BUTTON);
  const bool bB = arduboy.justPressed(B_BUTTON);

  if (menu.mode == MMODE_BROWSE) {
    const uint8_t prev_cursor = menu.cursor;
    if (menu.type == MENU_UPGRADES) {
      // Carrossel horizontal infinito: LEFT/RIGHT circulam entre os 5 upgrades
      if (bL && menu.list_size > 0) {
        menu.cursor = (menu.cursor == 0) ? (uint8_t)(menu.list_size - 1) : (uint8_t)(menu.cursor - 1);
      }
      if (bR && menu.list_size > 0) {
        menu.cursor = (uint8_t)((menu.cursor + 1) % menu.list_size);
      }
    } else {
      if (bU && menu.cursor > 0) {
        menu.cursor--;
        clamp_menu();
      }
      if (bD && menu.cursor + 1 < menu.list_size) {
        menu.cursor++;
        clamp_menu();
      }
    }
    if (menu.cursor != prev_cursor) shop_blink_mask = 0; // mudou de ferramenta: para de piscar

    if (bB) {
      shop_blink_mask = 0;
      if (current_state == state_inventory) {
        miner.flags &= ~PF_MINING;
        current_state = state_gameplay;
      } else {
        current_state = state_base_interior;
      }
      return;
    }

    if (bA) {
      if (!cursor_item_enabled()) {
        // Compra falhou no shop: pisca o que estiver faltando (dinheiro, minerio e/ou gema)
        if (menu.type == MENU_UPGRADES && upgrades[menu.cursor] < max_level_for(menu.cursor)) {
          const uint8_t id = menu.cursor;
          uint8_t m = 0;
          if (player_coins < upgrade_cost_for(id)) m |= SHOP_BLINK_PRICE;
          if (!upgrade_materials_met(id)) {
            if (id == UP_SHIP) {
              m |= SHOP_BLINK_ORE; // no ship, o texto "Needs all minerals"
            } else {
              uint8_t o, g;
              upgrade_requirements(id, o, g);
              if (!(seen_mask & (1UL << o))) m |= SHOP_BLINK_ORE;
              if (!(seen_mask & (1UL << g))) m |= SHOP_BLINK_GEM;
            }
          }
          shop_blink_mask = m;
          shop_blink_start = millis();
        }
        return;
      }

      shop_blink_mask = 0;
      menu.mode = MMODE_CONFIRM;
      if (menu.type == MENU_UPGRADES) {
        menu.confirm_value = 1;
        menu.confirm_max = 1;
      } else {
        const uint8_t inv_idx = nth_non_empty_inv(menu.cursor);
        if (inv_idx == 0xFF) {
          menu.mode = MMODE_BROWSE;
          menu_recount_inv();
          return;
        }
        menu.confirm_max = inventory[inv_idx];
        menu.confirm_value = (menu.type == MENU_SELL) ? menu.confirm_max : 1;
      }
    }
  } else { // MMODE_CONFIRM
    if (bR && menu.confirm_value < menu.confirm_max) menu.confirm_value++;
    if (bL && menu.confirm_value > 1) menu.confirm_value--;
    if (bB) {
      shop_blink_mask = 0;
      menu.mode = MMODE_BROWSE;
      return;
    }

    if (bA) {
      if (menu.type == MENU_UPGRADES) {
        apply_current_upgrade();
        if (current_state != state_shop_upgrades) return; // comprou a nave -> tela de vitoria
        menu.mode = MMODE_BROWSE;
      } else {
        const uint8_t inv_idx = nth_non_empty_inv(menu.cursor);
        if (inv_idx != 0xFF) {
          if (menu.type == MENU_SELL) {
            const uint32_t earned = (uint32_t)pgm_read_word(&inv_sell_price[inv_idx]) * menu.confirm_value;
            inventory_remove(inv_idx, menu.confirm_value);
            player_coins += earned;
          } else {
            inventory_remove(inv_idx, menu.confirm_value);
          }
        }
        menu.mode = MMODE_BROWSE;
        menu_recount_inv();
      }
    }
  }
}

static void build_row_text(uint8_t idx, char* label_buf, char* value_buf) {
  label_buf[0] = '\0';
  value_buf[0] = '\0';

  const uint8_t inv_idx = nth_non_empty_inv(idx);
  if (inv_idx == 0xFF) return;
  PGM_P name_p = (PGM_P)pgm_read_ptr(&inv_names[inv_idx]);
  copy_pgm_trunc(name_p, label_buf, 19);

  if (menu.type == MENU_SELL) {
    value_buf[0] = '(';
    value_buf[1] = '$';
    char* p = u32_to_sep_str(pgm_read_word(&inv_sell_price[inv_idx]), value_buf + 2);
    *p++ = ')';
    *p++ = ' ';
    u16_to_str(inventory[inv_idx], p);
  } else {
    u16_to_str(inventory[inv_idx], value_buf);
  }
}

void menu_draw() {
  if (menu.type == MENU_UPGRADES) {
    draw_shop(); // layout dedicado em carrossel (render.cpp)
    return;
  }

  char right_buf[16];
  right_buf[0] = '\0';

  arduboy.clear();

  // Cabecalho branco (linha 0, 8 px)
  if (menu.type == MENU_INVENTORY) {
    char* p = u16_to_str(inventory_total(), right_buf);
    *p++ = '/';
    u16_to_str(backpack_capacity(), p);
  } else if (menu.type == MENU_SELL) {
    right_buf[0] = '$';
    u32_to_sep_str(player_coins, right_buf + 1);
  }

  arduboy.fillRect(0, 0, 128, 8, WHITE);
  arduboy.setTextColor(BLACK);
  arduboy.setTextBackground(WHITE);

  arduboy.setCursor(2, 0);
  if (menu.type == MENU_INVENTORY) arduboy.print(F("BAG"));
  else if (menu.type == MENU_SELL) arduboy.print(F("SELL"));
  else arduboy.print(F("SHOP"));

  if (right_buf[0] != '\0') {
    int16_t rx = 128 - (int16_t)strlen(right_buf) * 6;
    if (rx < 0) rx = 0;
    arduboy.setCursor(rx, 0);
    arduboy.print(right_buf);
  }

  arduboy.setTextColor(WHITE);
  arduboy.setTextBackground(BLACK);

  // 5 linhas visiveis (linhas 1..5 -> y = 8, 16, 24, 32, 40)
  if (menu.list_size == 0) {
    arduboy.setCursor(43, 24);
    arduboy.print(F("(empty)"));
  } else {
    for (uint8_t row = 0; row < MENU_VISIBLE_ROWS; row++) {
      const uint8_t idx = menu.scroll + row;
      if (idx >= menu.list_size) break;

      const uint8_t y_px = (uint8_t)((row + 1) * 8);
      const bool selected = (idx == menu.cursor);
      char label_buf[20];
      char value_buf[14];
      build_row_text(idx, label_buf, value_buf);

      if (selected && menu.mode == MMODE_CONFIRM) {
        value_buf[0] = '-';
        char* p = u16_to_str(menu.confirm_value, value_buf + 1);
        *p++ = '+';
        *p = '\0';
      }

      int16_t value_x = 128 - (int16_t)strlen(value_buf) * 6;
      if (value_x < 0) value_x = 0;

      // Inventario/venda: sprite do minerio antes do nome (x=1..8, texto em x=11)
      const bool with_icon = (menu.type == MENU_INVENTORY || menu.type == MENU_SELL);
      const int16_t label_x = with_icon ? 11 : 1;
      int16_t max_label_px = (value_x - 2) - label_x;
      uint8_t max_label_chars = max_label_px > 0 ? (uint8_t)(max_label_px / 6) : 0;
      if (max_label_chars > 19) max_label_chars = 19;
      label_buf[max_label_chars] = '\0';

      if (selected) {
        arduboy.fillRect(0, y_px, 128, 8, WHITE);
        arduboy.setTextColor(BLACK);
        arduboy.setTextBackground(WHITE);
      }

      if (with_icon) {
        const uint8_t row_inv = nth_non_empty_inv(idx);
        if (row_inv != 0xFF) draw_inv_row_sprite(1, y_px, row_inv, selected);
      }

      arduboy.setCursor(label_x, y_px);
      arduboy.print(label_buf);

      if (value_buf[0] != '\0') {
        arduboy.setCursor(value_x, y_px);
        arduboy.print(value_buf);
      }

      if (selected) {
        arduboy.setTextColor(WHITE);
        arduboy.setTextBackground(BLACK);
      }
    }
  }

  // Rodape com icones de botao: centros em x=32 e x=96
  if (menu.mode == MMODE_BROWSE) {
    if (menu.type == MENU_INVENTORY) draw_button_footer(PSTR("drop"), false, PSTR("close"), true);
    else draw_button_footer(PSTR("sell"), false, PSTR("close"), true);
  } else {
    draw_button_footer(PSTR("ok"), false, PSTR("no"), true);
  }
}
