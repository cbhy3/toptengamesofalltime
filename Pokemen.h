
#ifndef POKEMEN_H
#define POKEMEN_H
#include "SDL3/SDL_mutex.h"

typedef struct Pokemen {
    unsigned int *id;
    char *name;
    char *sprite;
    float health;
    unsigned int attack;
    unsigned int defense;
    unsigned int speed;
    char *effect;
    char *effect_category;
} Pokemen;
typedef struct effect {
    char *effect[2];
    unsigned int length[2];
    unsigned int og_attack;
    unsigned int og_speed;
    unsigned int og_defense;
    float og_health;
} effect;

typedef struct fight_state {
    Pokemen *player;
    Pokemen *enemy;
    unsigned int round;
    int player_pos; // 1 indicates projectile distance, 2 indicates melee position
    int enemy_pos;
    char winner;
    effect *player_effect;
    effect *enemy_effect;
} fight_state;

typedef struct move {
    Pokemen *attacker;
    Pokemen *target;
    char move[4];
} move ;

typedef enum {
    STRENGTH,
    SLOWNESS,
    POISON,
    HEALING,
    BLOCK,
    NONE
} MoveEffect;
extern char fight_messages[3][128];
extern int E_POSITION;
extern int P_POSITION;
extern SDL_Mutex* fight_mutex;
void add_fight_message(const char *t);
Pokemen* load_pokemen(const char *id);
void print_pokemen(Pokemen* p);
fight_state* new_fight(Pokemen* player, Pokemen* enemy);
void free_fight(fight_state* f);
void fight_move(fight_state* f, move* move);
void init_fight_messages(void);
#endif //POKEMEN_H
