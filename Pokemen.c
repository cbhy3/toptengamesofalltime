
#include "Pokemen.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <tgmath.h>
#include "vcpkg/packages/cjson_x64-mingw-dynamic/include/cjson/cJSON.h"
#include<windows.h>

#include "SDL3/SDL_mutex.h"
#include "SDL3/SDL_timer.h"

void add_fight_message(const char* t) {
    SDL_LockMutex(fight_mutex);
    strcpy(fight_messages[2], fight_messages[1]);
    strcpy(fight_messages[1], fight_messages[0]);
    strncpy(fight_messages[0], t, 127);
    fight_messages[0][127] = '\0';
    SDL_UnlockMutex(fight_mutex);

    SDL_Delay(1000);

}

MoveEffect get_move_effect(const char* effect) {
    if (strcmp(effect, "strength") == 0) return STRENGTH;
    if (strcmp(effect, "slowness") == 0) return SLOWNESS;
    if (strcmp(effect, "poison") == 0) return POISON;
    if (strcmp(effect, "healing") == 0) return HEALING;
    if (strcmp(effect, "block") == 0) return BLOCK;
    return NONE;
};
Pokemen* load_pokemen(const char *id) {
    Pokemen* p = malloc(sizeof(Pokemen));
    FILE *pokemen_ptr = fopen("C:\\Users\\Admin\\CLionProjects\\untitled\\Assets\\pokemen.json", "r");
    if (pokemen_ptr == NULL) {
        printf("Could not open file pokemen.json\n" );
        return;
    }
    fseek(pokemen_ptr, 0, SEEK_END);
    long length = ftell(pokemen_ptr);
    fseek(pokemen_ptr, 0, SEEK_SET);

    char *buffer = malloc(length+1);
    if (!buffer) {
        printf("Could not allocate memory for buffer\n");
    }

    fread(buffer, 1, length, pokemen_ptr);
    buffer[length] = '\0';
    fclose(pokemen_ptr);
    cJSON *json = cJSON_Parse(buffer);

    if (json == NULL) {
        printf("Could not parse JSON\n");
        free(buffer);
        return;
    }

    const cJSON *pokemen = cJSON_GetObjectItem(json, id);
    const cJSON *name = cJSON_GetObjectItem(pokemen, "name");
    const cJSON *sprite = cJSON_GetObjectItem(pokemen, "sprite");
    const cJSON *health = cJSON_GetObjectItem(pokemen, "health");
    const cJSON *attack = cJSON_GetObjectItem(pokemen, "attack");
    const cJSON *defense = cJSON_GetObjectItem(pokemen, "defense");
    const cJSON *speed = cJSON_GetObjectItem(pokemen, "speed");
    const cJSON *effect = cJSON_GetObjectItem(pokemen, "effect");
    const cJSON *effect_category = cJSON_GetObjectItem(pokemen, "effect_category");

    if (name && cJSON_IsString(name)) {
        p->name = strdup(name->valuestring);
    }
    else {
        printf("Missing or Invalid Name\n");

    }
    if (sprite && cJSON_IsString(sprite)) {
        char path_buffer[256];
        snprintf(path_buffer, sizeof(path_buffer), "C:\\Users\\Admin\\CLionProjects\\untitled\\Assets\\Pokemen\\%s", sprite->valuestring);
        p->sprite = strdup(path_buffer);
    }
    else {
        printf("Missing or Invalid Sprite\n");
        p->sprite = NULL;
    }
    if (health && cJSON_IsNumber(health)) {
        p->health = (float) health->valueint;
    }
    else {
        printf("Missing or Invalid Health\n");
        p->health = 0;
    }
    if (attack && cJSON_IsNumber(attack)) {
        p->attack = attack->valueint;
    }
    else {
        printf("Missing or Invalid Attack\n");
        p->attack = 0;
    }
    if (defense && cJSON_IsNumber(defense)) {
        p->defense = defense->valueint;
    }
    else {
        printf("Missing or Invalid Defense\n");
        p->defense = 0;
    }
    if (speed && cJSON_IsNumber(speed)) {
        p->speed = speed->valueint;
    }
    else {
        printf("Missing or Invalid Speed\n");
        p->speed = 0;
    }
    if (effect && cJSON_IsString(effect)) {
        p->effect = strdup(effect->valuestring);
    }
    else {
        printf("Missing or Invalid Effect\n");
        p->effect = NULL;
    }
    if (effect_category && cJSON_IsString(effect_category)) {
        p->effect_category = strdup(effect_category->valuestring);
    }
    else {
        printf("Missing or Invalid Effect_category\n");
        p->effect_category = NULL;
    }
    cJSON_Delete(json);
    free(buffer);
    return p;
}

