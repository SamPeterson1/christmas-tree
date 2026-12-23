#include "glad/glad.h"
#include <GLFW/glfw3.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "effect.h"

#define N_LEDS 500

#define FOV 100.0f
#define Z_NEAR 0.1f
#define Z_FAR 1000.0f

#define WIDTH 700
#define HEIGHT 1000

#define U8_MIN 0
#define U8_MAX ((1L << 8) - 1)

#define U32_MIN 0
#define U32_MAX ((1L << 32) - 1)

#define INT8_MIN (-1L << 7)
#define INT8_MAX ((1L << 7) - 1)

#define INT32_MIN (-1L << 31)
#define INT32_MAX ((1L << 31) - 1)

#define MIN_POINT_SIZE 2.0f
#define MAX_POINT_SIZE 12.0f

#define PI 3.14159265359f

int create_shader(const char *source_path, uint32_t type, uint32_t *shader);
int create_shader_program(const char *vertex_shader_path, const char *fragment_shader_path, uint32_t *shader_program);

void create_projection(float *matrix);
void create_view(float *matrix, float rx, float ry, float rz, float tx, float ty, float tz);

void update_effect(EffectController *controller);

void init_window(GLFWwindow **window);
void init_point_vao(uint32_t *vao, uint32_t *vbo, void *vertexData, int size);
void init_line_vao(uint32_t *vao, uint32_t *vbo, void *lineData, int size);
uint8_t *init_line_data(uint32_t *size, uint32_t *n_lines);
void init_shader(uint32_t *shaderProgram, int *projLoc, int *viewLoc, int *widthLoc, int *heightLoc, int *pointSizeLoc, int *isLineLoc, int *selectedIndexLoc);

int configure_parameter(uint8_t *params, uint16_t *param_ptr, uint8_t type);
void configure_effect(EffectController *controller);

void scroll_callback(GLFWwindow *window, double xoffset, double yoffset);
void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods);

/* xyz rotation */
float rx = -PI / 2; // Point the tree upwards
float ry = 0;
float rz = 0;

/* xyz translation */
float tx = 0;
float ty = 0;
float tz = -30.0f; /* Give some distance so we can see the whole tree */

float pointSize = 5.0f;

int selectedIndex = -1;

EffectController controller;

