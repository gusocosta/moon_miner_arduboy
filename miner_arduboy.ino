#include "game.h"

// 1 = remove stack USB para economizar flash/SRAM; para gravar no Pro Micro,
//     segure DOWN ao ligar/resetar (o proprio mainNoUSB da Arduboy2 entra no bootloader).
// 0 = mantem USB/Serial padrao do Arduino (auto-reset pelo cabo).
#ifndef MINI_MINER_NO_USB
#define MINI_MINER_NO_USB 1
#endif

#if (MINI_MINER_NO_USB == 0) && (max_depth > 144)
#error "Com max_depth=160, ligar USB deixa so ~159B de pilha. Mantenha MINI_MINER_NO_USB em 1 (ou use max_depth <= 144 para USB)."
#endif

// =============================================================
// GLOBAIS DO JOGO
// =============================================================
// CHEAT DE TESTE: true = ao iniciar a partida comeca com $1.000.000 e todos os 16
// minerais/gemas ja descobertos (permite comprar Fix Ship direto e testar o final).
// Volte para false no build normal de jogo.
const bool CHEAT_TEST_FINAL = false;

Arduboy2 arduboy;

uint8_t  mined_bits[MINED_BITS_BYTES];
uint8_t  portal_flags = 0;
uint32_t map_seed = 0;
int16_t  camera_x = 0, camera_y = 0;
uint32_t player_coins = 0;
uint16_t day = 0;
uint8_t  upgrades[UP_COUNT] = {0};
uint8_t  inventory[INV_TYPES] = {0};
uint32_t seen_mask = 0;
PlayerData miner = {};
MenuState menu = {};
uint8_t  current_state = state_title;
uint8_t  base_player_x = 50;
uint32_t win_start_time = 0;
uint8_t  prologue_step = 0;
uint32_t play_time_ms = 0;
uint8_t  shop_blink_mask = 0;
uint32_t shop_blink_start = 0;

#if MINI_MINER_NO_USB
ARDUBOY_NO_USB
#endif

static uint32_t last_oxygen_tick = 0;
static uint32_t last_loop_ms = 0;
static uint32_t prologue_start_ms = 0;

// =============================================================
// FLUXO DE PARTIDA E EXPEDICAO
// =============================================================
void update_camera() {
  const int16_t px = (int16_t)(miner.x >> 3); // subpixels -> pixels
  const int16_t py = (int16_t)(miner.y >> 3);
  camera_x = px - (screen_width / 2);
  camera_y = py - (screen_height / 2);
  if (camera_x < 0) camera_x = 0;
  if (camera_x > (map_width * block_size) - screen_width) {
    camera_x = (map_width * block_size) - screen_width;
  }
  if (camera_y < 0) camera_y = 0;
  if (camera_y > (max_depth * block_size) - screen_height) {
    camera_y = (max_depth * block_size) - screen_height;
  }
}

void reset_progress() {
  player_coins = 0;
  play_time_ms = 0;
  day = 0;
  for (uint8_t i = 0; i < UP_COUNT; i++) upgrades[i] = 0;
  for (uint8_t i = 0; i < INV_TYPES; i++) inventory[i] = 0;
  seen_mask = 0;
  portal_flags = 0;

  miner.flags = 0;
  miner.health = 0;
  miner.shake_x = miner.shake_y = 0;
  miner.x = miner.target_x = (uint16_t)PORTAL_X * 64; // subpixel: 8px/bloco * 8 subpx/px = 64
  miner.y = miner.target_y = 4 * 64;
  miner.oxygen = max_oxygen_value();
  base_player_x = 50;
}

static uint32_t new_random_seed() {
  randomSeed(micros() ^ (millis() << 5));
  return ((uint32_t)random(0, 65536) << 16) | (uint32_t)random(0, 65536);
}

void start_new_game() {
  reset_progress();
  if (CHEAT_TEST_FINAL) {
    player_coins = 1000000UL;      // $1.000.000
    seen_mask = ALL_MINERALS_MASK; // todos os 16 tipos de minerio/gema ja coletados
  }
  world_set_seed(new_random_seed());
  miner.oxygen = max_oxygen_value();
  update_camera();
  current_state = state_base_interior;
}