void print_pokemen(Pokemen* p) {
    printf("Name: %s, Health: %4.f, Attack: %d, Defense: %d, Speed: %d, Sprite: %s, Effect: %s, Effect_Category: %s", p->name, p->health, p->attack, p->defense, p->speed, p->sprite, p->effect, p->effect_category);
}
int add_effect(effect* target, const char *effect, const int length) {
    for (int i = 0; i < 2; i++) {
        // Skip if this slot already has the effect
        if (strcmp(target->effect[i], effect) == 0) return -1;


        // If we're trying to clear a slot with length 0, allow it
        if (strcmp(effect, "none") == 0 && target->length[i] == 0) {
            free(target->effect[i]);
            target->effect[i] = strdup("none");
            target->length[i] = 0;
            continue;
        }

        // If slot is "none" and we're not duplicating effect already in the other slot
        if (strcmp(target->effect[i], "none") == 0) {
            int other = (i == 0) ? 1 : 0;

            // Allow only if the other slot is different or also "none"
            if (strcmp(target->effect[other], effect) != 0 || strcmp(target->effect[other], "none") == 0) {
                free(target->effect[i]);
                target->effect[i] = strdup(effect);
                target->length[i] = length;
                return i;
            }

            return -1; // trying to add duplicate effect
        }
    }
    return -1;
}

fight_state* new_fight(Pokemen* player, Pokemen* enemy) {

    fight_state* f = malloc(sizeof(fight_state));
    if (!f) {printf("Could not allocate memory for fight_state\n"); return NULL;}

    f->player = malloc(sizeof(Pokemen));
    if (!f->player) { printf("Could not allocate memory for fight_state\n"); return NULL; }
    f->enemy = malloc(sizeof(Pokemen));
    if (!f->enemy) { printf("Could not allocate memory for fight_state\n"); return NULL; }
    memcpy(f->player, player, sizeof(Pokemen));
    memcpy(f->enemy, enemy, sizeof(Pokemen));
    f->round = 0;
    f->player_pos = 1;
    f->enemy_pos = 1;
    f->winner = 'n';
    f->player_effect = malloc(sizeof(effect));
    f->player_effect->effect[0] = strdup("none");
    f->player_effect->effect[1] = strdup("none");
    f->player_effect->length[0] = 0;
    f->player_effect->length[1] = 0;
    f->player_effect->og_attack = f->player->attack;
    f->player_effect->og_speed = f->player->speed;
    f->player_effect->og_defense = f->player->defense;
    f->player_effect->og_health = f->player->health;
    f->enemy_effect = malloc(sizeof(effect));
    f->enemy_effect->effect[0] = strdup("none");
    f->enemy_effect->effect[1] = strdup("none");
    f->enemy_effect->length[0] = 0;
    f->enemy_effect->length[1] = 0;
    f->enemy_effect->og_attack = f->enemy->attack;
    f->enemy_effect->og_speed = f->enemy->speed;
    f->enemy_effect->og_defense = f->enemy->defense;
    f->enemy_effect->og_health = f->enemy->health;
    return f;
}

