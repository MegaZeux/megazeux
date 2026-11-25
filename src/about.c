/* MegaZeux
 *
 * Copyright (C) 2023-2026 Alice Rowan <petrifiedrowan@gmail.com>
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

#include "about.h"
#include "resource.h"
#include "window.h"
#include "algorithm/arch.h"
#include "algorithm/arch_features.h"
#include "algorithm/bitmath.h"
#include "algorithm/string_compare.h"
#include "io/path.h"
#include "io/vio.h"

#include <ctype.h>
#include <zlib.h>

#ifdef CONFIG_SDL
#include "platform/sdl/SDLmzx.h"
#endif
#ifdef CONFIG_XMP
#include <xmp.h>
#endif
#ifdef CONFIG_MIKMOD
#include <mikmod.h>
#endif
#ifdef CONFIG_OPENMPT
#include <libopenmpt/libopenmpt.h>
#endif
#ifdef CONFIG_LIBPNG
#include <png.h>
#endif
#ifdef CONFIG_VORBIS
#if !defined(CONFIG_TREMOR) && !defined(CONFIG_STB_VORBIS)
#include <vorbis/codec.h>
#endif
#endif

#ifndef VERSION_DATE
#define VERSION_DATE
#endif

#ifdef VERSION_HEAD
#define VERSION_HEAD_STR " ~9\xf9 ~f" VERSION_HEAD ""
#else
#define VERSION_HEAD_STR
#endif

#define ABOUT_X       0
#define ABOUT_Y       1
#define ABOUT_WIDTH   80
#define ABOUT_HEIGHT  23
#define MAX_FILES     8
#define MAX_LICENSE   (1 << 18) /* 256k should be enough for a license... */

#define PATRON_TITLE "~bStolen Airship Club"
#define BG_COLOR "@1"
#define RESET_COLOR "~9@1"
#define NO_CHAR "    "
static const char * const patrons[] =
{
  "~e@0 \xf7 " BG_COLOR " Dr. Lancer-X",
  "~9@0 a ~f" BG_COLOR " asgromo",
  NO_CHAR "<1 anonymous patron>"
};

#ifdef CONFIG_LIBPNG
static char *png_version_string(char version_str[16], png_uint_32 version)
{
  int v = (int)version;
  snprintf(version_str, 16, "%d.%d.%d", v / 10000, (v / 100) % 100, v % 100);

  return version_str;
}
#endif

struct about_label
{
  char *buffer;
  size_t len;
  size_t alloc;
};

MZX_ATTRIBUTE_PRINTF(1, 2)
static char *about_line(const char *fmt, ...)
{
  va_list args;
  char buf[ABOUT_WIDTH - 5];
  char *str;
  size_t len;

  va_start(args, fmt);
  vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);

  len = strlen(buf) + 1;
  str = (char *)mzx_io_malloc(len);
  if(str)
    memcpy(str, buf, len);

  return str;
}

MZX_ATTRIBUTE_PRINTF(2, 3)
static boolean about_label_append(struct about_label *txt, const char *fmt, ...)
{
  va_list args;
  char buf[256];
  size_t len;

  va_start(args, fmt);
  len = (size_t)vsnprintf(buf, sizeof(buf), fmt, args);
  va_end(args);

  if(len > sizeof(buf))
  {
    len = sizeof(buf) - 1;
    buf[len] = '\0';
  }

  if(len >= txt->alloc - txt->len)
  {
    size_t new_alloc;
    void *tmp;

    new_alloc = mzx_round_to_power_of_two(txt->len + len + 1);
    new_alloc = MZX_MAX(new_alloc, 64);
    if(new_alloc < txt->alloc)
      return false;

    tmp = mzx_io_realloc(txt->buffer, new_alloc);
    if(!tmp)
      return false;

    txt->buffer = (char *)tmp;
    txt->alloc = new_alloc;
  }

  memcpy(txt->buffer + txt->len, buf, len + 1);
  txt->len += len;
  return true;
}

static void about_label_shrink(struct about_label *txt)
{
  void *tmp;
  if(!txt->alloc || txt->len >= txt->alloc - 1)
    return;

  tmp = mzx_io_realloc(txt->buffer, txt->len + 1);
  if(tmp)
  {
    txt->buffer = (char *)tmp;
    txt->alloc = txt->len + 1;
  }
}

