#define _POSIX_C_SOURCE 200809L

#include <math.h>
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/select.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>

typedef struct {
    uint8_t r, g, b;
} Color;

typedef struct {
    char ch;
    uint8_t r, g, b;
    bool bold;
} Cell;

/* Paleta Gruvbox Material Dark */
static const Color BG      = { 0x28, 0x28, 0x28 }; /* #282828 */
static const Color DARK    = { 0x50, 0x49, 0x45 }; /* #504945 */
static const Color GRAY    = { 0x92, 0x83, 0x74 }; /* #928374 */
static const Color SAND    = { 0xA8, 0x99, 0x84 }; /* #a89984 */
static const Color CREAM   = { 0xEB, 0xDB, 0xB2 }; /* #ebdbb2 */
static const Color GREEN   = { 0xA9, 0xB6, 0x65 }; /* #a9b665 */
static const Color GREEN_D = { 0x6C, 0x78, 0x2E };
static const Color AQUA    = { 0x89, 0xB4, 0x82 }; /* #89b482 */
static const Color BLUE    = { 0x7D, 0xAE, 0xA3 }; /* #7daea3 */
static const Color YELLOW  = { 0xD8, 0xA6, 0x57 }; /* #d8a657 */
static const Color ORANGE  = { 0xE7, 0x8A, 0x4E }; /* #e78a4e */
static const Color RED     = { 0xEA, 0x69, 0x62 }; /* #ea6962 */

static const Color ACCENTS[] = {
    { 0xEA, 0x69, 0x62 }, /* red */
    { 0xE7, 0x8A, 0x4E }, /* orange */
    { 0xD8, 0xA6, 0x57 }, /* yellow */
    { 0xA9, 0xB6, 0x65 }, /* green */
    { 0x89, 0xB4, 0x82 }, /* aqua */
    { 0x7D, 0xAE, 0xA3 }, /* blue */
    { 0xD3, 0x86, 0x9B }, /* purple */
    { 0xEB, 0xDB, 0xB2 }, /* cream */
};
static const int NUM_ACCENTS = (int)(sizeof(ACCENTS) / sizeof(ACCENTS[0]));

/* Tipos de tren */
enum {
    T_STEAM = 0,
    T_FREIGHT,
    T_EXPRESS
};

/* Tipos de vagón */
enum {
    C_STEAM_LOCO = 0,
    C_COAL,
    C_PASSENGER,
    C_DIESEL_LOCO,
    C_CONTAINER,
    C_TANKER,
    C_EXPRESS_LOCO,
    C_EXPRESS_CAR
};

typedef struct {
    int h;
    int w;
    const char *right[4]; /* frente hacia la derecha (dir = +1) */
    const char *left[4];  /* frente hacia la izquierda (dir = -1) */
} CarSprite;

