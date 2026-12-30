#include <stddef.h>
#include <stdint.h>
#include "graphics.h"

#define MULTIBOOT_BOOTLOADER_MAGIC 0x2BADB002u
#define MULTIBOOT_INFO_FRAMEBUFFER (1u << 12)

struct multiboot_info_v1 {
    uint32_t flags;
    uint32_t mem_lower, mem_upper, boot_device, cmdline;
    uint32_t mods_count, mods_addr;
    uint8_t syms[16];
    uint32_t mmap_length, mmap_addr, drives_length, drives_addr;
    uint32_t config_table, boot_loader_name, apm_table;
    uint32_t vbe_control_info, vbe_mode_info;
    uint16_t vbe_mode, vbe_interface_seg, vbe_interface_off, vbe_interface_len;
    uint64_t framebuffer_addr;
    uint32_t framebuffer_pitch, framebuffer_width, framebuffer_height;
    uint8_t framebuffer_bpp, framebuffer_type;
    uint8_t padding[2];
    uint8_t color_info[6];
} __attribute__((packed));

struct channel_info { uint8_t position, size; };
static volatile uint8_t *framebuffer;
static uint32_t fb_width, fb_height, fb_pitch;
static uint8_t fb_bpp;
static struct channel_info red, green, blue;

int graphics_is_available(void) { return framebuffer != 0; }
uint32_t graphics_width(void) { return fb_width; }
uint32_t graphics_height(void) { return fb_height; }

int graphics_init(uint32_t info_address) {
    if (info_address == 0) return 0;
    const struct multiboot_info_v1 *info =
        (const struct multiboot_info_v1 *)info_address;
    if (!(info->flags & MULTIBOOT_INFO_FRAMEBUFFER) ||
        info->framebuffer_addr >> 32 || info->framebuffer_type != 1 ||
        (info->framebuffer_bpp != 24 && info->framebuffer_bpp != 32))
        return 0;

    fb_width = info->framebuffer_width;
    fb_height = info->framebuffer_height;
    fb_pitch = info->framebuffer_pitch;
    fb_bpp = info->framebuffer_bpp;
    red.position = info->color_info[0]; red.size = info->color_info[1];
    green.position = info->color_info[2]; green.size = info->color_info[3];
    blue.position = info->color_info[4]; blue.size = info->color_info[5];
    if (fb_width < 640 || fb_height < 600 ||
        fb_pitch < fb_width * (fb_bpp / 8) ||
        !red.size || !green.size || !blue.size)
        return 0;

    framebuffer = (volatile uint8_t *)(uintptr_t)(uint32_t)info->framebuffer_addr;
    return 1;
}

static uint32_t pack_channel(uint8_t value, struct channel_info channel) {
    uint32_t max = (1u << channel.size) - 1u;
    return ((uint32_t)value * max / 255u) << channel.position;
}

static void put_pixel(uint32_t x, uint32_t y, uint32_t rgb) {
    if (!framebuffer || x >= fb_width || y >= fb_height) return;
    uint32_t pixel = pack_channel((uint8_t)(rgb >> 16), red) |
                     pack_channel((uint8_t)(rgb >> 8), green) |
                     pack_channel((uint8_t)rgb, blue);
    volatile uint8_t *dest = framebuffer + y * fb_pitch + x * (fb_bpp / 8);
    for (uint8_t i = 0; i < fb_bpp / 8; ++i)
        dest[i] = (uint8_t)(pixel >> (i * 8));
}

void graphics_fill_rect(uint32_t x, uint32_t y, uint32_t width,
                        uint32_t height, uint32_t rgb) {
    if (x >= fb_width || y >= fb_height) return;
    if (width > fb_width - x) width = fb_width - x;
    if (height > fb_height - y) height = fb_height - y;
    for (uint32_t row = 0; row < height; ++row)
        for (uint32_t col = 0; col < width; ++col)
            put_pixel(x + col, y + row, rgb);
}

void graphics_clear(uint32_t rgb) {
    graphics_fill_rect(0, 0, fb_width, fb_height, rgb);
}

/* Five by seven bitmap glyphs for letters and digits. Lowercase uses capitals. */
static const uint8_t alpha_font[36][7] = {
    {14,17,17,31,17,17,17}, {30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14}, {30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31}, {31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15}, {17,17,17,31,17,17,17},
    {31,4,4,4,4,4,31}, {7,2,2,2,18,18,12},
    {17,18,20,24,20,18,17}, {16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17}, {17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14}, {30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13}, {30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30}, {31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14}, {17,17,17,17,17,10,4},
    {17,17,17,21,21,21,10}, {17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4}, {31,1,2,4,8,16,31},
    {14,17,19,21,25,17,14}, {4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31}, {30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2}, {31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14}, {31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14}, {14,17,17,15,1,1,14},
};

