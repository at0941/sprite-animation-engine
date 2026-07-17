/**
 * A simple test file to help you get started
 */

#include "sae.h"

#include <stdio.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <stdlib.h>

#define OUTPUT_FILE "demo_frame.argb"

int main(int argc, char** argv) {
    (void)argc;
    (void)argv;

    struct sae_scene* canvas = sae_scene_create(
        10, 10, sae_argb(0, 0, 0, 0));
    struct sae_image* rect = sae_image_create_rectangle(
        3, 6, sae_argb(0, 255, 255, 0), 1);

    struct sae_layer* prect1 = sae_layer_add(canvas, rect, 0, 0);
    struct sae_layer* prect2 = sae_layer_add(canvas, rect, 2, 1);

    (void)prect1;
    (void)prect2;

    size_t frame_size_bytes = sae_scene_frame_bytes(canvas);
    void* data = malloc(frame_size_bytes);
    sae_render_frame(canvas, 1, 25, data);

    FILE* fp = fopen(OUTPUT_FILE, "w");
    if (fp == NULL) {
        perror("Failed to open target file\n");
        return -1;
    }

    size_t bytes_written = fwrite(data, 1, frame_size_bytes, fp);
    if (bytes_written != frame_size_bytes) {
        printf("Failed to write buffer (%ld/%ld): %s\n", bytes_written,
               frame_size_bytes, strerror(errno));
        return -1;
    }

    fclose(fp);
    free(data);

    sae_scene_destroy(canvas);
    sae_image_destroy(rect);

    return 0;
}

