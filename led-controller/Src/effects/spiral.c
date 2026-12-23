#include "effect.h"
#include <math.h>

#define PI 3.14159265f

uint8_t init_spiral_params(uint8_t *params);
void update_spiral(LEDController *led_controller);

float spiral_slope = 0.1f;
float speed = 0.1f;

void init_spiral_effect(Effect *effect) {
    const static char *effect_name = "Spiral";

    effect->id = SPIRAL_EFFECT_ID;
    effect->version = SPIRAL_EFFECT_VERSION;

    effect->name_len = strlen(effect_name);
    strcpy(effect->name, effect_name);
    effect->n_params = 2;

    effect->params[0].type = PARAM_TYPE_FLOAT;
    effect->params[0].name_len = strlen("SpiralSlope");
    strcpy(effect->params[0].name, "SpiralSlope");

    effect->params[1].type = PARAM_TYPE_FLOAT;
    effect->params[1].name_len = strlen("Speed");
    strcpy(effect->params[1].name, "Speed");

    effect->init_params = init_spiral_params;
    effect->update = update_spiral;
}

uint8_t init_spiral_params(uint8_t *params) {
    uint8_t index = 0;

    spiral_slope = next_float(params, &index);
    speed = next_float(params, &index);

    return ERR_OK;
}

void update_spiral(LEDController *led_controller) {
    static float t = 0;

    for (int i = 0; i < N_LEDS; i ++) {
        led_set(led_controller, i, (RGBColor) {0, 0, 0});

        float x = led_positions[i][0];
        float y = led_positions[i][1];
        float z = led_positions[i][2];

        float angle = atan2f(y, x);

        float spiral_angle = z * spiral_slope + angle + t;
        
        while (spiral_angle < 0) {
            spiral_angle += 2 * PI;
        }

        while (spiral_angle > 2*PI) {
            spiral_angle -= 2 * PI;
        }

        RGBColor color = {0};

        if (spiral_angle < PI) {
            color.r = 255;
        } else {
            color.g = 255;
        }

        led_set(led_controller, i, color);
    }

    t += speed;

    while (t > 2 * PI) {
        t -= 2 * PI;
    }

    while (t < 0) {
        t += 2 * PI;
    }
}

