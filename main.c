#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#define GL_SILENCE_DEPRECATION
#define STB_EASY_FONT_IMPLEMENTATION

#include <GLFW/glfw3.h>
#include "stb_easy_font.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <math.h>

#define FIELD_SIZE 10
#define WINDOW_SIZE 900

#define SCREEN_MENU 0
#define SCREEN_PLACEMENT 1
#define SCREEN_DIFFICULTY 2
#define SCREEN_GAME 3
#define SCREEN_VICTORY 4
#define SCREEN_DEFEAT 5

#define DIFFICULTY_EASY 1
#define DIFFICULTY_HARD 2

typedef enum {
    CELL_EMPTY = 0,
    CELL_SHIP,
    CELL_HIT,
    CELL_MISS,
    CELL_DEAD
} CellType;

typedef struct {
    int x, y;
    int size;
    int horizontal;
    int hits;
    int is_sunk;
} Ship;

typedef struct {
    int known_field[FIELD_SIZE][FIELD_SIZE];
    int last_hit_x, last_hit_y;
    int prev_hit_x, prev_hit_y;
    int direction_x, direction_y;
    int hunt_mode_active;
    int target_queue[100][2];
    int queue_count;
} AISmartMemory;

typedef struct {
    CellType player_field[FIELD_SIZE][FIELD_SIZE];
    CellType enemy_field[FIELD_SIZE][FIELD_SIZE];
    Ship player_ships[10];
    int player_ships_count;
    Ship computer_ships[10];
    int computer_ships_count;
    int player_turn;
    int game_over;
    int winner;
    int difficulty;
    AISmartMemory ai_memory;
} GameState;

GameState game;
int current_screen = SCREEN_MENU;
int difficulty = DIFFICULTY_EASY;

int placement_ship_index = 0;
int placement_sizes[] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
int placement_start_x = -1, placement_start_y = -1;
int placement_waiting_for_second = 0;

Ship placed_ships[10];
int placed_ships_count = 0;

void draw_text(float x, float y, const char* text, float r, float g, float b) {
    static char buffer[99999];
    int num_quads = stb_easy_font_print(x, y, (char*)text, NULL, buffer, sizeof(buffer));
    glColor3f(r, g, b);
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, 16, buffer);
    glDrawArrays(GL_QUADS, 0, num_quads * 4);
    glDisableClientState(GL_VERTEX_ARRAY);
}

void draw_one_field(CellType field[FIELD_SIZE][FIELD_SIZE], float pos_x, float pos_y, float scale,
    int is_my_field, int highlight_x, int highlight_y) {
    float cell_size = scale * 2.0f / FIELD_SIZE;
    float start_x = pos_x - scale;
    float start_y = pos_y + scale;
    for (int i = 0; i < FIELD_SIZE; i++) {
        for (int j = 0; j < FIELD_SIZE; j++) {
            float x = start_x + j * cell_size;
            float y = start_y - i * cell_size;

            if (highlight_x == i && highlight_y == j) {
                glColor3f(1.0f, 1.0f, 0.5f);
            }
            else if (field[i][j] == CELL_DEAD) {
                glColor3f(0.6f, 0.1f, 0.1f);
            }
            else if (field[i][j] == CELL_HIT) {
                glColor3f(1.0f, 0.5f, 0.0f);
            }
            else if (field[i][j] == CELL_MISS) {
                glColor3f(0.5f, 0.5f, 0.5f);
            }
            else if (field[i][j] == CELL_SHIP && is_my_field) {
                glColor3f(0.3f, 0.7f, 0.3f);
            }
            else {
                glColor3f(0.2f, 0.4f, 0.7f);
            }
            glBegin(GL_QUADS);
            glVertex2f(x, y);
            glVertex2f(x + cell_size, y);
            glVertex2f(x + cell_size, y - cell_size);
            glVertex2f(x, y - cell_size);
            glEnd();
        }
    }
    glColor3f(0, 0, 0);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    for (int i = 1; i < FIELD_SIZE; i++) {
        float line = start_x + i * cell_size;
        glVertex2f(line, start_y);
        glVertex2f(line, start_y - scale * 2);
        line = start_y - i * cell_size;
        glVertex2f(start_x, line);
        glVertex2f(start_x + scale * 2, line);
    }
    glEnd();
}

