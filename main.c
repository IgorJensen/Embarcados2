/** ***************************************************************************
 * @file    main.c
 * @brief   Demo com controle de áudio por botão e status no LCD (estilo original)
 * @version 2.0 - Lógica corrigida e mais robusta
 ******************************************************************************/

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>

#include "em_device.h"
#include "led.h"
#include "lcd.h"
#include "pwm.h"
#include "clock_efm32gg2.h"
#include "1.c" 

#include "gpio.h" 

#define DELAYVAL 100

// --- Declarações Globais ---
static const uint32_t SAMPLE_RATE = 44100;
static const uint32_t SYSTEM_CLOCK = 48000000;

static int g_play_status = 0; 
static volatile uint32_t g_debounce_delay = 0;
static const uint32_t DEBOUNCE_TIME = 100000; 

static const uint32_t LED_PWM_FREQ = 1000;

extern const uint16_t r[];

#define BUTTON_PORT GPIOC
#define BUTTON_PIN_MASK (1 << 6)

// Strings para o LCD
static char *on_string = "LIGADO";
static char *off_string = "DESLIGADO";

// --- Funções de Configuração ---

void Delay(uint32_t delay) {
    volatile uint32_t counter;
    for (int i = 0; i < delay; i++) {
        counter = 5000;
        while (counter) counter--;
    }
}

void setup_led_pwm(void) {
    PWM_Init(TIMER1, PWM_LOC0, PWM_PARAMS_CH0_ENABLEPIN);
    uint32_t top_value = SYSTEM_CLOCK / LED_PWM_FREQ;
    PWM_ConfigTimer(TIMER1, 0, top_value);
    PWM_Write(TIMER1, 0, 0);
    PWM_Start(TIMER1);
}

void setup_audio_player(void) {
    PWM_Init(TIMER2, PWM_LOC1, PWM_PARAMS_CH2_ENABLEPIN);
    uint32_t top_value = SYSTEM_CLOCK / SAMPLE_RATE;
    if (top_value == 0) top_value = 1;
    PWM_ConfigTimer(TIMER2, 1, top_value);
    PWM_Write(TIMER2, 2, 32768);
    PWM_Start(TIMER2);
}

void animate_lcd_text(char *text) {
    char *s = text;
    int pos = 1;
    LCD_ClearAll();
    while (*s != '\0') {
        LCD_WriteChar(*s, pos++);
        s++;
        Delay(10); // Pequeno atraso para a animação
    }
}

// --- Função Principal ---
int main(void) {
    (void)SystemCoreClockSet(CLOCK_HFXO, 1, 1);

    LED_Init(LED1 | LED2);
    LCD_Init();

    GPIO_Init(BUTTON_PORT, BUTTON_PIN_MASK, 0);

    setup_led_pwm();
    setup_audio_player();

    // Exibe a mensagem inicial "DESLIGADO"
    LCD_ClearAll();
    LCD_WriteString("DESLIGADO");
    Delay(DELAYVAL);

    while (1) {
        if (!(GPIO_ReadPins(BUTTON_PORT) & BUTTON_PIN_MASK)) {
            if (g_debounce_delay == 0) {
                g_play_status = !g_play_status;
                g_debounce_delay = DEBOUNCE_TIME;
            }
        }
        if (g_debounce_delay > 0) {
            g_debounce_delay--;
        }
        
        if (g_play_status == 1) {
            LCD_ClearAll();
            LCD_WriteString("LIGADO");
            for (uint32_t i = 0; i < r_SIZE; i++) {
                uint16_t audio_pwm_value = r[i];
                PWM_Write(TIMER2, 2, audio_pwm_value);

                int16_t sample_amplitude = (int16_t)audio_pwm_value - 32768;
                uint16_t led_duty_cycle = abs(sample_amplitude);
                PWM_Write(TIMER1, 0, led_duty_cycle);

                if (!(GPIO_ReadPins(BUTTON_PORT) & BUTTON_PIN_MASK)) {
                    if (g_debounce_delay == 0) {
                         g_play_status = 0; 
                         g_debounce_delay = DEBOUNCE_TIME;
                    }
                }
                if (g_play_status == 0) break;
            }
        } else {
            LCD_ClearAll();
            LCD_WriteString("DESLIGADO");
            PWM_Write(TIMER2, 2, 32768);
            PWM_Write(TIMER1, 0, 0);
        }
    }

    return 0;
}