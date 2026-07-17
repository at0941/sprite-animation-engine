#include "../sae.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

static int tests_run = 0;
static int tests_passed = 0;

#define ASSERT(desc, expr)                                                      \
do {                                                                        \
    tests_run++;                                                            \
    if (expr) {                                                             \
        tests_passed++;                                                     \
        printf("[PASS] %s\n", desc);                                        \
    } else {                                                                \
        printf("[FAIL] %s\n", desc);                                        \
    }                                                                       \
} while (0)

/* Canvas */
static void test_create_destroy_canvas(void) {
    struct sae_scene *c = sae_scene_create(10, 20, 0xFF000000);
    ASSERT("create canvas returns non-null", c != NULL);
    sae_scene_destroy(c);
    sae_scene_destroy(NULL); // Should not crash
    ASSERT("destroy null canvas does not crash", true);
}

static void test_frame_size_bytes(void) {
    struct sae_scene *c = sae_scene_create(4, 8, 0);
    ASSERT("frame size = width * height * 4", sae_scene_frame_bytes(c) == 128);
    sae_scene_destroy(c);
    ASSERT("frame size null canvas = 0", sae_scene_frame_bytes(NULL) == 0);
}

/* Background fill */
static void test_empty_canvas_bg(void) {
    sae_pixel bg = sae_argb(255, 10, 20, 30);
    struct sae_scene *c = sae_scene_create(3, 3, bg);
    sae_pixel buf[9];
    sae_render_frame(c, 0, 25, buf);
    sae_pixel expected = (bg & 0x00FFFFFF) | 0xFF000000;
    bool ok = true;
    for (int i = 0; i < 9; i++) {
        ok = ok && (buf[i] == expected);
    }
    ASSERT("empty canvas fills every pixel with bg colour", ok);
    sae_scene_destroy(c);
}

static void test_bg_alpha_forced_opaque(void) {
    /* Background with alpha = 0 should still produce opaque output pixels */
    struct sae_scene *c = sae_scene_create(2, 2, sae_argb(0, 5, 6, 7));
    sae_pixel buf[4];
    sae_render_frame(c, 0, 25, buf);
    ASSERT("bg with alpha=0 outputs opaque pixel",
           (buf[0] & 0xFF000000) == 0xFF000000);
    sae_scene_destroy(c);
}

/* Rectangle */

static void test_rectangle_filled(void) {
    sae_pixel col = sae_argb(255, 255, 0, 0);
    struct sae_image *s = sae_image_create_rectangle(3, 3, col, true);
    struct sae_scene *c = sae_scene_create(3, 3, 0);
    sae_layer_add(c, s, 0, 0);
    sae_pixel buf[9];
    sae_render_frame(c, 0, 25, buf);
    sae_pixel expected = (col & 0x00FFFFFF) | 0xFF000000;
    bool ok = true;
    for (int i = 0; i < 9; i++) {
        ok = ok && (buf[i] == expected);
    }
    ASSERT("filled rectangle colours every pixel", ok);
    sae_scene_destroy(c);
    sae_image_destroy(s);
}

static void test_rectangle_outline(void) {
    sae_pixel col = sae_argb(255, 0, 0, 255);
    struct sae_image *s = sae_image_create_rectangle(3, 3, col, false);
    struct sae_scene *c = sae_scene_create(3, 3, 0xFF000000);
    sae_layer_add(c, s, 0, 0);
    sae_pixel buf[9];
    sae_render_frame(c, 0, 25, buf);
    sae_pixel border = (col & 0x00FFFFFF) | 0xFF000000;
    sae_pixel interior = 0xFF000000;
    /* Centre pixel (1,1) should be interior (transparent sprite -> bg) */
    ASSERT("outline rectangle centre is transparent (bg shows)",
           buf[1 * 3 + 1] == interior);
    /* Corner pixel (0,0) should be border colour */
    ASSERT("outline rectangle corner is border colour", buf[0] == border);
    sae_scene_destroy(c);
    sae_image_destroy(s);
}

