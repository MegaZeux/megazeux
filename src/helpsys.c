/* MegaZeux
 *
 * Copyright (C) 1996 Alexis Janson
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

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "core.h"
#include "data.h"
#include "graphics.h"
#include "helpsys.h"
#include "scrdisp.h"
#include "window.h"
#include "world.h"
#include "algorithm/string_char.h" /* Win32: memchr */
#include "io/vio.h"
#include "event/event.h"
#include "platform/log.h"

#define HELP_FILE_MAX 65536

enum help_line_type
{
  HELP_LINE,
  HELP_LINE_CENTERED,
  HELP_LINE_LABEL,
  HELP_OPTION,
  HELP_OPTION_FILE,
  HELP_LINE_ERROR
};

static enum help_line_type help_line_type(const char *help, size_t help_len, size_t pos)
{
  if(pos >= help_len)
    return HELP_LINE_ERROR;

  if(help[pos] == 0xff)
  {
    pos++;
    if(pos < help_len)
    {
      switch(help[pos])
      {
        case '$': return HELP_LINE_CENTERED;
        case ':': return HELP_LINE_LABEL;
        case '>': return HELP_OPTION;
        case '<': return HELP_OPTION_FILE;
      }
    }
    return HELP_LINE_ERROR;
  }
  return HELP_LINE;
}

static size_t help_prev_line_pos(const char *help, size_t help_len, size_t pos)
{
  if(pos > help_len)
    pos = help_len;

  if(pos <= 1 || help[pos - 1] == 0x01)
    return MZX_MAX(pos, 1);

  for(pos -= 2; pos > 0; pos--)
    if(help[pos] == '\n' || help[pos] == 0x01)
      break;

  return pos + 1;
}

static size_t help_next_line_pos(const char *help, size_t help_len, size_t pos)
{
  const char *next;

  if(pos >= help_len || help[pos] == '\0')
    return help_len;

  next = (const char *)memchr(help + pos, '\n', help_len - pos);
  if(!next)
    return help_len;

  return next - help + 1;
}

/* Previous line from EOF is the last line the cursor should be permitted at. */
static size_t help_last_cursor_pos(const char *help, size_t help_len)
{
  return help_prev_line_pos(help, help_len, help_len - 1);
}

static boolean help_get_label(const char *help, size_t help_len, size_t pos,
 char *label, size_t label_len)
{
  const char *end_pos;
  const char *nul_pos;
  const char *label_pos;
  size_t len;
  int n;

  if(help_len < 3 || pos > help_len - 3 || help[pos] != 0xff || help[pos + 1] != '>')
    return false;

  len = help[pos + 2];
  if(len + 4 > help_len || pos > help_len - len - 4)
    return false;

  label_pos = help + pos + 3;
  end_pos = label_pos + len;

  nul_pos = (const char *)memchr(label_pos, '\0', len + 1);
  if(nul_pos != end_pos)
    return false;

  n = (int)(nul_pos - label_pos);
  if((size_t)snprintf(label, label_len, "%*.*s", n, n, label_pos) >= label_len)
    return false;

  return true;
}

static boolean help_get_file_label(const char *help, size_t help_len, size_t pos,
 char *file, size_t file_len, char *label, size_t label_len)
{
  const char *end_pos;
  const char *sep_pos;
  const char *nul_pos;
  const char *file_pos;
  const char *label_pos;
  size_t len;
  int n;

  if(help_len < 3 || pos > help_len - 3 || help[pos] != 0xff || help[pos + 1] != '<')
    return false;

  len = help[pos + 2];
  if(len + 4 > help_len || pos > help_len - len - 4)
    return false;

  file_pos = help + pos + 3;
  end_pos = file_pos + len;

  sep_pos = (const char *)memchr(file_pos, ':', len + 1);
  if(sep_pos == NULL || sep_pos >= end_pos)
    return false;

  label_pos = sep_pos + 1;
  nul_pos = (const char *)memchr(label_pos, '\0', end_pos - label_pos + 1);
  if(nul_pos != end_pos)
    return false;

  n = (int)(sep_pos - file_pos);
  if((size_t)snprintf(file, file_len, "%*.*s", n, n, file_pos) >= file_len)
    return false;

  n = (int)(nul_pos - label_pos);
  if((size_t)snprintf(label, label_len, "%*.*s", n, n, label_pos) >= label_len)
    return false;

  return true;
}

