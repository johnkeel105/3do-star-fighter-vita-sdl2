/* sf_vita.c - Vita-only helpers: data directory + boot log.
 * Vita-only file: listed in vita/CMakeLists.txt, not in the desktop build. */
#include "sf_vita.h"

#ifdef __vita__
#include <stdio.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/types.h>

void
vita_ensure_data_dir(void)
{
  mkdir(VITA_DATA_DIR, 0777);
}

void
vita_log(const char *fmt, ...)
{
  FILE *f;
  va_list ap;
  vita_ensure_data_dir();
  f = fopen(VITA_BOOT_LOG, "a");
  if (!f) {
    return;
  }
  va_start(ap, fmt);
  vfprintf(f, fmt, ap);
  va_end(ap);
  fputc('\n', f);
  fclose(f);
}
#endif /* __vita__ */