static void about_label_destroy(struct about_label *txt)
{
  free(txt->buffer);
  txt->buffer = NULL;
}

#if ARCH_BYTE_ORDER == ARCH_LIL_ENDIAN
#define ENDIAN_STR "le"
#elif ARCH_BYTE_ORDER == ARCH_BIG_ENDIAN
#define ENDIAN_STR "be"
#else
#define ENDIAN_STR "?e"
#endif

static void get_features(struct about_label *txt)
{
  about_label_append(txt, ARCHITECTURE_NAME " " ENDIAN_STR);

  if(mzx_architecture_has_sse2())
    about_label_append(txt, " sse2");
  if(mzx_architecture_has_avx())
    about_label_append(txt, " avx");
  if(mzx_architecture_has_avx2())
    about_label_append(txt, " avx2");

  if(mzx_architecture_has_neon())
    about_label_append(txt, " neon");
  if(mzx_architecture_has_sve())
    about_label_append(txt, " sve");

  if(mzx_architecture_has_rvv())
    about_label_append(txt, " rvv");

  if(mzx_architecture_has_altivec())
    about_label_append(txt, " vmx");
  if(mzx_architecture_has_altivec_vsx())
    about_label_append(txt, " vsx");

  if(mzx_architecture_has_lsx())
    about_label_append(txt, " lsx");
  if(mzx_architecture_has_lasx())
    about_label_append(txt, " lasx");
}

/**
 * Build the "About MegaZeux" list text, including all version information.
 */