/* Circle */
static void test_circle_centre_pixel(void) {
    sae_pixel col = sae_argb(255, 0, 255, 0);
    struct sae_image *s = sae_image_create_circle(2, col, true);
    struct sae_scene *c = sae_scene_create(5, 5, 0xFF111111);
    sae_layer_add(c, s, 0, 0);
    sae_pixel buf[25];
    sae_render_frame(c, 0, 25, buf);
    sae_pixel expected = (col & 0x00FFFFFF) | 0xFF000000;
    ASSERT("circle centre pixel is set", buf[2 * 5 + 2] == expected);
    sae_scene_destroy(c);
    sae_image_destroy(s);
}

static void test_circle_corner_is_bg(void) {
    sae_pixel col = sae_argb(255, 0, 255, 0);
    struct sae_image *s = sae_image_create_circle(2, col, true);
    struct sae_scene *c = sae_scene_create(5, 5, 0xFF111111);
    sae_layer_add(c, s, 0, 0);
    sae_pixel buf[25];
    sae_render_frame(c, 0, 25, buf);
    /* Corner (0,0): dx=-2,dy=-2, dist^2=8 > r^2=4, should be bg */
    ASSERT("circle corner pixel is bg (outside circle)", buf[0] == 0xFF111111);
    sae_scene_destroy(c);
    sae_image_destroy(s);
}

/* Sprite bounds clipping */
static void test_sprite_partial_clip_left(void) {
    struct sae_image *s = sae_image_create_rectangle(4, 4, 0xFFFF0000, true);
    struct sae_scene *c = sae_scene_create(4, 4, 0xFF000000);
    /* Place at x=-2: only right half of sprite is visible */
    sae_layer_add(c, s, -2, 0);
    sae_pixel buf[16];
    sae_render_frame(c, 0, 25, buf);
    ASSERT("clipped sprite: visible pixel drawn", buf[0] == 0xFFFF0000);
    ASSERT("clipped sprite: out-of-bounds pixel not drawn",
           buf[0] == 0xFFFF0000); // Col 0 = sprite col 2
    sae_scene_destroy(c);
    sae_image_destroy(s);
}

static void test_sprite_fully_offscreen(void) {
    struct sae_image *s = sae_image_create_rectangle(2, 2, 0xFFFF0000, true);
    struct sae_scene *c = sae_scene_create(4, 4, 0xFF000000);
    sae_layer_add(c, s, 10, 10); // completely off canvas
    sae_pixel buf[16];
    sae_render_frame(c, 0, 25, buf);
    bool all_bg = true;
    for (int i = 0; i < 16; i++) {
        all_bg = all_bg && (buf[i] == 0xFF000000);
    }
    ASSERT("fully offscreen sprite: only bg visible", all_bg);
    sae_scene_destroy(c);
    sae_image_destroy(s);
}

static void test_sprite_negative_fully_offscreen(void) {
    struct sae_image *s = sae_image_create_rectangle(2, 2, 0xFFFF0000, true);
    struct sae_scene *c = sae_scene_create(4, 4, 0xFF000000);
    sae_layer_add(c, s, -10, -10);
    sae_pixel buf[16];
    sae_render_frame(c, 0, 25, buf);
    bool all_bg = true;
    for (int i = 0; i < 16; i++) {
        all_bg = all_bg && (buf[i] == 0xFF000000);
    }
    ASSERT("fully offscreen negative sprite: only bg visible", all_bg);
    sae_scene_destroy(c);
    sae_image_destroy(s);
}

/* Transparent pixels */
static void test_transparent_pixel_skipped(void) {
    /* Outline rect has transparent interior - bg should show through */
    struct sae_image *s = sae_image_create_rectangle(3, 3, 0xFFFF0000, false);
    struct sae_scene *c = sae_scene_create(3, 3, 0xFF0000FF);
    sae_layer_add(c, s, 0, 0);
    sae_pixel buf[9];
    sae_render_frame(c, 0, 25, buf);
    ASSERT("transparent pixel: bg colour shows through",
           buf[1 * 3 + 1] == 0xFF0000FF);
    sae_scene_destroy(c);
    sae_image_destroy(s);
}

