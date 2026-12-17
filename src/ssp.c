/* MegaZeux
 *
 * Copyright (C) 2026 Alice Rowan <petrifiedrowan@gmail.com>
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

#include "ssp.h"

#include <stdint.h>
#include <stdlib.h>

/* Stack Smashing Protector variable defines for compilers/libcs that do not
 * automatically provide their own. If the stack protector is enabled, this
 * needs to be linked once and everywhere.
 *
 * These days, this is mostly just for Amiga.
 */
#if UINTPTR_MAX > UINT32_MAX
#define DEFAULT_GUARD 0x983549f319f502aeull
#else
#define DEFAULT_GUARD 0x923e9430ul
#endif

/* This should be initialized by libc, but set a default value just in case. */
MZX_ATTRIBUTE_USED
uintptr_t __stack_chk_guard = DEFAULT_GUARD;

MZX_ATTRIBUTE_USED
void __stack_chk_fail(void)
{
  abort();
}

MZX_ATTRIBUTE_USED
void __stack_chk_fail_local(void)
{
  __stack_chk_fail();
}
