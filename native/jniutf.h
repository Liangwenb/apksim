// Android libraries sometimes pass standard UTF-8 to NewStringUTF. HotSpot expects modified UTF-8:
// each supplementary character must be a pair of three-byte surrogate encodings. Keep the other
// bytes verbatim, including a modified NUL (C0 80) and any already encoded surrogates.
#pragma once
#include <jni.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static int utf8_quad(const unsigned char *p) {
  if (*p < 0xf0 || *p > 0xf4 || (p[1] & 0xc0) != 0x80 ||
      (p[2] & 0xc0) != 0x80 || (p[3] & 0xc0) != 0x80) return 0;
  return !(*p == 0xf0 && p[1] < 0x90) && !(*p == 0xf4 && p[1] >= 0x90);
}

static jstring JNICALL s_new_string_utf(JNIEnv *env, const char *text) {
  if (!text) return jni_orig->NewStringUTF(env, text);
  const unsigned char *p = (const unsigned char *)text;
  while (*p && !utf8_quad(p)) p++;
  if (!*p || !jni_guest_call(env, __builtin_return_address(0))) return jni_orig->NewStringUTF(env, text);

  size_t prefix = (const char *)p - text, tail = strlen((const char *)p);
  // At most six output bytes per four input bytes, plus the terminator.
  unsigned char *buf = malloc(prefix + tail + tail / 2 + 1);
  if (!buf) {
    jclass oom = (*env)->FindClass(env, "java/lang/OutOfMemoryError");
    if (oom) (*env)->ThrowNew(env, oom, "NewStringUTF");
    return NULL;
  }
  memcpy(buf, text, prefix);
  unsigned char *q = buf + prefix;
  while (*p) {
    if (!utf8_quad(p)) {
      *q++ = *p++;
      continue;
    }
    uint32_t code = ((*p & 7) << 18) | ((p[1] & 63) << 12) | ((p[2] & 63) << 6) | (p[3] & 63);
    code -= 0x10000;
    *q++ = 0xed;
    *q++ = 0xa0 | (code >> 16);
    *q++ = 0x80 | ((code >> 10) & 63);
    *q++ = 0xed;
    *q++ = 0xb0 | ((code >> 6) & 15);
    *q++ = 0x80 | (code & 63);
    p += 4;
  }
  *q = 0;
  jstring result = jni_orig->NewStringUTF(env, (const char *)buf);
  free(buf);
  return result;
}