/* Search a loaded help file for destination label. */
static size_t help_find_label(const char *help, size_t help_len, const char *label)
{
  const char *pos = help;
  size_t len = strlen(label);
  size_t i;

  for(i = 0; i < help_len; i++)
  {
    const char *next = (const char *)memchr(pos, 0xff, help_len - i);
    if(!next)
      break;

    i += next - pos;
    pos = next + 1;

    if(i + 3 + len + 1 > help_len)
      break;

    if(help[i - 1] != '\n' && help[i - 1] != 0x01)
      continue;
    if(help[i + 1] != ':' || help[i + 2] != len)
      continue;
    if(memcmp(help + i + 3, label, len + 1))
      continue;

    /* Found label */
    return i;
  }
  return 0;
}

static boolean help_read_context_index(size_t *offset, size_t *len,
 size_t *start, int index, vfile *vf)
{
  int total_files;
  int total_links;

  if(index < 0)
    return false;

  vrewind(vf);
  total_files = vfgetw(vf);
  if(total_files < 0)
    return false;

  if(vfseek(vf, total_files * 21 + 2, SEEK_SET) < 0)
    return false;

  total_links = vfgetw(vf);
  if(index >= total_links)
    return false;

  if(vfseek(vf, total_files * 21 + 4 + index * 12, SEEK_SET) != 0)
    return false;

  *offset = vfgetd(vf); // Where file to load is
  *len    = vfgetd(vf); // Size of file to load
  *start  = vfgetd(vf); // Offset within file to indexed link

  /* EOF */
  if(*start > INT_MAX)
    return false;

  /* Ignore anything past the preallocated buffer size. */
  *len = MZX_MIN(*len, HELP_FILE_MAX);
  *start = MZX_MIN(*start, *len);

  trace("--HELPSYS-- context file %d: offset %zu, size %zu, start %zu\n",
   index, *offset, *len, *start);
  return true;
}

static boolean help_read_file_index(size_t *offset, size_t *len,
 const char *file, vfile *vf)
{
  char cur_file[13];
  int total_files;
  int i;

  vrewind(vf);
  total_files = vfgetw(vf);
  if(total_files < 0)
    return false;

  for(i = 0; i < total_files; i++)
  {
    if(vfread(cur_file, 1, 13, vf) < 13)
      return false;

    cur_file[sizeof(cur_file) - 1] = '\0';

    if(!strcmp(file, cur_file))
      break;
    if(vfseek(vf, 8, SEEK_CUR) != 0)
      return false;
  }
  if(i >= total_files)
    return false;

  *offset = vfgetd(vf);
  *len = vfgetd(vf);

  /* EOF */
  if(*len > INT_MAX)
    return false;

  /* Ignore anything past the preallocated buffer size. */
  *len = MZX_MIN(*len, HELP_FILE_MAX);

  trace("--HELPSYS-- file %s: offset %zu, size %zu\n", file, *offset, *len);
  return true;
}

static boolean help_read_file(char *help, size_t *help_len,
 size_t offset, size_t expected_len, vfile *vf)
{
  if(vfseek(vf, offset, SEEK_SET) != 0)
    return false;

  *help_len = vfread(help, 1, expected_len, vf);
  /* Minimum file size is 3 (\0x01\n\0) */
  if(*help_len < 3)
    return false;

  return true;
}


/* TODO: most of this code is too difficult to unit test right now. */
#ifndef MZX_UNIT_TESTS

static char *help_buffer;

void help_open(struct world *mzx_world, const char *file_name)
{
  if(file_name)
  {
    mzx_world->help_file = vfopen_unsafe(file_name, "rb");
    if(!mzx_world->help_file)
      return;

    help_buffer = (char *)cmalloc(HELP_FILE_MAX);
  }
}

void help_close(struct world *mzx_world)
{
  if(mzx_world->help_file)
  {
    vfclose(mzx_world->help_file);
    mzx_world->help_file = NULL;
  }

  free(help_buffer);
  help_buffer = NULL;
}

struct help_context
{
  context ctx;
  vfile *vf;
  char *help;
  size_t help_len;
  size_t final_pos;
  size_t pos;
};

static void help_color_string(char *buffer, size_t buffer_len,
 size_t max_chars, int x, int y, int scroll_base_color, boolean centered)
{
  size_t clip_pos = color_string_index_of(buffer, buffer_len, max_chars, '\n');
  buffer[clip_pos] = '\0';

  if(centered)
  {
    size_t len = color_string_length(buffer, clip_pos);
    x += (max_chars >> 1) - (MZX_MIN(len, max_chars) >> 1);
  }
  color_string(buffer, x, y, scroll_base_color);
}

/**
 * Note this currently only draws the inside of the help frame.
 */
