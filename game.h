#ifndef GAME_H
#define GAME_H

#include <Arduboy2.h>
#include "config.h"

extern Arduboy2 arduboy;

// Conversoes inteiras para texto sem snprintf/String (retornam ponteiro ao NUL)
char* u16_to_str(uint16_t v, char* buf);
char* u32_to_str(uint32_t v, char* buf);
// Converte inteiro com separador de milhar '.' (ex.: 10000 -> "10.000")
char* u32_to_sep_str(uint32_t v, char* buf);

// Mundo (world.cpp)
void world_clear_cache();
void world_sync_cache(int16_t cam_x, int16_t cam_y);
void world_set_seed(uint32_t seed);
bool is_mined(uint8_t x, uint8_t y);
void set_mined(uint8_t x, uint8_t y);
block_type get_active_block(int16_t x, int16_t y);
uint16_t get_block_hardness(int16_t x, int16_t y);
block_type get_generated_block(uint8_t x, uint8_t y);

// Menus (menu.cpp)
void menu_build_inventory();
void menu_build_sell();
void menu_build_upgrades();
void menu_update();
void menu_draw();

// Telas e renderizacao (render.cpp)
void draw_frame();
void draw_shop();
// Rodape com icones de botao (8x8) + texto: 2 dicas centradas em x=32 e x=96,
// ou 1 unica dica centralizada em x=64 quando lbl2 == nullptr.
void draw_button_footer(PGM_P lbl1, bool b1_is_b, PGM_P lbl2, bool b2_is_b);
// Sprite 8x8 de um item do inventario (para linhas de inventario/venda)
void draw_inv_row_sprite(int16_t x, int16_t y, uint8_t inv_idx, bool inverted);
void update_camera();

// Acoes de fluxo (miner_arduboy.ino)
void reset_progress();
void start_new_game();
void start_expedition(uint8_t portal_index);
void go_to_base();

// Diagnostico de pilha (sem malloc/heap no jogo)
void note_stack_usage();
uint16_t min_stack_free_bytes();

#endif
