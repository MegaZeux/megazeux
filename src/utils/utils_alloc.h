/* MegaZeux
 *
 * Copyright (C) 2007 Alistair John Strachan <alistair@devzero.co.uk>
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
 * Standalone copy of the check_alloc functions so the utils can link fewer
 * core objects from MZX.
 */

#ifndef MEGAZEUX_UTILS_ALLOC_H
#define MEGAZEUX_UTILS_ALLOC_H

#include "../compat.h"

MEGAZEUX_BEGIN_DECLS

#include "../platform/platform_main.h"

#ifdef MZX_UTILS_SSP_HACK
#include "../ssp.c"
#endif

#include <stdlib.h>

#define mzx_io_malloc(size) malloc((size))
#define mzx_io_calloc(nmemb, size) calloc((nmemb), (size))
#define mzx_io_realloc(ptr, size) realloc((ptr), (size))

#ifdef CONFIG_CHECK_ALLOC

MZX_LIBCORE void *mzx_out_of_memory_check(void *p, const char *file, int line)
{
  if(!p)
  {
    fprintf(stderr, "Out of memory in %s:%d\n", file, line);
    fflush(stderr);
    exit(-1);
  }
  return p;
}

#endif

MEGAZEUX_END_DECLS

#endif /* MEGAZEUX_UTILS_ALLOC_H */
