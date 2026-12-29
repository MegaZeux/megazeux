/* MegaZeux
 *
 * Copyright (C) 2024-2026 Alice Rowan <petrifiedrowan@gmail.com>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */

#include "arch.h"
#include "arch_features.h"

/* TODO: MSVC and Watcom ASM */
#ifdef ARCHITECTURE_IS_X86

/* Note: old versions of GCC (encountered in GCC 4.1) can't clobber ebx
 * when PIC is enabled, so save and restore ebx in the cpuid and SSE2 tests.
 * This doesn't affect compiler versions that support AVX.
 */
static inline boolean has_cpuid(void)
{
#ifdef ARCHITECTURE_IS_X86_64
  return true;

#elif defined(__GNUC__) || defined(__clang__)
  unsigned tmp;
  __asm__(
    "push %%ebx"            "\n\t" // see PIC+ebx note
    "pushf"                 "\n\t" // save eflags
    "pop %%eax"             "\n\t" // load eflags
    "xor $0x200000, %%eax"  "\n\t" // invert ID bit in eflags
    "mov %%eax, %%ebx"      "\n\t"
    "push %%eax"            "\n\t" // save modified eflags
    "popf"                  "\n\t"
    "pushf"                 "\n\t"
    "pop %%eax"             "\n\t" // reload modified(?) eflags
    "xor %%ebx, %%eax"      "\n\t" // should be 0
    "pop %%ebx"             "\n\t"
    : "=a"(tmp)
  );
  if(tmp)
    return false;
  return true;

#else
  return false;
#endif
}
#endif

boolean mzx_architecture_has_sse2(void)
{
#ifdef ARCHITECTURE_IS_X86_64
  return true;

#elif defined(ARCHITECTURE_IS_X86)
  static boolean checked = false;
  static boolean has_sse2 = false;
  if(!checked)
  {
    unsigned eax = 1;
    unsigned edx;

    if(has_cpuid())
    {
#if defined(__GNUC__) || defined(__clang__)
      __asm__(
        "push %%ebx"  "\n\t" // see PIC+ebx note
        "cpuid"       "\n\t"
        "pop %%ebx"   "\n\t"
        : "=d"(edx), "+a"(eax)
        :
        : "ecx"
      );
      if((edx & (3 << 25)) == 3 << 25) /* SSE + SSE2 */
        has_sse2 = true;
#endif
    }
    checked = true;
  }
  return has_sse2;

#else
  return false;
#endif
}

boolean mzx_architecture_has_avx(void)
{
#if defined(ARCHITECTURE_IS_X86) && defined(MZX_COMPILER_HAS_AVX_SUPPORT)
  static boolean checked = false;
  static boolean has_avx = false;
  if(!checked)
  {
    if(has_cpuid())
    {
#if defined(__GNUC__) || defined(__clang__)
#define CPUID_1_AVX_XGETBV ((1 << 28) | (1 << 27))
#define XGETBV_XMM_YMM_ENABLED ((1 << 2) | (1 << 1))
      int eax = 1;
      int ecx;
      __asm__(
        "cpuid"
        : "=c"(ecx), "+a"(eax)
        :
        : "ebx", "edx"
      );
      if((ecx & CPUID_1_AVX_XGETBV) == CPUID_1_AVX_XGETBV)
      {
        ecx = 0;
        __asm__(
          "xgetbv"
          : "=a"(eax), "+c"(ecx)
          :
          : "edx"
        );
        if((eax & XGETBV_XMM_YMM_ENABLED) == XGETBV_XMM_YMM_ENABLED)
          has_avx = true;
      }
#endif
    }
    checked = true;
  }
  return has_avx;

#else
  return false;
#endif
}

boolean mzx_architecture_has_avx2(void)
{
#if defined(ARCHITECTURE_IS_X86) && defined(MZX_COMPILER_HAS_AVX_SUPPORT)
  static boolean checked = false;
  static boolean has_avx2 = false;

  if(!checked)
  {
    if(mzx_architecture_has_avx())
    {
#if defined(__GNUC__) || defined(__clang__)
      int eax = 7;
      int ecx = 0;
      int ebx;
      __asm__(
        "cpuid"
        : "=b"(ebx), "+a"(eax), "+c"(ecx)
        :
        : "edx"
      );
      if(ebx & (1 << 5)) /* AVX2 */
        has_avx2 = true;
#endif
    }
    checked = true;
  }
  return has_avx2;

#else
  return false;
#endif
}