static boolean help_draw(struct help_context *hctx)
{
  struct world *mzx_world = hctx->ctx.world;
  const char *help = hctx->help;
  size_t help_len = hctx->help_len;
  size_t pos = hctx->pos;

  /* Theoretical useful maximum--64x(2x2 color codes + 1x2 escaped char). */
  char buffer[64 * 6];
  int i;
  int first;
  int scroll_base_color = mzx_world->scroll_base_color;
  int scroll_arrow_color = mzx_world->scroll_arrow_color;
  size_t next_pos;
  size_t len;

  // Work backwards up to 6 lines
  for(i = 5; i >= 0; i--)
  {
    size_t prev = help_prev_line_pos(help, help_len, pos);
    if(prev == pos)
      break;

    pos = prev;
  }
  first = i + 1;
  for(; i >= 0; i--)
    fill_line(64, 8, 6 + i, 32, scroll_base_color);

  for(i = first; i < 13; i++)
  {
    next_pos = help_next_line_pos(help, help_len, pos);
    if(pos >= help_len)
      break;

    fill_line(64, 8, 6 + i, 32, scroll_base_color);

    /* TODO: color_string requires a nul-terminated input.
     * Would be nice for it to take an input length + max display length. */
    len = MZX_MIN(next_pos - pos, sizeof(buffer));
    memcpy(buffer, help + pos, len);
    buffer[len - 1] = '\0';

    switch(help_line_type(help, help_len, pos))
    {
      case HELP_LINE:
        help_color_string(buffer, len, 64, 8, 6 + i, scroll_base_color, false);
        break;

      case HELP_LINE_CENTERED:
        help_color_string(buffer + 2, len - 2, 64, 8, 6 + i,
         scroll_base_color, true);
        break;

      case HELP_LINE_LABEL:
        pos = buffer[2] + 4;
        if(pos <= len)
        {
          help_color_string(buffer + pos, len - pos, 64, 8, 6 + i,
           scroll_base_color, false);
        }
        break;

      case HELP_OPTION:
      case HELP_OPTION_FILE:
      {
        // Option: byte 2 = label length
        pos = buffer[2] + 4;
        if(pos <= len)
        {
          help_color_string(buffer + pos, len - pos, 62, 10, 6 + i,
           scroll_base_color, false);
        }
        draw_char('\x10', scroll_arrow_color, 8, 6 + i);
        break;
      }

      case HELP_LINE_ERROR:
        break;
    }
    pos = next_pos;
  }

  for(; i < 13; i++)
    fill_line(64, 8, 6 + i, 32, scroll_base_color);

  cursor_hint(8, 12);
  return true;
}

/**
 * If the inside of the help frame is clicked, jump to the line and activate
 * the option on that line (if applicable). Otherwise, exit the help system.
 */
static boolean help_click(struct help_context *hctx, int *key, int button, int x, int y)
{
  const char *help = hctx->help;
  size_t help_len = hctx->help_len;
  size_t pos = hctx->pos;
  int i;

  if(y >= 6 && y <= 18 && x >= 8 && x <= 71)
  {
    int rel = y - 12;
    if(rel >= 0)
    {
      for(i = 0; i < rel; i++)
        pos = help_next_line_pos(help, help_len, pos);
    }
    else
    {
      for(i = 0; i < -rel; i++)
        pos = help_prev_line_pos(help, help_len, pos);
    }
    if(pos > hctx->final_pos)
      pos = hctx->final_pos;

    hctx->pos = pos;
    *key = IKEY_RETURN;
  }
  else
    *key = IKEY_ESCAPE;

  return true;
}

/**
 * Help system currently has no special gamepad handling.
 */
static boolean help_joystick(struct help_context *hctx, int *key, int action)
{
  enum keycode default_key = get_joystick_ui_key();
  if(default_key)
  {
    *key = default_key;
    return true;
  }
  return false;
}

/**
 * Handle input for the help system, loading a new help file if necessary.
 */