static const CarSprite CAR_SPRITES[] = {
    /* 0: Locomotora de vapor (4x18) */
    {
        4, 18,
        {
            " .---.      ||    ",
            " |[#]|______||__. ",
            " |   |======|   |D",
            "  (O)-(O)===(o)-(o"
        },
        {
            "    ||      .---. ",
            " .__||______|[#]| ",
            "C|   |======|   | ",
            "o)-(o)===(O)-(O)  "
        }
    },
    /* 1: Vagón de carbón (4x11) */
    {
        4, 11,
        {
            "           ",
            "  .#####.  ",
            " |_______| ",
            "  (o) (o)  "
        },
        {
            "           ",
            "  .#####.  ",
            " |_______| ",
            "  (o) (o)  "
        }
    },
    /* 2: Vagón de pasajeros (4x16) */
    {
        4, 16,
        {
            " .------------. ",
            " |[=] [=] [=] | ",
            " |____________| ",
            "  (o)(o)  (o)(o)"
        },
        {
            " .------------. ",
            " | [=] [=] [=]| ",
            " |____________| ",
            "(o)(o)  (o)(o)  "
        }
    },
    /* 3: Locomotora diésel (4x16) */
    {
        4, 16,
        {
            " .------------. ",
            " |  ====   [#]\\ ",
            " |  DIESEL    |D",
            "  (o)(o)  (o)(o)"
        },
        {
            " .------------. ",
            " /[#]   ====  | ",
            "C|    DIESEL  | ",
            "(o)(o)  (o)(o)  "
        }
    },
    /* 4: Contenedor de carga (4x15) */
    {
        4, 15,
        {
            " .-----------. ",
            " ||||||||||||| ",
            " |___________| ",
            "  (o)(o) (o)(o)"
        },
        {
            " .-----------. ",
            " ||||||||||||| ",
            " |___________| ",
            "(o)(o) (o)(o)  "
        }
    },
    /* 5: Vagón cisterna (4x14) */
    {
        4, 14,
        {
            "    __..__    ",
            "  .(      ).  ",
            " |__'----'__| ",
            "  (o)    (o)  "
        },
        {
            "    __..__    ",
            "  .(      ).  ",
            " |__'----'__| ",
            "  (o)    (o)  "
        }
    },
    /* 6: Locomotora expreso moderna (4x18) */
    {
        4, 18,
        {
            " .-----------.__  ",
            " | [=] [=]   \\__\\ ",
            " |______________>D",
            "  (o)(o)   (o)(o) "
        },
        {
            "  __.-----------. ",
            " /__/   [=] [=] | ",
            "C<______________| ",
            " (o)(o)   (o)(o)  "
        }
    },
    /* 7: Coche expreso (4x16) */
    {
        4, 16,
        {
            " .------------. ",
            " | [=] [=] [=]| ",
            " |____________| ",
            "  (o)(o)  (o)(o)"
        },
        {
            " .------------. ",
            " | [=] [=] [=]| ",
            " |____________| ",
            "(o)(o)  (o)(o)  "
        }
    }
};

#define MAX_CARS 8
#define MAX_TRAINS 2
#define MAX_SMOKE 90
#define MAX_STARS 160
#define MAX_CLOUDS 4
#define MAX_SHOOTING 4

typedef struct {
    int type;
    int track;      /* 0 superior (derecha), 1 inferior (izquierda) */
    int dir;        /* +1 derecha, -1 izquierda */
    float x;        /* posición del frente de la locomotora */
    float speed;
    int num_cars;
    int cars[MAX_CARS];
    Color car_colors[MAX_CARS];
    Color loco_color;
    double next_smoke;
    bool active;
} Train;

typedef struct {
    float x, y;
    float vx, vy;
    float age;
    float life;
    bool active;
} Smoke;

typedef struct {
    int x, y;
    float phase;
    bool big;
    Color col;
} Star;

typedef struct {
    float x, y;
    float vx, vy;
    int tail_len;
    Color col;
    bool active;
} ShootingStar;

typedef struct {
    float x;
    int y;
    float speed;
} Cloud;

static volatile sig_atomic_t g_running = 1;
static volatile sig_atomic_t g_resized = 1;
static struct termios g_old_tty;
static bool g_tty_saved = false;

static void handle_sigint(int sig) {
    (void)sig;
    g_running = 0;
}

static void handle_sigwinch(int sig) {
    (void)sig;
    g_resized = 1;
}

static void restore_tty(void) {
    if (g_tty_saved) {
        tcsetattr(STDIN_FILENO, TCSADRAIN, &g_old_tty);
        g_tty_saved = false;
    }
    const char *seq = "\033[0m\033[?25h\033[?1049l";
    (void)!write(STDOUT_FILENO, seq, strlen(seq));
}

static double rand_d(void) {
    return (double)rand() / (double)RAND_MAX;
}

static int rand_ri(int lo, int hi) {
    if (hi <= lo) return lo;
    return lo + (rand() % (hi - lo + 1));
}

static uint8_t lerp_u8(uint8_t a, uint8_t b, double t) {
    if (t < 0.0) t = 0.0;
    if (t > 1.0) t = 1.0;
    return (uint8_t)(a + (b - a) * t);
}

static Color blend_c(Color a, Color b, double t) {
    return (Color){
        lerp_u8(a.r, b.r, t),
        lerp_u8(a.g, b.g, t),
        lerp_u8(a.b, b.b, t)
    };
}

static void get_term_size(int *cols, int *rows) {
    struct winsize ws;
    if (ioctl(STDOUT_FILENO, TIOCGWINSZ, &ws) == 0 && ws.ws_col > 0 && ws.ws_row > 0) {
        *cols = ws.ws_col;
        *rows = ws.ws_row;
    } else {
        *cols = 80;
        *rows = 24;
    }
}

