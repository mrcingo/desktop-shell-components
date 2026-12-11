#ifndef PIXEL_BOX_DOWNSCALING_H
#define PIXEL_BOX_DOWNSCALING_H

#include <stddef.h>
#include <stdint.h>

#include <glib.h>

/** Shrinks an image of 4-byte pixels with a box filter.
 *
 * Every block of source pixels that maps onto one target pixel is averaged.
 * Each byte is averaged on its own, so the result is correct for any channel
 * order and for premultiplied alpha, and keeps the source's pixel format.
 *
 * One pass reads the source row by row, so a large window capture costs a
 * single sequential sweep through memory.
 */
enum {
    PIXEL_BOX_BYTES_PER_PIXEL = 4,
};

struct pixel_box_image {
    const uint8_t *pixels;
    uint32_t       width;
    uint32_t       height;
    size_t         row_stride; // bytes from one row to the next
};

/** Finds the largest size that fits in maximum_width x maximum_height and keeps the aspect ratio.
 *
 * The size is never upscaled.
 *
 * \param source_width   the image's width
 * \param source_height  the image's height
 * \param maximum_width  the largest width allowed
 * \param maximum_height the largest height allowed
 * \param fitted_width   receives the fitted width
 * \param fitted_height  receives the fitted height
 */
void pixel_box_fit_size(
    uint32_t  source_width,
    uint32_t  source_height,
    uint32_t  maximum_width,
    uint32_t  maximum_height,
    uint32_t *fitted_width,
    uint32_t *fitted_height
);

/** Shrinks source to the target size.
 *
 * \param source        the image to shrink
 * \param target_width  the width of the result
 * \param target_height the height of the result
 * \return target_width * target_height pixels, rows packed without padding
 */
GBytes *pixel_box_downscale(const struct pixel_box_image *source, uint32_t target_width, uint32_t target_height);

#endif
