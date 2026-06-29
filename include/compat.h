/**git
 * @file compat.h
 * @brief Compatibility layer for C23 features on older standards (C99/C11/C17).
 */
#ifndef AIC_COMPAT_H
#define AIC_COMPAT_H

/* Keywords that became built-in in C23 */
#if __STDC_VERSION__ < 202311L
  #include <stdbool.h>
  #include <stddef.h>

  #define nullptr NULL
#endif

/* Compiler attributes — independent of standard version */
#if __STDC_VERSION__ >= 202311L
  #define AIC_NODISCARD       [[nodiscard]]
  #define AIC_MAYBE_UNUSED    [[maybe_unused]]
  #define AIC_DEPRECATED(msg) [[deprecated(msg)]]
  #define AIC_NORETURN        [[noreturn]]
#elif defined(__GNUC__) || defined(__clang__)
  #define AIC_NODISCARD       __attribute__((warn_unused_result))
  #define AIC_MAYBE_UNUSED    __attribute__((unused))
  #define AIC_DEPRECATED(msg) __attribute__((deprecated(msg)))
  #define AIC_NORETURN        __attribute__((noreturn))
#else
  #define AIC_NODISCARD
  #define AIC_MAYBE_UNUSED
  #define AIC_DEPRECATED(msg)
  #define AIC_NORETURN
#endif

#endif // AIC_COMPAT_H

