#include "sae_internal.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

/* This is the header structure that we can expect to find at position 0 in a
 * bitmap file. */
struct bitmap_header {
    uint8_t magic[2];    // Expect {'B', 'M'}
    uint32_t size_bytes; // Size of the file in bytes
    uint16_t reserved[2];
    uint32_t pixel_offset; // Starting address of pixel data
    // Don't pad this struct for alignment
} __attribute__((packed));

/*
 * This header immediately follows bitmap_header in the file.
 * You may ignore all fields except bV5Width and bV5Height, unless you'd like to
 * validate the image format
 * */
struct bitmapv5_header {
    // Offset     Size Description
    uint32_t bV5Size;        // 0x00          4 Size of this header (124 bytes)
    uint32_t bV5Width;       // 0x04          4 Width of the bitmap in pixels
    uint32_t bV5Height;      // 0x08          4 Height of the bitmap in pixels
    uint16_t bV5Planes;      // 0x0C          2 Number of planes (must be 1)
    uint16_t bV5BitCount;    // 0x0E          2 Bits per pixel (e.g., 32)
    uint32_t bV5Compression; // 0x10          4 BI_RGB (0), BI_BITFIELDS (3)
    uint32_t
    bV5SizeImage; // 0x14          4 Size of image data (0 if uncompressed)
    uint32_t bV5XPelsPerMeter; // 0x18          4 Horizontal pixels per meter
    uint32_t bV5YPelsPerMeter; // 0x1C          4 Vertical pixels per meter
    uint32_t bV5ClrUsed;       // 0x20          4 Number of color indices used
    uint32_t bV5ClrImportant;  // 0x24          4 Number of important colors
    uint32_t bV5RedMask;       // 0x28          4 Color mask for red component
    uint32_t bV5GreenMask;     // 0x2C          4 Color mask for green component
    uint32_t bV5BlueMask;      // 0x30          4 Color mask for blue component
    uint32_t bV5AlphaMask;     // 0x34          4 Color mask for alpha channel
    uint32_t
    bV5CSType; // 0x38          4 Color space type (e.g., LCS_CALIBRATED_RGB)
    uint8_t bV5Endpoints[36]; // 0x3C-0x5B    36 CIE XYZ color space endpoints
    uint32_t bV5GammaRed;     // 0x5C          4 Gamma red component
    uint32_t bV5GammaGreen;   // 0x60          4 Gamma green component
    uint32_t bV5GammaBlue;    // 0x64          4 Gamma blue component
    uint32_t bV5Intent;       // 0x68          4 Rendering intent
    uint32_t bV5ProfileData;  // 0x6C          4 Offset to ICC profile data
    uint32_t bV5ProfileSize;  // 0x70          4 Size of embedded profile data
    uint32_t bV5Reserved;     // 0x74          4 Reserved (must be 0)
};

struct sae_image *sae_image_load_bmp(const char *file) {
    if (file == NULL) {
        return NULL;
    }

    FILE *fp = fopen(file, "rb");
    if (fp == NULL) {
        return NULL;
    }

    struct bitmap_header bh;
    struct bitmapv5_header b5;

    if (fread(&bh, sizeof(bh), 1, fp) != 1) {
        fclose(fp);
        return NULL;
    }

    if (fread(&b5, sizeof(b5), 1, fp) != 1) {
        fclose(fp);
        return NULL;
    }

    /* Validate BMP magic number */
    if (bh.magic[0] != 'B' || bh.magic[1] != 'M') {
        fclose(fp);
        return NULL;
    }

    /* Validate this is a 32-bit ARGB BMP as expected */
    if (b5.bV5Size != 124 || b5.bV5Planes != 1 || b5.bV5BitCount != 32) {
        fclose(fp);
        return NULL;
    }

    uint32_t width = b5.bV5Width;
    uint32_t height = b5.bV5Height;

    /* Reject zero-size images */
    if (width == 0 || height == 0) {
        fclose(fp);
        return NULL;
    }

