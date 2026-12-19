/**
 * @file    head_oled.c
 * @brief   ST7315 OLED driver (64x48) via software I2C (bit-bang)
 *
 * Hardware: PB6=SCL, PB7=SDA (open-drain GPIO)
 * Display:  ST7315 0.66", 64x48, I2C addr 0x3C (write 0x78)
 * Geometry: 6 pages x 8 rows (SSD1306-style), visible window at column 32
 * Init:     follows vendor example OLED-0.66XL-ST7315-6448-IIC/OLED.c
 * States:   Dying = black screen, Normal = white with black circle
 *
 * Change Logs:
 * Date           Author      Notes
 * 2026-09-27     coder       the first version (wrong init/geometry)
 * 2026-12-20     coder       rewrite init + addressing from vendor example
 */
#include "head_sys.h"

/* --- Pin access macros (open-drain: BSRR/BRR, read via IDR) --- */
#define SCL_HIGH()  (OLED_SCL_PORT->BSRR = (1UL << OLED_SCL_PIN))
#define SCL_LOW()   (OLED_SCL_PORT->BRR  = (1UL << OLED_SCL_PIN))
#define SDA_HIGH()  (OLED_SDA_PORT->BSRR = (1UL << OLED_SDA_PIN))
#define SDA_LOW()   (OLED_SDA_PORT->BRR  = (1UL << OLED_SDA_PIN))
#define SDA_READ()  ((OLED_SDA_PORT->IDR >> OLED_SDA_PIN) & 1U)
#define SCL_READ()  ((OLED_SCL_PORT->IDR >> OLED_SCL_PIN) & 1U)

/* --- I2C timing (soft) --- */
#define I2C_DELAY() Delay_us(1)

/* --- Framebuffer: [page * WIDTH + x], bit = row-in-page (0..7) --- */
static uint8_t s_fb[OLED_BUF_SIZE];

static void set_pixel(int x, int y, uint8_t color);

/* ====== Soft I2C primitives (match vendor example edge order) ====== */

static void i2c_start(void)
{
    SDA_HIGH();
    I2C_DELAY();
    SCL_HIGH();
    I2C_DELAY();
    SDA_LOW();          /* START: SDA fall while SCL high */
    I2C_DELAY();
    SCL_LOW();
}

static void i2c_stop(void)
{
    SDA_LOW();
    I2C_DELAY();
    SCL_HIGH();
    I2C_DELAY();
    SDA_HIGH();         /* STOP: SDA rise while SCL high */
}

/**
 * @brief  Write one byte, return ACK bit (0=ACK, 1=NACK)
 */
static uint8_t i2c_write_byte(uint8_t data)
{
    for (int i = 7; i >= 0; i--) {
        SCL_LOW();
        if (data & (1 << i))
            SDA_HIGH();
        else
            SDA_LOW();
        I2C_DELAY();
        SCL_HIGH();
        I2C_DELAY();
    }
    /* ACK clock: release SDA, sample during SCL high */
    SCL_LOW();
    SDA_HIGH();
    I2C_DELAY();
    SCL_HIGH();
    I2C_DELAY();
    uint8_t nack = SDA_READ();   /* 0 = slave ACK */
    SCL_LOW();
    return nack;
}

/**
 * @brief  One command byte: START + addr(0x78) + 0x00 + cmd + STOP
 */
static void oled_send_cmd(uint8_t cmd)
{
    i2c_start();
    i2c_write_byte(OLED_ADDR << 1); /* 0x78 write */
    i2c_write_byte(0x00);               /* Co=0, D/C#=0 */
    i2c_write_byte(cmd);
    i2c_stop();
}

/**
 * @brief  One data byte: START + addr(0x78) + 0x40 + data + STOP
 */
static void oled_send_data(uint8_t data)
{
    i2c_start();
    i2c_write_byte(OLED_ADDR << 1);
    i2c_write_byte(0x40);               /* Co=0, D/C#=1 */
    i2c_write_byte(data);
    i2c_stop();
}

/**
 * @brief  Probe I2C bus: idle levels + ACK for OLED address
 * @param  report  optional printf-style logger (may be NULL)
 * @retval 0 = ACK received, 1 = NACK, 2 = bus stuck low
 */
int OLED_Probe(void (*log)(const char *fmt, ...))
{
    /* Idle levels after release */
    SDA_HIGH();
    SCL_HIGH();
    Delay_ms(2);
    uint8_t sda = SDA_READ();
    uint8_t scl = SCL_READ();
    if (log)
        log("[OLED] idle SCL=%u SDA=%u\r\n", scl, sda);

    if (scl == 0 || sda == 0) {
        if (log)
            log("[OLED] FAIL: bus stuck low\r\n");
        return 2;
    }

    /* START + address write, check ACK */
    i2c_start();
    uint8_t nack = i2c_write_byte(OLED_ADDR << 1);
    i2c_stop();

    if (log)
        log("[OLED] addr 0x%02X -> %s\r\n",
            (unsigned)(OLED_ADDR << 1),
            nack ? "NACK" : "ACK");

    return nack ? 1 : 0;
}