#if defined(ARCHITECTURE_IS_ARM) && !defined(ARCHITECTURE_IS_ARM64)
/* iOS processor feature detection header (32-bit). */
#if defined(__APPLE__)
#include <sys/sysctl.h>
static boolean has_neon_check(void)
{
  size_t val = 0;
  size_t sz = sizeof(val);
  int ret = sysctlbyname("hw.optional.neon", &val, &sz, NULL, 0);
  return (ret == 0 && val);
}

/* Android API <18 feature detection via /proc/cpuinfo (32-bit). */
#elif defined(__ANDROID__) && (!defined(__ANDROID_API__) || __ANDROID_API__ < 18)
#include <stdio.h>
#warning hey this really sucks, please replace for 2.94

static boolean has_neon_check(void)
{
  char buffer[1024];
  FILE *fp = fopen_unsafe("/proc/cpuinfo", "r");
  if(!fp)
    return false;

  while(fgets(buffer, sizeof(buffer), fp))
  {
    if(strstr(buffer, "neon") == NULL && strstr(buffer, "asimd") == NULL)
      continue;

    fclose(fp);
    return true;
  }
  fclose(fp);
  return false;
}

/* Linux processor feature detection headers (32-bit). */
#elif defined(MZX_HAS_GETAUXVAL)
#include <sys/auxv.h>
#include <asm/hwcap.h>
static boolean has_neon_check(void)
{
  unsigned long tmp = getauxval(AT_HWCAP);
  return !!(tmp & HWCAP_NEON);
}

/* Anything with intrinsics visible here has Neon enabled globally (32-bit)? */
#elif (defined(__ARM_ARCH) && __ARM_ARCH >= 8) || defined(__ARM_NEON)
#define has_neon_check() true

/* No intrinsics and no runtime check available; disable. */
#else
#define has_neon_check() false
#endif
#endif /* ARCHITECTURE_IS_ARM && !ARCHITECTURE_IS_ARM64 */

boolean mzx_architecture_has_neon(void)
{
#ifdef ARCHITECTURE_IS_ARM64
  return true;

#elif defined(ARCHITECTURE_IS_ARM)
  static boolean checked = false;
  static boolean has_neon = false;

  if(!checked)
  {
    has_neon = has_neon_check();
    checked = true;
  }
  return has_neon;

#else
  return false;
#endif
}

boolean mzx_architecture_has_sve(void)
{
  return false;
}


#if defined(ARCHITECTURE_IS_RISCV) && defined(MZX_HAS_GETAUXVAL)
#include <sys/auxv.h>
// The position of this is standard but none of the headers seem to agree
// on the define name or on which extensions actually get defines.
#define MZX_HWCAP_ISA_V (1ul << ('V'-'A'))

boolean mzx_architecture_has_rvv(void)
{
  int tmp = getauxval(AT_HWCAP);
  return !!(tmp & MZX_HWCAP_ISA_V);
}
#else
boolean mzx_architecture_has_rvv(void)
{
  return false;
}
#endif


#ifdef ARCHITECTURE_IS_PPC
#if defined(MZX_HAS_GETAUXVAL)
#include <sys/auxv.h>
#include <asm/cputable.h>
static int has_altivec_check(void)
{
  unsigned long tmp = getauxval(AT_HWCAP);
  return !!(tmp & PPC_FEATURE_HAS_ALTIVEC) + !!(tmp & PPC_FEATURE_HAS_VSX);
}

#elif defined(__APPLE__) || defined(__NetBSD__) || defined(__OpenBSD__)
#include <sys/sysctl.h>
/* https://developer.apple.com/library/archive/documentation/Performance/Conceptual/CodeSpeed/Articles/HardwareTuning.html */
static int has_altivec_check(void)
{
#if defined(__APPLE__)
  int mib[2] = { CTL_HW, HW_VECTORUNIT };
#else
  int mib[2] = { CTL_MACHDEP, CPU_ALTIVEC };
#endif
  int has_ve = 0;
  size_t has_ve_sz = sizeof(has_ve);

  if(sysctl(mib, MZX_ARRAY_SIZE(mib), &has_ve, &has_ve_sz, NULL, 0) < 0)
    return 0;

  return has_ve != 0;
}

