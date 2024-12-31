#include "effect.h"

uint8_t init_set_led_params(uint8_t *params);
void update_set_led(LEDController *led_controller);

struct {
    RGBColor color;
    uint32_t index;
} set_led_params;

void init_set_led_effect(Effect *effect) {
    const static char *effect_name = "Set LED";
    const static char *param_1_name = "Index";
    const static char *param_2_name = "Color";

    effect->id = SET_LED_EFFECT_ID;
    effect->version = SET_LED_EFFECT_VERSION;

    effect->name_len = strlen(effect_name);
    strcpy(effect->name, effect_name);
    effect->n_params = 2;

    effect->params[0].type = PARAM_TYPE_UINT32;
    effect->params[0].name_len = strlen(param_1_name);
    strcpy(effect->params[0].name, param_1_name);

    effect->params[1].type = PARAM_TYPE_COLOR;
    effect->params[1].name_len = strlen(param_2_name);
    strcpy(effect->params[1].name, param_2_name);

    effect->init_params = init_set_led_params;
    effect->update = update_set_led;
}

uint8_t init_set_led_params(uint8_t *params) {
    uint8_t i = 0;

    set_led_params.index = next_u32(params, &i);
    set_led_params.color = next_color(params, &i);

    if (set_led_params.index >= N_LEDS) {
        return ERR_PARAM_OUT_OF_BOUNDS;
    }
    
    return ERR_OK;
}

void update_set_led(LEDController *led_controller) {
    led_set_all(led_controller, (RGBColor) {0, 0, 0});
    led_set(led_controller, set_led_params.index, set_led_params.color);
}