static boolean help_key(struct help_context *hctx, int *key)
{
  const char *help = hctx->help;
  size_t help_len = hctx->help_len;
  size_t pos = hctx->pos;
  int i;
  boolean change_file = false;
  boolean change_label = false;
  char file[13];
  char label[13];

  if(get_exit_status())
    *key = IKEY_ESCAPE;

  switch(*key)
  {
    case IKEY_F1:
    {
      if(get_alt_status(keycode_internal))
      {
        strcpy(file, "MAIN.HLP");
        strcpy(label, "072");
      }
      else
      {
        strcpy(file, "HELPONHE.HLP");
        strcpy(label, "000");
      }
      change_file = true;
      change_label = true;
      break;
    }

    case IKEY_UP:
    {
      pos = help_prev_line_pos(help, help_len, pos);
      break;
    }

    case IKEY_DOWN:
    {
      pos = help_next_line_pos(help, help_len, pos);
      break;
    }

    case IKEY_PAGEUP:
    {
      for(i = 0; i < 6; i++)
        pos = help_prev_line_pos(help, help_len, pos);
      break;
    }

    case IKEY_PAGEDOWN:
    {
      for(i = 0; i < 6; i++)
        pos = help_next_line_pos(help, help_len, pos);
      break;
    }

    case IKEY_HOME:
    {
      pos = 1;
      break;
    }

    case IKEY_END:
    {
      pos = hctx->final_pos;
      break;
    }

    case IKEY_RETURN:
    {
      switch(help_line_type(help, help_len, pos))
      {
        case HELP_OPTION_FILE:
          if(help_get_file_label(help, help_len, pos, file, sizeof(file),
           label, sizeof(label)))
          {
            change_file = true;
            change_label = true;
          }
          break;

        case HELP_OPTION:
          if(help_get_label(help, help_len, pos, label, sizeof(label)))
            change_label = true;
          break;

        default:
          break;
      }
      break;
    }

    default:
      break;
  }

  if(change_file)
  {
    size_t where;
    size_t size;

    /* Label selected; search the index for the destination file. */
    trace("--HELPSYS-- seeking %s:%s\n", file, label);

    if(!help_read_file_index(&where, &size, file, hctx->vf))
    {
      debug("--HELPSYS-- failed to find file %s in file index\n", file);
      *key = IKEY_ESCAPE;
      return true;
    }

    if(!help_read_file(hctx->help, &help_len, where, size, hctx->vf))
    {
      debug("--HELPSYS-- failed to read file for %s:%s\n", file, label);
      *key = IKEY_ESCAPE;
      return true;
    }
    hctx->help_len = help_len;
    hctx->final_pos = help_last_cursor_pos(help, help_len);
    pos = 1;
  }

  if(change_label)
  {
    /* Search loaded file for destination label. */
    size_t next_pos = help_find_label(help, help_len, label);
    if(next_pos)
    {
      pos = next_pos;
      trace("--HELPSYS-- -> %zu, len %zu\n", pos, help_len);
    }
    else
      debug("--HELPSYS-- failed to find label :%s\n", label);
  }

  /* Position may have advanced to final \0, clamp back to the line before. */
  if(pos > hctx->final_pos)
    pos = hctx->final_pos;

  hctx->pos = pos;
  return true;
}

/**
 * This really ought to only take the context, but this function is still used
 * outside of core.c in the following places:
 *
 * src/editor/char_ed.c
 * src/window.c (dialogs)
 */
void help_system(context *ctx, struct world *mzx_world)
{
  struct help_context hctx;
  enum context_type ctx_type;
  int key = IKEY_UNKNOWN;
  size_t where;
  size_t offs;
  size_t size;
  vfile *vf;

  vf = mzx_world->help_file;
  if(!vf)
    return;

  ctx_type = get_context(ctx);
  trace("--HELPSYS-- seeking context %d\n", (int)ctx_type);

  if(!help_read_context_index(&where, &size, &offs, ctx_type, vf))
  {
    debug("--HELPSYS-- context %d doesn't exist!\n", (int)ctx_type);
    return;
  }

  if(!help_read_file(help_buffer, &size, where, size, vf))
  {
    debug("--HELPSYS-- failed to read file for context %d\n", (int)ctx_type);
    return;
  }
  trace("--HELPSYS-- -> %zu, len %zu\n", offs, size);

  cursor_off();

  /* The above functions are mostly context-ready, but this can't actually
   * be implemented as a context yet. Fake it instead... */
  hctx.ctx.world = mzx_world;
  hctx.vf = vf;
  hctx.help = help_buffer;
  hctx.help_len = size;
  hctx.final_pos = help_last_cursor_pos(help_buffer, size);
  hctx.pos = offs;

  m_show();
  save_screen();
  dialog_fadein();

  scroll_edging_ext(mzx_world, 3, true);

  while(key != IKEY_ESCAPE)
  {
    help_draw(&hctx);

    update_screen();
    update_event_status_delay();

    if(get_mouse_press())
    {
      int mouse_x, mouse_y;
      get_mouse_position(&mouse_x, &mouse_y);
      help_click(&hctx, &key, MOUSE_BUTTON_LEFT, mouse_x, mouse_y);
    }
    else
      key = get_key(keycode_internal_wrt_numlock);

    help_joystick(&hctx, &key, 0);
    help_key(&hctx, &key);
  }

  dialog_fadeout();

  cursor_off();
  restore_screen();
}

#endif /* !MZX_UNIT_TESTS */