int main() {
    GLFWwindow *window;
    init_window(&window);
    
    uint8_t step_size = 6 * sizeof(float) + sizeof(int);
    uint8_t vertexData[N_LEDS * step_size];

    for (int i = 0; i < N_LEDS; i++) {
        float translated_led_positions[3];
        translated_led_positions[0] = led_positions[i][0];
        translated_led_positions[1] = led_positions[i][1];
        translated_led_positions[2] = led_positions[i][2] - 10.0f;
        
        /* Position data */
        memcpy(vertexData + i * step_size, translated_led_positions, 3 * sizeof(float));

        /* Color data */
        memset(vertexData + i * step_size + 3 * sizeof(float), 0, 3 * sizeof(float));

        /* Index data */
        memcpy(vertexData + i * step_size + 6 * sizeof(float), &i, sizeof(int));
    }

    uint32_t point_vao;
    uint32_t point_vbo;
    init_point_vao(&point_vao, &point_vbo, vertexData, sizeof(vertexData));

    int projLoc;
    int viewLoc;
    int widthLoc;
    int heightLoc;
    int pointSizeLoc;
    int isLineLoc;
    int selectedIndexLoc;

    uint32_t shaderProgram;

    init_shader(&shaderProgram, &projLoc, &viewLoc, &widthLoc, &heightLoc, &pointSizeLoc, &isLineLoc, &selectedIndexLoc);

    glUseProgram(shaderProgram);

    glUniform1f(widthLoc, WIDTH);
    glUniform1f(heightLoc, HEIGHT);

    glUseProgram(0);

    /* Projection matrix */
    float proj[16];
    create_projection(proj);

    /* View matrix */
    float view[16];

    init_effects(&controller);

    double cursorX = 0;
    double cursorY = 0;

    double prevCursorX = 0;
    double prevCursorY = 0;

    uint32_t lineDataSize;
    uint32_t n_lines;

    uint8_t *lineData = init_line_data(&lineDataSize, &n_lines);

    uint32_t line_vbo;
    uint32_t line_vao;

    init_line_vao(&line_vao, &line_vbo, lineData, lineDataSize);

    while (!glfwWindowShouldClose(window)) {
        /* Respond to mouse dragging */
        glfwGetCursorPos(window, &cursorX, &cursorY);

        if (glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_LEFT) == GLFW_PRESS) {
            rz -= (cursorX - prevCursorX) * 0.01f;
            rx += (cursorY - prevCursorY) * 0.01f;
        }

        prevCursorX = cursorX;
        prevCursorY = cursorY;
       
        /* Run effect update function */
        update_effects(&controller, NULL);

        /* Update vertex color data */
        glBindBuffer(GL_ARRAY_BUFFER, point_vbo);

        for (int i = 0; i < N_LEDS; i++) {
            float r = (float) controller.led_controller.colors[i].r / 255;
            float g = (float) controller.led_controller.colors[i].g / 255;
            float b = (float) controller.led_controller.colors[i].b / 255;

            memcpy(vertexData + i * step_size + 3 * sizeof(float), &r, sizeof(float));
            memcpy(vertexData + i * step_size + 4 * sizeof(float), &g, sizeof(float));
            memcpy(vertexData + i * step_size + 5 * sizeof(float), &b, sizeof(float));
        }

        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertexData), vertexData);

        glUseProgram(shaderProgram);

        /* Update projection matrix variable */
        glUniformMatrix4fv(projLoc, 1, GL_FALSE, proj);

        /* Create new view matrix */
        create_view(view, rx, ry, rz, tx, ty, tz);

        /* Update view matrix variable */
        glUniformMatrix4fv(viewLoc, 1, GL_FALSE, view);

        glUniform1f(pointSizeLoc, pointSize);
        glPointSize(pointSize * 2);

        glBindVertexArray(point_vao);

        /* Re-draw */
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glUniform1i(isLineLoc, 0);
        glUniform1i(selectedIndexLoc, selectedIndex);
        glDrawArrays(GL_POINTS, 0, N_LEDS);
        
        glBindBuffer(GL_ARRAY_BUFFER, line_vbo);
        glBindVertexArray(line_vao);

        glUniform1i(isLineLoc, 1);
        glDrawArrays(GL_LINES, 0, n_lines * 2);
        
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glfwTerminate();

    return 0;
}

void init_line_vao(uint32_t *vao, uint32_t *vbo, void *lineData, int size) {
    glGenBuffers(1, vbo);

    glBindBuffer(GL_ARRAY_BUFFER, *vbo);
    glBufferData(GL_ARRAY_BUFFER, size, lineData, GL_STATIC_DRAW);

    glGenVertexArrays(1, vao);
    glBindVertexArray(*vao);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float) + sizeof(int), (void *)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float) + sizeof(int), (void *)(3 * sizeof(float)));
    glVertexAttribIPointer(2, 1, GL_INT, 6 * sizeof(float) + sizeof(int), (void *)(6 * sizeof(float)));

    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
}

uint8_t *init_line_data(uint32_t *size, uint32_t *n_lines) {
    FILE *file = fopen("lines.bin", "r");

    if (!file) {
        printf("Failed to open file\n");
        return NULL;
    }

    fread(n_lines, sizeof(uint32_t), 1, file);

    uint32_t step_size = 12 * sizeof(float) + 2 * sizeof(int);
    *size = *n_lines * step_size;

    uint8_t *line_data = malloc(*n_lines * step_size);

    printf("Number of lines: %d\n", *n_lines);

    int line_count[N_LEDS] = {0};

    for (int i = 0; i < *n_lines; i++) {
        int led_index;
        float origin[3];
        float direction[3];

        fread(origin, sizeof(float), 3, file);
        fread(direction, sizeof(float), 3, file);
        fread(&led_index, sizeof(int), 1, file);

        line_count[led_index]++;

        float p1[3];
        float p2[3];

        p1[0] = origin[0] + 50 * direction[0];
        p1[1] = origin[1] + 50 * direction[1];
        p1[2] = origin[2] + 50 * direction[2] - 10.0f;

        p2[0] = origin[0] - 0 * direction[0];
        p2[1] = origin[1] - 0 * direction[1];
        p2[2] = origin[2] - 0 * direction[2] - 10.0f;

        float red[3] = {1.0f, 0.0f, 0.0f};

        memcpy(line_data + i * step_size, p1, 3 * sizeof(float));
        memcpy(line_data + i * step_size + 3 * sizeof(float), red, 3 * sizeof(float));
        memcpy(line_data + i * step_size + 6 * sizeof(float), &led_index, sizeof(int));

        memcpy(line_data + i * step_size + 6 * sizeof(float) + sizeof(int), p2, 3 * sizeof(float));
        memcpy(line_data + i * step_size + 9 * sizeof(float) + sizeof(int), red, 3 * sizeof(float));
        memcpy(line_data + i * step_size + 12 * sizeof(float) + sizeof(int), &led_index, sizeof(int));
    }

    for (int i = 0; i < N_LEDS; i++) {
        printf("LED %d has %d lines\n", i, line_count[i]);
    }
    
    fclose(file);

    return line_data;
}

