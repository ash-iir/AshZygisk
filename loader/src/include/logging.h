#ifndef LOGGING_H
#define LOGGING_H

#include <errno.h>
#include <string.h>

#include <android/log.h>

#include "misc.h"

#ifndef LOG_TAG
  #define LOG_TAG "zygisk-core" LP_SELECT("32", "64")
#endif

/* INFO: Release builds pass -DNDEBUG. Logcat is world-readable on the tags
         detectors scan (zygisk-core64 and the rest), so release keeps every
         android_log call out of the binary. Debug builds still log. */
#ifdef NDEBUG
  #define LOGD(...) do { } while (0)
  #define LOGV(...) do { } while (0)
  #define LOGI(...) do { } while (0)
  #define LOGW(...) do { } while (0)
  #define LOGE(...) do { } while (0)
  #define LOGF(...) do { } while (0)
#else
  #define LOGD(...) __android_log_print(ANDROID_LOG_DEBUG, LOG_TAG, __VA_ARGS__)
  #define LOGV(...) __android_log_print(ANDROID_LOG_VERBOSE, LOG_TAG, __VA_ARGS__)
  #define LOGI(...) __android_log_print(ANDROID_LOG_INFO, LOG_TAG, __VA_ARGS__)
  #define LOGW(...) __android_log_print(ANDROID_LOG_WARN, LOG_TAG, __VA_ARGS__)
  #define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, LOG_TAG, __VA_ARGS__)
  #define LOGF(...) __android_log_print(ANDROID_LOG_FATAL, LOG_TAG, __VA_ARGS__)
#endif

#define PLOGE(fmt, args...) LOGE(fmt " failed with %d: %s", ##args, errno, strerror(errno))

#endif /* LOGGING_H */
