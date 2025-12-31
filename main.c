#define SDL_MAIN_USE_CALLBACKS 1  /* use the callbacks instead of main() */
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <stdlib.h>
#include <SDL3/SDL_log.h>
#include <SDL3/SDL_thread.h>
#include "vcpkg/packages/cjson_x64-mingw-dynamic/include/cjson/cJSON.h"
#include <windows.h>

#include "Pokemen.h"
#define BUTTON_WIDTH 140
#define BUTTON_HEIGHT 40
static SDL_Window *window = NULL;
static SDL_Renderer *renderer = NULL;

float pos_x = 400;
float pos_y = 300;
float *pX = &pos_x;
float *pY = &pos_y;
float absolute_x = 258;
float absolute_y = 194;
SDL_Texture *sprite = NULL;
SDL_Texture *map = NULL;
SDL_Texture *p_fight = NULL;
SDL_Texture *e_fight = NULL;
int frame[2] = {0,0};
int frame_delay = 100;
Uint32 last_frame_time = 0;

FILE *map_ptr;
const int fmap_w = 40;
const int fmap_h = 30;
float map_y = 0;
float map_x = 0;



const int FRONT = 0;
const int LEFT = 1;
const int RIGHT = 2;
float walk_speed = 0.75f;
SDL_Thread *fight_thread = NULL;
bool walking = true;
bool in_fight = false;
bool pause = false;
int P_POSITION = 100;
int E_POSITION = 500;
struct coordinates {
    float x;
    float y;
};
struct coordinates* MELEE ;
struct coordinates* PROJECTILE ;
struct coordinates* BLCK ;
struct coordinates* POS_CHANGE ;
char fight_messages[3][128] = {"None", "None", "None"};
bool dialog = true;
char* dialog_to_render;
char* current_dialog;
SDL_Mutex* fight_mutex;
typedef struct {
    fight_state* f;
    char move[8];
} fight_args;
bool is_mouse_over(struct coordinates *pos, struct coordinates mouse) {
    return (mouse.x >= pos->x / (1.0/1.3) &&
            mouse.x <= pos->x / (1.0/1.3) + BUTTON_WIDTH &&
            mouse.y <= pos->y / (1.0/1.3) + 50&&
            mouse.y >= pos->y / (1.0/1.3)- BUTTON_HEIGHT);
}
typedef enum {
    M,
    P,
    B,
    PC,
    N
} hovered;
char hover[12] = "None";

hovered get_hovered(char* s) {
    if (strcmp(s, "Melee") == 0) return M;
    if (strcmp(s, "Projectile") == 0) return P;
    if (strcmp(s, "Block") == 0) return B;
    if (strcmp(s, "Pos_Change") == 0) return PC;
    return N;
}

typedef struct {
    int start_x;
    int start_y;
    int end_x;
    int end_y;
} border;



struct map {
    char *name;
    char *map_file;
    int map_width;
    int map_height;
    border *borders;
    int num_borders;
};

fight_state* f_ptr;
struct map current_map;

struct npc {
    char* sprite;
    int pos_x;
    int pos_y;
    char* dialog;
    bool battle;
    char pokemen[2];
};
char* render_dialog(char* dialog) {
    current_dialog = dialog;
    int num_lines = ((int)strlen(dialog) + 49)/ 50;
    char **d  = malloc(num_lines * sizeof(char*));
    char* unrendered = NULL;
    int unrendered_len = 0;
    for (int i = 0; i < num_lines; i++) {
        d[i] = malloc(51);
        strncpy(d[i], dialog + i * 50, 50);
        d[i][50] = '\0';

        if (i >= 2) {
            unrendered_len += strlen(d[i]);
        }
    }

    if (unrendered_len > 0) {
        unrendered = malloc(unrendered_len + 1);
        unrendered[0] = '\0';

        for (int i = 2; i < num_lines; i++) {
            strncat(unrendered, d[i], 50);
        }
    }
    int screen_width = 800;
    int screen_height = 600;
    int box_height = 200;
    int padding = 50;

    SDL_FRect command_rect = {
        .x = padding/2,
        .y = screen_height - box_height - padding/2,
        .w = screen_width - padding,
        .h = box_height
    };

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderFillRect(renderer, &command_rect);

    int border_thickness = 4;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

    for (int i = 0; i < border_thickness; i++) {
        SDL_FRect thick_border = {
            .x = command_rect.x + i,
            .y = command_rect.y + i,
            .w = command_rect.w - 2 * i,
            .h = command_rect.h - 2 * i
        };
        SDL_RenderRect(renderer, &thick_border);
    }
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_SetRenderScale(renderer, 1.5f, 1.5f);
    for (int i = 0; i< num_lines; i++) {
        if (i < 2) {
            SDL_RenderDebugText(renderer, 50, 290 + 50*i, d[i]) ;
        }
    }

    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
    for (int i = 0; i < num_lines; i++) {
        free(d[i]);
    }
    free(d);
    if (unrendered) {
        return unrendered;
    }
    return NULL;

}
void display_text(char* t, int index) {
    if (!t) return;
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderDebugText(renderer, 300, 100 + (40 * index), t);
}

