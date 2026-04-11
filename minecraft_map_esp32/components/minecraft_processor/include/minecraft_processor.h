/**
 * @file minecraft_processor.h
 * @brief Minecraft-style map processor
 * 
 * Implements:
 * - Pixelization (reduce to blocky Minecraft look)
 * - Palette mapping (map colors to Minecraft palette)
 * - Pointer rendering (map marker)
 * - RGB888 to RGB565 conversion
 */

#ifndef MINECRAFT_PROCESSOR_H
#define MINECRAFT_PROCESSOR_H

#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Pixelize an image (make it blocky)
 * 
 * Each block_size x block_size region is averaged to a single color.
 * This modifies the image in-place.
 * 
 * @param image RGB888 image data
 * @param width Image width
 * @param height Image height
 * @param block_size Size of each block (e.g., 8 for 8x8 blocks)
 */
void pixelize_image(uint8_t *image, int width, int height, int block_size);

/**
 * @brief Apply Minecraft color palette to image
 * 
 * Maps each pixel to the nearest color in the Minecraft palette.
 * Modifies the image in-place.
 * 
 * @param image RGB888 image data
 * @param width Image width
 * @param height Image height
 */
void apply_minecraft_palette(uint8_t *image, int width, int height);

/**
 * @brief Render image to framebuffer with cropping and pointer
 * 
 * Converts RGB888 to RGB565, crops to LCD size, and optionally
 * draws the map pointer at center.
 * 
 * @param src_image Source RGB888 image
 * @param src_width Source image width
 * @param src_height Source image height
 * @param crop_x X offset for cropping
 * @param crop_y Y offset for cropping
 * @param dest_fb Destination framebuffer (RGB565)
 * @param dest_width Destination width
 * @param dest_height Destination height
 * @param show_pointer Whether to draw the map pointer
 */
void render_to_framebuffer(
    const uint8_t *src_image,
    int src_width, int src_height,
    int crop_x, int crop_y,
    uint16_t *dest_fb,
    int dest_width, int dest_height,
    bool show_pointer
);

/**
 * @brief Get the Minecraft color palette
 * @param count Output: number of colors in palette
 * @return Pointer to RGB888 palette array
 */
const uint8_t* get_minecraft_palette(int *count);

#endif // MINECRAFT_PROCESSOR_H
