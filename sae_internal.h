#ifndef SAE_INTERNAL_H
#define SAE_INTERNAL_H

#include "sae.h"

#include <stdint.h>

/* Stores pixel data and tracks how many placements are using it */
struct sae_image {
  size_t width;
  size_t height;
  sae_pixel *pixels;
  size_t refcount; // Number of active placements referencing this sprite
};

/* Links a sprite to a position on a canvas, stored as a doubly-linked
 * list from bottom to top layer */
struct sae_layer {
  struct sae_image *sprite;
  struct sae_scene *canvas;

  ssize_t x; /* Top-left x position on canvas */
  ssize_t y; /* Top-left y position on canvas */

  /* Velocity and acceleration for physics-based animation */
  ssize_t vx;
  ssize_t vy;
  ssize_t ax;
  ssize_t ay;

  struct sae_layer *prev; // Layer below, NULL if at bottom
  struct sae_layer *next; // Layer above, NULL if at top
};

/* Defines the drawing area and owns the list of placements */
struct sae_scene {
  size_t width;
  size_t height;
  sae_pixel background_color;

  struct sae_layer *bottom; // Lowest layer, rendered first
  struct sae_layer *top;    // Highest layer, rendered last
};

#endif /* SAE_INTERNAL_H */