int fight(fight_state* f, const char m[4]) {

    bool faster = (f->player->speed >= f->enemy->speed);
    move* P_move = malloc(sizeof(move));
    P_move->attacker = f->player; P_move->target = f->enemy; strcpy(P_move->move, m);

    move* e_move = malloc(sizeof(move));
    e_move->attacker = f->enemy; e_move->target = f->player; strcpy(e_move->move, "proj");
    if (faster) {
        fight_move(f, P_move);

        SDL_Delay(1000);
        if (f_ptr->winner != 'n') goto end;
        print_pokemen(f->enemy);
        printf("\n");
        fight_move(f, e_move);
        if (f_ptr->winner != 'n') goto end;

        SDL_Delay(1000);
        print_pokemen(f->player);
        printf("\n");
    }
    else {
        fight_move(f, e_move);
        if (f_ptr->winner != 'n') goto end;
        if (f->enemy_pos == 2 && P_POSITION == 100 /*player original position*/) {
            E_POSITION = 250;
        }
        else if (f->enemy_pos == 1) {
            E_POSITION = 500;
        }
        SDL_Delay(1000);
        print_pokemen(f->player);
        printf("\n");
        fight_move(f, P_move);
        if (f_ptr->winner != 'n') goto end;
        if (f->player_pos == 2 && E_POSITION == 500 /*enemy original position*/) {
            P_POSITION = 350;
        }
        else if (f->player_pos == 1) {
            P_POSITION = 100;
        }
        pause = false;
        SDL_Delay(1000);
        print_pokemen(f->enemy);
        printf("\n");
    }

    return 1;
    end: ;
    if (f_ptr->winner == 'p') {
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "%s won the fight!", f_ptr->player->name);
        add_fight_message(buffer);
        SDL_Delay(3000);
    }
    if (f_ptr->winner == 'e') {
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "%s won the fight!", f_ptr->enemy->name);
        add_fight_message(buffer);
        SDL_Delay(3000);
    }

    free_fight(f_ptr);
    walking= true;
    in_fight = false;
    return 1;
}
int fight_thread_function(void* data) {
    fight_args* args = (fight_args*)data;
    fight(args->f, args->move);
    pause = false;
    free(args);
    return 0;
}
int load_map(char *map_name) {

    map_ptr = fopen("C:\\Users\\Admin\\CLionProjects\\untitled\\Assets\\maps.json", "r");
    if (map_ptr == NULL) {
        printf("Failed to open maps.json\n");
        return 0;
    }
    fseek(map_ptr, 0, SEEK_END);
    long length = ftell(map_ptr);
    fseek(map_ptr, 0, SEEK_SET);

    char *buffer = malloc(length + 1);
    if (!buffer) {
        printf("Failed to allocate memory for maps.json\n");
        fclose(map_ptr);
        return 0;
    }

    fread(buffer, 1 ,length, map_ptr);
    buffer[length] = '\0';

    fclose(map_ptr);

    cJSON *json = cJSON_Parse(buffer);
    if (!json) {
        printf("Failed to parse JSON\n");
        free(buffer);
        return 0;
    }


    const cJSON *map = cJSON_GetObjectItem(json, map_name);
    const cJSON *file_name = cJSON_GetObjectItem(map, "file_name");
    const cJSON *width = cJSON_GetObjectItem(map, "map_w");
    const cJSON *height = cJSON_GetObjectItem(map, "map_h");
    const cJSON *borders = cJSON_GetObjectItem(map, "borders");


    if (file_name && cJSON_IsString(file_name)) {
         char path_buffer[256];
        snprintf(path_buffer, sizeof(path_buffer),
         "C:\\Users\\Admin\\CLionProjects\\untitled\\Assets\\%s",
         file_name->valuestring);
        current_map.map_file = strdup(path_buffer);

    } else {
        printf("Missing or invalid 'file' key\n");
    }

    if (width && cJSON_IsNumber(width)) {
        current_map.map_width = width->valueint;
    } else {
        printf("Missing or invalid 'map_w' key\n");
    }

    if (height && cJSON_IsNumber(height)) {
        current_map.map_height = height->valueint;
    } else {
        printf("Missing or invalid 'map_h' key\n");
    }
    current_map.name = map_name;
    cJSON *brd = NULL;

    cJSON_ArrayForEach(brd, borders) { current_map.num_borders++; }
    current_map.borders = malloc(sizeof(border) * current_map.num_borders);
    int index = 0;
    cJSON_ArrayForEach(brd, borders) {
        int start_x = cJSON_GetObjectItem(brd, "start_x")->valueint;
        int start_y = cJSON_GetObjectItem(brd, "start_y")->valueint;
        int end_x = cJSON_GetObjectItem(brd, "end_x")->valueint;
        int end_y = cJSON_GetObjectItem(brd, "end_y")->valueint;
        border b = {start_x, start_y, end_x, end_y};
        current_map.borders[index++] = b;
    }
    cJSON_Delete(json);
    free(buffer);
    return 1;
}
bool check_border_collision(float direction_x, float direction_y) {
    printf("%f, %f \n", absolute_x, absolute_y);

    for (int i = 0; i < current_map.num_borders; i++) {
        if (absolute_x + direction_x >= current_map.borders[i].start_x - 20
            && absolute_y + direction_y >= current_map.borders[i].start_y - 20
            && absolute_y + direction_y <= current_map.borders[i].end_y + 20
            && absolute_x + direction_x <= current_map.borders[i].end_x + 20) {
            return false;
        }
    }
    return true;
}
/* This function runs once at startup. */
SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    fight_mutex = SDL_CreateMutex();
    MELEE = malloc(sizeof(struct coordinates));
    PROJECTILE = malloc(sizeof(struct coordinates));
    BLCK = malloc(sizeof(struct coordinates));
    POS_CHANGE = malloc(sizeof(struct coordinates));
    printf("%i", load_map("Test2"));
    if (SDL_Init(SDL_INIT_VIDEO) < 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    /* Create the window */
    if (!SDL_CreateWindowAndRenderer("test", 800, 600, SDL_WINDOW_MAXIMIZED, &window, &renderer)) {
        SDL_Log("Couldn't create window and renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    /* Character Sprite */
    SDL_Surface *temp = SDL_LoadBMP("C:\\Users\\Admin\\CLionProjects\\untitled\\Assets\\spritesheet.bmp");
    if (!temp) {
        SDL_Log("Couldn't load sprite.bmp: %s", SDL_GetError());
        printf("Couldn't load sprite.bmp");
        return SDL_APP_FAILURE;
    }
    sprite = SDL_CreateTextureFromSurface(renderer, temp);
    if (!sprite) {
        SDL_Log("Couldn't create texture: %s", SDL_GetError());
        printf("Couldn't create texture");
        return SDL_APP_FAILURE;
    }
    SDL_SetTextureColorMod(sprite, 255, 100, 50);
    SDL_SetTextureScaleMode(sprite, SDL_SCALEMODE_NEAREST);
    SDL_DestroySurface(temp);

    /* Map Sprite */
    SDL_Surface *temp_map = SDL_LoadBMP(current_map.map_file);
    if (!temp_map) {
        SDL_Log("Couldn't load map bmp: %s", SDL_GetError());
        printf("Couldn't load map bmp");
        return SDL_APP_FAILURE;
    }
    map = SDL_CreateTextureFromSurface(renderer, temp_map);
    if (!map) {
        SDL_Log("Couldn't create texture: %s", SDL_GetError());
        printf("Couldn't create texture");
        return SDL_APP_FAILURE;
    }
    SDL_SetTextureColorMod(map, 255, 255, 255);
    SDL_SetTextureScaleMode(map, SDL_SCALEMODE_NEAREST);
    SDL_DestroySurface(temp_map);

    return SDL_APP_CONTINUE;
}

/* This function runs when a new event (mouse input, keypresses, etc) occurs. */
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    Uint32 currentTime = SDL_GetTicks();
    if (in_fight && !pause) {
        struct coordinates mouse_coordinates;
        SDL_GetMouseState(&mouse_coordinates.x, &mouse_coordinates.y);
        if (is_mouse_over(MELEE, mouse_coordinates)) {
            strcpy(hover, "Melee");
            if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {

                fight_args* args = malloc(sizeof(fight_args));
                args->f = f_ptr;
                strcpy(args->move, "mele");

                pause = true;
                fight_thread = SDL_CreateThread(fight_thread_function, "fight_thread", args);


            }
        }
        else if (is_mouse_over(PROJECTILE, mouse_coordinates)) {
            strcpy(hover, "Projectile");
            if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                fight_args* args = malloc(sizeof(fight_args));
                args->f = f_ptr;
                strcpy(args->move, "proj");

                pause = true;
                fight_thread = SDL_CreateThread(fight_thread_function, "fight_thread", args);
            }
        }
        else if (is_mouse_over(BLCK, mouse_coordinates)) {
            strcpy(hover, "Block");
            if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                fight_args* args = malloc(sizeof(fight_args));
                args->f = f_ptr;
                strcpy(args->move, "blck");

                pause = true;
                fight_thread = SDL_CreateThread(fight_thread_function, "fight_thread", args);
            }
        }
        else if (is_mouse_over(POS_CHANGE, mouse_coordinates) && f_ptr->player_pos == 2  && E_POSITION == 500 /* enemy original position */) {
            strcpy(hover, "Pos_Change");
            if (event->type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
                fight_args* args = malloc(sizeof(fight_args));
                args->f = f_ptr;
                strcpy(args->move, "back");

                pause = true;
                fight_thread = SDL_CreateThread(fight_thread_function, "fight_thread", args);
            }
        }
        else strcpy(hover, "None");
    }
    if (event->type == SDL_EVENT_QUIT) {
        return SDL_APP_SUCCESS;  /* end the program, reporting success to the OS. */
        }


    if (event->type == SDL_EVENT_KEY_DOWN && walking == true) {
        /* movement */

        if (event->key.scancode == SDL_SCANCODE_S && currentTime - last_frame_time >= frame_delay) {
            if (check_border_collision(0, 6.45)) {
                if (*pY < 300) {
                    *pY += 10;
                    absolute_y += 6.45;
                    goto anim_s;
                }

                if (map_y < fmap_h) {
                    map_y += walk_speed;
                    absolute_y += 6.45;
                }

                else if (*pY < 600) {
                    *pY += 10;
                    absolute_y += 6.45;
                }
            }
            anim_s: ;
            frame[1] = FRONT;
            if (frame[0] < 2) {
                frame[0]++;

            }
            else {
                frame[0]--;

            }


            last_frame_time = currentTime;
        }
        else if (event->key.scancode == SDL_SCANCODE_W && currentTime - last_frame_time >= frame_delay) {
            if (check_border_collision(0, -6.45)) {
                if (*pY > 300) {
                    *pY -= 10;
                    absolute_y -= 6.45;
                    goto anim_w;
                }
                if (map_y > 0) {
                    map_y -= walk_speed;
                    absolute_y -= 6.45;
                }
                else if (*pY > 0) {
                    *pY -= 10;
                    absolute_y -= 6.45;
                }
            }
            anim_w: ;
            frame[1] = FRONT;

            if (frame[0] < 2) {
                frame[0]++;
            }
            else {
                frame[0]--;
            }
            last_frame_time = currentTime;
        }
        else if (event->key.scancode == SDL_SCANCODE_A && currentTime - last_frame_time >= frame_delay) {
            if (check_border_collision(-6.45,0)) {
                if (*pX > 400) {
                    *pX -= 10;
                    absolute_x -= 6.45;
                    goto anim_a;
                }
                if (map_x > 0) {
                    map_x -= walk_speed;
                    absolute_x -= 6.45;
                }
                else if (*pX > 0) {
                    *pX -= 10;
                    absolute_x -= 6.45;
                }
            }
            anim_a: ;
            frame[1] = RIGHT;

            if (frame[0] < 2) {
                frame[0]++;
            }
            else {
                frame[0]--;
            }
            last_frame_time = currentTime;
        }
        else if (event->key.scancode == SDL_SCANCODE_D && currentTime - last_frame_time >= frame_delay) {
            if (check_border_collision(6.45,0)) {
                if (*pX < 400) {
                    *pX += 10;
                    absolute_x += 6.45;
                    goto anim_d;
                }
                if (map_x < fmap_w) {
                    map_x += walk_speed;
                    absolute_x += 6.45;
                }
                else if (*pX < 700) {
                    *pX += 10;
                    absolute_x += 6.45;
                }
            }

            anim_d: ;
            frame[1] = LEFT;
            if (frame[0] < 2) {
                frame[0]++;
            }
            else {
                frame[0]--;
            }
            last_frame_time = currentTime;
        }
    }
    if (event->type == SDL_EVENT_KEY_DOWN && in_fight == false) {
        if (event->key.scancode == SDL_SCANCODE_0) {

            fight_state* f = new_fight(load_pokemen("2"), load_pokemen("3"));
            f_ptr = f;

            char path[512];
            snprintf(path, sizeof(path),  f_ptr->player->sprite);
            SDL_FlipMode flip = SDL_FLIP_HORIZONTAL;
            SDL_Surface *pf_temp = SDL_LoadBMP(path);
            if (!pf_temp) {
                SDL_Log("Couldn't load sprite: %s", SDL_GetError());
                printf("Couldn't load sprite");
                return SDL_APP_FAILURE;
            }
            SDL_FlipSurface(pf_temp, flip);
            p_fight = SDL_CreateTextureFromSurface(renderer, pf_temp);
            if (!p_fight) {
                SDL_Log("Couldn't create texture: %s", SDL_GetError());
                printf("Couldn't create texture");
                return SDL_APP_FAILURE;
            }
            SDL_SetTextureScaleMode(p_fight, SDL_SCALEMODE_NEAREST);
            SDL_DestroySurface(pf_temp);
            char e_path[512];
            snprintf(e_path, sizeof(e_path), f_ptr->enemy->sprite);
            SDL_Surface *ef_temp = SDL_LoadBMP(e_path);
            if (!ef_temp) {
                SDL_Log("Couldn't load sprite: %s", SDL_GetError());
                printf("Couldn't load sprite");
                return SDL_APP_FAILURE;
            }
            e_fight = SDL_CreateTextureFromSurface(renderer, ef_temp);
            if (!e_fight) {
                SDL_Log("Couldn't create texture: %s", SDL_GetError());
                printf("Couldn't create texture");
                return SDL_APP_FAILURE;
            }
            SDL_SetTextureScaleMode(e_fight, SDL_SCALEMODE_NEAREST);
            SDL_DestroySurface(ef_temp);

            walking = false;
            in_fight = true;
        }
    }
    if (event->type == SDL_EVENT_KEY_UP) {
        frame[0] = 0;
    }
    if (event->type == SDL_EVENT_KEY_DOWN && dialog_to_render ) {


    }
    return SDL_APP_CONTINUE;
}