void fight_move(fight_state* f, move* move) {
    if (!f) { printf("Could not find fight state" ); return; }
    f->round++;

    unsigned int atk = move->attacker->attack;
    unsigned int def = move->target->defense;
    unsigned int spd = move->attacker->speed;
    float type_modifier = 1.0f;
    float pos_modifier = 1.0f;

    float raw = (((float)atk * (float)atk) / ((float)atk + (float)def * 1.45f))/2.2;
    if (def == 0) { def = 1; }

    if (strcmp(move->move, "proj") == 0) {


        char buffer[128];
        snprintf(buffer, sizeof(buffer), "%s shot a projectile!", move->attacker->name);
        add_fight_message(buffer);

        type_modifier = 0.8f;
        if (f->player_pos == 2 || f->enemy_pos == 2) {
            pos_modifier = 1.3f;
            if (spd >= 80) { pos_modifier *= 1.05f + ((float)(rand() % 6) / 100.0f); }
            add_fight_message("Projectile gained bonus close-up damage!");
        }
        move->target->health -= raw * type_modifier * pos_modifier * (90.0f + (rand() % 21)) / 100.0f;

        if (move->target == f->player && strcmp(f->enemy->effect_category , "debuff") == 0 && (strcmp(f->player_effect->effect[0], "block") != 0 || strcmp(f->player_effect->effect[1], "block") != 0)) {
            if (add_effect(f->player_effect->effect, f->enemy->effect, rand() % (5 - 2 + 1) + 2) != -1) {
                char b[128];
                snprintf(b, sizeof(b), "%s gained %s", move->target->name, f->enemy->effect);
                add_fight_message(b);
            }
        }
        else if (move->target == f->player && strcmp(f->enemy->effect_category , "buff")== 0) {
            if (add_effect(f->enemy_effect->effect, f->enemy->effect, rand() % (5 - 2 + 1) + 2) != -1) {
                char u[128];
                snprintf(u, sizeof(u), "%s gained %s", move->attacker->name, f->enemy->effect);
                add_fight_message(u);
            }
        }

        else if (move->target == f->enemy && strcmp(f->player->effect_category, "debuff") == 0 && (strcmp(f->enemy_effect->effect[0], "block") != 0 || strcmp(f->enemy_effect->effect[1], "block") != 0) ) {
            if (add_effect(f->enemy_effect->effect, f->player->effect, rand() % (5 - 2 + 1) + 2) != -1) {
                char ff[128];
                snprintf(ff, sizeof(ff), "%s gained %s", move->target->name, f->player->effect);
                add_fight_message(ff);
            }
        }
        else if (move->target == f->enemy && strcmp(f->player->effect_category, "buff") == 0 ) {
            if (add_effect(f->player_effect->effect, f->player->effect, rand() % (5 - 2 + 1) + 2) != -1) {
                char er[128];
                snprintf(er, sizeof(er), "%s gained %s", move->attacker->name, f->player->effect);
                add_fight_message(er);
            }
        }
    }

    else if (strcmp(move->move, "mele") == 0) {
        if (move->attacker == f->player) {
            f->player_pos = 2;
            if (f->player_pos == 2 && E_POSITION == 500 /*enemy original position*/) {
                P_POSITION = 350;
            }
            else if (f->player_pos == 1) {
                P_POSITION = 100;
            }
        }
        else if (move->attacker == f->enemy) {
            f->enemy_pos = 2;
            if (f->enemy_pos == 2 && P_POSITION == 100 /*player original position*/) {
                E_POSITION = 250;
            }
            else if (f->enemy_pos == 1) {
                E_POSITION = 500;
            }
        }
        type_modifier = 1.0f;
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "%s landed a melee attack!", move->attacker->name);
        add_fight_message(buffer);
        if (f->player_pos == 2 || f->enemy_pos == 2) {
            add_fight_message("Melee attack gained bonus close-up damage!");
            pos_modifier = 1.15f; // 15% more if at melee distance
            if (spd <= 50) { pos_modifier *= 1.1f + ((float)(rand() % 6) / 100.0f); add_fight_message("Melee attack gained bonus slowness multiplier!"); }
        }

        move->target->health -= raw * type_modifier * pos_modifier * (90.0f + (rand() % 21)) / 100.0f;

    }

    else if (strcmp(move->move, "blck") == 0) {
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "%s prepares for an attack...", move->attacker->name);
        add_fight_message(buffer);
        if (move->attacker == f->player) {

            if (f->player->speed >= f->enemy->speed) {
                add_effect(f->player_effect->effect, "block",1);

            }
            else {
                add_effect(f->player_effect->effect, "block",2);

            }
        }
        else if (move->attacker == f->enemy) {

            if (f->enemy->speed > f->player->speed) {
                add_effect(f->player_effect->effect, "block",1);

            }
            else {
                add_effect(f->player_effect->effect, "block",2);

            }
        }
    }

    else if (strcmp(move->move, "back") == 0) {
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "%s moves backwards.", move->attacker->name);
        add_fight_message(buffer);
        if (move->attacker == f->player) {
            f->player_pos = 1;
            P_POSITION = 100;
            printf("\nplayer's current position: %d", f->player_pos);
        }
        else if (move->attacker == f->enemy) {
            f->enemy_pos = 1;
            E_POSITION = 500;
            printf("\nenemy's current position: %d", f->enemy_pos);
        }
    }
    if (move->target == f->player && (get_move_effect(f->player_effect->effect[0]) == BLOCK || get_move_effect(f->player_effect->effect[1]) == BLOCK)) {
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "%s blocked the attack!", f->player->name);
        add_fight_message(buffer);
    }
    if (move->target == f->enemy && (get_move_effect(f->enemy_effect->effect[0]) == BLOCK || get_move_effect(f->enemy_effect->effect[1]) == BLOCK)) {
        char buffer[128];
        snprintf(buffer, sizeof(buffer), "%s blocked the attack!", f->enemy->name);
        add_fight_message(buffer);
    }
    for (int i = 0; i < 2; i++) {
        if (f->player_effect->length[i] > 0) {
            switch (get_move_effect(f->player_effect->effect[i])) {
                case NONE : { break; }
                case POISON: {
                    f->player->health *= 0.94f;
                    f->player_effect->length[i] --;
                    char buffer[128];
                    snprintf(buffer, sizeof(buffer), "%s received poison damage!", f->player->name);
                    add_fight_message(buffer);
                    break;
                }
                case HEALING: {
                    if (f->player->health < f->player_effect->og_health) {
                        f->player->health  *= 1.1f;
                    }
                    f->player_effect->length[i] --;
                    char buffer[128];
                    snprintf(buffer, sizeof(buffer), "%s restored health!", f->player->name);
                    add_fight_message(buffer);

                    break;
                }
                case STRENGTH: {
                    if (f->player_effect->og_attack == f->player->attack) {
                        round(f->player->attack *= 1.25f);
                        char buffer[128];
                        snprintf(buffer, sizeof(buffer), "%s received increased strength!", f->player->name);
                        add_fight_message(buffer);
                    }
                    f->player_effect->length[i] --;

                    break;
                }
                case SLOWNESS: {
                    if (f->player_effect->og_speed == f->player->speed) {
                        round(f->player->speed *= 0.3);
                        char buffer[128];
                        snprintf(buffer, sizeof(buffer), "%s was slowed!", f->player->name);
                        add_fight_message(buffer);
                    }
                    f->player_effect->length[i] --;
                    printf("\nSlowness Applied\n");
                    break;
                }
                case BLOCK: {
                    if (f->player_effect->og_defense == f->player->defense) {
                        round(f->player->defense *= 9);
                    }
                    if (f->player->health < f->player_effect->og_health) {
                        f->player->health  *= 1.05f;
                    }
                    f->player_effect->length[i] --;
                    printf("\nBlock Applied\n");
                    break;
                }
                default: { f->player_effect->length[i]--; break ;};
                }
            }
        else {
                switch (get_move_effect(f->player_effect->effect[i])) {
                    case NONE : { break; }
                    case STRENGTH: {
                        f->player->attack = f->player_effect->og_attack;
                        char buffer[128];
                        snprintf(buffer, sizeof(buffer), "%s lost increased strength!", f->player->name);
                        add_fight_message(buffer);
                        break;
                    }
                    case SLOWNESS: {
                        f->player->speed = f->player_effect->og_speed;
                        char buffer[128];
                        snprintf(buffer, sizeof(buffer), "%s regained their speed!", f->player->name);
                        add_fight_message(buffer);
                        break;
                    }
                    case BLOCK: {
                        f->player->defense = f->player_effect->og_defense;

                        break;
                    }
                    default: {
                        char buffer[128];
                        snprintf(buffer, sizeof(buffer), "%s lost %s!", f->player->name, f->player_effect->effect[i]);
                        add_fight_message(buffer);
                        break ;
                    }
                }

                add_effect(f->player_effect->effect, "none", 0);
            }
        }
    for (int i = 0 ; i < 2; i++) {
        if (f->enemy_effect->length[i] > 0) {
            switch (get_move_effect(f->enemy_effect->effect[i])) {
                case NONE : { break; }
                case POISON: {
                    f->enemy->health *= 0.94f;
                    f->enemy_effect->length[i] --;
                    char buffer[128];
                    snprintf(buffer, sizeof(buffer), "%s received poison damage!", f->enemy->name);
                    add_fight_message(buffer);
                    break;
                }
                case HEALING: {
                    if (f->enemy->health < f->enemy_effect->og_health) {
                        f->enemy->health *= 1.1f;
                        char buffer[128];
                        snprintf(buffer, sizeof(buffer), "%s restored health!", f->enemy->name);
                        add_fight_message(buffer);
                    }
                    f->enemy_effect->length[i] --;

                    break;
                }
                case STRENGTH: {
                    if (f->enemy_effect->og_attack == f->enemy->attack) {
                        round(f->enemy->attack *= 1.25f);
                        char buffer[128];
                        snprintf(buffer, sizeof(buffer), "%s received increase strength!", f->enemy->name);
                        add_fight_message(buffer);
                    }
                    f->enemy_effect->length[i] --;

                    break;
                }
                case SLOWNESS: {
                    if (f->enemy_effect->og_speed == f->enemy->speed) {
                        round(f->enemy->speed *= 0.3);
                        char buffer[128];
                        snprintf(buffer, sizeof(buffer), "%s was slowed!", f->enemy->name);
                        add_fight_message(buffer);
                    }
                    f->enemy_effect->length[i] --;

                    break;
                }
                case BLOCK: {
                    if (f->enemy_effect->og_defense == f->enemy->defense) {
                        round(f->enemy->defense *= 9);
                    }
                    if (f->enemy->health < f->enemy_effect->og_health) {
                        f->enemy->health *= 1.05f;
                    }
                    f->enemy_effect->length[i] --;

                    break;
                }
                default: { f->enemy_effect->length[i]--; break; };
            }
        }
        else {
            switch (get_move_effect(f->enemy_effect->effect[i])) {
                case NONE : { break; }
                case STRENGTH: {
                    f->enemy->attack = f->enemy_effect->og_attack;
                    char buffer[128];
                    snprintf(buffer, sizeof(buffer), "%s lost increased strength!", f->enemy->name);
                    add_fight_message(buffer);
                    break;
                }
                case SLOWNESS: {
                    f->enemy->speed = f->enemy_effect->og_speed;
                    char buffer[128];
                    snprintf(buffer, sizeof(buffer), "%s regained their speed!", f->enemy->name);
                    add_fight_message(buffer);
                    break;
                }
                case BLOCK: {
                    f->enemy->defense = f->enemy_effect->og_defense;

                    break;
                }
                default: {
                    char buffer[128];
                    snprintf(buffer, sizeof(buffer), "%s lost %s!", f->enemy->name, f->enemy_effect->effect[i]);
                    add_fight_message(buffer);
                    break ;

                }
            }
            add_effect(f->enemy_effect->effect, "none", 0);
        }
    }
    if (f->player->health < 1) {
        f->winner = 'e';
    }
    else if (f->enemy->health < 1) {
        f->winner = 'p';
    }
    free(move);
}

void free_fight(fight_state* f) {
    if (!f) return;
    free(f->player);
    free(f->enemy);
    free(f->player_effect);
    free(f->enemy_effect);
    free(f);
}