static void glyph_rows(char c, uint8_t rows[7]) {
    if (c >= 'a' && c <= 'z') c = (char)(c - 'a' + 'A');
    if (c >= 'A' && c <= 'Z') {
        for (uint8_t i = 0; i < 7; ++i) rows[i] = alpha_font[c - 'A'][i];
        return;
    }
    if (c >= '0' && c <= '9') {
        for (uint8_t i = 0; i < 7; ++i) rows[i] = alpha_font[26 + c - '0'][i];
        return;
    }
    for (uint8_t i = 0; i < 7; ++i) rows[i] = 0;
    switch (c) {
    case '.': rows[6] = 4; break;
    case ':': rows[2] = rows[5] = 4; break;
    case '-': rows[3] = 14; break;
    case '_': rows[6] = 31; break;
    case '>': rows[2] = 16; rows[3] = 8; rows[4] = 16; break;
    case '/': rows[0] = 1; rows[1] = 2; rows[2] = 2; rows[3] = 4; rows[4] = 8; rows[5] = 8; rows[6] = 16; break;
    case '!': rows[0] = rows[1] = rows[2] = rows[3] = 4; rows[6] = 4; break;
    case '?': rows[0] = 14; rows[1] = 17; rows[2] = 1; rows[3] = 2; rows[4] = 4; rows[6] = 4; break;
    case '(': rows[0] = 2; rows[1] = 4; rows[2] = 8; rows[3] = 8; rows[4] = 8; rows[5] = 4; rows[6] = 2; break;
    case ')': rows[0] = 8; rows[1] = 4; rows[2] = 2; rows[3] = 2; rows[4] = 2; rows[5] = 4; rows[6] = 8; break;
    case '[': rows[0] = rows[6] = 14; rows[1] = rows[2] = rows[3] = rows[4] = rows[5] = 8; break;
    case ']': rows[0] = rows[6] = 14; rows[1] = rows[2] = rows[3] = rows[4] = rows[5] = 2; break;
    case '=': rows[2] = rows[4] = 14; break;
    case '+': rows[2] = 4; rows[3] = 14; rows[4] = 4; break;
    case '\'': rows[0] = 4; rows[1] = 4; break;
    case '"': rows[0] = rows[1] = 10; break;
    }
}

void graphics_draw_char(uint32_t x, uint32_t y, char c,
                        uint32_t foreground, uint32_t background) {
    uint8_t rows[7];
    glyph_rows(c, rows);
    graphics_fill_rect(x, y, 8, 12, background);
    for (uint32_t row = 0; row < 7; ++row)
        for (uint32_t col = 0; col < 5; ++col)
            if (rows[row] & (1u << (4 - col))) put_pixel(x + col, y + row, foreground);
}

void graphics_draw_text(uint32_t x, uint32_t y, const char *text, uint32_t rgb) {
    for (; *text; ++text, x += 8) graphics_draw_char(x, y, *text, rgb, 0x000000);
}

void graphics_draw_rgb_image(uint32_t x, uint32_t y, uint32_t width,
                             uint32_t height, const uint32_t *pixels) {
    if (!pixels) return;
    for (uint32_t row = 0; row < height; ++row)
        for (uint32_t col = 0; col < width; ++col)
            put_pixel(x + col, y + row, pixels[row * width + col] & 0xFFFFFF);
}

void graphics_scroll_text_up(uint32_t pixel_rows, uint32_t background) {
    if (!framebuffer || pixel_rows == 0 || pixel_rows >= fb_height) return;
    for (uint32_t y = 0; y < fb_height - pixel_rows; ++y) {
        volatile uint8_t *dest = framebuffer + y * fb_pitch;
        volatile uint8_t *src = framebuffer + (y + pixel_rows) * fb_pitch;
        for (uint32_t x = 0; x < fb_pitch; ++x) dest[x] = src[x];
    }
    graphics_fill_rect(0, fb_height - pixel_rows, fb_width, pixel_rows, background);
}

uint32_t graphics_vga_color(uint8_t color) {
    static const uint32_t palette[16] = {
        0x000000, 0x0000AA, 0x00AA00, 0x00AAAA,
        0xAA0000, 0xAA00AA, 0xAA5500, 0xAAAAAA,
        0x555555, 0x5555FF, 0x55FF55, 0x55FFFF,
        0xFF5555, 0xFF55FF, 0xFFFF55, 0xFFFFFF
    };
    return palette[color & 0x0F];
}
