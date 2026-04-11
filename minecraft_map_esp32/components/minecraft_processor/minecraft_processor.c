/**
 * @file minecraft_processor.c
 * @brief Minecraft-style map processor implementation
 * 
 * This is a C port of the Python minecraft_map generator.
 * Optimized for ESP32-S3 with PSRAM.
 */

#include <string.h>
#include <math.h>
#include "minecraft_processor.h"
#include "board_config.h"

// =============================================================================
// Minecraft Color Palette (36 colors from vanilla Minecraft maps)
// =============================================================================

static const uint8_t MINECRAFT_PALETTE[MINECRAFT_PALETTE_SIZE][3] = {
    {127, 178, 56},   // GRASS
    {247, 233, 163},  // SAND
    {199, 199, 199},  // WOOL
    {255, 0, 0},      // FIRE
    {160, 160, 255},  // ICE
    {167, 167, 167},  // METAL
    {0, 124, 0},      // PLANT
    {255, 255, 255},  // SNOW
    {164, 168, 184},  // CLAY
    {151, 109, 77},   // DIRT
    {112, 112, 112},  // STONE
    {64, 64, 255},    // WATER
    {143, 119, 72},   // WOOD
    {255, 252, 245},  // QUARTZ
    {216, 127, 51},   // ORANGE
    {178, 76, 216},   // MAGENTA
    {102, 153, 216},  // LIGHT_BLUE
    {229, 229, 51},   // YELLOW
    {127, 204, 25},   // LIME
    {242, 127, 165},  // PINK
    {76, 76, 76},     // GRAY
    {153, 153, 153},  // LIGHT_GRAY
    {76, 127, 153},   // CYAN
    {127, 63, 178},   // PURPLE
    {51, 76, 178},    // BLUE
    {102, 76, 51},    // BROWN
    {102, 127, 51},   // GREEN
    {153, 51, 51},    // RED
    {25, 25, 25},     // BLACK
    {250, 238, 77},   // GOLD
    {92, 219, 213},   // DIAMOND
    {74, 128, 255},   // LAPIS
    {0, 217, 58},     // EMERALD
    {129, 86, 49},    // PODZOL
    {112, 2, 0},      // NETHER
    {209, 177, 161},  // TERRACOTTA
};

// =============================================================================
// Lookup Table for fast palette mapping
// =============================================================================

// Pre-computed LUT: 32x32x32 RGB -> nearest palette index
// This uses 32KB but makes palette mapping ~10x faster
static uint8_t palette_lut[32][32][32];
static bool lut_initialized = false;

/**
 * @brief Build the color lookup table
 */
static void build_palette_lut(void)
{
    if (lut_initialized) return;
    
    for (int r = 0; r < 32; r++) {
        for (int g = 0; g < 32; g++) {
            for (int b = 0; b < 32; b++) {
                // Expand 5-bit to 8-bit
                int r8 = (r << 3) | (r >> 2);
                int g8 = (g << 3) | (g >> 2);
                int b8 = (b << 3) | (b >> 2);
                
                // Find nearest palette color
                int best_idx = 0;
                int best_dist = INT32_MAX;
                
                for (int i = 0; i < MINECRAFT_PALETTE_SIZE; i++) {
                    int dr = r8 - MINECRAFT_PALETTE[i][0];
                    int dg = g8 - MINECRAFT_PALETTE[i][1];
                    int db = b8 - MINECRAFT_PALETTE[i][2];
                    int dist = dr*dr + dg*dg + db*db;
                    
                    if (dist < best_dist) {
                        best_dist = dist;
                        best_idx = i;
                    }
                }
                
                palette_lut[r][g][b] = best_idx;
            }
        }
    }
    
    lut_initialized = true;
}

/**
 * @brief Find nearest palette color using LUT
 */