/**
 * @brief  Set column address window (two cmds, SSD1306-style)
 */
static void oled_set_column(uint8_t col)
{
    oled_send_cmd(0x10 | (col >> 4));  /* high nibble */
    oled_send_cmd(0x00 | (col & 0x0F)); /* low nibble */
}

/**
 * @brief  Set page address (0xB0 + page)
 */
static void oled_set_page(uint8_t page)
{
    oled_send_cmd(0xB0 + page);
}

/* ====== Framebuffer operations ====== */

void OLED_Clear(void)
{
    for (int i = 0; i < OLED_BUF_SIZE; i++)
        s_fb[i] = 0x00;
}

void OLED_FillWhite(void)
{
    for (int i = 0; i < OLED_BUF_SIZE; i++)
        s_fb[i] = 0xFF;
}

void OLED_DrawCircle(int cx, int cy, int r, uint8_t color)
{
    /* Bresenham circle outline + horizontal fill spans */
    int x = r, y = 0, err = 1 - r;
    while (x >= y) {
        set_pixel(cx + x, cy + y, color);
        set_pixel(cx + y, cy + x, color);
        set_pixel(cx - y, cy + x, color);
        set_pixel(cx - x, cy + y, color);
        set_pixel(cx - x, cy - y, color);
        set_pixel(cx - y, cy - x, color);
        set_pixel(cx + y, cy - x, color);
        set_pixel(cx + x, cy - y, color);
        y++;
        if (err < 0) {
            err += 2 * y + 1;
        } else {
            x--;
            err += 2 * (y - x) + 1;
        }
    }
    for (int dy = -r; dy <= r; dy++) {
        int dx = (int)(r * r - dy * dy);
        int w = 0;
        while ((w + 1) * (w + 1) <= dx) w++;
        for (int i = -w; i <= w; i++) {
            set_pixel(cx + i, cy + dy, color);
        }
    }
}

static void set_pixel(int x, int y, uint8_t color)
{
    if (x < 0 || x >= OLED_WIDTH || y < 0 || y >= OLED_HEIGHT)
        return;
    /* SSD1306-style: 8 rows per page */
    int page = y / 8;
    int bit = y % 8;
    int idx = page * OLED_WIDTH + x;
    if (idx >= OLED_BUF_SIZE)
        return;
    if (color)
        s_fb[idx] |= (uint8_t)(1 << bit);
    else
        s_fb[idx] &= (uint8_t)~(1 << bit);
}

void OLED_Flush(void)
{
    /*
     * Vendor LCD_Fill starts each page at column 32 (visible 64px window
     * on a 128-wide controller map). Match that.
     */
    for (int page = 0; page < OLED_PAGES; page++) {
        oled_set_page((uint8_t)page);
        oled_set_column(OLED_COL_OFFSET);
        for (int x = 0; x < OLED_WIDTH; x++) {
            oled_send_data(s_fb[page * OLED_WIDTH + x]);
        }
    }
}

/* ====== Initialization (verbatim from vendor OLED_init) ====== */

void OLED_Init(void)
{
    SCL_HIGH();
    SDA_HIGH();
    Delay_ms(10);

    oled_send_cmd(0xAE); /* display off */
    oled_send_cmd(0x00); /* set lower column address */
    oled_send_cmd(0x12); /* set higher column address */
    oled_send_cmd(0x40); /* set display start line */
    oled_send_cmd(0xB0); /* set page address */
    oled_send_cmd(0x81); /* contract control */
    oled_send_cmd(0xFF); /* 128 */
    oled_send_cmd(0xA1); /* set segment remap */
    oled_send_cmd(0xA6); /* normal / reverse */
    oled_send_cmd(0xA8); /* multiplex ratio */
    oled_send_cmd(0x2F); /* duty = 1/48 */
    oled_send_cmd(0xC8); /* COM scan direction */
    oled_send_cmd(0xD3); /* set display offset */
    oled_send_cmd(0x00);
    oled_send_cmd(0xD5); /* set osc division */
    oled_send_cmd(0x80);
    oled_send_cmd(0xD9); /* set pre-charge period */
    oled_send_cmd(0x21);
    oled_send_cmd(0xDA); /* set COM pins */
    oled_send_cmd(0x12);
    oled_send_cmd(0xDB); /* set vcomh */
    oled_send_cmd(0x40);
    oled_send_cmd(0x8D); /* set charge pump enable */
    oled_send_cmd(0x14);
    oled_send_cmd(0xAF); /* display ON */
    Delay_ms(10);

    OLED_Clear();
    OLED_Flush();
}

/* ====== Eye state control ====== */

void OLED_SetEyeState(eye_state_et state)
{
    switch (state) {
        case EYE_DYING:
            OLED_Clear();
            OLED_Flush();
            break;

        case EYE_NORMAL:
            OLED_FillWhite();
            OLED_DrawCircle(OLED_WIDTH / 2, OLED_HEIGHT / 2, 12, 0);
            OLED_Flush();
            break;

        default:
            OLED_Clear();
            OLED_Flush();
            break;
    }
}
