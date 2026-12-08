/* sf_vita.h - Vita-only helpers: data directory + boot log.
 * Only compiled on Vita (vita/CMakeLists.txt); call sites are guarded with
 * #ifdef __vita__. On other platforms this header declares nothing. */
#ifndef SF_VITA_H
#define SF_VITA_H

#ifdef __vita__
/* Player data lives under ux0:data/starfighter/ (see the Vita Porting
 * Guide, docs/input-audio-files.md): resources, saves, config, logs. */
#define VITA_DATA_DIR "ux0:data/starfighter"
#define VITA_RESOURCE_DIR "ux0:data/starfighter/SF_Resources/"
#define VITA_CONFIG_FILE "ux0:data/starfighter/config.txt"
#define VITA_BOOT_LOG "ux0:data/starfighter/boot.log"
#define VITA_PERF_LOG "ux0:data/starfighter/perf.log"

void vita_ensure_data_dir(void);
/* Append one line to boot.log (creates the data dir first). Crash-safe:
 * opens, writes and closes on every call. */
void vita_log(const char *fmt, ...);
#endif /* __vita__ */

#endif /* SF_VITA_H */
