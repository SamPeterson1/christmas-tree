CFLAGS = -std=c99 -O2
LDFLAGS = -lglfw -ldl -lm -lpthread -lX11 -lXxf86vm -lXrandr -lXi

C_SOURCES = \
	main.c \
	glad.c \
	../color.c \
	../led_controller.c \
	../effect_controller.c \
	../params.c \
	../pwm.c \
	../gpio.c \
	../util.c \
	../uart.c \
	../systick.c \
	../ring_buffer.c \
	../rcc.c \
	../effects/off.c \
	../effects/rainbow.c \
	../effects/set_color.c \
	../effects/set_led.c \
	../effects/sweep.c \

C_INCLUDES = \
	-I../../Inc/ \
	-I../../CMSIS/Device/ST/STM32F4xx/Include \
	-I../../CMSIS/Include/ \

all:
	gcc $(CFLAGS) $(C_INCLUDES) -o visualizer ${C_SOURCES} $(LDFLAGS)