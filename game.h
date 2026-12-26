#ifndef GAME_H
#define GAME_H

#include <Arduboy2.h>
#include "config.h"

extern Arduboy2 arduboy;

// Conversoes inteiras para texto sem snprintf/String (retornam ponteiro ao NUL)
char* u16_to_str(uint16_t v, char* buf);
char* u32_to_str(uint32_t v, char* buf);

// Mundo (world.cpp)
void world_clear_cache();
void world_sync_cache(int16_t cam_x, int16_t cam_y);
void world_set_seed(uint32_t seed);
bool is_mined(uint8_t x, uint8_t y);
void set_mined(uint8_t x, uint8_t y);
block_type get_active_block(int16_t x, int16_t y);
uint16_t get_block_hardness(int16_t x, int16_t y);
block_type get_generated_block(uint8_t x, uint8_t y);

// Save em EEPROM (savegame.cpp)
bool check_save_exists();
void save_game();
bool load_game();

// Menus (menu.cpp)
void menu_build_main();
void menu_build_inventory();
void menu_build_sell();
void menu_build_upgrades();
void menu_update();
void menu_draw();

// Telas e renderizacao (render.cpp)
void draw_frame();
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
