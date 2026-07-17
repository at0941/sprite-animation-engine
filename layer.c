#include "sae_internal.h"

#include <stdlib.h>

/* Remove a placement from the canvas linked list without freeing it */
static void unlink_placement(struct sae_layer *placement) {
    struct sae_scene *canvas = placement->canvas;

    if (placement->prev != NULL) {
        placement->prev->next = placement->next;
    } else {
        canvas->bottom = placement->next;
    }

    if (placement->next != NULL) {
        placement->next->prev = placement->prev;
    } else {
        canvas->top = placement->prev;
    }

    placement->prev = NULL;
    placement->next = NULL;
}

struct sae_layer *sae_layer_add(struct sae_scene *canvas,
                                              struct sae_image *sprite, ssize_t x,
                                              ssize_t y) {
    if (canvas == NULL || sprite == NULL) {
        return NULL;
    }

    struct sae_layer *placement =
        malloc(sizeof(struct sae_layer));
    if (placement == NULL) {
        return NULL;
    }

    placement->canvas = canvas;
    placement->sprite = sprite;
    placement->x = x;
    placement->y = y;
    placement->vx = 0;
    placement->vy = 0;
    placement->ax = 0;
    placement->ay = 0;

    /* Insert at the top of the layer stack */
    placement->prev = canvas->top;
    placement->next = NULL;

    if (canvas->top != NULL) {
        canvas->top->next = placement;
    } else {
        canvas->bottom = placement;
    }

    canvas->top = placement;
    sprite->refcount++;

    return placement;
}


void sae_layer_move_front(struct sae_layer *sprite_placement) {
    if (sprite_placement == NULL) {
        return;
    }

    struct sae_scene *canvas = sprite_placement->canvas;

    if (canvas->top == sprite_placement) {
        return;
    }

    unlink_placement(sprite_placement);

    sprite_placement->prev = canvas->top;
    sprite_placement->next = NULL;

    if (canvas->top != NULL) {
        canvas->top->next = sprite_placement;
    } else {
        canvas->bottom = sprite_placement;
    }
    canvas->top = sprite_placement;
}

void sae_layer_move_back(struct sae_layer *sprite_placement) {
    if (sprite_placement == NULL) {
        return;
    }

    struct sae_scene *canvas = sprite_placement->canvas;

    if (canvas->bottom == sprite_placement) {
        return;
    }

    unlink_placement(sprite_placement);

    sprite_placement->prev = NULL;
    sprite_placement->next = canvas->bottom;

    if (canvas->bottom != NULL) {
        canvas->bottom->prev = sprite_placement;
    } else {
        canvas->top = sprite_placement;
    }
    canvas->bottom = sprite_placement;
}

void sae_layer_remove(struct sae_layer *sprite_placement) {
    if (sprite_placement == NULL) {
        return;
    }

    unlink_placement(sprite_placement);
    sprite_placement->sprite->refcount--;
    free(sprite_placement);
}

void sae_layer_set_motion(struct sae_layer *sprite_placement,
                                  ssize_t vx, ssize_t vy, ssize_t ax,
                                  ssize_t ay) {
    if (sprite_placement == NULL) {
        return;
    }

    sprite_placement->vx = vx;
    sprite_placement->vy = vy;
    sprite_placement->ax = ax;
    sprite_placement->ay = ay;
}

/* Optional extension */