void start_expedition(uint8_t portal_index) {
  world_set_seed(new_random_seed()); // nova semente e mapa limpo a cada saida da base

  uint8_t spawn_y = 4;
  if (portal_index == 1) spawn_y = PORTAL_1_Y;
  else if (portal_index == 2) spawn_y = PORTAL_2_Y;

  miner.x = miner.target_x = (uint16_t)PORTAL_X * 64;
  miner.y = miner.target_y = (uint16_t)spawn_y * 64;
  miner.flags = 0;
  miner.health = 0;
  miner.shake_x = miner.shake_y = 0;
  miner.oxygen = max_oxygen_value();

  day += 1;
  update_camera();
  last_oxygen_tick = millis();
  current_state = state_gameplay;
}

void go_to_base() {
  miner.flags &= ~(PF_MOVING | PF_MINING); // cancela movimento/mineracao pendente
  miner.shake_x = miner.shake_y = 0;
  base_player_x = 50;
  current_state = state_base_interior;
}

// =============================================================
// INPUT E LOGICA POR ESTADO (sintaxe Arduboy2)
// =============================================================
static void update_title() {
  if (arduboy.justPressed(A_BUTTON)) {
    prologue_step = 0; // 0 = tela preta de 0,3 s antes do slide 1
    prologue_start_ms = millis();
    current_state = state_prologue;
  }
}

// Passo 0: 0,3 s de tela preta inicial. Passos 1..5: telas de texto (4 slides; slide 3 tem 2 partes).
// Passo 6: 0,3 s de tela preta final antes de iniciar a partida na base.
static void update_prologue() {
  const uint32_t now = millis();
  if (prologue_step == 0 || prologue_step == 6) {
    if (now - prologue_start_ms >= 300UL) {
      if (prologue_step == 0) prologue_step = 1;
      else start_new_game();
    }
    return;
  }
  if (arduboy.justPressed(A_BUTTON) || arduboy.justPressed(B_BUTTON)) {
    prologue_step++;
    if (prologue_step > 5) {
      prologue_step = 6; // entra nos 0,3 s finais de tela preta
      prologue_start_ms = now;
    }
  }
}

static void step_axis(uint16_t& cur, uint16_t target, uint16_t step) {
  if (cur < target) {
    const uint32_t next = (uint32_t)cur + step;
    cur = next >= target ? target : (uint16_t)next;
  } else if (cur > target) {
    cur = (cur - target > step) ? (uint16_t)(cur - step) : target;
  }
}

bool player_in_entry_zone() {
  const uint8_t gx = (uint8_t)(miner.x >> 6);
  const uint8_t gy = (uint8_t)(miner.y >> 6);
  if (gy == 4) {
    return gx >= (uint8_t)(PORTAL_X - 4) && gx <= (uint8_t)(PORTAL_X + 4);
  }
  if (gx < (uint8_t)(PORTAL_X - 1) || gx > (uint8_t)(PORTAL_X + 1)) return false;
  if (gy >= (uint8_t)(PORTAL_1_Y - 1) && gy <= (uint8_t)(PORTAL_1_Y + 1)) return true;
  return gy >= (uint8_t)(PORTAL_2_Y - 1) && gy <= (uint8_t)(PORTAL_2_Y + 1);
}

