#include "sae_internal.h"

#include <stdlib.h>

struct sae_scene *sae_scene_create(size_t height, size_t width,
                                     sae_pixel background_color) {

    struct sae_scene *canvas = malloc(sizeof(struct sae_scene));
    if (canvas == NULL) {
        return NULL;
    }

    canvas->height = height;
    canvas->width = width;
    canvas->background_color = background_color;
    canvas->bottom = NULL;
    canvas->top = NULL;

    return canvas;
}

void sae_scene_destroy(struct sae_scene *canvas) {
    struct sae_layer *current = NULL;
    struct sae_layer *next = NULL;

    if (canvas == NULL) {
        return;
    }

    /* Free all placements and decrement sprite refcounts */
    current = canvas->bottom;
    while (current != NULL) {
        next = current->next;
        current->sprite->refcount--;
        free(current);
        current = next;
    }
    free(canvas);
}

size_t sae_scene_frame_bytes(struct sae_scene *canvas) {
    if (canvas == NULL) {
        return 0;
    }

    if (canvas->width != 0 &&
        canvas->height > SIZE_MAX / canvas->width / sizeof(sae_pixel)) {
        return 0;
    }

    return canvas->height * canvas->width * sizeof(sae_pixel);
}