static double now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
}

static void put_cell(Cell *fb, int cols, int rows, int x, int y, char ch, Color c, bool bold) {
    if (x < 0 || x >= cols || y < 0 || y >= rows) return;
    if (ch == ' ') return;
    Cell *cell = &fb[y * cols + x];
    cell->ch = ch;
    cell->r = c.r;
    cell->g = c.g;
    cell->b = c.b;
    cell->bold = bold;
}

static void put_str(Cell *fb, int cols, int rows, int x, int y, const char *s, Color c, bool bold) {
    for (int i = 0; s[i] != '\0'; i++) {
        put_cell(fb, cols, rows, x + i, y, s[i], c, bold);
    }
}

typedef struct {
    char *data;
    size_t len;
    size_t cap;
} Buf;

static void buf_append(Buf *b, const char *s, size_t n) {
    if (b->len + n + 1 > b->cap) {
        size_t ncap = b->cap ? b->cap * 2 : 32768;
        while (ncap < b->len + n + 1) ncap *= 2;
        char *p = realloc(b->data, ncap);
        if (!p) return;
        b->data = p;
        b->cap = ncap;
    }
    memcpy(b->data + b->len, s, n);
    b->len += n;
    b->data[b->len] = '\0';
}

static void spawn_smoke(Smoke *smoke, float x, float y, float wind_x, bool burst) {
    for (int i = 0; i < MAX_SMOKE; i++) {
        if (smoke[i].active) continue;
        smoke[i].active = true;
        smoke[i].x = x;
        smoke[i].y = y;
        smoke[i].vx = wind_x + (float)((rand_d() - 0.5) * (burst ? 4.0 : 1.8));
        smoke[i].vy = -(float)((burst ? 5.5 : 3.2) + rand_d() * 2.2);
        smoke[i].age = 0.0f;
        smoke[i].life = (float)(1.4 + rand_d() * 1.1);
        return;
    }
}

static int train_total_width(const Train *t) {
    int total = 0;
    for (int i = 0; i < t->num_cars; i++) {
        total += CAR_SPRITES[t->cars[i]].w;
        if (i > 0) total += 1; /* enganche */
    }
    return total;
}

static void spawn_train(Train *t, int track, int cols, bool initial, double now) {
    t->track = track;
    t->dir = (track == 0) ? 1 : -1;
    t->type = rand() % 3;
    t->active = true;
    t->next_smoke = now;

    if (t->type == T_STEAM) {
        t->speed = 13.0f + (float)rand_d() * 6.0f;
        t->loco_color = (rand() % 2 == 0) ? RED : ORANGE;
        t->num_cars = rand_ri(4, 6);
        t->cars[0] = C_STEAM_LOCO;
        t->car_colors[0] = t->loco_color;
        t->cars[1] = C_COAL;
        t->car_colors[1] = DARK;
        for (int i = 2; i < t->num_cars; i++) {
            t->cars[i] = C_PASSENGER;
            t->car_colors[i] = (rand() % 2 == 0) ? GREEN : YELLOW;
        }
    } else if (t->type == T_FREIGHT) {
        t->speed = 10.0f + (float)rand_d() * 5.0f;
        t->loco_color = (rand() % 2 == 0) ? YELLOW : ORANGE;
        t->num_cars = rand_ri(5, 7);
        t->cars[0] = C_DIESEL_LOCO;
        t->car_colors[0] = t->loco_color;
        for (int i = 1; i < t->num_cars; i++) {
            if (rand() % 3 == 0) {
                t->cars[i] = C_TANKER;
                t->car_colors[i] = (rand() % 2 == 0) ? CREAM : BLUE;
            } else {
                t->cars[i] = C_CONTAINER;
                t->car_colors[i] = ACCENTS[rand() % NUM_ACCENTS];
            }
        }
    } else {
        t->speed = 24.0f + (float)rand_d() * 8.0f;
        t->loco_color = (rand() % 2 == 0) ? BLUE : AQUA;
        t->num_cars = rand_ri(4, 6);
        t->cars[0] = C_EXPRESS_LOCO;
        t->car_colors[0] = t->loco_color;
        for (int i = 1; i < t->num_cars; i++) {
            t->cars[i] = C_EXPRESS_CAR;
            t->car_colors[i] = (i % 2 == 0) ? CREAM : t->loco_color;
        }
    }

    if (initial) {
        t->x = (float)rand_ri(cols / 4, (cols * 3) / 4);
    } else if (t->dir > 0) {
        t->x = (float)(-rand_ri(6, 28));
    } else {
        t->x = (float)(cols + rand_ri(6, 28));
    }
}