static void update_gameplay() {
  miner.shake_x = 0;
  miner.shake_y = 0;

  // B abre o inventario (borda de descida: nao precisa delay(200))
  if (arduboy.justPressed(B_BUTTON)) {
    menu_build_inventory();
    current_state = state_inventory;
    return;
  }

  const uint8_t gx = (uint8_t)(miner.x >> 6); // 64 subpixels = 1 bloco
  const uint8_t gy = (uint8_t)(miner.y >> 6);

  // A interage com entrada da base ou portais fisicos, na mesma hitbox do aviso HUD
  if (arduboy.justPressed(A_BUTTON) && player_in_entry_zone()) {
    if (gy == 4) {
      go_to_base();
      return;
    }
    if (gy >= (uint8_t)(PORTAL_1_Y - 1) && gy <= (uint8_t)(PORTAL_1_Y + 1)) {
      portal_flags |= PF_PORTAL_1;
      go_to_base();
      return;
    }
    if (gy >= (uint8_t)(PORTAL_2_Y - 1) && gy <= (uint8_t)(PORTAL_2_Y + 1)) {
      portal_flags |= PF_PORTAL_2;
      go_to_base();
      return;
    }
  }

  // Movimento suave (interpolacao em subpixels inteiros)
  if (miner.flags & PF_MOVING) {
    const uint16_t spd = pgm_read_byte(&speed_sub_table[upgrades[UP_BOOTS]]);
    step_axis(miner.x, miner.target_x, spd);
    step_axis(miner.y, miner.target_y, spd);
    if (miner.x == miner.target_x && miner.y == miner.target_y) {
      miner.flags &= ~PF_MOVING;
    }
    return;
  }

  // Direcoes seguradas para andar/minerar (como no original)
  const bool bU = arduboy.pressed(UP_BUTTON);
  const bool bD = arduboy.pressed(DOWN_BUTTON);
  const bool bL = arduboy.pressed(LEFT_BUTTON);
  const bool bR = arduboy.pressed(RIGHT_BUTTON);

  int16_t nx = gx, ny = gy;
  bool intent = false;
  if (bL)      { nx--; intent = true; }
  else if (bR) { nx++; intent = true; }

  if (gy > 4) {
    if (bU) { ny--; intent = true; }
    if (bD) { ny++; intent = true; }
  } else {
    if (bD) { ny++; intent = true; }
  }

  if (!intent) {
    miner.flags &= ~PF_MINING;
    return;
  }

  if (nx < 1) nx = 1;
  if (nx > map_width - 2) nx = map_width - 2;
  if (ny < 4) ny = 4;
  if (ny >= max_depth) ny = max_depth - 1;

  const block_type target = get_active_block(nx, ny);

  if (target == air) {
    miner.flags &= ~PF_MINING;
    miner.target_x = (uint16_t)nx * 64;
    miner.target_y = (uint16_t)ny * 64;
    miner.flags |= PF_MOVING;
    return;
  }

  if (target == bedrock) return;

  // Mochila cheia bloqueia minera-la sem deixar o jogador entrar no bloco solido
  const int8_t inv_idx = block_to_inv_index(target);
  if (inv_idx >= 0 && !inventory_has_space()) {
    miner.flags &= ~PF_MINING;
    return;
  }

  // Mineracao
  if (!(miner.flags & PF_MINING) || miner.mining_x != (uint8_t)nx || miner.mining_y != (uint8_t)ny) {
    miner.flags |= PF_MINING;
    miner.mining_x = (uint8_t)nx;
    miner.mining_y = (uint8_t)ny;
    miner.health = get_block_hardness(nx, ny);
  }

  static bool shake_flip = false;
  shake_flip = !shake_flip;
  if (shake_flip) {
    miner.shake_x = (nx > gx) ? 1 : (nx < gx) ? -1 : 0;
    miner.shake_y = (ny > gy) ? 1 : (ny < gy) ? -1 : 0;
  }

  const uint16_t power = current_pickaxe_power();
  if (miner.health <= power) {
    // Bloco quebrado: marca no bitset (air permanente nesta semente) e coleta
    set_mined((uint8_t)nx, (uint8_t)ny);
    if (inv_idx >= 0) {
      inventory[inv_idx]++;
      seen_mask |= (1UL << inv_idx);
    }
    miner.flags &= ~PF_MINING;
    miner.target_x = (uint16_t)nx * 64;
    miner.target_y = (uint16_t)ny * 64;
    miner.flags |= PF_MOVING;
  } else {
    miner.health -= power;
  }
}

