#include "effect.h"

uint8_t init_sweep_params(uint8_t *params);
void update_sweep(LEDController *led_controller);

struct {
    RGBColor color;
    float speed;
    float min;
    float max;
    int axis;
} sweep_params;

struct {
    float pos;
    int direction;
} sweep_state;

void init_sweep_effect(Effect *effect) {
    const static char *effect_name = "Sweep";
    const static char *param_1_name = "Color";
    const static char *param_2_name = "Speed";
    const static char *param_3_name = "Min";
    const static char *param_4_name = "Max";
    const static char *param_5_name = "Axis";

    effect->id = SWEEP_EFFECT_ID;
    effect->version = SWEEP_EFFECT_VERSION;

    effect->name_len = strlen(effect_name);
    strcpy(effect->name, effect_name);
    effect->n_params = 5;

    effect->params[0].type = PARAM_TYPE_COLOR;
    effect->params[0].name_len = strlen(param_1_name);
    strcpy(effect->params[0].name, param_1_name);

    effect->params[1].type = PARAM_TYPE_FLOAT;
    effect->params[1].name_len = strlen(param_2_name);
    strcpy(effect->params[1].name, param_2_name);

    effect->params[2].type = PARAM_TYPE_FLOAT;
    effect->params[2].name_len = strlen(param_3_name);
    strcpy(effect->params[2].name, param_3_name);

    effect->params[3].type = PARAM_TYPE_FLOAT;
    effect->params[3].name_len = strlen(param_4_name);
    strcpy(effect->params[3].name, param_4_name);

    effect->params[4].type = PARAM_TYPE_UINT8;
    effect->params[4].name_len = strlen(param_5_name);
    strcpy(effect->params[4].name, param_5_name);

    effect->init_params = init_sweep_params;
    effect->update = update_sweep;
}

uint8_t init_sweep_params(uint8_t *params) {
    uint8_t i = 0;

    sweep_params.color = next_color(params, &i);
    sweep_params.speed = next_float(params, &i);
    sweep_params.min = next_float(params, &i);
    sweep_params.max = next_float(params, &i);
    sweep_params.axis = next_u8(params, &i);

    if (sweep_params.axis > 2) {
        return ERR_PARAM_OUT_OF_BOUNDS;
    }

    if (sweep_params.speed <= 0) {
        return ERR_PARAM_OUT_OF_BOUNDS;
    }

    if (sweep_params.min >= sweep_params.max) {
        return ERR_PARAM_OUT_OF_BOUNDS;
    }

    sweep_state.pos = sweep_params.min;
    sweep_state.direction = 1;

    return ERR_OK;
}



void update_sweep(LEDController *led_controller) {
    sweep_state.pos += sweep_params.speed * sweep_state.direction;

    if (sweep_state.pos >= sweep_params.max) {
        sweep_state.pos = sweep_params.max;
        sweep_state.direction = -1;
    } else if (sweep_state.pos <= sweep_params.min) {
        sweep_state.pos = sweep_params.min;
        sweep_state.direction = 1;
    }

    RGBColor color = sweep_params.color;

    for (int i = 0; i < N_LEDS; i++) {
        if (led_positions[i][sweep_params.axis] < sweep_state.pos) {
            led_set(led_controller, i, color);
        } else {
            led_set(led_controller, i, (RGBColor) {0, 0, 0});
        }
    }
}