/* Respond to scroll event */
void scroll_callback(GLFWwindow *window, double xoffset, double yoffset) {
    tz += yoffset;
}

/* Respond to key events */
void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        switch (key) {
            case GLFW_KEY_SPACE:
                configure_effect(&controller);
                break;
            case GLFW_KEY_MINUS:
                pointSize -= 0.5f;
                break;
            case GLFW_KEY_EQUAL:
                pointSize += 0.5f;
                break;
            case GLFW_KEY_TAB:
                if (selectedIndex != -1) {
                    selectedIndex = -1;
                } else {
                    selectedIndex = 0;
                }
                break;
            case GLFW_KEY_LEFT_BRACKET:
                selectedIndex = (selectedIndex + N_LEDS - 1) % N_LEDS;
                break;
            case GLFW_KEY_RIGHT_BRACKET:
                selectedIndex = (selectedIndex + 1) % N_LEDS;
                break;
        }

        printf("Selected index: %d\n", selectedIndex);
    }

    if (pointSize < MIN_POINT_SIZE) {
        pointSize = MIN_POINT_SIZE;
    } else if (pointSize > MAX_POINT_SIZE) {
        pointSize = MAX_POINT_SIZE;
    }
}

/**
 * Create the shader program by compiling the vertex and fragment shaders
 * Also get the location of the uniform variables
 */
void init_shader(uint32_t *shaderProgram, int *projLoc, int *viewLoc, int *widthLoc, int *heightLoc, int *pointSizeLoc, int *isLineLoc, int *selectedIndexLoc) {
    if (!create_shader_program("vert.glsl", "frag.glsl", shaderProgram)) {
        printf("Failed to create shader program\n");
        return -1;
    }

    *projLoc = glGetUniformLocation(*shaderProgram, "proj");

    if (*projLoc == -1) {
        printf("Failed to get projection uniform location\n");
        return -1;
    }

    *viewLoc = glGetUniformLocation(*shaderProgram, "view");

    if (viewLoc == -1) {
        printf("Failed to get view uniform location\n");
        return -1;
    }

    *widthLoc = glGetUniformLocation(*shaderProgram, "width");

    if (widthLoc == -1) {
        printf("Failed to get width uniform location\n");
        return -1;
    }

    *heightLoc = glGetUniformLocation(*shaderProgram, "height");

    if (heightLoc == -1) {
        printf("Failed to get height uniform location\n");
        return -1;
    }

    *pointSizeLoc = glGetUniformLocation(*shaderProgram, "pointSize");

    if (pointSizeLoc == -1) {
        printf("Failed to get point size uniform location\n");
        return -1;
    }

    *isLineLoc = glGetUniformLocation(*shaderProgram, "isLine");

    if (isLineLoc == -1) {
        printf("Failed to get isLine uniform location\n");
        return -1;
    }

    *selectedIndexLoc = glGetUniformLocation(*shaderProgram, "selectedIndex");

    if (selectedIndexLoc == -1) {
        printf("Failed to get selected index uniform location\n");
        return -1;
    }
}

/**
 * Init VAO and VBO for color and position data
 */
void init_point_vao(uint32_t *vao, uint32_t *vbo, void *vertexData, int size) {
    glGenBuffers(1, vbo);

    glBindBuffer(GL_ARRAY_BUFFER, *vbo);
    glBufferData(GL_ARRAY_BUFFER, size, vertexData, GL_DYNAMIC_DRAW);

    glGenVertexArrays(1, vao);
    glBindVertexArray(*vao);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float) + sizeof(int), (void *)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float) + sizeof(int), (void *)(3 * sizeof(float)));
    glVertexAttribIPointer(2, 1, GL_INT, 6 * sizeof(float) + sizeof(int), (void *)(6 * sizeof(float)));

    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glEnableVertexAttribArray(2);
}

