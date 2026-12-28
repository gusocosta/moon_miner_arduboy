#include "game.h"
#include <string.h>

// Mundo 48 x 160 gerado sob demanda a partir de map_seed.
// Os blocos minerados sao marcados num bitset de 960 bytes:
//   bit 1 = bloco virou ar pelo jogador (ou sala fixa de portal).
//
// Cache de JANELA DESLIZANTE 17 x 9 tiles (153 bytes) guardando o bloco
// ATIVO (ja inclui air dos blocos minerados), cobrindo exatamente o maximo
// de tiles visiveis na tela. Ao mover a camera, apenas as linhas/colunas
// novas sao geradas (0 nos frames em que a camera nao cruza um tile).

#define CACHE_W 17
#define CACHE_H 9

static uint8_t tile_cache[CACHE_W * CACHE_H];
static uint8_t cache_ox = 0, cache_oy = 0;
static bool cache_valid = false;

// Grade de centros de veio com celulas de 4 blocos (shift >> 2)
#define VEIN_CELL_SHIFT 2
#define BAND_EDGE_FADE 3
#define COAL_VEIN_CHANCE 40
#define METAL_VEIN_CHANCE_BASE 50
#define METAL_DEPTH_BONUS 2
#define METAL_CHANCE_FLOOR 10
// Clusters maiores (raio efetivo sorteado 2..6 para metais e 3..6 para carvao,
// rendendo veios variados de ~4 a ~13 blocos). A densidade visual ja validada
// foi mantida; nas simulacoes, os coletaveis ficam entre ~26% e ~31% por camada.
#define METAL_VEIN_SCALE_PCT 22
#define COAL_VEIN_SCALE_PCT 12
#define METAL_CLUSTER_RMIN 2
#define METAL_CLUSTER_RSPAN 4
#define COAL_CLUSTER_RMIN 3
#define COAL_CLUSTER_RSPAN 3

void world_clear_cache() {
  cache_valid = false;
}

void set_mined(uint8_t x, uint8_t y) {
  if (x >= map_width || y >= max_depth) return;
  uint16_t idx = (uint16_t)y * map_width + x;
  mined_bits[idx >> 3] |= (uint8_t)(1U << (idx & 7));
  // Mantem o cache de janela coerente imediatamente
  if (cache_valid) {
    int16_t lx = (int16_t)x - cache_ox;
    int16_t ly = (int16_t)y - cache_oy;
    if (lx >= 0 && lx < CACHE_W && ly >= 0 && ly < CACHE_H) {
      tile_cache[ly * CACHE_W + lx] = air;
    }
  }
}

bool is_mined(uint8_t x, uint8_t y) {
  if (x >= map_width || y >= max_depth) return false;
  uint16_t idx = (uint16_t)y * map_width + x;
  return (mined_bits[idx >> 3] & (1U << (idx & 7))) != 0;
}

static void carve_portal_room(uint8_t center_y) {
  for (int8_t dy = -1; dy <= 1; dy++) {
    for (int8_t dx = -1; dx <= 1; dx++) {
      set_mined((uint8_t)(PORTAL_X + dx), (uint8_t)(center_y + dy));
    }
  }
}

void world_set_seed(uint32_t seed) {
  map_seed = seed;
  world_clear_cache();
  memset(mined_bits, 0, sizeof(mined_bits));
  carve_portal_room(PORTAL_1_Y);
  carve_portal_room(PORTAL_2_Y);
}

// Mesmo fast_hash deterministico e bem misturado do map.h original
static uint32_t hash_coord(uint32_t x, uint32_t y, uint32_t seed) {
  uint32_t h = seed;
  h ^= (x * 2654435761UL);
  h ^= (y * 2246822519UL);
  h ^= h >> 16;
  h *= 0x45d9f3bUL;
  h ^= h >> 16;
  return h;
}