static void update_base() {
  const bool bL = arduboy.pressed(LEFT_BUTTON);
  const bool bR = arduboy.pressed(RIGHT_BUTTON);
  const bool bA = arduboy.justPressed(A_BUTTON);

  if (bL && base_player_x > 2)   base_player_x -= 2;
  if (bR && base_player_x < 118) base_player_x += 2;

  if (!bA) return;

  if (base_player_x >= 5 && base_player_x <= 18) {
    menu_build_sell();
    current_state = state_shop_sell;
  } else if (base_player_x >= 21 && base_player_x <= 34) {
    menu_build_upgrades();
    current_state = state_shop_upgrades;
  } else if (base_player_x >= 70 && base_player_x <= 83) {
    start_expedition(0);
  } else if (base_player_x >= 90 && base_player_x <= 103 && (portal_flags & PF_PORTAL_1)) {
    start_expedition(1);
  } else if (base_player_x >= 110 && base_player_x <= 123 && (portal_flags & PF_PORTAL_2)) {
    start_expedition(2);
  }
}

// =============================================================
// SETUP E LOOP
// =============================================================
void setup() {
  arduboy.beginDoFirst(); // inicia hardware e display sem logo (economiza flash)
  arduboy.setFrameRate(30);
  arduboy.setTextSize(1);
  arduboy.setTextColor(WHITE);
  arduboy.setTextBackground(BLACK);

  randomSeed(micros() ^ 0x9E3779B9UL);
  map_seed = new_random_seed();
  world_set_seed(map_seed);

  miner.x = miner.target_x = (uint16_t)PORTAL_X * 64;
  miner.y = miner.target_y = 4 * 64;
  miner.oxygen = max_oxygen_value();

  last_oxygen_tick = millis();
  last_loop_ms = millis();
}

void loop() {
  if (!arduboy.nextFrame()) return;

  arduboy.pollButtons();

  // Tempo de jogo da expedicao/corrida: acumula ms nos estados de partida (nao no titulo/prologo/fim)
  const uint32_t now_loop_ms = millis();
  const uint32_t dt_ms = (uint32_t)(now_loop_ms - last_loop_ms);
  last_loop_ms = now_loop_ms;
  if (current_state == state_gameplay || current_state == state_base_interior ||
      current_state == state_inventory || current_state == state_shop_sell ||
      current_state == state_shop_upgrades) {
    play_time_ms += dt_ms;
  }

  switch (current_state) {
    case state_title:           update_title(); break;
    case state_prologue:        update_prologue(); break;
    case state_inventory:
    case state_shop_sell:
    case state_shop_upgrades:   menu_update(); break;
    case state_gameplay:        update_gameplay(); break;
    case state_base_interior:   update_base(); break;
    case state_gameover:
      if (arduboy.justPressed(B_BUTTON)) {
        reset_progress();
        current_state = state_title;
      }
      break;
    case state_win:
      if (millis() - win_start_time >= 3000UL && arduboy.justPressed(B_BUTTON)) {
        reset_progress();
        current_state = state_title;
      }
      break;
    default: break;
  }

  if (current_state == state_gameplay) {
    update_camera();

    // Desbloqueio permanente ao alcancar a profundidade dos portais (regra original)
    const uint8_t gx = (uint8_t)(miner.x >> 6);
    const uint8_t gy = (uint8_t)(miner.y >> 6);
    if (gx >= (uint8_t)(PORTAL_X - 1) && gx <= (uint8_t)(PORTAL_X + 1)) {
      if (gy == PORTAL_1_Y) portal_flags |= PF_PORTAL_1;
      if (gy == PORTAL_2_Y) portal_flags |= PF_PORTAL_2;
    }

    // Oxigenio: taxa = (99 + 2*u)/90 unidades/s. As sete capacidades foram
    // calibradas nas simulacoes para rotas de 100% da mochila + retorno.
    const uint32_t o2_interval = 90000UL / (99UL + 2UL * upgrades[UP_OXYGEN]);
    const uint32_t now = millis();
    if (now - last_oxygen_tick >= o2_interval) {
      last_oxygen_tick = now;
      if (miner.oxygen > 0) miner.oxygen--;
      if (miner.oxygen == 0) {
        miner.flags &= ~PF_MINING;
        current_state = state_gameover;
      }
    }
  } else {
    last_oxygen_tick = millis();
  }

  draw_frame();
}