static boolean about_info_label(struct about_label *txt)
{
  boolean ret;

  if(!about_label_append(txt,
   "~fMegaZeux " VERSION VERSION_DATE VERSION_HEAD_STR "\n"
   "~c" PLATFORM " ~9\xf9 "))
    return false;
  get_features(txt);

  if(!about_label_append(txt, "\n\n"))
    return false;

  if(!about_label_append(txt, RESET_COLOR
   "MegaZeux is free software licensed under the\n"
   "GNU GPL version 2 and comes with NO WARRANTY.\n\n"))
    return false;

#ifdef CONFIG_SDL
  {
    int ver_compiled = sdl_compiled_version();
    int ver_linked = sdl_linked_version();

    if(ver_compiled != ver_linked)
    {
      ret = about_label_append(txt,
       RESET_COLOR "SDL: ~7%u.%u.%u ~9(compiled: %u.%u.%u)\n",
       SDL_VERSIONNUM_MAJOR(ver_linked),
       SDL_VERSIONNUM_MINOR(ver_linked),
       SDL_VERSIONNUM_MICRO(ver_linked),
       SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION);
    }
    else
    {
      ret = about_label_append(txt, RESET_COLOR "SDL: ~7%u.%u.%u\n",
       SDL_MAJOR_VERSION, SDL_MINOR_VERSION, SDL_MICRO_VERSION);
    }
    if(!ret)
      return false;
  }
#endif

#ifdef CONFIG_XMP
  if(strcmp(XMP_VERSION, xmp_version))
  {
    ret = about_label_append(txt,
     RESET_COLOR "libxmp: ~7%s ~9(compiled: " XMP_VERSION ")\n", xmp_version);
  }
  else
    ret = about_label_append(txt, RESET_COLOR "libxmp: ~7%s\n", xmp_version);

  if(!ret)
    return false;
#endif

#ifdef CONFIG_MIKMOD
  {
    long compiled = LIBMIKMOD_VERSION;
    long ver = MikMod_GetVersion();

    if(compiled != ver)
    {
      ret = about_label_append(txt,
       RESET_COLOR "MikMod: ~7%ld.%ld.%ld ~9(compiled: %ld.%ld.%ld)\n",
       ver >> 16, (ver >> 8) & 0xff, ver & 0xff,
       compiled >> 16, (compiled >> 8) & 0xff, compiled & 0xff);
    }
    else
    {
      ret = about_label_append(txt, RESET_COLOR "MikMod: ~7%ld.%ld.%ld\n",
       ver >> 16, (ver >> 8) & 0xff, ver & 0xff);
    }
    if(!ret)
      return false;
  }
#endif

#ifdef CONFIG_MODPLUG
  if(!about_label_append(txt, RESET_COLOR "libmodplug\n"))
    return false;
#endif

#ifdef CONFIG_OPENMPT
  {
    const char *compiled = OPENMPT_API_VERSION_STRING;
    const char *ver = openmpt_get_string("library_version");

    if(strcmp(ver, compiled))
    {
      ret = about_label_append(txt,
       RESET_COLOR "libopenmpt: ~7%s ~9(compiled: %s)\n", ver, compiled);
    }
    else
      ret = about_label_append(txt, RESET_COLOR "libopenmpt: ~7%s\n", ver);

    if(!ret)
      return false;
  }
#endif

  if(strcmp(ZLIB_VERSION, zlibVersion()))
  {
    ret = about_label_append(txt,
     RESET_COLOR "zlib: ~7%s ~9(compiled: " ZLIB_VERSION ")\n", zlibVersion());
  }
  else
    ret = about_label_append(txt, RESET_COLOR "zlib: ~7" ZLIB_VERSION "\n");

  if(!ret)
    return false;

#ifdef CONFIG_LIBPNG
  {
    png_uint_32 version_link = png_access_version_number();
    png_uint_32 version_comp = PNG_LIBPNG_VER;
    char version_a[16];
    char version_b[16];

    png_version_string(version_a, version_link);
    png_version_string(version_b, version_comp);

    if(version_link != version_comp)
    {
      ret = about_label_append(txt,
       RESET_COLOR "libpng: ~7%s ~9(compiled: %s)\n", version_a, version_b);
    }
    else
      ret = about_label_append(txt, RESET_COLOR "libpng: ~7%s\n", version_a);

    if(!ret)
      return false;
  }
#endif

#ifdef CONFIG_VORBIS
#if defined(CONFIG_STB_VORBIS)
  ret = about_label_append(txt, RESET_COLOR "stb_vorbis\n");
#elif defined(CONFIG_TREMOR)
  ret = about_label_append(txt, RESET_COLOR "libtremor\n");
#else
  ret = about_label_append(txt, RESET_COLOR  "libvorbis: ~7%s\n",
   vorbis_version_string());
#endif
#endif
  if(!ret)
    return false;

  if(!about_label_append(txt, "\n"
   RESET_COLOR "CONFDIR: ~7" CONFDIR "\n"
   RESET_COLOR "CONFFILE: ~7" CONFFILE "\n"
   RESET_COLOR "SHAREDIR: ~7" SHAREDIR "\n"
   RESET_COLOR "LICENSEDIR: ~7" LICENSEDIR "\n"))
    return false;

  // Report available SIMD/vector software renderers.
  // FIXME: availability may have other runtime requirements!
  // This should be done by calling into the renderer somehow.
  {
    boolean has_sse2 = mzx_architecture_has_sse2();
    boolean has_avx = mzx_architecture_has_avx();
    boolean has_neon = mzx_architecture_has_neon();
    boolean has_sve = mzx_architecture_has_sve();
    boolean has_rvv = mzx_architecture_has_rvv();
    boolean has_altivec = mzx_architecture_has_altivec();
    boolean has_vsx = mzx_architecture_has_altivec_vsx();

    if(has_sse2 || has_avx || has_neon || has_sve || has_rvv ||
     has_altivec || has_vsx)
    {
#ifdef __aarch64__
#define NEON_STRING "Neon(A64 32x4) "
#else
#define NEON_STRING "Neon(32x4) "
#endif
      about_label_append(txt,
        RESET_COLOR "\nExtra software renderers: %s%s%s%s%s%s\n",
        has_sse2 ? "SSE2(32x4) " : "",
        has_avx ? "AVX(32x8) " : "",
        has_neon ? NEON_STRING : "",
        has_sve ? "SVE(32x8) " : "",
        has_rvv ? "RVV(32x8) " : "",
        has_altivec ? has_vsx ? "VSX(32x4)" : "VMX(32x4)" : ""
      );
    }
  }

  about_label_shrink(txt);
  return true;
}

/**
 * Build the "About MegaZeux" patron list text.
 */