// Clusters ovalados/circulares variados em grade de celulas de 4 blocos.
// Tamanho (r) sorteado por veio dentro de [rmin, rmin+rspan]; chance8 controla
// quantos centros nascem. Ruido de borda pequeno irregulariza o contorno.
static bool vein_at(uint8_t bx, uint8_t by, uint8_t chance8,
                    uint8_t rmin, uint8_t rspan, uint32_t salt, uint32_t hb) {
  const int16_t cx0 = bx >> VEIN_CELL_SHIFT;
  const int16_t cy0 = by >> VEIN_CELL_SHIFT;
  const uint32_t vseed = map_seed ^ salt;
  const int16_t noise_x = (int16_t)(hb & 1U) - (int16_t)((hb >> 1) & 1U);
  const int16_t noise_y = (int16_t)((hb >> 2) & 1U) - (int16_t)((hb >> 3) & 1U);

  for (int8_t dy = -1; dy <= 1; dy++) {
    const int16_t cy = cy0 + dy;
    if (cy < 0) continue;
    for (int8_t dx = -1; dx <= 1; dx++) {
      const int16_t cx = cx0 + dx;
      const int16_t box_x = (cx << VEIN_CELL_SHIFT) + 2;
      const int16_t box_y = (cy << VEIN_CELL_SHIFT) + 2;
      if (abs(box_x - (int16_t)bx) > 4 || abs(box_y - (int16_t)by) > 4) continue;

      uint32_t h = hash_coord((uint32_t)(cx + 16), (uint32_t)(cy + 16), vseed);
      if ((uint8_t)(h >> 24) >= chance8) continue;

      const int16_t px = (int16_t)bx - ((cx << VEIN_CELL_SHIFT) + (int16_t)((h >> 8) & 3U)) + noise_x;
      const int16_t py = (int16_t)by - ((cy << VEIN_CELL_SHIFT) + (int16_t)((h >> 13) & 3U)) + noise_y;

      const uint8_t r = (uint8_t)(rmin + (uint8_t)((uint8_t)(h >> 4) % (uint8_t)(rspan + 1)));
      const uint16_t r2 = (uint16_t)r * 8U;

      int16_t ax, ay;
      switch ((h >> 21) & 3U) {
        case 1:  ax = px * 3; ay = py * 4; break;
        case 2:  ax = px * 4; ay = py * 3; break;
        default: ax = px * 4; ay = py * 4; break;
      }
      if ((uint16_t)(ax * ax + ay * ay) <= r2) return true;
    }
  }
  return false;
}

block_type get_generated_block(uint8_t x, uint8_t y) {
  // y = max_depth - 1 (linha 159) tambem e bedrock visivel indicando o fundo da mina
  if (x == 0 || x == map_width - 1 || y >= max_depth - 1) return bedrock;
  if (y <= 4) return air;

  const uint32_t hb = hash_coord(x, y, map_seed ^ 0xA511E9B3UL);

  // GEMAS: faixas amplas podem se sobrepor. Um unico sorteio e repartido
  // cumulativamente entre as gemas elegiveis; as probabilidades sao compensadas
  // para manter a quantidade de cada tipo praticamente igual a anterior.
  {
    const uint16_t gem_roll = (uint16_t)(hb >> 16);
    uint16_t cumulative = 0;
    for (uint8_t i = 0; i < 8; i++) {
      if (y < pgm_read_byte(&gem_depths[i]) || y > pgm_read_byte(&gem_max_depths[i])) continue;
      cumulative += pgm_read_word(&gem_chance_table[i]);
      if (gem_roll < cumulative) return (block_type)(gem_quartz + i);
    }
  }

  // METAIS: faixas com plataforma de chance plena entre pontos medios dos tiers
  const int16_t y16 = y;
  for (int8_t i = 6; i >= 0; i--) {
    const int16_t depth = pgm_read_byte(&metal_depths[i]);
    const int16_t prev_depth = (i > 0) ? pgm_read_byte(&metal_depths[i - 1]) : 5;
    const int16_t next_depth = (i < 6) ? pgm_read_byte(&metal_depths[i + 1]) : max_depth;

    const int16_t mid_lo = (i > 0) ? ((prev_depth + depth) >> 1) : 5;
    // Mithril mantem plato cheio ate o fundo do mapa, evitando uma faixa esteril.
    const int16_t mid_hi = (i < 6) ? ((depth + next_depth) >> 1) : max_depth;

    if (y16 < mid_lo - BAND_EDGE_FADE || y16 >= mid_hi + BAND_EDGE_FADE) continue;

    int16_t factor;
    if (y16 >= mid_lo && y16 < mid_hi) {
      factor = 100; // platô principal cheio
    } else if (y16 < mid_lo) {
      factor = ((y16 - (mid_lo - BAND_EDGE_FADE)) * 100) / BAND_EDGE_FADE;
    } else {
      factor = (((mid_hi + BAND_EDGE_FADE) - y16) * 100) / BAND_EDGE_FADE;
    }
    if (factor <= 0) continue;

    int16_t chance = METAL_VEIN_CHANCE_BASE + (i * METAL_DEPTH_BONUS);
    chance = (chance * factor) / 100;
    if (chance < METAL_CHANCE_FLOOR) chance = METAL_CHANCE_FLOOR;
    chance = (chance * METAL_VEIN_SCALE_PCT) / 100;
    if (chance < 1) chance = 1;

    const uint8_t chance8 = (uint8_t)((chance * 255) / 100);
    if (vein_at(x, y, chance8, METAL_CLUSTER_RMIN, METAL_CLUSTER_RSPAN,
                0xDEAD0000UL + (uint32_t)i, hb)) {
      return (block_type)(ore_copper + i);
    }
  }

  // CARVAO
  {
    int16_t coal_chance = COAL_VEIN_CHANCE;
    coal_chance = (coal_chance * COAL_VEIN_SCALE_PCT) / 100;
    if (coal_chance < 1) coal_chance = 1;
    const uint8_t chance8 = (uint8_t)((coal_chance * 255) / 100);
    if (vein_at(x, y, chance8, COAL_CLUSTER_RMIN, COAL_CLUSTER_RSPAN, 0xC0A10000UL, hb)) {
      return coal;
    }
  }

  return dirt;
}

