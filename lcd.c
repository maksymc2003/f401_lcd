#include "lcd.h"

#include <string.h>

static lcd_ring_buf_t lcd_ring_buf;

static lcd_fsm_state_t lcd_fsm_state;

static bool lcd_busy;

static uint32_t lcd_last_micros;
static uint32_t lcd_last_millis;


/* Platform Configuration */
#include "us_utils.h"

static void _lcd_delay_ms(uint32_t ms)
{
    HAL_Delay(ms);
}

static void _lcd_delay_us(uint32_t us)
{
    us_delay(us);
}

static uint32_t _lcd_get_ms_tick(void)
{
    return HAL_GetTick();
}

static uint32_t _lcd_get_us_tick(void)
{
    return us_get_micros();
}

static inline void _lcd_en_set(void)
{
    LCD_E_PORT->BSRR = LCD_E_PIN;
}

static inline void _lcd_en_clear(void)
{
    LCD_E_PORT->BSRR = (uint32_t)LCD_E_PIN << 16U;
}

static inline void _lcd_rs_set(void)
{
    LCD_RS_PORT->BSRR = LCD_RS_PIN;
}

static inline void _lcd_rs_clear(void)
{
    LCD_RS_PORT->BSRR = (uint32_t)LCD_RS_PIN << 16U;
}

static inline void _lcd_rw_set(void)
{
    LCD_RW_PORT->BSRR = LCD_RW_PIN;
}

static inline void _lcd_rw_clear(void)
{
    LCD_RW_PORT->BSRR = (uint32_t)LCD_RW_PIN << 16U;
}

static void _lcd_write_4(uint8_t data)
{
    if (data & 0x01) LCD_D4_PORT->BSRR = LCD_D4_PIN; else LCD_D4_PORT->BSRR = (uint32_t)LCD_D4_PIN << 16U;
    if (data & 0x02) LCD_D5_PORT->BSRR = LCD_D5_PIN; else LCD_D5_PORT->BSRR = (uint32_t)LCD_D5_PIN << 16U;
    if (data & 0x04) LCD_D6_PORT->BSRR = LCD_D6_PIN; else LCD_D6_PORT->BSRR = (uint32_t)LCD_D6_PIN << 16U;
    if (data & 0x08) LCD_D7_PORT->BSRR = LCD_D7_PIN; else LCD_D7_PORT->BSRR = (uint32_t)LCD_D7_PIN << 16U;
}
/* ---------------------- */

static void lcd_send_byte(uint8_t data)
{

    _lcd_write_4(data >> 4);
    _lcd_en_set();
    _lcd_delay_us(1);
    _lcd_en_clear();

    _lcd_write_4(data & 0x0F);
    _lcd_en_set();
    _lcd_delay_us(1);
    _lcd_en_clear();
}

static void lcd_send_cmd(uint8_t cmd)
{
    _lcd_rs_clear();
    _lcd_rw_clear();
    lcd_send_byte(cmd);
}

static void lcd_send_data(uint8_t data)
{
    _lcd_rs_set();
    _lcd_rw_clear();
    lcd_send_byte(data);
}

static bool lcd_ring_buf_write(uint8_t *data, uint8_t len)
{
    uint8_t current_head = lcd_ring_buf.head;

    for (uint8_t i = 0; i < len; i++) 
    {
        lcd_ring_buf.buf[lcd_ring_buf.head] = data[i];
        lcd_ring_buf.head = (lcd_ring_buf.head + 1) % LCD_BUFFER_SIZE;
        
        if (lcd_ring_buf.head == lcd_ring_buf.tail) 
        {
            // Buffer overflow, reset head to previous position and return false
            lcd_ring_buf.head = current_head;
            return false;
        }
    }

    lcd_busy = true;
    return true;
}

static bool lcd_ring_buf_read(uint8_t *data, uint8_t len)
{
    for (uint8_t i = 0; i < len; i++) 
    {
        if (lcd_ring_buf.tail == lcd_ring_buf.head) 
        {
            return false;
        }

        data[i] = lcd_ring_buf.buf[lcd_ring_buf.tail];
        lcd_ring_buf.tail = (lcd_ring_buf.tail + 1) % LCD_BUFFER_SIZE;
    }

    return true;
}