static boolean about_patron_label(struct about_label *txt)
{
  size_t i;
  if(!about_label_append(txt,
   PATRON_TITLE "\n" RESET_COLOR "patreon.com/LachesisMZX\n\n"))
    return false;

  for(i = 0; i < MZX_ARRAY_SIZE(patrons); i++)
  {
    if(!about_label_append(txt, RESET_COLOR "%s\n", patrons[i]))
      return false;
  }
  about_label_shrink(txt);
  return true;
}

/**
 * Get the license directory.
 */
static const char *get_license_dir(char *license_dir, size_t len)
{
  if(!path_is_absolute(LICENSEDIR))
  {
    const char *exec_dir = mzx_resource_get_by_id(MZX_EXECUTABLE_DIR);
    if(!exec_dir)
      return "";

    if(path_join(license_dir, len, exec_dir, LICENSEDIR) < 0)
      return "";

    return license_dir;
  }
  else
    return LICENSEDIR;
}

/**
 * Scan license_dir for all applicable license files.
 */
static void load_license_list(char *names[MAX_FILES], char *files[MAX_FILES],
 const char *license_dir)
{
  vdir *dir;
  enum vdir_type type;
  char buf[MAX_PATH];
  char *license = NULL;
  char *license_3rd = NULL;
  int num_files = 0;

  dir = vdir_open(license_dir);
  if(dir)
  {
    // Pass 1: find LICENSE (or LICENSE.) and LICENCE.3rd.
    while(num_files < MAX_FILES)
    {
      if(!vdir_read(dir, buf, sizeof(buf), &type))
        break;
      if(type == DIR_TYPE_DIR)
        continue;

      if((!strcasecmp(buf, "LICENSE") || !strcasecmp(buf, "LICENSE.")) && !license)
      {
        license = about_line("%s", buf);
      }
      else

      if(!strcasecmp(buf, "LICENSE.3rd") && !license_3rd)
      {
        license_3rd = about_line("%s", buf);
      }
    }
    // MegaZeux's license should always go first.
    if(license)
    {
      names[num_files] = about_line("License");
      files[num_files++] = license;
    }
    if(license_3rd)
    {
      names[num_files] = about_line("3rd Party");
      files[num_files++] = license_3rd;
    }

    // Pass 2: add all other license files.
    vdir_rewind(dir);
    while(num_files < MAX_FILES)
    {
      if(!vdir_read(dir, buf, sizeof(buf), &type))
        break;
      if(type == DIR_TYPE_DIR)
        continue;

      if(!strncasecmp(buf, "LICENSE.", 8) && strcasecmp(buf, "LICENSE.3rd") && buf[8])
      {
        names[num_files] = about_line("%-.16s", buf + 8);
        files[num_files++] = about_line("%s", buf);
      }
#ifdef CONFIG_DJGPP
      else

      /* Even if the extensions are completely different, having multiple of
       * these licenses might cause SFN numbers greater than 1. */
      if(!strncasecmp(buf, "LICENS~", 7) && isdigit((unsigned char)buf[7]) &&
       buf[8] == '.' && buf[9] != '\0')
      {
        names[num_files] = about_line("%-.16s", buf + 9);
        files[num_files++] = about_line("%s", buf);
      }
#endif
    }

    vdir_close(dir);
  }
}

static void destroy_license_list(char *names[MAX_FILES], char *files[MAX_FILES])
{
  int i;
  for(i = 0; i < MAX_FILES; i++)
  {
    free(names[i]);
    free(files[i]);
  }
}

// TODO: text editor element would be preferable here.
// please kill this entire function with fire in a future release
static char **load_license(const char *filename, int *_lines)
{
  vfile *fp;
  char **arr = (char **)mzx_io_malloc(32 * sizeof(char *));
  char **tmp;
  boolean tab;
  size_t lines_alloc = 32;
  size_t lines = 0;
  size_t total = 0;
  size_t len;
  size_t sz;
  size_t i;
  size_t j;

  if(!arr)
    return NULL;

  fp = vfopen_unsafe(filename, "r");
  if(fp)
  {
    char buf[256];

    while(vfsafegets(buf, sizeof(buf), fp))
    {
      if(lines >= lines_alloc)
      {
        lines_alloc *= 2;
        tmp = (char **)mzx_io_realloc(arr, lines_alloc * sizeof(char *));
        if(!tmp)
          break;
        arr = tmp;
      }
      tab = false;
      len = strlen(buf);
      sz = len + 1;
      for(i = 0; i < len; i++)
      {
        if(buf[i] == '\t')
        {
          sz += 7;
          tab = true;
        }
      }
      total += sz;
      if(total > MAX_LICENSE)
        break;

      arr[lines] = (char *)mzx_io_malloc(sz);
      if(!arr[lines])
        break;

      if(tab)
      {
        for(i = 0, j = 0; i < len && j < sz - 1; i++)
        {
          if(buf[i] == '\t')
          {
            memset(arr[lines] + j, ' ', 8);
            j += 8;
          }
          else
            arr[lines][j++] = buf[i];
        }
        arr[lines][j] = '\0';
      }
      else
        memcpy(arr[lines], buf, sz);

      lines++;
    }
    vfclose(fp);
  }
  *_lines = lines;
  return arr;
}