static block_type uncached_active_block(int16_t x, int16_t y) {
  if (x < 0 || x >= map_width || y < 0 || y >= max_depth) return bedrock;
  const uint8_t ux = (uint8_t)x;
  const uint8_t uy = (uint8_t)y;
  if (is_mined(ux, uy)) return air;
  return get_generated_block(ux, uy);
}

void world_sync_cache(int16_t cam_x, int16_t cam_y) {
  const uint8_t nox = (uint8_t)(cam_x >> 3);
  const uint8_t noy = (uint8_t)(cam_y >> 3);

  if (!cache_valid) {
    for (uint8_t r = 0; r < CACHE_H; r++) {
      for (uint8_t c = 0; c < CACHE_W; c++) {
        tile_cache[r * CACHE_W + c] = uncached_active_block((int16_t)nox + c, (int16_t)noy + r);
      }
    }
    cache_ox = nox;
    cache_oy = noy;
    cache_valid = true;
    return;
  }

  if (nox == cache_ox && noy == cache_oy) return; // camera no mesmo tile: zero geracao

  const int16_t ox0 = cache_ox, ox1 = ox0 + CACHE_W;
  const int16_t oy0 = cache_oy, oy1 = oy0 + CACHE_H;
  const int16_t cx0 = max((int16_t)nox, ox0);
  const int16_t cx1 = min((int16_t)(nox + CACHE_W), ox1);
  const int16_t cy0 = max((int16_t)noy, oy0);
  const int16_t cy1 = min((int16_t)(noy + CACHE_H), oy1);

  if (cx0 < cx1 && cy0 < cy1) {
    const int16_t src_dx = cx0 - ox0;
    const int16_t dst_dx = cx0 - nox;
    const uint8_t len = (uint8_t)(cx1 - cx0);

    // Ordem das linhas evita sobrescrever fonte ainda nao copiada
    if (noy > cache_oy) {
      for (int16_t r = cy0; r < cy1; r++) {
        memmove(&tile_cache[(r - noy) * CACHE_W + dst_dx],
                &tile_cache[(r - oy0) * CACHE_W + src_dx], len);
      }
    } else {
      for (int16_t r = cy1 - 1; r >= cy0; r--) {
        memmove(&tile_cache[(r - noy) * CACHE_W + dst_dx],
                &tile_cache[(r - oy0) * CACHE_W + src_dx], len);
      }
    }
  }

  // Preenche apenas as faixas que entraram no mundo (fora do retangulo antigo)
  for (uint8_t r = 0; r < CACHE_H; r++) {
    const int16_t wr = (int16_t)noy + r;
    if (wr < oy0 || wr >= oy1) {
      for (uint8_t c = 0; c < CACHE_W; c++) {
        tile_cache[r * CACHE_W + c] = uncached_active_block((int16_t)nox + c, wr);
      }
    } else {
      for (uint8_t c = 0; c < CACHE_W; c++) {
        const int16_t wc = (int16_t)nox + c;
        if (wc < ox0 || wc >= ox1) {
          tile_cache[r * CACHE_W + c] = uncached_active_block(wc, wr);
        }
      }
    }
  }

  cache_ox = nox;
  cache_oy = noy;
}

block_type get_active_block(int16_t x, int16_t y) {
  if (x < 0 || x >= map_width || y < 0 || y >= max_depth) return bedrock;
  if (cache_valid) {
    const int16_t lx = x - (int16_t)cache_ox;
    const int16_t ly = y - (int16_t)cache_oy;
    if (lx >= 0 && lx < CACHE_W && ly >= 0 && ly < CACHE_H) {
      return (block_type)tile_cache[ly * CACHE_W + lx];
    }
  }
  return uncached_active_block(x, y);
}

uint16_t get_block_hardness(int16_t x, int16_t y) {
  const block_type type = get_active_block(x, y);
  if (type == air) return 0;
  if (type == bedrock) return 0xFFFF;
  if (type == coal) return 15;
  if (type >= ore_copper && type <= ore_mithril) {
    return pgm_read_word(&metal_hardness[type - ore_copper]);
  }
  if (type >= gem_quartz && type <= gem_diamond) {
    return pgm_read_word(&gem_hardness[type - gem_quartz]);
  }

  // Sete camadas de dureza. metal_depths[0] = 5 marca o inicio da camada 0;
  // os seis limites seguintes avancam para as camadas 1..6.
  uint8_t layer = 0;
  for (uint8_t i = 1; i < 7; i++) {
    if (y >= pgm_read_byte(&metal_depths[i])) layer = i;
    else break;
  }
  return pgm_read_word(&dirt_hardness_table[layer]);
}
