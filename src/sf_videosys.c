/* sf_videosys.c - screens and frame pacing (see sf_videosys.h) */
#include "sf_videosys.h"
#include "sf_platform.h"

void music_poll(void);

#define FRAME_MS 17 /* ~60 Hz VBL */

int sf_scale = 1, sf_fb_w = SF_SCREEN_W, sf_fb_h = SF_SCREEN_H;
int sf_wide = 0, sf_scr_w = SF_SCREEN_W;

static uint16_t *g_fb[2];
static int g_back; /* buffer being drawn into */

/* Display brightness, 0..256. On the 3DO the fades work on the screens'
   colour tables, which keep their value: after a fade to black the next screen
   shown is still black until the fade up. Presenting at full brightness here
   flashed each new picture for a frame before it faded in (Fednet logo, menu
   background, mission pyramid...). */
static int g_display_br = 256;

static uint32_t vbl_deadline;

static void
video_recompute(void)
{
  sf_fb_w = sf_scr_w * sf_scale;
  sf_fb_h = SF_SCREEN_H * sf_scale;
}

int
video_set_scale(int n)
{
  if (n < 1 || n > SF_MAX_SCALE || g_fb[0]) {
    return 0;
  }
  sf_scale = n;
  video_recompute();
  return 1;
}

/* Choose wide (16:9) mode: the logical screen becomes 426x240 instead of
   320x240.  Only before video_open allocates the frame buffers (the
   platform's plat_init calls it, from config.txt or SF_WIDE); returns 0 for
   a late request.  Off by default; 4:3 is unchanged. */
int
video_set_wide(int wide)
{
  if (g_fb[0]) {
    return 0;
  }
  sf_wide = wide ? 1 : 0;
  sf_scr_w = sf_wide ? SF_SCREEN_WIDE_W : SF_SCREEN_W;
  video_recompute();
  return 1;
}

int
video_open(void)
{
  int i, ok = plat_init(); /* may choose the scale (config.txt, SF_SCALE) */
  for (i = 0; i < 2; i++) {
    if (!g_fb[i]) {
      g_fb[i] = (uint16_t *) calloc((size_t) sf_fb_w * sf_fb_h, 2);
    }
  }
  g_back = 0;
  return ok;
}

void
video_close(void)
{
  plat_shutdown();
}

uint16_t *
video_buffer(int n)
{
  return g_fb[n & 1];
}

int
video_back(void)
{
  return g_back;
}

void
video_show(int n)
{
  plat_present(g_fb[n & 1], g_display_br);
}

void
video_flip(void)
{
  video_show(g_back);
  g_back = 1 - g_back;
}

void
video_fill(int n, uint16_t colour)
{
  uint16_t *d = g_fb[n & 1];
  int i;
  for (i = 0; i < sf_fb_w * sf_fb_h; i++) {
    d[i] = colour;
  }
}

void
video_upscale(uint16_t *dst, const uint16_t *src)
{
  int x, y, k;
  if (sf_scale == 1 && !sf_wide) {
    memcpy(dst, src, SF_SCREEN_W * SF_SCREEN_H * 2);
    return;
  }
  if (sf_wide) {
    /* The 320-wide picture is centred; the side strips stay black.  The
       buffer is only ever filled by this function or video_fill, so clear
       it here before drawing the picture into the middle. */
    memset(dst, 0, (size_t) sf_fb_w * sf_fb_h * 2);
  }
  for (y = 0; y < SF_SCREEN_H; y++) {
    uint16_t *row = dst + (size_t) y * sf_scale * sf_fb_w;
    uint16_t *d = row + (size_t) SF_SCR_X0 * sf_scale;
    const uint16_t *s = src + (size_t) y * SF_SCREEN_W;
    for (x = 0; x < SF_SCREEN_W; x++) {
      for (k = 0; k < sf_scale; k++) {
        d[x * sf_scale + k] = s[x];
      }
    }
    /* Replicate the whole row (picture plus side strips), starting from
     * the row start, not from d: in wide mode d is offset by
     * SF_SCR_X0 * sf_scale, and copying a full row from d ran past the
     * end of the buffer (heap overflow, found by ASan at scale 2 + wide
     * during the StarLogo video; it corrupted the heap and broke the
     * following videos). */
    for (k = 1; k < sf_scale; k++) {
      memcpy(row + (size_t) k * sf_fb_w, row, (size_t) sf_fb_w * 2);
    }
  }
}

void
video_copy_in(int n, const uint16_t *image)
{
  video_upscale(g_fb[n & 1], image);
}

void
video_fade_out(int frames)
{
  int i;
  uint16_t *fb = g_fb[1 - g_back];
  for (i = 1; i <= frames; i++) {
    plat_present(fb, 256 - 256 * i / frames);
    frame_wait(1);
  }
  g_display_br = 0; /* stays black until video_fade_in */
}

void
video_fade_in(int frames)
{
  int i;
  uint16_t *fb = g_fb[1 - g_back];
  for (i = 1; i <= frames; i++) {
    plat_present(fb, 256 * i / frames);
    frame_wait(1);
  }
  g_display_br = 256;
}

void
frame_wait(int ticks)
{
  plat_pad(); /* pump events */
  music_poll();
  if (ticks > 0) {
    plat_sleep_ms((uint32_t) ticks * FRAME_MS);
  }
  vbl_deadline = plat_ticks_ms();
}

void
frame_defer(int ticks)
{
  vbl_deadline = plat_ticks_ms() + (uint32_t) ticks * FRAME_MS;
}

void
frame_sync(void)
{
  uint32_t now = plat_ticks_ms();
  plat_pad();
  music_poll();
  if ((int32_t) (vbl_deadline - now) > 0) {
    plat_sleep_ms(vbl_deadline - now);
  }
}
