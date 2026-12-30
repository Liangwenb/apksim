// Build with the JDK include paths and link to libjvm to exercise HotSpot's real NewStringUTF.
#include <assert.h>
#include <jni.h>
#include <stdio.h>
#include <string.h>

static const struct JNINativeInterface_ *jni_orig;
static int guest = 1;
static int jni_guest_call(JNIEnv *env, const void *caller) { return guest; }
#include "../../native/jniutf.h"

static void check(JNIEnv *env, const char *s, const jchar *expected, jsize n) {
  jstring text = s_new_string_utf(env, s);
  assert(text && (*env)->GetStringLength(env, text) == n);
  const jchar *actual = (*env)->GetStringChars(env, text, NULL);
  assert(actual && !memcmp(expected, actual, n * sizeof *actual));
  (*env)->ReleaseStringChars(env, text, actual);
  (*env)->DeleteLocalRef(env, text);
}

int main(void) {
  JavaVM *vm;
  JNIEnv *env;
  JavaVMInitArgs init = {.version = JNI_VERSION_1_8};
  assert(JNI_CreateJavaVM(&vm, (void **)&env, &init) == JNI_OK);
  jni_orig = *env;
  check(env, "", (jchar[]){0}, 0);
  check(env, "A中文", (jchar[]){'A', 0x4e2d, 0x6587}, 3);
  check(env, "😀Z}", (jchar[]){0xd83d, 0xde00, 'Z', '}'}, 4);
  check(env, "\xf0\x90\x80\x80\xf4\x8f\xbf\xbf", (jchar[]){0xd800, 0xdc00, 0xdbff, 0xdfff}, 4);
  check(env, "\xc0\x80\xed\xa0\xbd\xed\xb8\x80", (jchar[]){0, 0xd83d, 0xde00}, 3);
  check(env, "😀\xc0\x80\xed\xa0\xbd\xed\xb8\x80中😀", (jchar[]){0xd83d,0xde00,0,0xd83d,0xde00,0x4e2d,0xd83d,0xde00}, 8);
  const char *bad[] = {"\xf0", "\xf0\x90", "\xf0\x90\x80", "\xf0\x80\x80\x80", "\xf4\x90\x80\x80"};
  for (size_t i = 0; i < sizeof bad / sizeof *bad; i++) assert(!utf8_quad((const unsigned char *)bad[i]));
  int n = 300000;
  char *large = malloc(n + 6);
  memset(large, 'a', n);
  strcpy(large + n, "😀}");
  jstring text = s_new_string_utf(env, large);
  assert((*env)->GetStringLength(env, text) == n + 3);
  jchar end[3];
  (*env)->GetStringRegion(env, text, n, 3, end);
  assert(end[0] == 0xd83d && end[1] == 0xde00 && end[2] == '}');
  free(large);
  guest = 0;
  jstring host = s_new_string_utf(env, "😀Z}");
  jstring direct = (*env)->NewStringUTF(env, "😀Z}");
  const jchar *expected = (*env)->GetStringChars(env, direct, NULL);
  check(env, "😀Z}", expected, (*env)->GetStringLength(env, direct));
  (*env)->ReleaseStringChars(env, direct, expected);
  assert(host && !(*env)->ExceptionCheck(env));
  (*vm)->DestroyJavaVM(vm);
  puts("PASS: BMP, supplementary, boundaries, modified NUL and surrogates, mixed, invalid prefix, 300KB, host");
}