/* This function runs once per frame, and is the heart of the program. */
SDL_AppResult SDL_AppIterate(void *appstate)
{

    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderClear(renderer);

    if (!in_fight) {
        SDL_FRect map_frame = {map_x,map_y, fmap_w,fmap_h};
        SDL_FRect map_rect = {0,0,current_map.map_width,current_map.map_height};
        SDL_RenderTexture(renderer, map, &map_frame, &map_rect); //render map

        SDL_FRect frame_rect = {frame[0] * 8, frame[1] * 8, 8 , 8};
        SDL_FRect rect = {*pX, *pY, 80, 80};
        SDL_RenderTexture(renderer, sprite, &frame_rect, &rect); // render player
    }
    else {
        if (!f_ptr) { printf("Fight not found") ; return SDL_APP_FAILURE; }

        for (int i = 0; i < 3; i++) {
            if (strcmp(fight_messages[i], "None") != 0){
                display_text(fight_messages[i], i);
            }
        }
        SDL_FRect p_frame = {0, 0, 32, 32};
        SDL_FRect p_rect = {P_POSITION, 200, 128,128};
        SDL_RenderTexture(renderer, p_fight, &p_frame, &p_rect);

        SDL_FRect e_frame = {0, 0 , 32, 32};
        SDL_FRect e_rect = {E_POSITION, 200, 128,128};
        SDL_RenderTexture(renderer, e_fight, &e_frame, &e_rect);
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        SDL_SetRenderScale(renderer, 1.4f, 1.4f);
        char p_health[10];
        sprintf(p_health, "%s Health: %.0f", f_ptr->player->name, f_ptr->player->health);
        SDL_RenderDebugText(renderer, 60 , 240, p_health);
        char e_health[10];
        sprintf(e_health, "%s Health: %.0f", f_ptr->enemy->name, f_ptr->enemy->health);
        SDL_RenderDebugText(renderer, 330 , 240, e_health);
        SDL_SetRenderScale(renderer, 1.0f, 1.0f);


        int screen_width = 800;
        int screen_height = 600;
        int box_height = 200;
        int padding = 50;

        SDL_FRect command_rect = {
            .x = padding/2,
            .y = screen_height - box_height - padding/2,
            .w = screen_width - padding,
            .h = box_height
        };

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
        SDL_RenderFillRect(renderer, &command_rect);

        int border_thickness = 4;
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);

        for (int i = 0; i < border_thickness; i++) {
            SDL_FRect thick_border = {
                .x = command_rect.x + i,
                .y = command_rect.y + i,
                .w = command_rect.w - 2 * i,
                .h = command_rect.h - 2 * i
            };
            SDL_RenderRect(renderer, &thick_border);
        }
        // Draw buttons
        const char *options[4] = {"Melee Attack", "Projectile Attack", "Block", "Move Position"};
        float box_top = screen_height - box_height;
        float row_spacing = 80;
        float col_spacing = screen_width / 2.8f;
        float text_offset_x = 120;
        float text_offset_y = -90;

        float old_scale_x, old_scale_y;
        SDL_GetRenderScale(renderer, &old_scale_x, &old_scale_y);

        SDL_SetRenderScale(renderer, 1.3f, 1.3f);

        float scale_adjust_x = 1.0f / 1.3f;
        float scale_adjust_y = 1.0f / 1.3f;

        MELEE->x = col_spacing * 0 + text_offset_x * scale_adjust_x;
        MELEE->y = box_top + text_offset_y * scale_adjust_y;
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        if (get_hovered(hover) == M) {
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150);
        }
        SDL_RenderDebugText(renderer, MELEE->x, MELEE->y, options[0]);

        PROJECTILE->x = col_spacing * 1 + text_offset_x * scale_adjust_x;
        PROJECTILE->y = box_top + text_offset_y * scale_adjust_y;
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        if (get_hovered(hover) == P) {
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150);
        }
        SDL_RenderDebugText(renderer, PROJECTILE->x, PROJECTILE->y, options[1]);

        BLCK->x = col_spacing * 0 + text_offset_x * scale_adjust_x;
        BLCK->y = box_top + (text_offset_y + row_spacing) * scale_adjust_y;
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        if (get_hovered(hover) == B) {
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150);
        }
        SDL_RenderDebugText(renderer, BLCK->x, BLCK->y, options[2]);

        POS_CHANGE->x = col_spacing * 1 + text_offset_x * scale_adjust_x;
        POS_CHANGE->y = box_top + (text_offset_y + row_spacing) * scale_adjust_y;
        SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
        if (f_ptr->player_pos == 1) {
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150);
        }
        else if (get_hovered(hover) == PC) {
            SDL_SetRenderDrawColor(renderer, 0, 0, 0, 150);
        }
        SDL_RenderDebugText(renderer, POS_CHANGE->x, POS_CHANGE->y, options[3]);

        SDL_SetRenderScale(renderer, old_scale_x, old_scale_y);
    }

    SDL_RenderPresent(renderer);
    SDL_Delay(16);
    return SDL_APP_CONTINUE;
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
    SDL_DestroyTexture(sprite);
    SDL_DestroyTexture(map);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_DetachThread(fight_thread);
    free(MELEE);
    free(PROJECTILE);
    free(BLCK);
    free(POS_CHANGE);

    SDL_Quit();

}