/* AmigaOS 4, MorphOS, others; brute force w/ illegal instruction handler. */
#elif !defined(CONFIG_WII) && !defined(CONFIG_WIIU)
/*
  Simple DirectMedia Layer
  Copyright (C) 1997-2026 Sam Lantinga <slouken@libsdl.org>

  This software is provided 'as-is', without any express or implied
  warranty.  In no event will the authors be held liable for any damages
  arising from the use of this software.

  Permission is granted to anyone to use this software for any purpose,
  including commercial applications, and to alter it and redistribute it
  freely, subject to the following restrictions:

  1. The origin of this software must not be misrepresented; you must not
     claim that you wrote the original software. If you use this software
     in a product, an acknowledgment in the product documentation would be
     appreciated but is not required.
  2. Altered source versions must be plainly marked as such, and must not be
     misrepresented as being the original software.
  3. This notice may not be removed or altered from any source distribution.
*/
#include <setjmp.h>
#include <signal.h>

static jmp_buf jmpbuf;
static void illegal_instruction(int sig)
{
  (void)sig;
  longjmp(jmpbuf, 1);
}

static int has_altivec_check(void)
{
  void (*handler)(int sig);
  volatile int ret = 0;

  handler = signal(SIGILL, illegal_instruction);
  if(setjmp(jmpbuf) == 0)
  {
    __asm__ volatile(
      "mtspr 256, %0\n\t"
      /* amigaos-cross-toolchain doesn't pass -many (or -maltivec) by default */
      // "vand %%v0, %%v0, %%v0"
      ".byte 0x10, 0x00, 0x04, 0x04"
      :
      : "r"(-1)
    );
    ret = 1;
  }
  signal(SIGILL, handler);

  return ret;
}
/* end code borrowed from SDL3 */

#else
#define has_altivec_check() false
#endif
#endif /* ARCHITECTURE_IS_PPC */

boolean mzx_architecture_has_altivec(void)
{
#ifdef ARCHITECTURE_IS_PPC
  static boolean checked = false;
  static boolean has_altivec = false;

  if(!checked)
  {
    has_altivec = has_altivec_check() >= 1;
    checked = true;
  }
  return has_altivec;
#else
  return false;
#endif
}

boolean mzx_architecture_has_altivec_vsx(void)
{
#ifdef ARCHITECTURE_IS_PPC
  static boolean checked = false;
  static boolean has_vsx = false;

  if(!checked)
  {
    has_vsx = has_altivec_check() >= 2;
    checked = true;
  }
  return has_vsx;
#else
  return false;
#endif
}


#if defined(ARCHITECTURE_IS_LOONGARCH)
#if defined(MZX_HAS_GETAUXVAL)
#include <sys/auxv.h>
#include <asm/hwcap.h>
static boolean has_hwcap(unsigned long hwcap)
{
  unsigned long ret = getauxval(AT_HWCAP);
  return !!(ret & hwcap);
}
#define has_lsx_check() has_hwcap(HWCAP_LOONGARCH_LSX)
#define has_lasx_check() has_hwcap(HWCAP_LOONGARCH_LASX)

#else
#define has_lsx_check() false
#define has_lasx_check() false
#endif
#endif /* ARCHITECTURE_IS_LOONGARCH */

boolean mzx_architecture_has_lsx(void)
{
#ifdef ARCHITECTURE_IS_LOONGARCH
  static boolean checked = false;
  static boolean has_lsx = false;

  if(!checked)
  {
    has_lsx = has_lsx_check();
    checked = true;
  }
  return has_lsx;
#else
  return false;
#endif
}

boolean mzx_architecture_has_lasx(void)
{
#ifdef ARCHITECTURE_IS_LOONGARCH
  static boolean checked = false;
  static boolean has_lasx = false;

  if(!checked)
  {
    has_lasx = has_lasx_check();
    checked = true;
  }
  return has_lasx;
#else
  return false;
#endif
}
