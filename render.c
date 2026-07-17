#include "sae_internal.h"

#include <stdbool.h>
#include <stdlib.h>

/* Fill every pixel in the output buffer with the background colour,
 * forcing full opacity regardless of the source alpha value */
static void fill_background(sae_pixel *out, size_t total_pixels,
                            sae_pixel background_color) {
    sae_pixel bg = (background_color & 0x00FFFFFF) | 0xFF000000;
    for (size_t i = 0; i < total_pixels; i++) {
        out[i] = bg;
    }
}

/* Compute canvas x position at time t using kinematic formula:
 * x(t) = x0 + vx*t + ax*t^2 / 2 */
static ssize_t position_at_time(ssize_t x0, ssize_t v, ssize_t a, float t) {
    return x0 + (ssize_t)(v * t + (a * t * t) / 2.0f);
}

/* Returns true if the canvas coordinate (cx, cy) is within bounds */
static bool within_canvas(ssize_t cx, ssize_t cy,
                          size_t width, size_t height) {
    if (cx < 0 || cy < 0) {
        return false;
    }
    if ((size_t)cx >= width || (size_t)cy >= height) {
        return false;
    }
    return true;
}

/* Draw a single sprite onto the output buffer at the given position */
static void draw_sprite(sae_pixel *out, const struct sae_scene *canvas,
                        const struct sae_image *sprite,
                        ssize_t draw_x, ssize_t draw_y) {
    for (size_t sy = 0; sy < sprite->height; sy++) {
        for (size_t sx = 0; sx < sprite->width; sx++) {
            ssize_t cx = draw_x + (ssize_t)sx;
            ssize_t cy = draw_y + (ssize_t)sy;

            /* Skip pixels outside canvas bounds */
            if (!within_canvas(cx, cy, canvas->width, canvas->height)) {
                continue;
            }

            sae_pixel pixel = sprite->pixels[sy * sprite->width + sx];

            /* Skip fully transparent pixels */
            if ((pixel >> 24) == 0) {
                continue;
            }

            out[(size_t)cy * canvas->width + (size_t)cx] =
                (pixel & 0x00FFFFFF) | 0xFF000000;
        }
    }
}

void sae_render_frame(const struct sae_scene *canvas, size_t frame,
                            size_t frame_rate, void *buf) {
    if (canvas == NULL || buf == NULL || frame_rate == 0) {
        return;
    }

    sae_pixel *out = buf;

    if (canvas->width != 0 &&
        canvas->height > SIZE_MAX / canvas->width) {
        return;
    }

    size_t total_pixels = canvas->width * canvas->height;

    fill_background(out, total_pixels, canvas->background_color);

    float t = (float)frame / (float)frame_rate; // Time in seconds

    /* Draw placements bottom to top so higher layers overwrite lower ones */
    struct sae_layer *placement = canvas->bottom;
    while (placement != NULL) {
        ssize_t draw_x = position_at_time(
            placement->x, placement->vx, placement->ax, t);
        ssize_t draw_y = position_at_time(
            placement->y, placement->vy, placement->ay, t);

        draw_sprite(out, canvas, placement->sprite, draw_x, draw_y);

        placement = placement->next;
    }
}