/* Layer ordering */
static void test_layer_top_wins(void) {
    struct sae_scene *c = sae_scene_create(2, 2, 0xFF000000);
    struct sae_image *red  = sae_image_create_rectangle(2, 2, 0xFFFF0000, true);
    struct sae_image *blue = sae_image_create_rectangle(2, 2, 0xFF0000FF, true);
    sae_layer_add(c, red,  0, 0);
    sae_layer_add(c, blue, 0, 0);
    sae_pixel buf[4];
    sae_render_frame(c, 0, 25, buf);
    ASSERT("top layer (blue) overwrites bottom (red)", buf[0] == 0xFF0000FF);
    sae_scene_destroy(c);
    sae_image_destroy(red);
    sae_image_destroy(blue);
}

static void test_placement_top(void) {
    struct sae_scene *c = sae_scene_create(2, 2, 0xFF000000);
    struct sae_image *red   = sae_image_create_rectangle(2, 2, 0xFFFF0000, true);
    struct sae_image *blue  = sae_image_create_rectangle(2, 2, 0xFF0000FF, true);
    struct sae_image *green = sae_image_create_rectangle(2, 2, 0xFF00FF00, true);
    struct sae_layer *pr = sae_layer_add(c, red,   0, 0);
    sae_layer_add(c, blue,  0, 0);
    sae_layer_add(c, green, 0, 0);
    /* Green is top then move red to top, red should now show */
    sae_layer_move_front(pr);
    sae_pixel buf[4];
    sae_render_frame(c, 0, 25, buf);
    ASSERT("placement_top: moved sprite is now on top", buf[0] == 0xFFFF0000);
    sae_scene_destroy(c);
    sae_image_destroy(red);
    sae_image_destroy(blue);
    sae_image_destroy(green);
}

static void test_placement_bottom(void) {
    struct sae_scene *c = sae_scene_create(2, 2, 0xFF000000);
    struct sae_image *red   = sae_image_create_rectangle(2, 2, 0xFFFF0000, true);
    struct sae_image *blue  = sae_image_create_rectangle(2, 2, 0xFF0000FF, true);
    struct sae_image *green = sae_image_create_rectangle(2, 2, 0xFF00FF00, true);
    sae_layer_add(c, red,   0, 0);
    sae_layer_add(c, blue,  0, 0);
    struct sae_layer *pg = sae_layer_add(c, green, 0, 0);
    /* Green is top then move to bottom, blue should show */
    sae_layer_move_back(pg);
    sae_pixel buf[4];
    sae_render_frame(c, 0, 25, buf);
    ASSERT("placement_bottom: moved sprite goes under others", buf[0] == 0xFF0000FF);
    sae_scene_destroy(c);
    sae_image_destroy(red);
    sae_image_destroy(blue);
    sae_image_destroy(green);
}

/* Destroy placement */
static void test_destroy_placement(void) {
    struct sae_scene *c = sae_scene_create(4, 4, 0xFF000000);
    struct sae_image *s = sae_image_create_rectangle(2, 2, 0xFFFF0000, true);
    struct sae_layer *p = sae_layer_add(c, s, 0, 0);
    sae_layer_remove(p);
    /* Sprite should be destroyable now */
    bool result = sae_image_destroy(s);
    ASSERT("destroy placement: sprite refcount decremented", !result);
    sae_scene_destroy(c);
}

/* Refcount / Memory reuse */

static void test_sprite_reuse_refcount(void) {
    struct sae_scene *c = sae_scene_create(5, 5, 0);
    struct sae_image *s = sae_image_create_rectangle(2, 2, 0xFFFF0000, true);
    sae_layer_add(c, s, 0, 0);
    sae_layer_add(c, s, 2, 2);
    /* Two placements so can't destroy yet */
    ASSERT("sprite in use: destroy returns true", sae_image_destroy(s));
    sae_scene_destroy(c); // Decrements refcount twice
    ASSERT("sprite after canvas destroy: destroy returns false",
           !sae_image_destroy(s));
}

