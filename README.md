# Sprite Animation Engine

A small C rendering library for composing ARGB32 images into layered scenes and generating animation frames using velocity and acceleration.

This repository is an independently adapted portfolio version of a systems programming project completed during my Software Engineering degree. It has been restructured and documented for public demonstration and excludes the original assignment specification, marking materials and supplied tests.

## Features

- Creates filled and outlined rectangles and filled circles
- Loads 32-bit BMP images
- Places one image multiple times without duplicating its pixel data
- Maintains front-to-back ordering with a doubly linked layer list
- Clips partially off-screen images safely
- Treats zero-alpha pixels as transparent
- Applies velocity and acceleration when rendering a requested frame
- Tracks image references to prevent use-after-free errors
- Includes 30 automated tests

## Build and test

```bash
make
make test
```

The default build creates:

- `sae.o`, a relocatable library object
- `demo`, a small example program
- `tests/test_sae`, the test executable

Run the demo with:

```bash
./demo
```

It writes one raw ARGB32 frame to `demo_frame.argb`.

## Public API example

```c
#include "sae.h"

#include <stdlib.h>

int main(void) {
    struct sae_scene *scene = sae_scene_create(
        120, 160, sae_argb(255, 20, 20, 20));
    struct sae_image *box = sae_image_create_rectangle(
        24, 16, sae_argb(255, 240, 180, 40), true);

    struct sae_layer *layer = sae_layer_add(scene, box, 10, 20);
    sae_layer_set_motion(layer, 30, 0, 0, 12);

    size_t bytes = sae_scene_frame_bytes(scene);
    void *frame = malloc(bytes);
    if (frame != NULL) {
        sae_render_frame(scene, 60, 30, frame);
        free(frame);
    }

    sae_scene_destroy(scene);
    sae_image_destroy(box);
    return 0;
}
```

## Design notes

`sae_scene` owns a doubly linked list of layers. Adding a layer and moving a layer directly to the front or back are constant-time operations. `sae_image` owns pixel data and keeps a reference count so the same image can be reused across many layers without duplicating memory.

Rendering starts with the background and traverses layers from back to front. A layer's position at time `t` is calculated independently for each axis using:

```text
position = initial_position + velocity * t + acceleration * t² / 2
```

## Repository structure

```text
sae.h             Public API
sae_internal.h    Private structures
image.c           Shape generation and BMP loading
scene.c           Scene lifecycle and frame sizing
layer.c           Layer insertion, ordering and motion
render.c          Frame composition and clipping
demo.c            Minimal usage example
tests/             Automated tests
```

## Limitations

- BMP loading expects a 32-bit Bitmap V5 layout
- Alpha is binary: zero is transparent and non-zero is opaque
- Circle generation currently produces filled circles
- Output is a raw ARGB32 frame rather than a PNG or video file

## What I practised

- Manual memory management and ownership in C
- Opaque public types and modular source organisation
- Doubly linked lists and constant-time reordering
- Binary file parsing
- Integer overflow checks and bounds-safe rendering
- Automated testing and AddressSanitizer-compatible code