static void destroy_lines(char **list, int lines)
{
  int i;
  if(list)
  {
    for(i = 0; i < lines; i++)
      free(list[i]);
    free(list);
  }
}

/**
 * Display the "About MegaZeux" dialog box.
 */
void about_megazeux(context *parent)
{
  struct dialog src;
  struct element *elements[MAX_FILES + 4];
  char **current = NULL;
  char *names[MAX_FILES];
  char *files[MAX_FILES];
  struct about_label about_info;
  struct about_label about_patron;
  const char *license_dir;
  char tmp[MAX_PATH];
  char path[MAX_PATH];
  int current_lines = 0;
  int num_elements;
  int start;
  int list_pos = 0;
  int list_scroll = 0;
  int show = 1;
  int prev = -1;
  int x = 2;
  int y = 1;
  int i;

  license_dir = get_license_dir(tmp, sizeof(tmp));

  memset(names, 0, sizeof(names));
  memset(files, 0, sizeof(files));
  load_license_list(names, files, license_dir);

  memset(&about_info, 0, sizeof(about_info));
  if(!about_info_label(&about_info))
    about_label_destroy(&about_info);

  memset(&about_patron, 0, sizeof(about_patron));
  if(!about_patron_label(&about_patron))
    about_label_destroy(&about_patron);

  while(show > 0)
  {
    if(show != prev)
    {
      list_pos = 0;
      list_scroll = 0;
      prev = show;
    }

    if(show == 1)
    {
      const char *info = about_info.buffer ? about_info.buffer : "(error)";
      const char *patron = about_patron.buffer ? about_patron.buffer : "(error)";

      elements[1] = construct_label(2, 3, info);
      elements[2] = construct_label(50, 3, patron);
      current = NULL;
      start = 3;
    }
    else
    {
      if(license_dir[0] != '\0')
      {
        if(path_join(path, sizeof(path), license_dir, files[show - 2]) < 0)
          path[0] = '\0';
      }
      else
        path_clean_copy(path, sizeof(path), files[show - 2]);

      current = load_license(path, &current_lines);
      if(!current)
        current_lines = 0;

      elements[1] = construct_list_box(1, 3, (const char **)current, current_lines,
       19, ABOUT_WIDTH - 2, show, &list_pos, &list_scroll, false);
      elements[2] = construct_label(1, 2, "");
      start = 1;
    }

    elements[0] = construct_button(74, 1, "OK", 0);
    elements[3] = construct_button(2, 1, "About", 1);

    num_elements = 4;
    x = 11;
    y = 1;

    for(i = 0; i < MAX_FILES; i++)
    {
      if(files[i])
      {
        int sz = strlen(names[i]) + 4;
        if(x + sz > ABOUT_WIDTH - 6)
        {
          x = 2;
          y++;
          if(y >= 3)
            break;
        }
        elements[num_elements++] = construct_button(x, y, names[i], i + 2);
        x += sz;
      }
    }

    construct_dialog(&src, "About MegaZeux",
     ABOUT_X, ABOUT_Y, ABOUT_WIDTH, ABOUT_HEIGHT, elements, num_elements, start);

    show = run_dialog(parent->world, &src);
    destruct_dialog(&src);

    destroy_lines(current, current_lines);
  }
  destroy_license_list(names, files);
  about_label_destroy(&about_info);
  about_label_destroy(&about_patron);
}
