#pragma once

#include <stdint.h>
#include <stdbool.h>

/* Platform Configuration */
#include "main.h"

#define LCD_WIDTH 16
#define LCD_HEIGHT 2

#define LCD_BUFFER_SIZE (2 * ((LCD_WIDTH * LCD_HEIGHT) + 1))

#define LCD_SEND_DATA_DELAY_US 50

#define LCD_RS_PORT GPIOA
#define LCD_RS_PIN LCD_RS_Pin

#define LCD_RW_PORT GPIOA
#define LCD_RW_PIN LCD_RW_Pin

#define LCD_E_PORT GPIOA
#define LCD_E_PIN LCD_E_Pin

#define LCD_D4_PORT GPIOA
#define LCD_D4_PIN LCD_D4_Pin

#define LCD_D5_PORT GPIOA
#define LCD_D5_PIN LCD_D5_Pin

#define LCD_D6_PORT GPIOA
#define LCD_D6_PIN LCD_D6_Pin

#define LCD_D7_PORT GPIOA
#define LCD_D7_PIN LCD_D7_Pin
/* ---------------------- */

// LCD COMMANDS
#define LCDC_CLS					0x01
#define LCDC_HOME					0x02
#define LCDC_ENTRY					0x04
#define LCDC_ENTRYR					0x02
#define LCDC_ENTRYL					0
#define LCDC_MOVE					0x01
#define LCDC_ONOFF					0x08
#define LCDC_DISPLAYON				0x04
#define LCDC_CURSORON				0x02
#define LCDC_CURSOROFF				0
#define LCDC_BLINKON				0x01
#define LCDC_SHIFT					0x10
#define LCDC_SHIFTDISP				0x08
#define LCDC_SHIFTR					0x04
#define LCDC_SHIFTL					0
#define LCDC_FUNC					0x20
#define LCDC_FUNC8B					0x10
#define LCDC_FUNC4B					0
#define LCDC_FUNC2L					0x08
#define LCDC_FUNC1L					0
#define LCDC_FUNC5x10				0x04
#define LCDC_FUNC5x7				0
#define LCDC_SET_CGRAM				0x40
#define LCDC_SET_DDRAM				0x80

// LCD DDRAM ADDRESSES
#define LCD_LINE0 0x00		
#define LCD_LINE1 0x40		
#define LCD_LINE2 0x10  	
#define LCD_LINE3 0x50

typedef struct
{
    uint8_t buf[LCD_BUFFER_SIZE];
    uint8_t head;
    uint8_t tail;

}lcd_ring_buf_t;

typedef enum
{
    LCD_FSM_STATE_IDLE = 0,
    LCD_FSM_STATE_SEND_BYTE,
    LCD_FSM_STATE_CLS_DELAY,
    LCD_FSM_STATE_CURSOR_UPDATE_DELAY
}lcd_fsm_state_t;



void lcd_init(void);
void lcd_clear(void);
void lcd_set_cursor(uint8_t x, uint8_t y);
void lcd_write_char(char c);
void lcd_write_string(const char* str);

bool lcd_nb_display(const char *str);
bool lcd_nb_clear(void);
bool lcd_nb_set_cursor(uint8_t x, uint8_t y);
bool lcd_check_busy(void);
void lcd_process(void);