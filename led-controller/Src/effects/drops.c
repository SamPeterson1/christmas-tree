#include "effect.h"
#include <math.h>

uint8_t init_drops_params(uint8_t *params);
void update_drops(LEDController *led_controller);

#define CONE_HALF_ANGLE_RAD (13.41f * (3.14159f / 180.0f)) // 13.41 degrees
#define N_DROPS 20
#define N_COLORS 3

typedef struct {
    float angle;
    float z;
    RGBColor color;

    float x;
    float y;

    float velocity_z;
} Drop;

Drop drops[N_DROPS] = {0};

int last_drop_index = 0;
float last_drop_time = 0;

float max_z = 0;
float min_z = 0;
float t = 0;

// Parameters
float drop_z_accel = 1.0f;
float drop_angular_speed = 0.3f;
float drop_size_x = 10.0f;
float drop_size_y = 10.0f;
float drop_size_z = 10.0f;
float drop_frequency = 10.0f;
RGBColor colors[3];

void init_drops_effect(Effect *effect) {
    const static char *effect_name = "Drops";

    effect->id = DROPS_EFFECT_ID;
    effect->version = DROPS_EFFECT_VERSION;

    effect->name_len = strlen(effect_name);
    strcpy(effect->name, effect_name);
    effect->n_params = 9;

    effect->params[0].type = PARAM_TYPE_FLOAT;
    effect->params[0].name_len = strlen("ZAccel");
    strcpy(effect->params[0].name, "ZAccel");

    effect->params[1].type = PARAM_TYPE_FLOAT;
    effect->params[1].name_len = strlen("AngularSpeed");
    strcpy(effect->params[1].name, "AngularSpeed");

    effect->params[2].type = PARAM_TYPE_FLOAT;
    effect->params[2].name_len = strlen("DropSizeX");
    strcpy(effect->params[2].name, "DropSizeX");

    effect->params[3].type = PARAM_TYPE_FLOAT;
    effect->params[3].name_len = strlen("DropSizeY");
    strcpy(effect->params[3].name, "DropSizeY");

    effect->params[4].type = PARAM_TYPE_FLOAT;
    effect->params[4].name_len = strlen("DropSizeZ");
    strcpy(effect->params[4].name, "DropSizeZ");

    effect->params[5].type = PARAM_TYPE_FLOAT;
    effect->params[5].name_len = strlen("Frequency");
    strcpy(effect->params[5].name, "Frequency");

    effect->params[6].type = PARAM_TYPE_COLOR;
    effect->params[6].name_len = strlen("Color1");
    strcpy(effect->params[6].name, "Color1");

    effect->params[7].type = PARAM_TYPE_COLOR;
    effect->params[7].name_len = strlen("Color2");
    strcpy(effect->params[7].name, "Color2");

    effect->params[8].type = PARAM_TYPE_COLOR;
    effect->params[8].name_len = strlen("Color3");
    strcpy(effect->params[8].name, "Color3");

    effect->init_params = init_drops_params;
    effect->update = update_drops;

    // Find min and max z positions
    for (int i = 0; i < N_LEDS; i ++) {
        float z = led_positions[i][2];
        if (z > max_z) {
            max_z = z;
        }

        if (z < min_z) {
            min_z = z;
        }
    }
}

uint8_t init_drops_params(uint8_t *params) {
    uint8_t index = 0;

    drop_z_accel = next_float(params, &index);
    drop_angular_speed = next_float(params, &index);
    drop_size_x = next_float(params, &index);
    drop_size_y = next_float(params, &index);
    drop_size_z = next_float(params, &index);
    drop_frequency = next_float(params, &index);
    
    for (int i = 0; i < N_COLORS; i ++) {
        colors[i] = next_color(params, &index);
    }

    return ERR_OK;
}

void update_drops(LEDController *led_controller) {
    static float t = 0;

    if (t - last_drop_time > drop_frequency) {
        last_drop_time = t;

        last_drop_index = (last_drop_index + 1) % N_DROPS;
        drops[last_drop_index].angle = (rand() % 360) * (3.14159f / 180.0f);
        drops[last_drop_index].z = max_z;
        drops[last_drop_index].velocity_z = 0.0f;

        RGBColor color = colors[(rand() % N_COLORS)];
        drops[last_drop_index].color = color;

        last_drop_index = (last_drop_index + 1) % N_DROPS;
    }

    for (int j = 0; j < N_DROPS; j ++) {
        Drop *drop = &drops[j];

        float radius = (max_z - drop->z) * tanf(CONE_HALF_ANGLE_RAD);

        drop->x = radius * cosf(drop->angle);
        drop->y = radius * sinf(drop->angle);
    }

    for (int i = 0; i < N_LEDS; i ++) {
        led_set(led_controller, i, (RGBColor) {0, 0, 0});

        float x = led_positions[i][0];
        float y = led_positions[i][1];
        float z = led_positions[i][2];

        for (int j = 0; j < N_DROPS; j ++) {
            Drop *drop = &drops[j];

            float dx = (x - drop->x) / drop_size_x;
            float dy = (y - drop->y) / drop_size_y;
            float dz = (z - drop->z) / drop_size_z;

            float sqrDist = dx * dx + dy * dy + dz * dz;

            if (sqrDist < 1.0f) {
                led_set(led_controller, i, drop->color);
            }
        }
    }

    for (int j = 0; j < N_DROPS; j ++) {
        Drop *drop = &drops[j];
        drop->velocity_z += drop_z_accel;
        drop->z -= drop->velocity_z;
        drop->angle += drop_angular_speed;
    }

    t += 0.1f;
}

