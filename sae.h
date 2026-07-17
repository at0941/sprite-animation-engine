#ifndef SAE_H
#define SAE_H

#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/** A packed 32-bit ARGB pixel. */
typedef uint32_t sae_pixel;

struct sae_image;
struct sae_scene;
struct sae_layer;

static inline sae_pixel sae_rgb(unsigned red, unsigned green, unsigned blue) {
    return ((red & 0xffU) << 16) | ((green & 0xffU) << 8) | (blue & 0xffU);
}

static inline sae_pixel sae_argb(unsigned alpha, unsigned red,
                                 unsigned green, unsigned blue) {
    return ((alpha & 0xffU) << 24) | sae_rgb(red, green, blue);
}

/** Create an empty rendering scene. */
struct sae_scene *sae_scene_create(size_t height, size_t width,
                                   sae_pixel background);

/** Destroy a scene and all layers placed in it. Images remain caller-owned. */
void sae_scene_destroy(struct sae_scene *scene);

/** Return the number of bytes required for one rendered frame. */
size_t sae_scene_frame_bytes(struct sae_scene *scene);

/** Load a 32-bit BMP image into memory. */
struct sae_image *sae_image_load_bmp(const char *path);

/** Create a filled or outlined rectangular image. */
struct sae_image *sae_image_create_rectangle(size_t width, size_t height,
                                             sae_pixel colour, bool filled);

/** Create a filled circular image with diameter (2 * radius + 1). */
struct sae_image *sae_image_create_circle(size_t radius, sae_pixel colour,
                                          bool filled);

/**
 * Destroy an image.
 * Returns true when the image is still referenced by a scene layer and cannot
 * be destroyed; otherwise destroys it and returns false.
 */
bool sae_image_destroy(struct sae_image *image);

/** Add an image to the front of a scene's layer stack. */
struct sae_layer *sae_layer_add(struct sae_scene *scene,
                                struct sae_image *image,
                                ssize_t x, ssize_t y);

/** Move a layer to the front of the stack. */
void sae_layer_move_front(struct sae_layer *layer);

/** Move a layer to the back of the stack. */
void sae_layer_move_back(struct sae_layer *layer);

/** Remove and destroy a layer without destroying its image. */
void sae_layer_remove(struct sae_layer *layer);

/** Set velocity and acceleration in pixels per second. */
void sae_layer_set_motion(struct sae_layer *layer,
                          ssize_t velocity_x, ssize_t velocity_y,
                          ssize_t acceleration_x, ssize_t acceleration_y);

/** Render a frame into a caller-provided ARGB32 buffer. */
void sae_render_frame(const struct sae_scene *scene,
                      size_t frame_number, size_t frames_per_second,
                      void *output_buffer);

#ifdef __cplusplus
}
#endif

#endif