static inline void map_to_palette(uint8_t *r, uint8_t *g, uint8_t *b)
{
    // Reduce to 5-bit indices
    int ri = *r >> 3;
    int gi = *g >> 3;
    int bi = *b >> 3;
    
    // Look up in pre-computed table
    int idx = palette_lut[ri][gi][bi];
    
    *r = MINECRAFT_PALETTE[idx][0];
    *g = MINECRAFT_PALETTE[idx][1];
    *b = MINECRAFT_PALETTE[idx][2];
}

// =============================================================================
// Image Processing Functions
// =============================================================================

void pixelize_image(uint8_t *image, int width, int height, int block_size)
{
    int blocks_x = width / block_size;
    int blocks_y = height / block_size;
    
    for (int by = 0; by < blocks_y; by++) {
        for (int bx = 0; bx < blocks_x; bx++) {
            // Calculate average color for this block
            int sum_r = 0, sum_g = 0, sum_b = 0;
            int count = 0;
            
            for (int py = 0; py < block_size; py++) {
                for (int px = 0; px < block_size; px++) {
                    int x = bx * block_size + px;
                    int y = by * block_size + py;
                    int idx = (y * width + x) * 3;
                    
                    sum_r += image[idx + 0];
                    sum_g += image[idx + 1];
                    sum_b += image[idx + 2];
                    count++;
                }
            }
            
            uint8_t avg_r = sum_r / count;
            uint8_t avg_g = sum_g / count;
            uint8_t avg_b = sum_b / count;
            
            // Fill entire block with average color
            for (int py = 0; py < block_size; py++) {
                for (int px = 0; px < block_size; px++) {
                    int x = bx * block_size + px;
                    int y = by * block_size + py;
                    int idx = (y * width + x) * 3;
                    
                    image[idx + 0] = avg_r;
                    image[idx + 1] = avg_g;
                    image[idx + 2] = avg_b;
                }
            }
        }
    }
}

void apply_minecraft_palette(uint8_t *image, int width, int height)
{
    // Build LUT if not done yet
    build_palette_lut();
    
    int total_pixels = width * height;
    
    for (int i = 0; i < total_pixels; i++) {
        int idx = i * 3;
        map_to_palette(&image[idx], &image[idx + 1], &image[idx + 2]);
    }
}

// =============================================================================
// Pointer (Map Marker) Rendering
// =============================================================================

/**
 * @brief Draw the Minecraft-style map pointer
 * 
 * Draws an oval pointer with shadow, black border, and white fill.
 */
static void draw_pointer(uint16_t *fb, int fb_width, int fb_height, int center_x, int center_y)
{
    int pointer_w = 16;
    int pointer_h = 20;
    
    // Draw shadow (offset by 2 pixels)
    for (int y = -pointer_h/2; y <= pointer_h/2; y++) {
        for (int x = -pointer_w/2; x <= pointer_w/2; x++) {
            // Ellipse equation: (x/a)^2 + (y/b)^2 <= 1
            float nx = (float)x / (pointer_w/2);
            float ny = (float)y / (pointer_h/2);
            
            if (nx*nx + ny*ny <= 1.0f) {
                int px = center_x + x + 2;
                int py = center_y + y + 2;
                
                if (px >= 0 && px < fb_width && py >= 0 && py < fb_height) {
                    // Semi-transparent shadow (darken existing pixel)
                    uint16_t existing = fb[py * fb_width + px];
                    uint16_t r = ((existing >> 11) & 0x1F) >> 1;
                    uint16_t g = ((existing >> 5) & 0x3F) >> 1;
                    uint16_t b = (existing & 0x1F) >> 1;
                    fb[py * fb_width + px] = (r << 11) | (g << 5) | b;
                }
            }
        }
    }
    
    // Draw black border
    for (int y = -pointer_h/2; y <= pointer_h/2; y++) {
        for (int x = -pointer_w/2; x <= pointer_w/2; x++) {
            float nx = (float)x / (pointer_w/2);
            float ny = (float)y / (pointer_h/2);
            
            if (nx*nx + ny*ny <= 1.0f) {
                int px = center_x + x;
                int py = center_y + y;
                
                if (px >= 0 && px < fb_width && py >= 0 && py < fb_height) {
                    fb[py * fb_width + px] = 0x0000;  // Black
                }
            }
        }
    }
    
    // Draw white fill (smaller ellipse)
    int inner_w = pointer_w - 4;
    int inner_h = pointer_h - 4;
    
    for (int y = -inner_h/2; y <= inner_h/2; y++) {
        for (int x = -inner_w/2; x <= inner_w/2; x++) {
            float nx = (float)x / (inner_w/2);
            float ny = (float)y / (inner_h/2);
            
            if (nx*nx + ny*ny <= 1.0f) {
                int px = center_x + x;
                int py = center_y + y;
                
                if (px >= 0 && px < fb_width && py >= 0 && py < fb_height) {
                    fb[py * fb_width + px] = 0xFFFF;  // White
                }
            }
        }
    }
    
    // Draw highlight
    int hl_x = center_x - pointer_w/4;
    int hl_y = center_y - pointer_h/4;
    for (int y = 0; y < 3; y++) {
        for (int x = 0; x < 3; x++) {
            int px = hl_x + x;
            int py = hl_y + y;
            if (px >= 0 && px < fb_width && py >= 0 && py < fb_height) {
                // Light gray highlight
                fb[py * fb_width + px] = 0xDEFB;
            }
        }
    }
}