    /* Check allocation size does not overflow */
    if (width > SIZE_MAX / height / sizeof(sae_pixel)) {
        fclose(fp);
        return NULL;
    }

    struct sae_image *sprite = malloc(sizeof(struct sae_image));
    if (sprite == NULL) {
        fclose(fp);
        return NULL;
    }

    sprite->width = width;
    sprite->height = height;
    sprite->refcount = 0;
    sprite->pixels = malloc((size_t)width * (size_t)height *
                            sizeof(sae_pixel));
    if (sprite->pixels == NULL) {
        free(sprite);
        fclose(fp);
        return NULL;
    }

    if (fseek(fp, (long)bh.pixel_offset, SEEK_SET) != 0) {
        free(sprite->pixels);
        free(sprite);
        fclose(fp);
        return NULL;
    }

    /* BMP rows are stored bottom to top, so this reverses them on load */
    for (size_t file_row = 0; file_row < height; file_row++) {
        size_t target_row = height - 1 - file_row;
        sae_pixel *row_start = &sprite->pixels[target_row * width];

        if (fread(row_start, sizeof(sae_pixel), width, fp) != width) {
            free(sprite->pixels);
            free(sprite);
            fclose(fp);
            return NULL;
        }
    }
    fclose(fp);
    return sprite;
}

struct sae_image *sae_image_create_circle(size_t radius, sae_pixel c, bool filled) {
    (void)filled;

    if (radius > (SIZE_MAX - 1) / 2) {
        return NULL;
    }

    size_t diameter = radius * 2 + 1; // Add 1 to include the centre pixel

    if (diameter > SIZE_MAX / diameter / sizeof(sae_pixel)) {
        return NULL;
    }

    struct sae_image *sprite = malloc(sizeof(struct sae_image));
    if (sprite == NULL) {
        return NULL;
    }

    sprite->width = diameter;
    sprite->height = diameter;
    sprite->refcount = 0;

    sprite->pixels = malloc(diameter * diameter * sizeof(sae_pixel));
    if (sprite->pixels == NULL) {
        free(sprite);
        return NULL;
    }

    /* Set pixel if within circle (dx^2 + dy^2 <= r^2), else transparent */
    for (size_t y = 0; y < diameter; y++) {
        for (size_t x = 0; x < diameter; x++) {
            ssize_t dx = (ssize_t)x - (ssize_t)radius;
            ssize_t dy = (ssize_t)y - (ssize_t)radius;

            if (dx * dx + dy * dy <= (ssize_t)radius * (ssize_t)radius) {
                sprite->pixels[y * diameter + x] = c;
            } else {
                sprite->pixels[y * diameter + x] = 0;
            }
        }
    }
    return sprite;
}

struct sae_image *sae_image_create_rectangle(size_t width, size_t height, sae_pixel c,
                                        bool filled) {
    if (width != 0 &&
        height > SIZE_MAX / width / sizeof(sae_pixel)) {
        return NULL;
    }

    struct sae_image *sprite = malloc(sizeof(struct sae_image));
    if (sprite == NULL) {
        return NULL;
    }

    sprite->width = width;
    sprite->height = height;
    sprite->refcount = 0;

    sprite->pixels = malloc(width * height * sizeof(sae_pixel));
    if (sprite->pixels == NULL) {
        free(sprite);
        return NULL;
    }

    for (size_t y = 0; y < height; y++) {
        for (size_t x = 0; x < width; x++) {
            size_t index = y * width + x;

            if (filled) {
                sprite->pixels[index] = c;
            } else {
                /* Colour only the border, interior is transparent */
                bool border = (x == 0 || x == width - 1 ||
                    y == 0 || y == height - 1);
                sprite->pixels[index] = border ? c : 0;
            }
        }
    }
    return sprite;
}

bool sae_image_destroy(struct sae_image *sprite) {
    if (sprite == NULL) {
        return false;
    }

    /* Prevents free if still referenced by a placement */
    if (sprite->refcount != 0) {
        return true;
    }

    free(sprite->pixels);
    free(sprite);
    return false;
}