/**
 * Create GLFW window and initialize OpenGL
 */
void init_window(GLFWwindow **window) {
    if (!glfwInit()) {
        printf("Failed to initialize GLFW\n");
        exit(-1);
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    *window = glfwCreateWindow(WIDTH, HEIGHT, "LED Visualizer", NULL, NULL);

    if (!*window) {
        printf("Failed to create window\n");
        glfwTerminate();
        exit(-1);
    }

    glfwMakeContextCurrent(*window);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        printf("Failed to initialize GLAD\n");
        exit(-1);
    }

    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);

    /* Respond to scrolling */
    glfwSetScrollCallback(*window, scroll_callback);

    /* Respond to key presses */
    glfwSetKeyCallback(*window, key_callback);
}

/**
 * Prompt the user to configure an effect
 */
void configure_effect(EffectController *controller) {
    uint8_t effect_ids[MAX_N_EFFECTS];
    uint8_t n_effects;

    get_effect_ids(controller, effect_ids, &n_effects);

    printf("Select an effect\n");

    for (int i = 0; i < n_effects; i++) {
        printf("%d: %s\n", i + 1, controller->effects[effect_ids[i]].name);
    }

    int effect_index;
    
    while (scanf("%d", &effect_index) != 1 || effect_index < 1 || effect_index > n_effects) {
        printf("Invalid input\n");

        /* flush input */
        int c;
        while ((c = getchar()) != '\n');
    }

    effect_index --;

    Effect *effect = &controller->effects[effect_ids[effect_index]];

    uint16_t params_size = calculate_param_bytes(effect);

    uint8_t *params = malloc(params_size);
    uint16_t param_ptr = 0;

    for (int i = 0; i < effect->n_params; i ++) {
        for (;;) {
            printf("Configuring parameter \"%s\"\n", effect->params[i].name);
        
            if (configure_parameter(params, &param_ptr, effect->params[i].type)) {
                break;
            }

            /* flush input */
            int c;
            while ((c = getchar()) != '\n');

            printf("Invalid input\n");  
        } 
    }

    if (set_effect(controller, params, effect_ids[effect_index]) == ERR_OK) {
        printf("Effect set\n");
    } else {
        printf("Invalid effect parameters\n");
    }

    free(params);

}

/**
 * Prompt the user to configure a parameter
 */
int configure_parameter(uint8_t *params, uint16_t *param_ptr, uint8_t param_type) {
    switch (param_type) {
        case PARAM_TYPE_UINT8:
            int64_t value_u8;
            printf("Enter value (unsigned 8-bit): ");
            
            if (scanf("%ld", &value_u8) != 1 || value_u8 < U8_MIN || value_u8 > U8_MAX) {
                return 0;
            }

            set_u8(params, param_ptr, value_u8);
            break;
        case PARAM_TYPE_UINT32:
            int64_t value_u32;
            printf("Enter value (unsigned 32-bit): ");
           
            if (scanf("%ld", &value_u32) != 1 || value_u32 < U32_MIN || value_u32 > U32_MAX) {
                return 0;
            }

            set_u32(params, param_ptr, value_u32);
            break;
        case PARAM_TYPE_INT8:
            int64_t value_i8;
            printf("Enter value (signed 8-bit): ");
            
            if (scanf("%ld", &value_i8) != 1 || value_i8 < INT8_MIN || value_i8 > INT8_MAX) {
                return 0;
            }

            set_i8(params, param_ptr, value_i8);
            break;
        case PARAM_TYPE_INT32:
            int64_t value_i32;
            printf("Enter value (signed 32-bit): ");
            
            if (scanf("%ld", &value_i32) != 1 || value_i32 < INT32_MIN || value_i32 > INT32_MAX) {
                return 0;
            }

            set_i32(params, param_ptr, value_i32);
            break;
        case PARAM_TYPE_FLOAT:
            float value_float;
            printf("Enter value (float): ");
            
            if (scanf("%f", &value_float) != 1) {
                return 0;
            }

            set_float(params, param_ptr, value_float);
            break;
        case PARAM_TYPE_COLOR:
            RGBColor color;
            printf("Enter r (0-255): ");
            
            int64_t value_color;

            if (scanf("%ld", &value_color) != 1 || value_color < U8_MIN || value_color > U8_MAX) {
                return 0;
            }

            color.r = value_color;

            printf("Enter g (0-255): ");
            
            if (scanf("%ld", &value_color) != 1 || value_color < U8_MIN || value_color > U8_MAX) {
                return 0;
            }

            color.g = value_color;

            printf("Enter b (0-255): ");
            
            if (scanf("%ld", &value_color) != 1 || value_color < U8_MIN || value_color > U8_MAX) {
                return 0;
            }

            color.b = value_color;

            set_color(params, param_ptr, color);
            break;
        case PARAM_TYPE_BOOLEAN:
            uint8_t value_bool;
            printf("Enter boolean (0 or 1): ");

            if (scanf("%hhd", &value_bool) != 1 || (value_bool != 0 && value_bool != 1)) {
                return 0;
            }

            set_bool(params, param_ptr, value_bool);
            break;
    }

    return 1;
}