/**
 * @brief Draw a simple border around the map
 */
static void draw_border(uint16_t *fb, int width, int height, int border_width, uint16_t color)
{
    // Top and bottom
    for (int y = 0; y < border_width; y++) {
        for (int x = 0; x < width; x++) {
            fb[y * width + x] = color;
            fb[(height - 1 - y) * width + x] = color;
        }
    }
    
    // Left and right
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < border_width; x++) {
            fb[y * width + x] = color;
            fb[y * width + (width - 1 - x)] = color;
        }
    }
}

// =============================================================================
// Framebuffer Rendering
// =============================================================================

/**
 * @brief Convert RGB888 to RGB565
 */
static inline uint16_t rgb888_to_rgb565(uint8_t r, uint8_t g, uint8_t b)
{
    return ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
}

void render_to_framebuffer(
    const uint8_t *src_image,
    int src_width, int src_height,
    int crop_x, int crop_y,
    uint16_t *dest_fb,
    int dest_width, int dest_height,
    bool show_pointer)
{
    // Convert and crop
    for (int y = 0; y < dest_height; y++) {
        for (int x = 0; x < dest_width; x++) {
            int src_x = crop_x + x;
            int src_y = crop_y + y;
            
            // Bounds check
            if (src_x >= 0 && src_x < src_width && src_y >= 0 && src_y < src_height) {
                int src_idx = (src_y * src_width + src_x) * 3;
                uint8_t r = src_image[src_idx + 0];
                uint8_t g = src_image[src_idx + 1];
                uint8_t b = src_image[src_idx + 2];
                
                dest_fb[y * dest_width + x] = rgb888_to_rgb565(r, g, b);
            } else {
                // Out of bounds - gray
                dest_fb[y * dest_width + x] = 0x8410;
            }
        }
    }
    
    // Draw border (Minecraft map style - brown/wood color)
    // RGB565: Brown ~= (139, 119, 101) = 0x8B75 in 565
    uint16_t border_color = rgb888_to_rgb565(139, 119, 101);
    draw_border(dest_fb, dest_width, dest_height, 4, border_color);
    
    // Draw pointer at center
    if (show_pointer) {
        draw_pointer(dest_fb, dest_width, dest_height, dest_width / 2, dest_height / 2);
    }
}

const uint8_t* get_minecraft_palette(int *count)
{
    if (count) {
        *count = MINECRAFT_PALETTE_SIZE;
    }
    return (const uint8_t*)MINECRAFT_PALETTE;
}