/* Blocking Functions */
void lcd_init(void)
{
    _lcd_delay_ms(40);

    _lcd_rw_clear();
    _lcd_rs_clear();


    _lcd_write_4(0x03);
    _lcd_en_set();
    _lcd_delay_us(1);
    _lcd_en_clear();
    _lcd_delay_ms(5);

    _lcd_write_4(0x03);
    _lcd_en_set();
    _lcd_delay_us(1);
    _lcd_en_clear();
    _lcd_delay_us(150);

    _lcd_write_4(0x03);
    _lcd_en_set();
    _lcd_delay_us(1);
    _lcd_en_clear();
    _lcd_delay_us(150);

    _lcd_write_4(0x02);
    _lcd_en_set();
    _lcd_delay_us(1);
    _lcd_en_clear();
    _lcd_delay_us(150);

    // Function set: 4-bit mode, 2 lines, 5x7 font
    lcd_send_cmd(LCDC_FUNC | LCDC_FUNC4B | LCDC_FUNC2L | LCDC_FUNC5x7);
    _lcd_delay_us(LCD_SEND_DATA_DELAY_US);

    // Display on, cursor off, blink off
    lcd_send_cmd(LCDC_ONOFF | LCDC_DISPLAYON);
    _lcd_delay_us(LCD_SEND_DATA_DELAY_US);

    // Clear display
    lcd_send_cmd(LCDC_CLS);

    _lcd_delay_ms(5);
}

void lcd_clear(void)
{
    lcd_send_cmd(LCDC_CLS);
    _lcd_delay_ms(5);
}

void lcd_set_cursor(uint8_t x, uint8_t y)
{
    uint8_t addr = 0;

    switch (y) 
    {
        case 0: addr = LCD_LINE0; break;
        case 1: addr = LCD_LINE1; break;
        case 2: addr = LCD_LINE2; break;
        case 3: addr = LCD_LINE3; break;
        default: return;
    }
    addr += x;

    lcd_send_cmd(LCDC_SET_DDRAM | addr);
}

void lcd_write_char(char c)
{
    lcd_send_data((uint8_t)c);
}

void lcd_write_string(const char* str)
{
    while (*str) 
    {
        lcd_write_char(*str++);
        _lcd_delay_us(LCD_SEND_DATA_DELAY_US);
    }
}

void lcd_create_character(uint8_t idx, uint8_t *character_data)
{
	lcd_send_cmd(0x40 + (idx * 8));
    _lcd_delay_us(LCD_SEND_DATA_DELAY_US);

	for(uint8_t i=0; i<8; i++)
	{
		lcd_send_data(character_data[i]);
        _lcd_delay_us(LCD_SEND_DATA_DELAY_US);
	}
}


/* Non-blocking Functions */

bool lcd_nb_display(const char *str)
{
    return lcd_ring_buf_write((uint8_t *)str, strlen(str));
}

bool lcd_nb_clear(void)
{
    uint8_t cmd = '\r';
    return lcd_ring_buf_write(&cmd, 1);
}

bool lcd_nb_set_cursor(uint8_t x, uint8_t y)
{
    uint8_t data[2] = {'\n', ((x & 0b111111) << 2) | (y & 0b11)};
    return lcd_ring_buf_write(data, 2);
}

bool lcd_check_busy(void)
{
    return lcd_busy;
}

void lcd_process(void)
{

    uint8_t data_byte;

    switch (lcd_fsm_state)
    {
    case LCD_FSM_STATE_IDLE:

        if(lcd_ring_buf_read(&data_byte, 1) == true)
        {
            // Return means clear display
            if(data_byte == '\r')
            {
                lcd_send_cmd(LCDC_CLS);
                lcd_last_millis = _lcd_get_ms_tick();
                lcd_fsm_state = LCD_FSM_STATE_CLS_DELAY;
            }
            // New line means change of position
            else if(data_byte == '\n')
            {
                uint8_t pos_byte;

                if(lcd_ring_buf_read(&pos_byte, 1) == true)
                {
                    uint8_t cursor_x = (pos_byte >> 2) & 0b111111;
                    uint8_t cursor_y = pos_byte & 0b11;

                    lcd_set_cursor(cursor_x, cursor_y);
                    lcd_last_micros = _lcd_get_us_tick();
                    lcd_fsm_state = LCD_FSM_STATE_CURSOR_UPDATE_DELAY;

                }
                else
                {
                    break;
                }
            }
            else
            {
                lcd_send_data(data_byte);
                lcd_last_micros = _lcd_get_us_tick();
                lcd_fsm_state = LCD_FSM_STATE_SEND_BYTE;
            }
        }
        else
        {
            lcd_busy = false;
        }

        break;

    case LCD_FSM_STATE_SEND_BYTE:
        
        if(_lcd_get_us_tick() - lcd_last_micros >= LCD_SEND_DATA_DELAY_US)
        {
            lcd_fsm_state = LCD_FSM_STATE_IDLE;
        }
        break;

    case LCD_FSM_STATE_CLS_DELAY:
        
        if(_lcd_get_ms_tick() - lcd_last_millis >= 5)
        {
            lcd_fsm_state = LCD_FSM_STATE_IDLE;
        }

        break;

    case LCD_FSM_STATE_CURSOR_UPDATE_DELAY:

        if(_lcd_get_us_tick() - lcd_last_micros >= LCD_SEND_DATA_DELAY_US)
        {
            lcd_fsm_state = LCD_FSM_STATE_IDLE;
        }

        break;
    
    default:
        lcd_fsm_state = LCD_FSM_STATE_IDLE;
        break;
    }

}