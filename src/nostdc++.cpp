/* MegaZeux
 *
 * Copyright (C) 2020-2026 Alice Rowan <petrifiedrowan@gmail.com>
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

/**
 * Compatibility functions for C++ when not linking libstdc++/libc++.
 * For platforms (Xcode, Nintendo Switch) or configurations (currently none)
 * that require linking one of those, this file can be disregarded.
 */

#include "compat.h"
#include "platform/log.h"

#include <stdio.h>
#include <stdlib.h>
#include <new>

#ifdef IS_CXX_11
#define throw_bad_alloc
#else
#define throw_bad_alloc throw(std::bad_alloc)
#endif

namespace std {
  const nothrow_t nothrow
#if !defined(IS_CXX_11) || \
 (defined(__apple_build_version__) && __apple_build_version__ < 9000000)
  /* Shut up GCC 4, old Xcode compile errors */ = {}
#endif
  ;
}

extern "C" void __cxa_pure_virtual();
extern "C" void __cxa_pure_virtual()
{
  fprintf(mzxerr, "Attempted to call pure virtual function! Aborting!\n");
  fflush(mzxerr);
  exit(1);
}

extern "C" void __cxa_deleted_virtual();
extern "C" void __cxa_deleted_virtual()
{
  fprintf(mzxerr, "Attempted to call deleted virtual function! Aborting!\n");
  fflush(mzxerr);
  exit(1);
}

void *operator new(size_t count) throw_bad_alloc
{
  void *ptr = mzx_io_malloc(count);
  if(!ptr)
  {
    // Allocation failed in thread--abort!
    fprintf(mzxerr, "Failed to allocate memory for new! Aborting!\n");
    fflush(mzxerr);
    exit(1);
  }
  return ptr;
}

void *operator new[](size_t count) throw_bad_alloc
{
  void *ptr = mzx_io_malloc(count);
  if(!ptr)
  {
    // Allocation failed in thread--abort!
    fprintf(mzxerr, "Failed to allocate memory for new[]! Aborting!\n");
    fflush(mzxerr);
    exit(1);
  }
  return ptr;
}

void *operator new(size_t count, const std::nothrow_t &n) noexcept
{
  return mzx_io_malloc(count);
}

void *operator new[](size_t count, const std::nothrow_t &n) noexcept
{
  return mzx_io_malloc(count);
}

void operator delete(void *ptr) noexcept
{
  free(ptr);
}

void operator delete[](void *ptr) noexcept
{
  free(ptr);
}

void operator delete(void *ptr, const std::nothrow_t &n) noexcept
{
  free(ptr);
}

void operator delete[](void *ptr, const std::nothrow_t &n) noexcept
{
  free(ptr);
}