int main(void) {
    srand((unsigned int)(time(NULL) ^ getpid()));

    struct sigaction sa_int = {0};
    sa_int.sa_handler = handle_sigint;
    sigaction(SIGINT, &sa_int, NULL);
    sigaction(SIGTERM, &sa_int, NULL);

    struct sigaction sa_win = {0};
    sa_win.sa_handler = handle_sigwinch;
    sigaction(SIGWINCH, &sa_win, NULL);

    if (tcgetattr(STDIN_FILENO, &g_old_tty) == 0) {
        g_tty_saved = true;
        struct termios raw = g_old_tty;
        raw.c_lflag &= (tcflag_t)~(ICANON | ECHO);
        raw.c_cc[VMIN] = 0;
        raw.c_cc[VTIME] = 0;
        tcsetattr(STDIN_FILENO, TCSADRAIN, &raw);
    }
    atexit(restore_tty);

    char init_seq[128];
    int init_len = snprintf(
        init_seq, sizeof(init_seq),
        "\033[?1049h\033[?25l\033[48;2;%u;%u;%um\033[2J\033[H",
        BG.r, BG.g, BG.b
    );
    (void)!write(STDOUT_FILENO, init_seq, (size_t)init_len);

    int cols = 80, rows = 24;
    Cell *fb = NULL, *prev_fb = NULL;
    Train trains[MAX_TRAINS];
    Smoke smoke[MAX_SMOKE];
    Star stars[MAX_STARS];
    ShootingStar shooting[MAX_SHOOTING];
    Cloud clouds[MAX_CLOUDS];
    memset(trains, 0, sizeof(trains));
    memset(smoke, 0, sizeof(smoke));
    memset(stars, 0, sizeof(stars));
    memset(shooting, 0, sizeof(shooting));
    memset(clouds, 0, sizeof(clouds));

    int rail1_y = 12;
    int rail2_y = 19;
    bool paused = false;
    bool whistle = false;
    double whistle_until = 0.0;
    Buf out = {0};
    double last_time = now_sec();
    double t_elapsed = 0.0;
    double next_shoot = last_time + 1.6;

    while (g_running) {
        double now = now_sec();
        double dt = now - last_time;
        if (dt > 0.1) dt = 0.1;
        last_time = now;

        for (;;) {
            fd_set rfds;
            FD_ZERO(&rfds);
            FD_SET(STDIN_FILENO, &rfds);
            struct timeval tv = {0, 0};
            if (select(STDIN_FILENO + 1, &rfds, NULL, NULL, &tv) <= 0) break;

            unsigned char ch = 0;
            if (read(STDIN_FILENO, &ch, 1) <= 0) break;

            if (ch == 'q' || ch == 'Q' || ch == 27 || ch == 3) {
                g_running = 0;
                break;
            } else if (ch == ' ' || ch == 'p' || ch == 'P') {
                paused = !paused;
            } else if (ch == 'r' || ch == 'R') {
                g_resized = 1;
            } else if (ch == 's' || ch == 'S') {
                whistle = true;
                whistle_until = now + 0.5;
                for (int i = 0; i < MAX_TRAINS; i++) {
                    if (trains[i].active && trains[i].type == T_STEAM) {
                        int loco_w = CAR_SPRITES[C_STEAM_LOCO].w;
                        float sx = (trains[i].dir > 0) ? (trains[i].x - 5.0f) : (trains[i].x + 5.0f);
                        int ry = (trains[i].track == 0) ? rail1_y : rail2_y;
                        for (int k = 0; k < 5; k++) {
                            spawn_smoke(smoke, sx, (float)(ry - 5), (float)(-trains[i].dir * 2.5f), true);
                        }
                        (void)loco_w;
                    }
                }
            }
        }
        if (!g_running) break;

        if (whistle && now >= whistle_until) whistle = false;

        if (g_resized) {
            g_resized = 0;
            get_term_size(&cols, &rows);
            free(fb);
            free(prev_fb);
            size_t total = (size_t)cols * (size_t)rows;
            fb = calloc(total, sizeof(Cell));
            prev_fb = calloc(total, sizeof(Cell));
            for (size_t i = 0; i < total; i++) prev_fb[i].ch = 0;

            rail2_y = rows - 4;
            rail1_y = rail2_y - 7;
            if (rail1_y < 6) rail1_y = 6;

            for (int i = 0; i < MAX_STARS; i++) {
                stars[i].x = rand_ri(0, cols - 1);
                int max_sy = rail1_y - 6;
                if (max_sy < 1) max_sy = 1;
                stars[i].y = rand_ri(0, max_sy);
                stars[i].phase = (float)(rand_d() * 6.28318);
                stars[i].big = (rand() % 4 == 0);
                stars[i].col = (rand() % 3 == 0) ? GRAY : ACCENTS[rand() % NUM_ACCENTS];
            }
            for (int i = 0; i < MAX_CLOUDS; i++) {
                clouds[i].x = (float)rand_ri(0, cols - 1);
                clouds[i].y = rand_ri(1, rail1_y > 10 ? 3 : 1);
                clouds[i].speed = 0.8f + (float)rand_d() * 1.1f;
            }
            memset(smoke, 0, sizeof(smoke));
            memset(shooting, 0, sizeof(shooting));
            spawn_train(&trains[0], 0, cols, true, now);
            spawn_train(&trains[1], 1, cols, true, now);

            char clr[48];
            int clen = snprintf(clr, sizeof(clr), "\033[48;2;%u;%u;%um\033[2J", BG.r, BG.g, BG.b);
            (void)!write(STDOUT_FILENO, clr, (size_t)clen);
        }

        if (!paused && fb && prev_fb) {
            t_elapsed += dt;

            /* Nubes */
            for (int i = 0; i < MAX_CLOUDS; i++) {
                clouds[i].x += clouds[i].speed * (float)dt;
                if (clouds[i].x > cols + 6) clouds[i].x = -12.0f;
            }

            /* Estrellas fugaces */
            if (rail1_y >= 8 && now >= next_shoot) {
                for (int i = 0; i < MAX_SHOOTING; i++) {
                    if (shooting[i].active) continue;
                    bool from_left = (rand() % 2 == 0);
                    shooting[i].active = true;
                    shooting[i].x = from_left ? (float)rand_ri(0, cols / 2) : (float)rand_ri(cols / 2, cols - 1);
                    shooting[i].y = (float)rand_ri(0, rail1_y > 10 ? rail1_y / 3 : 1);
                    shooting[i].vx = from_left ? (28.0f + (float)rand_d() * 14.0f) : -(28.0f + (float)rand_d() * 14.0f);
                    shooting[i].vy = 4.5f + (float)rand_d() * 3.5f;
                    shooting[i].tail_len = rand_ri(6, 11);
                    shooting[i].col = ACCENTS[rand() % NUM_ACCENTS];
                    break;
                }
                next_shoot = now + 2.0 + rand_d() * 3.0;
            }
            for (int i = 0; i < MAX_SHOOTING; i++) {
                ShootingStar *ss = &shooting[i];
                if (!ss->active) continue;
                ss->x += ss->vx * (float)dt;
                ss->y += ss->vy * (float)dt;
                if (ss->y >= rail1_y - 4 || ss->x < -12 || ss->x > cols + 12) ss->active = false;
            }

            /* Actualizar trenes */
            for (int i = 0; i < MAX_TRAINS; i++) {
                Train *t = &trains[i];
                if (!t->active) continue;
                t->x += t->dir * t->speed * (float)dt;

                if (t->type == T_STEAM && now >= t->next_smoke) {
                    int ry = (t->track == 0) ? rail1_y : rail2_y;
                    float sx = (t->dir > 0) ? (t->x - 5.0f) : (t->x + 5.0f);
                    spawn_smoke(smoke, sx, (float)(ry - 5), (float)(-t->dir * 3.5f), false);
                    t->next_smoke = now + 0.14 + rand_d() * 0.12;
                }

                int total_w = train_total_width(t);
                if (t->dir > 0 && t->x - total_w > cols + 8) {
                    spawn_train(t, t->track, cols, false, now);
                } else if (t->dir < 0 && t->x + total_w < -8) {
                    spawn_train(t, t->track, cols, false, now);
                }
            }

            /* Actualizar humo */
            for (int i = 0; i < MAX_SMOKE; i++) {
                Smoke *s = &smoke[i];
                if (!s->active) continue;
                s->age += (float)dt;
                s->x += s->vx * (float)dt;
                s->y += s->vy * (float)dt;
                s->vx *= 0.985f;
                if (s->age >= s->life || s->y < 0) s->active = false;
            }

            /* Limpiar framebuffer */
            for (int i = 0; i < cols * rows; i++) {
                fb[i].ch = ' ';
                fb[i].r = BG.r;
                fb[i].g = BG.g;
                fb[i].b = BG.b;
                fb[i].bold = false;
            }

            /* 1. Estrellas, fugaces, luna y nubes */
            if (rail1_y >= 7) {
                for (int i = 0; i < MAX_STARS; i++) {
                    double tw = sin(t_elapsed * 1.9 + stars[i].phase);
                    if (tw < -0.78) continue;
                    char ch = (stars[i].big && tw > 0.30) ? '*' : ((i % 6 == 0 && tw > 0.05) ? '+' : '.');
                    Color sc = (tw > 0.55 && stars[i].big) ? CREAM : stars[i].col;
                    put_cell(fb, cols, rows, stars[i].x, stars[i].y, ch, sc, stars[i].big && tw > 0.35);
                }
                for (int i = 0; i < MAX_SHOOTING; i++) {
                    ShootingStar *ss = &shooting[i];
                    if (!ss->active) continue;
                    float norm = sqrtf(ss->vx * ss->vx + ss->vy * ss->vy);
                    if (norm < 0.001f) continue;
                    float dx = -ss->vx / norm;
                    float dy = -ss->vy / norm;
                    for (int k = ss->tail_len; k >= 0; k--) {
                        int tx = (int)(ss->x + dx * (float)k);
                        int ty = (int)(ss->y + dy * (float)k);
                        if (ty >= rail1_y - 4) continue;
                        char ch = (k == 0) ? '*' : ((k <= 2) ? ((ss->vx > 0) ? '\\' : '/') : (k <= 5 ? '-' : '.'));
                        Color c = (k == 0) ? CREAM : ((k <= 5) ? ss->col : DARK);
                        put_cell(fb, cols, rows, tx, ty, ch, c, k <= 1);
                    }
                }
                if (cols > 22 && rail1_y >= 10) {
                    int mx = cols - 13;
                    put_str(fb, cols, rows, mx, 1, " .-. ", CREAM, true);
                    put_str(fb, cols, rows, mx, 2, "(   )", CREAM, true);
                    put_str(fb, cols, rows, mx, 3, " '-' ", YELLOW, false);
                }
                for (int i = 0; i < MAX_CLOUDS; i++) {
                    int cx = (int)clouds[i].x;
                    int cy = clouds[i].y;
                    put_str(fb, cols, rows, cx, cy, " .---. ", DARK, false);
                    put_str(fb, cols, rows, cx - 1, cy + 1, "(_____)", DARK, false);
                }
            }

            /* 2. Montañas y pinos al fondo */
            if (rail1_y >= 6) {
                int base_y = rail1_y - 4;
                for (int x = 0; x < cols; x++) {
                    double mh = 2.0 + 3.0 * (0.5 + 0.5 * sin(x * 0.07)) + 1.5 * (0.5 + 0.5 * sin(x * 0.16 + 1.2));
                    int hmax = (int)mh;
                    if (hmax > rail1_y - 5) hmax = rail1_y - 5;
                    for (int h = 0; h < hmax; h++) {
                        int y = base_y - h;
                        if (h == hmax - 1) {
                            put_cell(fb, cols, rows, x, y, '^', (hmax >= 5) ? CREAM : GRAY, false);
                        } else if (h == hmax - 2 && hmax >= 5) {
                            put_cell(fb, cols, rows, x, y, '/', DARK, false);
                        } else {
                            put_cell(fb, cols, rows, x, y, (h % 2 == 0) ? '.' : ':', DARK, false);
                        }
                    }
                }
                for (int x = 6; x < cols; x += 15) {
                    int ty = rail1_y - 4;
                    put_cell(fb, cols, rows, x, ty, '|', SAND, false);
                    if (ty - 1 >= 0) put_str(fb, cols, rows, x - 1, ty - 1, "/|\\", GREEN_D, false);
                    if (ty - 2 >= 0) put_str(fb, cols, rows, x - 1, ty - 2, "^^^", GREEN, false);
                }
            }

            /* 3. Postes de señal ferroviaria */
            int sig_alt = ((int)(t_elapsed * 0.6) % 3);
            int sig_x1 = cols / 4;
            int sig_x2 = (cols * 3) / 4;
            if (cols > 30) {
                for (int ry = 0; ry < 4; ry++) {
                    put_cell(fb, cols, rows, sig_x1, rail1_y - 1 - ry, '|', GRAY, false);
                    put_cell(fb, cols, rows, sig_x2, rail2_y - 1 - ry, '|', GRAY, false);
                }
                Color sc1 = (sig_alt == 0) ? GREEN : ((sig_alt == 1) ? YELLOW : RED);
                Color sc2 = (trains[1].active && trains[1].x > 0 && trains[1].x < cols) ? RED : GREEN;
                put_cell(fb, cols, rows, sig_x1, rail1_y - 5, 'o', sc1, true);
                put_cell(fb, cols, rows, sig_x2, rail2_y - 5, 'o', sc2, true);
            }

            /* 4. Vías de tren (rieles + durmientes) */
            for (int x = 0; x < cols; x++) {
                put_cell(fb, cols, rows, x, rail1_y, '=', GRAY, true);
                put_cell(fb, cols, rows, x, rail1_y + 1, (x % 3 == 0) ? '|' : '-', DARK, false);
                put_cell(fb, cols, rows, x, rail2_y, '=', GRAY, true);
                put_cell(fb, cols, rows, x, rail2_y + 1, (x % 3 == 0) ? '|' : '-', DARK, false);

                /* Vegetación entre vías y en el borde inferior */
                if (rail2_y + 2 < rows) {
                    char gc = ((x * 13) % 9 == 0) ? '^' : ((x % 4 == 0) ? '.' : '_');
                    Color gcol = ((x * 13) % 9 == 0) ? GREEN : GREEN_D;
                    put_cell(fb, cols, rows, x, rail2_y + 2, gc, gcol, false);
                }
                if (rail1_y + 3 < rail2_y - 3 && (x % 19 == 0)) {
                    put_cell(fb, cols, rows, x, rail1_y + 3, '|', SAND, false);
                    put_str(fb, cols, rows, x - 1, rail1_y + 2, "/^\\", GREEN_D, false);
                }
            }

            /* 5. Humo de locomotora */
            for (int i = 0; i < MAX_SMOKE; i++) {
                Smoke *s = &smoke[i];
                if (!s->active) continue;
                double t = (double)s->age / (double)s->life;
                char ch = (t < 0.25) ? 'O' : ((t < 0.55) ? 'o' : ((t < 0.8) ? '~' : '.'));
                Color sc = blend_c(CREAM, BG, t * 0.88);
                put_cell(fb, cols, rows, (int)s->x, (int)s->y, ch, sc, t < 0.2);
            }

            /* 6. Trenes y vagones */
            for (int i = 0; i < MAX_TRAINS; i++) {
                Train *t = &trains[i];
                if (!t->active) continue;
                int rail_y = (t->track == 0) ? rail1_y : rail2_y;
                int top_y = rail_y - 4;
                int cursor_x = (int)t->x;

                for (int c_idx = 0; c_idx < t->num_cars; c_idx++) {
                    int sp_id = t->cars[c_idx];
                    const CarSprite *sp = &CAR_SPRITES[sp_id];
                    int cx;
                    if (t->dir > 0) {
                        cx = cursor_x - sp->w;
                        if (c_idx > 0) {
                            put_cell(fb, cols, rows, cursor_x, top_y + 2, '=', GRAY, false);
                        }
                        cursor_x = cx - 1;
                    } else {
                        cx = cursor_x;
                        if (c_idx > 0) {
                            put_cell(fb, cols, rows, cursor_x - 1, top_y + 2, '=', GRAY, false);
                        }
                        cursor_x = cx + sp->w + 1;
                    }

                    const char *const *lines = (t->dir > 0) ? sp->right : sp->left;
                    Color body = t->car_colors[c_idx];

                    for (int ry = 0; ry < sp->h; ry++) {
                        const char *line = lines[ry];
                        for (int rx = 0; line[rx] != '\0'; rx++) {
                            char ch = line[rx];
                            Color col = body;
                            bool bold = false;

                            if (ry == sp->h - 1) {
                                /* Ruedas */
                                col = (ch == 'O' || ch == 'o') ? CREAM : GRAY;
                                bold = (ch == 'O');
                            } else if ((ch == 'D' || ch == 'C') && ry == 2) {
                                /* Faro */
                                col = whistle ? CREAM : YELLOW;
                                bold = true;
                            } else if (ch == '#') {
                                col = (sp_id == C_COAL) ? GRAY : YELLOW;
                                bold = (sp_id != C_COAL);
                            } else if (ch == '=' && (sp_id == C_PASSENGER || sp_id == C_EXPRESS_CAR || sp_id == C_EXPRESS_LOCO)) {
                                col = YELLOW;
                                bold = true;
                            } else if (ch == '|' && sp_id == C_CONTAINER) {
                                col = body;
                                bold = (rx % 2 == 0);
                            } else if (ch == '|' && sp_id == C_STEAM_LOCO && ry <= 1 && rx >= 3 && rx <= 14) {
                                col = DARK;
                                bold = true;
                            } else {
                                bold = (ry == 1 && (sp_id == C_STEAM_LOCO || sp_id == C_DIESEL_LOCO || sp_id == C_EXPRESS_LOCO));
                            }

                            put_cell(fb, cols, rows, cx + rx, top_y + ry, ch, col, bold);
                        }
                    }

                    /* Haz de luz del faro de la locomotora */
                    if (c_idx == 0) {
                        int beam_y = top_y + 2;
                        Color bc = whistle ? CREAM : YELLOW;
                        if (t->dir > 0) {
                            int bx = (int)t->x;
                            put_cell(fb, cols, rows, bx,     beam_y, '=', bc, true);
                            put_cell(fb, cols, rows, bx + 1, beam_y, '-', bc, whistle);
                            put_cell(fb, cols, rows, bx + 2, beam_y, '.', whistle ? YELLOW : DARK, false);
                        } else {
                            int bx = (int)t->x - 1;
                            put_cell(fb, cols, rows, bx,     beam_y, '=', bc, true);
                            put_cell(fb, cols, rows, bx - 1, beam_y, '-', bc, whistle);
                            put_cell(fb, cols, rows, bx - 2, beam_y, '.', whistle ? YELLOW : DARK, false);
                        }
                    }
                }
            }

            /* Render incremental */
            out.len = 0;
            char tmp[64];
            int last_r = -1, last_g = -1, last_b = -1, last_bold = -1;
            int nbg = snprintf(tmp, sizeof(tmp), "\033[48;2;%u;%u;%um", BG.r, BG.g, BG.b);
            buf_append(&out, tmp, (size_t)nbg);

            for (int y = 0; y < rows; y++) {
                for (int x = 0; x < cols; x++) {
                    int idx = y * cols + x;
                    Cell *c = &fb[idx];
                    Cell *p = &prev_fb[idx];
                    if (c->ch == p->ch && c->r == p->r && c->g == p->g && c->b == p->b && c->bold == p->bold) {
                        continue;
                    }
                    int n = snprintf(tmp, sizeof(tmp), "\033[%d;%dH", y + 1, x + 1);
                    buf_append(&out, tmp, (size_t)n);
                    if (c->r != last_r || c->g != last_g || c->b != last_b || (int)c->bold != last_bold) {
                        n = snprintf(tmp, sizeof(tmp), "\033[%d;38;2;%u;%u;%um", c->bold ? 1 : 0, c->r, c->g, c->b);
                        buf_append(&out, tmp, (size_t)n);
                        last_r = c->r;
                        last_g = c->g;
                        last_b = c->b;
                        last_bold = (int)c->bold;
                    }
                    buf_append(&out, &c->ch, 1);
                    *p = *c;
                }
            }

            if (out.len > (size_t)nbg) {
                (void)!write(STDOUT_FILENO, out.data, out.len);
            }
        }

        struct timespec sleep_ts = { 0, 33000000L }; /* ~30 FPS */
        nanosleep(&sleep_ts, NULL);
    }

    free(fb);
    free(prev_fb);
    free(out.data);
    return 0;
}