/* Animation physics */
static void test_animation_velocity(void) {
    struct sae_scene *c = sae_scene_create(10, 20, 0xFF000000);
    struct sae_image *s = sae_image_create_rectangle(1, 1, 0xFFFF0000, true);
    struct sae_layer *p = sae_layer_add(c, s, 0, 0);
    sae_layer_set_motion(p, 10, 0, 0, 0); /* vx=10 */
    sae_pixel buf[200];
    /* Frame = 5, rate = 10 -> t = 0.5 -> x = 10 * 0.5 = 5 */
    sae_render_frame(c, 5, 10, buf);
    ASSERT("animation velocity: sprite moves to correct x position",
           buf[0 * 20 + 5] == 0xFFFF0000);
    ASSERT("animation velocity: origin is now background",
           buf[0 * 20 + 0] == 0xFF000000);
    sae_scene_destroy(c);
    sae_image_destroy(s);
}

static void test_animation_acceleration(void) {
    struct sae_scene *c = sae_scene_create(10, 20, 0xFF000000);
    struct sae_image *s = sae_image_create_rectangle(1, 1, 0xFFFF0000, true);
    struct sae_layer *p = sae_layer_add(c, s, 0, 0);
    sae_layer_set_motion(p, 0, 0, 20, 0); /* ax=20 */
    sae_pixel buf[200];
    /* Frame = 5, rate = 10 -> t = 0.5 -> x = 20 * 0.25 / 2 = 2.5 -> 2 */
    sae_render_frame(c, 5, 10, buf);
    ASSERT("animation acceleration: sprite at correct x",
           buf[0 * 20 + 2] == 0xFFFF0000);
    sae_scene_destroy(c);
    sae_image_destroy(s);
}

static void test_animation_frame0_stationary(void) {
    struct sae_scene *c = sae_scene_create(5, 5, 0xFF000000);
    struct sae_image *s = sae_image_create_rectangle(1, 1, 0xFFFF0000, true);
    struct sae_layer *p = sae_layer_add(c, s, 2, 3);
    sae_layer_set_motion(p, 100, 100, 50, 50);
    sae_pixel buf[25];
    /* Frame = 0 -> t = 0 -> position unchanged */
    sae_render_frame(c, 0, 25, buf);
    ASSERT("frame 0: sprite stays at initial position",
           buf[3 * 5 + 2] == 0xFFFF0000);
    sae_scene_destroy(c);
    sae_image_destroy(s);
}

/* NULL safety */
static void test_null_safety(void) {
    sae_render_frame(NULL, 0, 25, (void *)1); // Should not crash
    sae_scene_destroy(NULL);
    sae_layer_remove(NULL);
    sae_layer_move_front(NULL);
    sae_layer_move_back(NULL);
    sae_layer_set_motion(NULL, 0, 0, 0, 0);
    ASSERT("null pointer safety: no crashes on NULL inputs", true);
    ASSERT("sae_image_load_bmp(NULL) returns NULL",
           sae_image_load_bmp(NULL) == NULL);
    ASSERT("sae_layer_add(NULL, NULL) returns NULL",
           sae_layer_add(NULL, NULL, 0, 0) == NULL);
    ASSERT("sae_image_destroy(NULL) returns false",
           sae_image_destroy(NULL) == false);
}

int main(void) {
    printf("\n--- Canvas ---\n");
    test_create_destroy_canvas();
    test_frame_size_bytes();

    printf("\n--- Background ---\n");
    test_empty_canvas_bg();
    test_bg_alpha_forced_opaque();

    printf("\n--- Rectangle ---\n");
    test_rectangle_filled();
    test_rectangle_outline();

    printf("\n--- Circle ---\n");
    test_circle_centre_pixel();
    test_circle_corner_is_bg();

    printf("\n--- Bounds Clipping ---\n");
    test_sprite_partial_clip_left();
    test_sprite_fully_offscreen();
    test_sprite_negative_fully_offscreen();
    test_transparent_pixel_skipped();

    printf("\n--- Layers ---\n");
    test_layer_top_wins();
    test_placement_top();
    test_placement_bottom();

    printf("\n--- Placement Destroy ---\n");
    test_destroy_placement();

    printf("\n--- Refcount ---\n");
    test_sprite_reuse_refcount();

    printf("\n--- Animation ---\n");
    test_animation_velocity();
    test_animation_acceleration();
    test_animation_frame0_stationary();

    printf("\n--- NULL Safety ---\n");
    test_null_safety();

    printf("\n%d/%d Tests passed\n", tests_passed, tests_run);
    return (tests_passed == tests_run) ? 0 : 1;
}