void draw_menu() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_SIZE, WINDOW_SIZE, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glClearColor(0.7f, 0.8f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glColor3f(0.2f, 0.6f, 0.2f);
    glBegin(GL_QUADS);
    glVertex2f(270, 477);
    glVertex2f(630, 477);
    glVertex2f(630, 585);
    glVertex2f(270, 585);
    glEnd();
    glColor3f(0, 0, 0);
    glLineWidth(2);
    glBegin(GL_LINE_LOOP);
    glVertex2f(270, 477);
    glVertex2f(630, 477);
    glVertex2f(630, 585);
    glVertex2f(270, 585);
    glEnd();

    glPushMatrix();
    glScalef(6.0f, 6.0f, 1.0f);
    draw_text(44, 56, "SEA BATTLE", 0.0f, 0.0f, 0.0f);
    glPopMatrix();

    glPushMatrix();
    glScalef(4.0f, 4.0f, 1.0f);
    draw_text(95, 130, "PLAY", 1.0f, 1.0f, 1.0f);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

void draw_difficulty() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_SIZE, WINDOW_SIZE, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glClearColor(0.7f, 0.8f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glColor3f(0.2f, 0.5f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(270, 300);
    glVertex2f(630, 300);
    glVertex2f(630, 400);
    glVertex2f(270, 400);
    glEnd();
    glColor3f(0, 0, 0);
    glLineWidth(2);
    glBegin(GL_LINE_LOOP);
    glVertex2f(270, 300);
    glVertex2f(630, 300);
    glVertex2f(630, 400);
    glVertex2f(270, 400);
    glEnd();
    glColor3f(0.8f, 0.3f, 0.3f);
    glBegin(GL_QUADS);
    glVertex2f(270, 150);
    glVertex2f(630, 150);
    glVertex2f(630, 250);
    glVertex2f(270, 250);
    glEnd();
    glColor3f(0, 0, 0);
    glLineWidth(2);
    glBegin(GL_LINE_LOOP);
    glVertex2f(270, 150);
    glVertex2f(630, 150);
    glVertex2f(630, 250);
    glVertex2f(270, 250);
    glEnd();
    glPushMatrix();
    glScalef(4.0f, 4.0f, 1.0f);
    draw_text(65, 20, "SELECT DIFFICULTY", 0.0f, 0.0f, 0.0f);
    glPopMatrix();
    glPushMatrix();
    glScalef(3.0f, 3.0f, 1.0f);
    draw_text(135, 113, "EASY", 1.0f, 1.0f, 1.0f);
    glPopMatrix();
    glPushMatrix();
    glScalef(3.0f, 3.0f, 1.0f);
    draw_text(135, 63, "HARD", 1.0f, 1.0f, 1.0f);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

void draw_placement() {
    glClearColor(0.7f, 0.8f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    int hx = -1, hy = -1;
    if (placement_waiting_for_second && placement_start_x != -1) {
        hx = placement_start_x;
        hy = placement_start_y;
    }

    draw_one_field(game.player_field, 0.0f, 0.0f, 0.9f, 1, hx, hy);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_SIZE, WINDOW_SIZE, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glPushMatrix();
    glScalef(3.0f, 3.0f, 1.0f);
    draw_text(104, 6, "PLACE YOUR SHIPS", 0.0f, 0.0f, 0.0f);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

void draw_game() {
    glClearColor(0.7f, 0.8f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    draw_one_field(game.player_field, -0.55f, 0.0f, 0.4f, 1, -1, -1);
    draw_one_field(game.enemy_field, 0.55f, 0.0f, 0.4f, 0, -1, -1);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_SIZE, WINDOW_SIZE, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glPushMatrix();
    glScalef(4.0f, 4.0f, 1.0f);
    draw_text(80, 25, "SEA BATTLE", 0.0f, 0.0f, 0.0f);
    glPopMatrix();

    glPushMatrix();
    glScalef(3.0f, 3.0f, 1.0f);
    draw_text(30, 55, "YOUR SHIPS", 0.0f, 0.0f, 0.0f);
    draw_text(190, 55, "ATTACK", 0.0f, 0.0f, 0.0f);
    glPopMatrix();

    int ships_left = 0;
    for (int i = 0; i < game.computer_ships_count; i++) {
        if (!game.computer_ships[i].is_sunk) ships_left++;
    }

    glPushMatrix();
    glScalef(3.0f, 3.0f, 1.0f);

    if (game.player_turn && !game.game_over) {
        draw_text(120, 250, "YOUR TURN", 0.0f, 0.5f, 0.0f);
    }
    else if (!game.player_turn && !game.game_over) {
        draw_text(120, 250, "COMPUTER TURN", 0.8f, 0.3f, 0.0f);
    }
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

void draw_victory() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_SIZE, WINDOW_SIZE, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glClearColor(0.7f, 0.8f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glPushMatrix();
    glScalef(2.0f, 2.0f, 1.0f);
    draw_text(165, 140, "YOU WIN!", 0.0f, 0.5f, 0.0f);
    draw_text(145, 160, "Click anywhere to continue", 0.0f, 0.0f, 0.0f);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

void draw_defeat() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_SIZE, WINDOW_SIZE, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glClearColor(0.7f, 0.8f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glPushMatrix();
    glScalef(2.0f, 2.0f, 1.0f);
    draw_text(165, 140, "YOU LOSE!", 0.8f, 0.2f, 0.2f);
    draw_text(145, 160, "Click anywhere to continue", 0.0f, 0.0f, 0.0f);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

int can_place_ship(CellType field[FIELD_SIZE][FIELD_SIZE], int x, int y, int size, int horizontal) {
    if (horizontal && y + size > FIELD_SIZE) return 0;
    if (!horizontal && x + size > FIELD_SIZE) return 0;
    for (int i = -1; i <= size; i++) {
        for (int j = -1; j <= 1; j++) {
            int cx = x + (horizontal ? j : i);
            int cy = y + (horizontal ? i : j);
            if (cx < 0 || cx >= FIELD_SIZE || cy < 0 || cy >= FIELD_SIZE) continue;
            if (field[cx][cy] == CELL_SHIP) return 0;
        }
    }
    return 1;
}

void place_ship_on_field(CellType field[FIELD_SIZE][FIELD_SIZE], int x, int y, int size, int horizontal) {
    for (int i = 0; i < size; i++) {
        if (horizontal) field[x][y + i] = CELL_SHIP;
        else field[x + i][y] = CELL_SHIP;
    }
}

void place_ships_auto(CellType field[FIELD_SIZE][FIELD_SIZE], Ship ships[10], int* ships_count) {
    for (int i = 0; i < FIELD_SIZE; i++)
        for (int j = 0; j < FIELD_SIZE; j++)
            field[i][j] = CELL_EMPTY;

    int sizes[] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
    *ships_count = 10;
    for (int s = 0; s < 10; s++) {
        int size = sizes[s];
        int placed = 0;
        while (!placed) {
            int x = rand() % FIELD_SIZE;
            int y = rand() % FIELD_SIZE;
            int horizontal = rand() % 2;
            if (can_place_ship(field, x, y, size, horizontal)) {
                ships[s].x = x;
                ships[s].y = y;
                ships[s].size = size;
                ships[s].horizontal = horizontal;
                ships[s].hits = 0;
                ships[s].is_sunk = 0;
                place_ship_on_field(field, x, y, size, horizontal);
                placed = 1;
            }
        }
    }
}

void mark_ship_as_dead(GameState* state, int is_player_ship, Ship* ship) {
    if (is_player_ship) {
        for (int i = 0; i < ship->size; i++) {
            int x = ship->x + (ship->horizontal ? 0 : i);
            int y = ship->y + (ship->horizontal ? i : 0);
            state->player_field[x][y] = CELL_DEAD;
        }
    }
    else {
        for (int i = 0; i < ship->size; i++) {
            int x = ship->x + (ship->horizontal ? 0 : i);
            int y = ship->y + (ship->horizontal ? i : 0);
            state->enemy_field[x][y] = CELL_DEAD;
        }
    }
}

void mark_cells_around_as_miss_on_field(GameState* state, Ship* ship) {
    for (int i = -1; i <= ship->size; i++) {
        for (int j = -1; j <= 1; j++) {
            int x, y;
            if (ship->horizontal) {
                x = ship->x + j;
                y = ship->y + i;
            }
            else {
                x = ship->x + i;
                y = ship->y + j;
            }
            if (x < 0 || x >= FIELD_SIZE || y < 0 || y >= FIELD_SIZE) continue;
            if (state->player_field[x][y] == CELL_EMPTY) {
                state->player_field[x][y] = CELL_MISS;
            }
            if (state->ai_memory.known_field[x][y] == 0) {
                state->ai_memory.known_field[x][y] = 1;
            }
        }
    }
}

void check_sunk(GameState* state, int is_player_ship, int x, int y) {
    Ship* ships = is_player_ship ? state->player_ships : state->computer_ships;
    int count = is_player_ship ? state->player_ships_count : state->computer_ships_count;
    for (int i = 0; i < count; i++) {
        Ship* ship = &ships[i];
        if (ship->is_sunk) continue;

        for (int j = 0; j < ship->size; j++) {
            int sx = ship->x + (ship->horizontal ? 0 : j);
            int sy = ship->y + (ship->horizontal ? j : 0);
            if (sx == x && sy == y) {
                ship->hits++;
                if (ship->hits == ship->size) {
                    ship->is_sunk = 1;
                    mark_ship_as_dead(state, is_player_ship, ship);
                    if (is_player_ship) {
                        mark_cells_around_as_miss_on_field(state, ship);
                        state->ai_memory.hunt_mode_active = 0;
                        state->ai_memory.last_hit_x = -1;
                        state->ai_memory.last_hit_y = -1;
                        state->ai_memory.prev_hit_x = -1;
                        state->ai_memory.prev_hit_y = -1;
                        state->ai_memory.direction_x = 0;
                        state->ai_memory.direction_y = 0;
                        state->ai_memory.queue_count = 0;
                    }
                }
                return;
            }
        }
    }
}

int check_win(GameState* state) {
    int computer_alive = 0;
    for (int i = 0; i < state->computer_ships_count; i++)
        if (!state->computer_ships[i].is_sunk) computer_alive++;
    if (computer_alive == 0) {
        state->game_over = 1;
        state->winner = 1;
        current_screen = SCREEN_VICTORY;
        return 1;
    }

    int player_alive = 0;
    for (int i = 0; i < state->player_ships_count; i++)
        if (!state->player_ships[i].is_sunk) player_alive++;
    if (player_alive == 0) {
        state->game_over = 1;
        state->winner = 2;
        current_screen = SCREEN_DEFEAT;
        return 1;
    }
    return 0;
}

int make_shot(GameState* state, int x, int y) {
    if (state->enemy_field[x][y] != CELL_EMPTY && state->enemy_field[x][y] != CELL_SHIP) {
        return 3;
    }

    int hit = 0;
    for (int i = 0; i < state->computer_ships_count; i++) {
        Ship* ship = &state->computer_ships[i];
        if (ship->is_sunk) continue;
        for (int j = 0; j < ship->size; j++) {
            int sx = ship->x + (ship->horizontal ? 0 : j);
            int sy = ship->y + (ship->horizontal ? j : 0);
            if (sx == x && sy == y) { hit = 1; break; }
        }
        if (hit) break;
    }

    if (hit) {
        state->enemy_field[x][y] = CELL_HIT;
        check_sunk(state, 0, x, y);
        printf("PLAYER HIT at (%d, %d)!\n", x, y);
        return 1;
    }
    else {
        state->enemy_field[x][y] = CELL_MISS;
        printf("PLAYER MISS at (%d, %d)\n", x, y);
        return 0;
    }
}

void add_to_queue(AISmartMemory* memory, int x, int y) {
    if (x < 0 || x >= FIELD_SIZE || y < 0 || y >= FIELD_SIZE) return;
    if (memory->known_field[x][y] != 0) return;
    for (int i = 0; i < memory->queue_count; i++) {
        if (memory->target_queue[i][0] == x && memory->target_queue[i][1] == y) return;
    }
    memory->target_queue[memory->queue_count][0] = x;
    memory->target_queue[memory->queue_count][1] = y;
    memory->queue_count++;
}

void add_neighbors_to_queue(AISmartMemory* memory, int x, int y) {
    add_to_queue(memory, x - 1, y);
    add_to_queue(memory, x + 1, y);
    add_to_queue(memory, x, y - 1);
    add_to_queue(memory, x, y + 1);
}

void clear_queue(AISmartMemory* memory) {
    memory->queue_count = 0;
}

void add_line_targets(AISmartMemory* memory, int x, int y, int dx, int dy) {
    int nx = x + dx;
    int ny = y + dy;
    if (nx >= 0 && nx < FIELD_SIZE && ny >= 0 && ny < FIELD_SIZE && memory->known_field[nx][ny] == 0) {
        add_to_queue(memory, nx, ny);
    }
    if (memory->prev_hit_x != -1) {
        int bx = memory->prev_hit_x - dx;
        int by = memory->prev_hit_y - dy;
        if (bx >= 0 && bx < FIELD_SIZE && by >= 0 && by < FIELD_SIZE && memory->known_field[bx][by] == 0) {
            add_to_queue(memory, bx, by);
        }
    }
}

void computer_turn_easy(GameState* state) {
    int x, y;
    do {
        x = rand() % FIELD_SIZE;
        y = rand() % FIELD_SIZE;
    } while (state->ai_memory.known_field[x][y] != 0);

    int was_hit = 0;
    if (state->player_field[x][y] == CELL_SHIP) {
        state->player_field[x][y] = CELL_HIT;
        state->ai_memory.known_field[x][y] = 2;
        was_hit = 1;
        check_sunk(state, 1, x, y);
        printf("Computer HIT at (%d, %d)!\n", x, y);
    }
    else {
        state->player_field[x][y] = CELL_MISS;
        state->ai_memory.known_field[x][y] = 1;
        printf("Computer MISS at (%d, %d)\n", x, y);
    }

    if (!was_hit) {
        state->player_turn = 1;
    }
}

void computer_turn_hard(GameState* state) {
    int x = -1, y = -1;
    AISmartMemory* mem = &state->ai_memory;
    static int hit_count_in_row = 0;
    static int first_hit_x = -1, first_hit_y = -1;
    int was_hit = 0;
    if (mem->hunt_mode_active) {
        if (mem->queue_count == 0) {
            mem->hunt_mode_active = 0;
            hit_count_in_row = 0;
            first_hit_x = -1;
            first_hit_y = -1;
            goto normal_search;
        }

        x = mem->target_queue[0][0];
        y = mem->target_queue[0][1];

        for (int i = 0; i < mem->queue_count - 1; i++) {
            mem->target_queue[i][0] = mem->target_queue[i + 1][0];
            mem->target_queue[i][1] = mem->target_queue[i + 1][1];
        }
        mem->queue_count--;

        if (state->player_field[x][y] == CELL_SHIP) {
            state->player_field[x][y] = CELL_HIT;
            mem->known_field[x][y] = 2;
            was_hit = 1;
            hit_count_in_row++;
            if (first_hit_x == -1) {
                first_hit_x = x;
                first_hit_y = y;
            }
            if (hit_count_in_row >= 2) {
                mem->direction_x = x - first_hit_x;
                mem->direction_y = y - first_hit_y;
                if (mem->direction_x != 0) mem->direction_x = (mem->direction_x > 0) ? 1 : -1;
                if (mem->direction_y != 0) mem->direction_y = (mem->direction_y > 0) ? 1 : -1;

                clear_queue(mem);
                int nx = x + mem->direction_x;
                int ny = y + mem->direction_y;
                if (nx >= 0 && nx < FIELD_SIZE && ny >= 0 && ny < FIELD_SIZE && mem->known_field[nx][ny] == 0) {
                    add_to_queue(mem, nx, ny);
                }
                int bx = first_hit_x - mem->direction_x;
                int by = first_hit_y - mem->direction_y;
                if (bx >= 0 && bx < FIELD_SIZE && by >= 0 && by < FIELD_SIZE && mem->known_field[bx][by] == 0) {
                    add_to_queue(mem, bx, by);
                }
            }
            else {
                add_neighbors_to_queue(mem, x, y);
            }

            check_sunk(state, 1, x, y);
            printf("Computer HIT at (%d, %d)!\n", x, y);
        }
        else {
            state->player_field[x][y] = CELL_MISS;
            mem->known_field[x][y] = 1;

            if (mem->direction_x != 0 || mem->direction_y != 0) {
                clear_queue(mem);
                int bx = first_hit_x - mem->direction_x;
                int by = first_hit_y - mem->direction_y;
                if (bx >= 0 && bx < FIELD_SIZE && by >= 0 && by < FIELD_SIZE && mem->known_field[bx][by] == 0) {
                    add_to_queue(mem, bx, by);
                }
                mem->direction_x = -mem->direction_x;
                mem->direction_y = -mem->direction_y;
            }
            printf("Computer MISS at (%d, %d)\n", x, y);
        }

        if (!was_hit) {
            state->player_turn = 1;
        }
        return;
    }

normal_search:
    do {
        x = rand() % FIELD_SIZE;
        y = rand() % FIELD_SIZE;
    } while (mem->known_field[x][y] != 0);

    if (state->player_field[x][y] == CELL_SHIP) {
        state->player_field[x][y] = CELL_HIT;
        mem->known_field[x][y] = 2;
        was_hit = 1;
        mem->hunt_mode_active = 1;
        hit_count_in_row = 1;
        first_hit_x = x;
        first_hit_y = y;
        mem->direction_x = 0;
        mem->direction_y = 0;
        clear_queue(mem);
        add_neighbors_to_queue(mem, x, y);

        check_sunk(state, 1, x, y);
        printf("Computer HIT at (%d, %d)!\n", x, y);
    }
    else {
        state->player_field[x][y] = CELL_MISS;
        mem->known_field[x][y] = 1;
        printf("Computer MISS at (%d, %d)\n", x, y);
    }

    if (!was_hit) {
        state->player_turn = 1;
    }
}

void game_init_from_placement() {
    memset(&game, 0, sizeof(GameState));

    game.player_ships_count = placed_ships_count;
    for (int i = 0; i < placed_ships_count; i++) {
        game.player_ships[i] = placed_ships[i];
        if (placed_ships[i].horizontal) {
            for (int j = 0; j < placed_ships[i].size; j++) {
                game.player_field[placed_ships[i].x][placed_ships[i].y + j] = CELL_SHIP;
            }
        }
        else {
            for (int j = 0; j < placed_ships[i].size; j++) {
                game.player_field[placed_ships[i].x + j][placed_ships[i].y] = CELL_SHIP;
            }
        }
    }
    game.player_turn = 1;
    game.difficulty = difficulty;
    game.game_over = 0;
    game.winner = 0;
    for (int i = 0; i < FIELD_SIZE; i++)
        for (int j = 0; j < FIELD_SIZE; j++)
            game.ai_memory.known_field[i][j] = 0;

    game.ai_memory.hunt_mode_active = 0;
    game.ai_memory.last_hit_x = -1;
    game.ai_memory.last_hit_y = -1;
    game.ai_memory.prev_hit_x = -1;
    game.ai_memory.prev_hit_y = -1;
    game.ai_memory.direction_x = 0;
    game.ai_memory.direction_y = 0;
    game.ai_memory.queue_count = 0;

    place_ships_auto(game.enemy_field, game.computer_ships, &game.computer_ships_count);
    for (int i = 0; i < FIELD_SIZE; i++)
        for (int j = 0; j < FIELD_SIZE; j++) {
            if (game.enemy_field[i][j] == CELL_SHIP)
                game.enemy_field[i][j] = CELL_EMPTY;
        }
}

int get_cell_from_click(float x, float y, float field_center_x, float field_center_y, float scale) {
    if (x < field_center_x - scale || x > field_center_x + scale) return -1;
    if (y < field_center_y - scale || y > field_center_y + scale) return -1;
    float local_x = (x - field_center_x) / scale;
    float local_y = (field_center_y - y) / scale;
    int col = (int)((local_x + 1.0f) / 2.0f * FIELD_SIZE);
    int row = (int)((local_y + 1.0f) / 2.0f * FIELD_SIZE);
    if (row < 0 || row >= FIELD_SIZE || col < 0 || col >= FIELD_SIZE) return -1;
    return row * FIELD_SIZE + col;
}

void mouse_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);

    if (current_screen == SCREEN_MENU) {
        if (xpos >= 270 && xpos <= 630 && ypos >= 477 && ypos <= 585) {
            current_screen = SCREEN_DIFFICULTY;
        }
    }
    else if (current_screen == SCREEN_DIFFICULTY) {
        if (xpos >= 270 && xpos <= 630 && ypos >= 300 && ypos <= 400) {
            difficulty = DIFFICULTY_EASY;
            current_screen = SCREEN_PLACEMENT;
            placement_ship_index = 0;
            placement_start_x = -1;
            placement_waiting_for_second = 0;
            placed_ships_count = 0;
            memset(game.player_field, 0, sizeof(game.player_field));
            memset(placed_ships, 0, sizeof(placed_ships));
        }
        else if (xpos >= 270 && xpos <= 630 && ypos >= 150 && ypos <= 250) {
            difficulty = DIFFICULTY_HARD;
            current_screen = SCREEN_PLACEMENT;
            placement_ship_index = 0;
            placement_start_x = -1;
            placement_waiting_for_second = 0;
            placed_ships_count = 0;
            memset(game.player_field, 0, sizeof(game.player_field));
            memset(placed_ships, 0, sizeof(placed_ships));
        }
    }
    else if (current_screen == SCREEN_PLACEMENT) {
        if (placement_ship_index >= 10) {
            current_screen = SCREEN_GAME;
            game_init_from_placement();
            return;
        }

        float x = (float)xpos / WINDOW_SIZE * 2.0f - 1.0f;
        float y = 1.0f - (float)ypos / WINDOW_SIZE * 2.0f;

        int cell = get_cell_from_click(x, y, 0.0f, 0.0f, 0.9f);
        if (cell == -1) return;
        int row = cell / FIELD_SIZE;
        int col = cell % FIELD_SIZE;
        if (!placement_waiting_for_second) {
            placement_start_x = row;
            placement_start_y = col;
            placement_waiting_for_second = 1;
        }
        else {
            int size, horizontal;
            if (placement_start_x == row) {
                size = abs(col - placement_start_y) + 1;
                horizontal = 1;
            }
            else if (placement_start_y == col) {
                size = abs(row - placement_start_x) + 1;
                horizontal = 0;
            }
            else {
                placement_waiting_for_second = 0;
                placement_start_x = -1;
                return;
            }
            if (size != placement_sizes[placement_ship_index]) {
                placement_waiting_for_second = 0;
                placement_start_x = -1;
                return;
            }
            int start_x = placement_start_x;
            int start_y = placement_start_y;
            if (!horizontal && start_x > row) start_x = row;
            if (horizontal && start_y > col) start_y = col;

            if (can_place_ship(game.player_field, start_x, start_y, size, horizontal)) {
                place_ship_on_field(game.player_field, start_x, start_y, size, horizontal);
                placed_ships[placed_ships_count].x = start_x;
                placed_ships[placed_ships_count].y = start_y;
                placed_ships[placed_ships_count].size = size;
                placed_ships[placed_ships_count].horizontal = horizontal;
                placed_ships[placed_ships_count].hits = 0;
                placed_ships[placed_ships_count].is_sunk = 0;
                placed_ships_count++;
                placement_ship_index++;
            }
            placement_waiting_for_second = 0;
            placement_start_x = -1;
        }
    }
    else if (current_screen == SCREEN_GAME) {
        if (!game.player_turn || game.game_over) return;
        float x = (float)xpos / WINDOW_SIZE * 2.0f - 1.0f;
        float y = 1.0f - (float)ypos / WINDOW_SIZE * 2.0f;
        int cell = get_cell_from_click(x, y, 0.55f, 0.0f, 0.4f);
        if (cell == -1) return;
        int row = cell / FIELD_SIZE;
        int col = cell % FIELD_SIZE;
        int result = make_shot(&game, row, col);
        if (result == 0) {
            game.player_turn = 0;
        }
        check_win(&game);
    }
    else if (current_screen == SCREEN_VICTORY || current_screen == SCREEN_DEFEAT) {
        current_screen = SCREEN_MENU;
        game.game_over = 0;
        game.winner = 0;
        placement_ship_index = 0;
        placed_ships_count = 0;
        memset(game.player_field, 0, sizeof(game.player_field));
        memset(placed_ships, 0, sizeof(placed_ships));
    }
}
void run_benchmark() {
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);

    printf("--- Starting Benchmark ---\n");

    
    memset(&game, 0, sizeof(GameState));
    place_ships_auto(game.enemy_field, game.computer_ships, &game.computer_ships_count);

    
    for (int i = 0; i < 10; i++)
        for (int j = 0; j < 10; j++)
            game.enemy_field[i][j] = CELL_EMPTY;

    QueryPerformanceCounter(&start);

    
    for (int i = 0; i < 10000; i++) {
        int x = rand() % 10;
        int y = rand() % 10;
        make_shot(&game, x, y);
    }

    QueryPerformanceCounter(&end);

    double time_spent = (double)(end.QuadPart - start.QuadPart) / frequency.QuadPart;
    printf("10000 shots took: %.6f seconds\n", time_spent);
    printf("--- Benchmark Finished ---\n\n");
}
int main() {
    run_benchmark();
    if (!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(WINDOW_SIZE, WINDOW_SIZE, "Sea Battle", NULL, NULL);
    if (!window) return -1;
    glfwMakeContextCurrent(window);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glfwSetMouseButtonCallback(window, mouse_callback);
    srand((unsigned int)time(NULL));

    while (!glfwWindowShouldClose(window)) {
        if (current_screen == SCREEN_MENU) draw_menu();
        else if (current_screen == SCREEN_PLACEMENT) draw_placement();
        else if (current_screen == SCREEN_DIFFICULTY) draw_difficulty();
        else if (current_screen == SCREEN_GAME) {
            draw_game();
            if (!game.player_turn && !game.game_over) {
                if (game.difficulty == DIFFICULTY_EASY) computer_turn_easy(&game);
                else computer_turn_hard(&game);
                check_win(&game);
            }
        }
        else if (current_screen == SCREEN_VICTORY) draw_victory();
        else if (current_screen == SCREEN_DEFEAT) draw_defeat();

        glfwSwapBuffers(window);
        glfwPollEvents();
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, 1);
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}#define _CRT_SECURE_NO_WARNINGS
#include <windows.h>
#define GL_SILENCE_DEPRECATION
#define STB_EASY_FONT_IMPLEMENTATION

#include <GLFW/glfw3.h>
#include "stb_easy_font.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <math.h>

#define FIELD_SIZE 10
#define WINDOW_SIZE 900

#define SCREEN_MENU 0
#define SCREEN_PLACEMENT 1
#define SCREEN_DIFFICULTY 2
#define SCREEN_GAME 3
#define SCREEN_VICTORY 4
#define SCREEN_DEFEAT 5

#define DIFFICULTY_EASY 1
#define DIFFICULTY_HARD 2

typedef enum {
    CELL_EMPTY = 0,
    CELL_SHIP,
    CELL_HIT,
    CELL_MISS,
    CELL_DEAD
} CellType;

typedef struct {
    int x, y;
    int size;
    int horizontal;
    int hits;
    int is_sunk;
} Ship;

typedef struct {
    int known_field[FIELD_SIZE][FIELD_SIZE];
    int last_hit_x, last_hit_y;
    int prev_hit_x, prev_hit_y;
    int direction_x, direction_y;
    int hunt_mode_active;
    int target_queue[100][2];
    int queue_count;
} AISmartMemory;

typedef struct {
    CellType player_field[FIELD_SIZE][FIELD_SIZE];
    CellType enemy_field[FIELD_SIZE][FIELD_SIZE];
    Ship player_ships[10];
    int player_ships_count;
    Ship computer_ships[10];
    int computer_ships_count;
    int player_turn;
    int game_over;
    int winner;
    int difficulty;
    AISmartMemory ai_memory;
} GameState;

GameState game;
int current_screen = SCREEN_MENU;
int difficulty = DIFFICULTY_EASY;

int placement_ship_index = 0;
int placement_sizes[] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
int placement_start_x = -1, placement_start_y = -1;
int placement_waiting_for_second = 0;

Ship placed_ships[10];
int placed_ships_count = 0;

void draw_text(float x, float y, const char* text, float r, float g, float b) {
    static char buffer[99999];
    int num_quads = stb_easy_font_print(x, y, (char*)text, NULL, buffer, sizeof(buffer));
    glColor3f(r, g, b);
    glEnableClientState(GL_VERTEX_ARRAY);
    glVertexPointer(2, GL_FLOAT, 16, buffer);
    glDrawArrays(GL_QUADS, 0, num_quads * 4);
    glDisableClientState(GL_VERTEX_ARRAY);
}

void draw_one_field(CellType field[FIELD_SIZE][FIELD_SIZE], float pos_x, float pos_y, float scale,
    int is_my_field, int highlight_x, int highlight_y) {
    float cell_size = scale * 2.0f / FIELD_SIZE;
    float start_x = pos_x - scale;
    float start_y = pos_y + scale;
    for (int i = 0; i < FIELD_SIZE; i++) {
        for (int j = 0; j < FIELD_SIZE; j++) {
            float x = start_x + j * cell_size;
            float y = start_y - i * cell_size;

            if (highlight_x == i && highlight_y == j) {
                glColor3f(1.0f, 1.0f, 0.5f);
            }
            else if (field[i][j] == CELL_DEAD) {
                glColor3f(0.6f, 0.1f, 0.1f);
            }
            else if (field[i][j] == CELL_HIT) {
                glColor3f(1.0f, 0.5f, 0.0f);
            }
            else if (field[i][j] == CELL_MISS) {
                glColor3f(0.5f, 0.5f, 0.5f);
            }
            else if (field[i][j] == CELL_SHIP && is_my_field) {
                glColor3f(0.3f, 0.7f, 0.3f);
            }
            else {
                glColor3f(0.2f, 0.4f, 0.7f);
            }
            glBegin(GL_QUADS);
            glVertex2f(x, y);
            glVertex2f(x + cell_size, y);
            glVertex2f(x + cell_size, y - cell_size);
            glVertex2f(x, y - cell_size);
            glEnd();
        }
    }
    glColor3f(0, 0, 0);
    glLineWidth(1.5f);
    glBegin(GL_LINES);
    for (int i = 1; i < FIELD_SIZE; i++) {
        float line = start_x + i * cell_size;
        glVertex2f(line, start_y);
        glVertex2f(line, start_y - scale * 2);
        line = start_y - i * cell_size;
        glVertex2f(start_x, line);
        glVertex2f(start_x + scale * 2, line);
    }
    glEnd();
}

void draw_menu() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_SIZE, WINDOW_SIZE, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glClearColor(0.7f, 0.8f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glColor3f(0.2f, 0.6f, 0.2f);
    glBegin(GL_QUADS);
    glVertex2f(270, 477);
    glVertex2f(630, 477);
    glVertex2f(630, 585);
    glVertex2f(270, 585);
    glEnd();
    glColor3f(0, 0, 0);
    glLineWidth(2);
    glBegin(GL_LINE_LOOP);
    glVertex2f(270, 477);
    glVertex2f(630, 477);
    glVertex2f(630, 585);
    glVertex2f(270, 585);
    glEnd();

    glPushMatrix();
    glScalef(6.0f, 6.0f, 1.0f);
    draw_text(44, 56, "SEA BATTLE", 0.0f, 0.0f, 0.0f);
    glPopMatrix();

    glPushMatrix();
    glScalef(4.0f, 4.0f, 1.0f);
    draw_text(95, 130, "PLAY", 1.0f, 1.0f, 1.0f);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

void draw_difficulty() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_SIZE, WINDOW_SIZE, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    glClearColor(0.7f, 0.8f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glColor3f(0.2f, 0.5f, 0.8f);
    glBegin(GL_QUADS);
    glVertex2f(270, 300);
    glVertex2f(630, 300);
    glVertex2f(630, 400);
    glVertex2f(270, 400);
    glEnd();
    glColor3f(0, 0, 0);
    glLineWidth(2);
    glBegin(GL_LINE_LOOP);
    glVertex2f(270, 300);
    glVertex2f(630, 300);
    glVertex2f(630, 400);
    glVertex2f(270, 400);
    glEnd();
    glColor3f(0.8f, 0.3f, 0.3f);
    glBegin(GL_QUADS);
    glVertex2f(270, 150);
    glVertex2f(630, 150);
    glVertex2f(630, 250);
    glVertex2f(270, 250);
    glEnd();
    glColor3f(0, 0, 0);
    glLineWidth(2);
    glBegin(GL_LINE_LOOP);
    glVertex2f(270, 150);
    glVertex2f(630, 150);
    glVertex2f(630, 250);
    glVertex2f(270, 250);
    glEnd();
    glPushMatrix();
    glScalef(4.0f, 4.0f, 1.0f);
    draw_text(65, 20, "SELECT DIFFICULTY", 0.0f, 0.0f, 0.0f);
    glPopMatrix();
    glPushMatrix();
    glScalef(3.0f, 3.0f, 1.0f);
    draw_text(135, 113, "EASY", 1.0f, 1.0f, 1.0f);
    glPopMatrix();
    glPushMatrix();
    glScalef(3.0f, 3.0f, 1.0f);
    draw_text(135, 63, "HARD", 1.0f, 1.0f, 1.0f);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

void draw_placement() {
    glClearColor(0.7f, 0.8f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
    int hx = -1, hy = -1;
    if (placement_waiting_for_second && placement_start_x != -1) {
        hx = placement_start_x;
        hy = placement_start_y;
    }

    draw_one_field(game.player_field, 0.0f, 0.0f, 0.9f, 1, hx, hy);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_SIZE, WINDOW_SIZE, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glPushMatrix();
    glScalef(3.0f, 3.0f, 1.0f);
    draw_text(104, 6, "PLACE YOUR SHIPS", 0.0f, 0.0f, 0.0f);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

void draw_game() {
    glClearColor(0.7f, 0.8f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    draw_one_field(game.player_field, -0.55f, 0.0f, 0.4f, 1, -1, -1);
    draw_one_field(game.enemy_field, 0.55f, 0.0f, 0.4f, 0, -1, -1);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_SIZE, WINDOW_SIZE, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glPushMatrix();
    glScalef(4.0f, 4.0f, 1.0f);
    draw_text(80, 25, "SEA BATTLE", 0.0f, 0.0f, 0.0f);
    glPopMatrix();

    glPushMatrix();
    glScalef(3.0f, 3.0f, 1.0f);
    draw_text(30, 55, "YOUR SHIPS", 0.0f, 0.0f, 0.0f);
    draw_text(190, 55, "ATTACK", 0.0f, 0.0f, 0.0f);
    glPopMatrix();

    int ships_left = 0;
    for (int i = 0; i < game.computer_ships_count; i++) {
        if (!game.computer_ships[i].is_sunk) ships_left++;
    }

    glPushMatrix();
    glScalef(3.0f, 3.0f, 1.0f);

    if (game.player_turn && !game.game_over) {
        draw_text(120, 250, "YOUR TURN", 0.0f, 0.5f, 0.0f);
    }
    else if (!game.player_turn && !game.game_over) {
        draw_text(120, 250, "COMPUTER TURN", 0.8f, 0.3f, 0.0f);
    }
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

void draw_victory() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_SIZE, WINDOW_SIZE, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glClearColor(0.7f, 0.8f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glPushMatrix();
    glScalef(2.0f, 2.0f, 1.0f);
    draw_text(165, 140, "YOU WIN!", 0.0f, 0.5f, 0.0f);
    draw_text(145, 160, "Click anywhere to continue", 0.0f, 0.0f, 0.0f);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

void draw_defeat() {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, WINDOW_SIZE, WINDOW_SIZE, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glClearColor(0.7f, 0.8f, 0.9f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glPushMatrix();
    glScalef(2.0f, 2.0f, 1.0f);
    draw_text(165, 140, "YOU LOSE!", 0.8f, 0.2f, 0.2f);
    draw_text(145, 160, "Click anywhere to continue", 0.0f, 0.0f, 0.0f);
    glPopMatrix();

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);
}

int can_place_ship(CellType field[FIELD_SIZE][FIELD_SIZE], int x, int y, int size, int horizontal) {
    if (horizontal && y + size > FIELD_SIZE) return 0;
    if (!horizontal && x + size > FIELD_SIZE) return 0;
    for (int i = -1; i <= size; i++) {
        for (int j = -1; j <= 1; j++) {
            int cx = x + (horizontal ? j : i);
            int cy = y + (horizontal ? i : j);
            if (cx < 0 || cx >= FIELD_SIZE || cy < 0 || cy >= FIELD_SIZE) continue;
            if (field[cx][cy] == CELL_SHIP) return 0;
        }
    }
    return 1;
}

void place_ship_on_field(CellType field[FIELD_SIZE][FIELD_SIZE], int x, int y, int size, int horizontal) {
    for (int i = 0; i < size; i++) {
        if (horizontal) field[x][y + i] = CELL_SHIP;
        else field[x + i][y] = CELL_SHIP;
    }
}

void place_ships_auto(CellType field[FIELD_SIZE][FIELD_SIZE], Ship ships[10], int* ships_count) {
    for (int i = 0; i < FIELD_SIZE; i++)
        for (int j = 0; j < FIELD_SIZE; j++)
            field[i][j] = CELL_EMPTY;

    int sizes[] = { 4, 3, 3, 2, 2, 2, 1, 1, 1, 1 };
    *ships_count = 10;
    for (int s = 0; s < 10; s++) {
        int size = sizes[s];
        int placed = 0;
        while (!placed) {
            int x = rand() % FIELD_SIZE;
            int y = rand() % FIELD_SIZE;
            int horizontal = rand() % 2;
            if (can_place_ship(field, x, y, size, horizontal)) {
                ships[s].x = x;
                ships[s].y = y;
                ships[s].size = size;
                ships[s].horizontal = horizontal;
                ships[s].hits = 0;
                ships[s].is_sunk = 0;
                place_ship_on_field(field, x, y, size, horizontal);
                placed = 1;
            }
        }
    }
}

void mark_ship_as_dead(GameState* state, int is_player_ship, Ship* ship) {
    if (is_player_ship) {
        for (int i = 0; i < ship->size; i++) {
            int x = ship->x + (ship->horizontal ? 0 : i);
            int y = ship->y + (ship->horizontal ? i : 0);
            state->player_field[x][y] = CELL_DEAD;
        }
    }
    else {
        for (int i = 0; i < ship->size; i++) {
            int x = ship->x + (ship->horizontal ? 0 : i);
            int y = ship->y + (ship->horizontal ? i : 0);
            state->enemy_field[x][y] = CELL_DEAD;
        }
    }
}

void mark_cells_around_as_miss_on_field(GameState* state, Ship* ship) {
    for (int i = -1; i <= ship->size; i++) {
        for (int j = -1; j <= 1; j++) {
            int x, y;
            if (ship->horizontal) {
                x = ship->x + j;
                y = ship->y + i;
            }
            else {
                x = ship->x + i;
                y = ship->y + j;
            }
            if (x < 0 || x >= FIELD_SIZE || y < 0 || y >= FIELD_SIZE) continue;
            if (state->player_field[x][y] == CELL_EMPTY) {
                state->player_field[x][y] = CELL_MISS;
            }
            if (state->ai_memory.known_field[x][y] == 0) {
                state->ai_memory.known_field[x][y] = 1;
            }
        }
    }
}

void check_sunk(GameState* state, int is_player_ship, int x, int y) {
    Ship* ships = is_player_ship ? state->player_ships : state->computer_ships;
    int count = is_player_ship ? state->player_ships_count : state->computer_ships_count;
    for (int i = 0; i < count; i++) {
        Ship* ship = &ships[i];
        if (ship->is_sunk) continue;

        for (int j = 0; j < ship->size; j++) {
            int sx = ship->x + (ship->horizontal ? 0 : j);
            int sy = ship->y + (ship->horizontal ? j : 0);
            if (sx == x && sy == y) {
                ship->hits++;
                if (ship->hits == ship->size) {
                    ship->is_sunk = 1;
                    mark_ship_as_dead(state, is_player_ship, ship);
                    if (is_player_ship) {
                        mark_cells_around_as_miss_on_field(state, ship);
                        state->ai_memory.hunt_mode_active = 0;
                        state->ai_memory.last_hit_x = -1;
                        state->ai_memory.last_hit_y = -1;
                        state->ai_memory.prev_hit_x = -1;
                        state->ai_memory.prev_hit_y = -1;
                        state->ai_memory.direction_x = 0;
                        state->ai_memory.direction_y = 0;
                        state->ai_memory.queue_count = 0;
                    }
                }
                return;
            }
        }
    }
}

int check_win(GameState* state) {
    int computer_alive = 0;
    for (int i = 0; i < state->computer_ships_count; i++)
        if (!state->computer_ships[i].is_sunk) computer_alive++;
    if (computer_alive == 0) {
        state->game_over = 1;
        state->winner = 1;
        current_screen = SCREEN_VICTORY;
        return 1;
    }

    int player_alive = 0;
    for (int i = 0; i < state->player_ships_count; i++)
        if (!state->player_ships[i].is_sunk) player_alive++;
    if (player_alive == 0) {
        state->game_over = 1;
        state->winner = 2;
        current_screen = SCREEN_DEFEAT;
        return 1;
    }
    return 0;
}

int make_shot(GameState* state, int x, int y) {
    if (state->enemy_field[x][y] != CELL_EMPTY && state->enemy_field[x][y] != CELL_SHIP) {
        return 3;
    }

    int hit = 0;
    for (int i = 0; i < state->computer_ships_count; i++) {
        Ship* ship = &state->computer_ships[i];
        if (ship->is_sunk) continue;
        for (int j = 0; j < ship->size; j++) {
            int sx = ship->x + (ship->horizontal ? 0 : j);
            int sy = ship->y + (ship->horizontal ? j : 0);
            if (sx == x && sy == y) { hit = 1; break; }
        }
        if (hit) break;
    }

    if (hit) {
        state->enemy_field[x][y] = CELL_HIT;
        check_sunk(state, 0, x, y);
        printf("PLAYER HIT at (%d, %d)!\n", x, y);
        return 1;
    }
    else {
        state->enemy_field[x][y] = CELL_MISS;
        printf("PLAYER MISS at (%d, %d)\n", x, y);
        return 0;
    }
}

void add_to_queue(AISmartMemory* memory, int x, int y) {
    if (x < 0 || x >= FIELD_SIZE || y < 0 || y >= FIELD_SIZE) return;
    if (memory->known_field[x][y] != 0) return;
    for (int i = 0; i < memory->queue_count; i++) {
        if (memory->target_queue[i][0] == x && memory->target_queue[i][1] == y) return;
    }
    memory->target_queue[memory->queue_count][0] = x;
    memory->target_queue[memory->queue_count][1] = y;
    memory->queue_count++;
}

void add_neighbors_to_queue(AISmartMemory* memory, int x, int y) {
    add_to_queue(memory, x - 1, y);
    add_to_queue(memory, x + 1, y);
    add_to_queue(memory, x, y - 1);
    add_to_queue(memory, x, y + 1);
}

void clear_queue(AISmartMemory* memory) {
    memory->queue_count = 0;
}

void add_line_targets(AISmartMemory* memory, int x, int y, int dx, int dy) {
    int nx = x + dx;
    int ny = y + dy;
    if (nx >= 0 && nx < FIELD_SIZE && ny >= 0 && ny < FIELD_SIZE && memory->known_field[nx][ny] == 0) {
        add_to_queue(memory, nx, ny);
    }
    if (memory->prev_hit_x != -1) {
        int bx = memory->prev_hit_x - dx;
        int by = memory->prev_hit_y - dy;
        if (bx >= 0 && bx < FIELD_SIZE && by >= 0 && by < FIELD_SIZE && memory->known_field[bx][by] == 0) {
            add_to_queue(memory, bx, by);
        }
    }
}

void computer_turn_easy(GameState* state) {
    int x, y;
    do {
        x = rand() % FIELD_SIZE;
        y = rand() % FIELD_SIZE;
    } while (state->ai_memory.known_field[x][y] != 0);

    int was_hit = 0;
    if (state->player_field[x][y] == CELL_SHIP) {
        state->player_field[x][y] = CELL_HIT;
        state->ai_memory.known_field[x][y] = 2;
        was_hit = 1;
        check_sunk(state, 1, x, y);
        printf("Computer HIT at (%d, %d)!\n", x, y);
    }
    else {
        state->player_field[x][y] = CELL_MISS;
        state->ai_memory.known_field[x][y] = 1;
        printf("Computer MISS at (%d, %d)\n", x, y);
    }

    if (!was_hit) {
        state->player_turn = 1;
    }
}

void computer_turn_hard(GameState* state) {
    int x = -1, y = -1;
    AISmartMemory* mem = &state->ai_memory;
    static int hit_count_in_row = 0;
    static int first_hit_x = -1, first_hit_y = -1;
    int was_hit = 0;
    if (mem->hunt_mode_active) {
        if (mem->queue_count == 0) {
            mem->hunt_mode_active = 0;
            hit_count_in_row = 0;
            first_hit_x = -1;
            first_hit_y = -1;
            goto normal_search;
        }

        x = mem->target_queue[0][0];
        y = mem->target_queue[0][1];

        for (int i = 0; i < mem->queue_count - 1; i++) {
            mem->target_queue[i][0] = mem->target_queue[i + 1][0];
            mem->target_queue[i][1] = mem->target_queue[i + 1][1];
        }
        mem->queue_count--;

        if (state->player_field[x][y] == CELL_SHIP) {
            state->player_field[x][y] = CELL_HIT;
            mem->known_field[x][y] = 2;
            was_hit = 1;
            hit_count_in_row++;
            if (first_hit_x == -1) {
                first_hit_x = x;
                first_hit_y = y;
            }
            if (hit_count_in_row >= 2) {
                mem->direction_x = x - first_hit_x;
                mem->direction_y = y - first_hit_y;
                if (mem->direction_x != 0) mem->direction_x = (mem->direction_x > 0) ? 1 : -1;
                if (mem->direction_y != 0) mem->direction_y = (mem->direction_y > 0) ? 1 : -1;

                clear_queue(mem);
                int nx = x + mem->direction_x;
                int ny = y + mem->direction_y;
                if (nx >= 0 && nx < FIELD_SIZE && ny >= 0 && ny < FIELD_SIZE && mem->known_field[nx][ny] == 0) {
                    add_to_queue(mem, nx, ny);
                }
                int bx = first_hit_x - mem->direction_x;
                int by = first_hit_y - mem->direction_y;
                if (bx >= 0 && bx < FIELD_SIZE && by >= 0 && by < FIELD_SIZE && mem->known_field[bx][by] == 0) {
                    add_to_queue(mem, bx, by);
                }
            }
            else {
                add_neighbors_to_queue(mem, x, y);
            }

            check_sunk(state, 1, x, y);
            printf("Computer HIT at (%d, %d)!\n", x, y);
        }
        else {
            state->player_field[x][y] = CELL_MISS;
            mem->known_field[x][y] = 1;

            if (mem->direction_x != 0 || mem->direction_y != 0) {
                clear_queue(mem);
                int bx = first_hit_x - mem->direction_x;
                int by = first_hit_y - mem->direction_y;
                if (bx >= 0 && bx < FIELD_SIZE && by >= 0 && by < FIELD_SIZE && mem->known_field[bx][by] == 0) {
                    add_to_queue(mem, bx, by);
                }
                mem->direction_x = -mem->direction_x;
                mem->direction_y = -mem->direction_y;
            }
            printf("Computer MISS at (%d, %d)\n", x, y);
        }

        if (!was_hit) {
            state->player_turn = 1;
        }
        return;
    }

normal_search:
    do {
        x = rand() % FIELD_SIZE;
        y = rand() % FIELD_SIZE;
    } while (mem->known_field[x][y] != 0);

    if (state->player_field[x][y] == CELL_SHIP) {
        state->player_field[x][y] = CELL_HIT;
        mem->known_field[x][y] = 2;
        was_hit = 1;
        mem->hunt_mode_active = 1;
        hit_count_in_row = 1;
        first_hit_x = x;
        first_hit_y = y;
        mem->direction_x = 0;
        mem->direction_y = 0;
        clear_queue(mem);
        add_neighbors_to_queue(mem, x, y);

        check_sunk(state, 1, x, y);
        printf("Computer HIT at (%d, %d)!\n", x, y);
    }
    else {
        state->player_field[x][y] = CELL_MISS;
        mem->known_field[x][y] = 1;
        printf("Computer MISS at (%d, %d)\n", x, y);
    }

    if (!was_hit) {
        state->player_turn = 1;
    }
}

void game_init_from_placement() {
    memset(&game, 0, sizeof(GameState));

    game.player_ships_count = placed_ships_count;
    for (int i = 0; i < placed_ships_count; i++) {
        game.player_ships[i] = placed_ships[i];
        if (placed_ships[i].horizontal) {
            for (int j = 0; j < placed_ships[i].size; j++) {
                game.player_field[placed_ships[i].x][placed_ships[i].y + j] = CELL_SHIP;
            }
        }
        else {
            for (int j = 0; j < placed_ships[i].size; j++) {
                game.player_field[placed_ships[i].x + j][placed_ships[i].y] = CELL_SHIP;
            }
        }
    }
    game.player_turn = 1;
    game.difficulty = difficulty;
    game.game_over = 0;
    game.winner = 0;
    for (int i = 0; i < FIELD_SIZE; i++)
        for (int j = 0; j < FIELD_SIZE; j++)
            game.ai_memory.known_field[i][j] = 0;

    game.ai_memory.hunt_mode_active = 0;
    game.ai_memory.last_hit_x = -1;
    game.ai_memory.last_hit_y = -1;
    game.ai_memory.prev_hit_x = -1;
    game.ai_memory.prev_hit_y = -1;
    game.ai_memory.direction_x = 0;
    game.ai_memory.direction_y = 0;
    game.ai_memory.queue_count = 0;

    place_ships_auto(game.enemy_field, game.computer_ships, &game.computer_ships_count);
    for (int i = 0; i < FIELD_SIZE; i++)
        for (int j = 0; j < FIELD_SIZE; j++) {
            if (game.enemy_field[i][j] == CELL_SHIP)
                game.enemy_field[i][j] = CELL_EMPTY;
        }
}

int get_cell_from_click(float x, float y, float field_center_x, float field_center_y, float scale) {
    if (x < field_center_x - scale || x > field_center_x + scale) return -1;
    if (y < field_center_y - scale || y > field_center_y + scale) return -1;
    float local_x = (x - field_center_x) / scale;
    float local_y = (field_center_y - y) / scale;
    int col = (int)((local_x + 1.0f) / 2.0f * FIELD_SIZE);
    int row = (int)((local_y + 1.0f) / 2.0f * FIELD_SIZE);
    if (row < 0 || row >= FIELD_SIZE || col < 0 || col >= FIELD_SIZE) return -1;
    return row * FIELD_SIZE + col;
}

void mouse_callback(GLFWwindow* window, int button, int action, int mods) {
    if (button != GLFW_MOUSE_BUTTON_LEFT || action != GLFW_PRESS) return;
    double xpos, ypos;
    glfwGetCursorPos(window, &xpos, &ypos);

    if (current_screen == SCREEN_MENU) {
        if (xpos >= 270 && xpos <= 630 && ypos >= 477 && ypos <= 585) {
            current_screen = SCREEN_DIFFICULTY;
        }
    }
    else if (current_screen == SCREEN_DIFFICULTY) {
        if (xpos >= 270 && xpos <= 630 && ypos >= 300 && ypos <= 400) {
            difficulty = DIFFICULTY_EASY;
            current_screen = SCREEN_PLACEMENT;
            placement_ship_index = 0;
            placement_start_x = -1;
            placement_waiting_for_second = 0;
            placed_ships_count = 0;
            memset(game.player_field, 0, sizeof(game.player_field));
            memset(placed_ships, 0, sizeof(placed_ships));
        }
        else if (xpos >= 270 && xpos <= 630 && ypos >= 150 && ypos <= 250) {
            difficulty = DIFFICULTY_HARD;
            current_screen = SCREEN_PLACEMENT;
            placement_ship_index = 0;
            placement_start_x = -1;
            placement_waiting_for_second = 0;
            placed_ships_count = 0;
            memset(game.player_field, 0, sizeof(game.player_field));
            memset(placed_ships, 0, sizeof(placed_ships));
        }
    }
    else if (current_screen == SCREEN_PLACEMENT) {
        if (placement_ship_index >= 10) {
            current_screen = SCREEN_GAME;
            game_init_from_placement();
            return;
        }

        float x = (float)xpos / WINDOW_SIZE * 2.0f - 1.0f;
        float y = 1.0f - (float)ypos / WINDOW_SIZE * 2.0f;

        int cell = get_cell_from_click(x, y, 0.0f, 0.0f, 0.9f);
        if (cell == -1) return;
        int row = cell / FIELD_SIZE;
        int col = cell % FIELD_SIZE;
        if (!placement_waiting_for_second) {
            placement_start_x = row;
            placement_start_y = col;
            placement_waiting_for_second = 1;
        }
        else {
            int size, horizontal;
            if (placement_start_x == row) {
                size = abs(col - placement_start_y) + 1;
                horizontal = 1;
            }
            else if (placement_start_y == col) {
                size = abs(row - placement_start_x) + 1;
                horizontal = 0;
            }
            else {
                placement_waiting_for_second = 0;
                placement_start_x = -1;
                return;
            }
            if (size != placement_sizes[placement_ship_index]) {
                placement_waiting_for_second = 0;
                placement_start_x = -1;
                return;
            }
            int start_x = placement_start_x;
            int start_y = placement_start_y;
            if (!horizontal && start_x > row) start_x = row;
            if (horizontal && start_y > col) start_y = col;

            if (can_place_ship(game.player_field, start_x, start_y, size, horizontal)) {
                place_ship_on_field(game.player_field, start_x, start_y, size, horizontal);
                placed_ships[placed_ships_count].x = start_x;
                placed_ships[placed_ships_count].y = start_y;
                placed_ships[placed_ships_count].size = size;
                placed_ships[placed_ships_count].horizontal = horizontal;
                placed_ships[placed_ships_count].hits = 0;
                placed_ships[placed_ships_count].is_sunk = 0;
                placed_ships_count++;
                placement_ship_index++;
            }
            placement_waiting_for_second = 0;
            placement_start_x = -1;
        }
    }
    else if (current_screen == SCREEN_GAME) {
        if (!game.player_turn || game.game_over) return;
        float x = (float)xpos / WINDOW_SIZE * 2.0f - 1.0f;
        float y = 1.0f - (float)ypos / WINDOW_SIZE * 2.0f;
        int cell = get_cell_from_click(x, y, 0.55f, 0.0f, 0.4f);
        if (cell == -1) return;
        int row = cell / FIELD_SIZE;
        int col = cell % FIELD_SIZE;
        int result = make_shot(&game, row, col);
        if (result == 0) {
            game.player_turn = 0;
        }
        check_win(&game);
    }
    else if (current_screen == SCREEN_VICTORY || current_screen == SCREEN_DEFEAT) {
        current_screen = SCREEN_MENU;
        game.game_over = 0;
        game.winner = 0;
        placement_ship_index = 0;
        placed_ships_count = 0;
        memset(game.player_field, 0, sizeof(game.player_field));
        memset(placed_ships, 0, sizeof(placed_ships));
    }
}
void run_benchmark() {
    LARGE_INTEGER frequency, start, end;
    QueryPerformanceFrequency(&frequency);

    printf("--- Starting Benchmark ---\n");

    
    memset(&game, 0, sizeof(GameState));
    place_ships_auto(game.enemy_field, game.computer_ships, &game.computer_ships_count);

    
    for (int i = 0; i < 10; i++)
        for (int j = 0; j < 10; j++)
            game.enemy_field[i][j] = CELL_EMPTY;

    QueryPerformanceCounter(&start);

    
    for (int i = 0; i < 10000; i++) {
        int x = rand() % 10;
        int y = rand() % 10;
        make_shot(&game, x, y);
    }

    QueryPerformanceCounter(&end);

    double time_spent = (double)(end.QuadPart - start.QuadPart) / frequency.QuadPart;
    printf("10000 shots took: %.6f seconds\n", time_spent);
    printf("--- Benchmark Finished ---\n\n");
}
int main() {
    run_benchmark();
    if (!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(WINDOW_SIZE, WINDOW_SIZE, "Sea Battle", NULL, NULL);
    if (!window) return -1;
    glfwMakeContextCurrent(window);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(-1, 1, -1, 1, -1, 1);
    glMatrixMode(GL_MODELVIEW);

    glfwSetMouseButtonCallback(window, mouse_callback);
    srand((unsigned int)time(NULL));

    while (!glfwWindowShouldClose(window)) {
        if (current_screen == SCREEN_MENU) draw_menu();
        else if (current_screen == SCREEN_PLACEMENT) draw_placement();
        else if (current_screen == SCREEN_DIFFICULTY) draw_difficulty();
        else if (current_screen == SCREEN_GAME) {
            draw_game();
            if (!game.player_turn && !game.game_over) {
                if (game.difficulty == DIFFICULTY_EASY) computer_turn_easy(&game);
                else computer_turn_hard(&game);
                check_win(&game);
            }
        }
        else if (current_screen == SCREEN_VICTORY) draw_victory();
        else if (current_screen == SCREEN_DEFEAT) draw_defeat();

        glfwSwapBuffers(window);
        glfwPollEvents();
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, 1);
    }
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