/**
 * Multiply two 4x4 matrices
 * Matrices are stored in column-major order
 */
void multiply(float *a, float *b, float *result) {
    for (int col = 0; col < 4; col++) {
        for (int row = 0; row < 4; row++) {
            result[col * 4 + row] = 0;

            for (int i = 0; i < 4; i++) {
                result[col * 4 + row] += a[i * 4 + row] * b[col * 4 + i];
            }
        }
    }
}

/**
 * Create a perspective projection matrix
 * Matrix is stored in column-major order
 */
void create_projection(float *matrix) {
    float aspect = (float)WIDTH / (float)HEIGHT;
    float tanHalfFov = tan(FOV / 2.0f);

    matrix[0] = 1.0f / (aspect * tanHalfFov);
    matrix[1] = 0.0f;
    matrix[2] = 0.0f;
    matrix[3] = 0.0f;

    matrix[4] = 0.0f;
    matrix[5] = 1.0f / tanHalfFov;
    matrix[6] = 0.0f;
    matrix[7] = 0.0f;

    matrix[8] = 0.0f;
    matrix[9] = 0.0f;
    matrix[10] = (Z_FAR + Z_NEAR) / (Z_NEAR - Z_FAR);
    matrix[11] = -1.0f;

    matrix[12] = 0.0f;
    matrix[13] = 0.0f;
    matrix[14] = 2 * Z_FAR * Z_NEAR / (Z_NEAR - Z_FAR);
    matrix[15] = 0.0f;
}

/**
 * Create a rotation matrix around the x-axis
 * Matrix is stored in column-major order
 */
void create_rx(float *matrix, float rx) {
    matrix[0] = 1.0f;
    matrix[1] = 0.0f;
    matrix[2] = 0.0f;
    matrix[3] = 0.0f;

    matrix[4] = 0.0f;
    matrix[5] = cos(rx);
    matrix[6] = -sin(rx);
    matrix[7] = 0.0f;

    matrix[8] = 0.0f;
    matrix[9] = sin(rx);
    matrix[10] = cos(rx);
    matrix[11] = 0.0f;

    matrix[12] = 0.0f;
    matrix[13] = 0.0f;
    matrix[14] = 0.0f;
    matrix[15] = 1.0f;
}

/**
 * Create a rotation matrix around the y-axis
 * Matrix is stored in column-major order
 */
void create_ry(float *matrix, float ry) {
    matrix[0] = cos(ry);
    matrix[1] = 0.0f;
    matrix[2] = sin(ry);
    matrix[3] = 0.0f;

    matrix[4] = 0.0f;
    matrix[5] = 1.0f;
    matrix[6] = 0.0f;
    matrix[7] = 0.0f;

    matrix[8] = -sin(ry);
    matrix[9] = 0.0f;
    matrix[10] = cos(ry);
    matrix[11] = 0.0f;

    matrix[12] = 0.0f;
    matrix[13] = 0.0f;
    matrix[14] = 0.0f;
    matrix[15] = 1.0f;
}

/**
 * Create a rotation matrix around the z-axis
 * Matrix is stored in column-major order
 */
void create_rz(float *matrix, float rz) {
    matrix[0] = cos(rz);
    matrix[1] = -sin(rz);
    matrix[2] = 0.0f;
    matrix[3] = 0.0f;

    matrix[4] = sin(rz);
    matrix[5] = cos(rz);
    matrix[6] = 0.0f;
    matrix[7] = 0.0f;

    matrix[8] = 0.0f;
    matrix[9] = 0.0f;
    matrix[10] = 1.0f;
    matrix[11] = 0.0f;

    matrix[12] = 0.0f;
    matrix[13] = 0.0f;
    matrix[14] = 0.0f;
    matrix[15] = 1.0f;
}

/**
 * Create a translation matrix
 * Matrix is stored in column-major order
 */
void create_translate(float *matrix, float tx, float ty, float tz) {
    matrix[0] = 1.0f;
    matrix[1] = 0.0f;
    matrix[2] = 0.0f;
    matrix[3] = 0.0f;

    matrix[4] = 0.0f;
    matrix[5] = 1.0f;
    matrix[6] = 0.0f;
    matrix[7] = 0.0f;

    matrix[8] = 0.0f;
    matrix[9] = 0.0f;
    matrix[10] = 1.0f;
    matrix[11] = 0.0f;

    matrix[12] = tx;
    matrix[13] = ty;
    matrix[14] = tz;
    matrix[15] = 1.0f;
}

/**
 * Create a view matrix from rotation and translation values
 * Rotation order is z, y, x
 * Matrix is stored in column-major order
 */
void create_view(float *matrix, float rx, float ry, float rz, float tx, float ty, float tz) {
    float rx_matrix[16];
    create_rx(rx_matrix, rx);

    float ry_matrix[16];
    create_ry(ry_matrix, ry);

    float rz_matrix[16];
    create_rz(rz_matrix, rz);

    float translate_matrix[16];
    create_translate(translate_matrix, tx, ty, tz);

    float temp[16];

    multiply(translate_matrix, rx_matrix, temp);
    multiply(temp, ry_matrix, matrix);
    multiply(matrix, rz_matrix, temp);

    memcpy(matrix, temp, sizeof(temp));
}

/**
 * Create a shader program from a vertex and fragment shader
 */
int create_shader_program(const char *vertex_shader_path, const char *fragment_shader_path, uint32_t *shader_program) {
    uint32_t vertex_shader;
    if (!create_shader(vertex_shader_path, GL_VERTEX_SHADER, &vertex_shader)) {
        printf("Failed to compile vertex shader\n");
        return 0;
    }

    uint32_t fragment_shader;
    if (!create_shader(fragment_shader_path, GL_FRAGMENT_SHADER, &fragment_shader)) {
        printf("Failed to compile fragment shader\n");
        return 0;
    }

    *shader_program = glCreateProgram();

    glAttachShader(*shader_program, vertex_shader);
    glAttachShader(*shader_program, fragment_shader);

    glLinkProgram(*shader_program);

    int success;
    char infoLog[512];

    glGetProgramiv(*shader_program, GL_LINK_STATUS, &success);

    if (!success) {
        glGetProgramInfoLog(*shader_program, 512, NULL, infoLog);
        printf("Shader program linking failed\n%s\n", infoLog);
    }

    glDeleteShader(vertex_shader);
    glDeleteShader(fragment_shader);

    return success;
}

/**
 * Create a shader from a source file
 */
int create_shader(const char *source_path, uint32_t type, uint32_t *shader) {
    *shader = glCreateShader(type);

    char *source;

    FILE *file = fopen(source_path, "r");

    if (!file) {
        printf("Failed to open shader file %s\n", source_path);
        return 0;
    }

    fseek(file, 0, SEEK_END);
    long length = ftell(file);
    rewind(file);

    source = (char *)malloc(length + 1);

    if (fread(source, 1, length, file) != length) {
        printf("Failed to read shader file %s\n", source_path);
        return 0;
    }

    fclose(file);

    source[length] = '\0';

    glShaderSource(*shader, 1, &source, NULL);
    glCompileShader(*shader);

    int success;    
    char infoLog[512];

    glGetShaderiv(*shader, GL_COMPILE_STATUS, &success);

    if (!success) {
        glGetShaderInfoLog(*shader, 512, NULL, infoLog);
        printf("Shader compilation failed for %s\n%s\n", source_path, infoLog);
    }

    return success;
}
