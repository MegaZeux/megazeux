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

#include "Unit.hpp"

/* TODO: Currently, can only test the internal functions. */
#include "../src/helpsys.c"

#include <functional>
#include <vector>

UNITTEST(help_line_type)
{
  static constexpr struct
  {
    const char *input;
    size_t len;
    size_t pos;
    enum help_line_type expected;
  } data[] =
  {
    { "",                 0,  0,  HELP_LINE_ERROR },
    { "",                 1,  1,  HELP_LINE_ERROR },
    { "",                 1,  0,  HELP_LINE },
    { "sdfsdfdf",         8,  7,  HELP_LINE },
    { "sdfjdsfs",         8,  0,  HELP_LINE },
    { "\x01:dgdfg",       7,  0,  HELP_LINE },
    { "\xfe$sdfsd",       7,  0,  HELP_LINE },
    { "\xfd<rrrrrr",      8,  0,  HELP_LINE },
    { "\xfc>oyouoytuyo",  12, 0,  HELP_LINE },
    { "\xfb:929483",      8,  0,  HELP_LINE },
    { "\xff",             1,  0,  HELP_LINE_ERROR },
    { "\xff\0",           2,  0,  HELP_LINE_ERROR },
    { "\xff*fddsfds",     9,  0,  HELP_LINE_ERROR },
    { "sdfs\xff",         5,  4,  HELP_LINE_ERROR },
    { "sdiyiyrg",         8,  8,  HELP_LINE_ERROR },
    { "fgkhgh\xff",       7,  5,  HELP_LINE },
    { "\xff$",            2,  0,  HELP_LINE_CENTERED },
    { "\xff$fdhgjdgf",    10, 0,  HELP_LINE_CENTERED },
    { "\xff$dfgf",        6,  1,  HELP_LINE },
    { "abc\xff$def",      8,  3,  HELP_LINE_CENTERED },
    { "\xff:",            2,  0,  HELP_LINE_LABEL },
    { "\xff:005",         5,  0,  HELP_LINE_LABEL },
    { "\xff:0169",        6,  1,  HELP_LINE },
    { "9876\xff:5432",    10, 4,  HELP_LINE_LABEL },
    { "\xff>",            2,  0,  HELP_OPTION },
    { "\xff>fak",         5,  0,  HELP_OPTION },
    { "\xff>gjkgfg",      8,  1,  HELP_LINE },
    { "fak\n\xff>fak",    9,  4,  HELP_OPTION },
    { "\xff<",            2,  0,  HELP_OPTION_FILE },
    { "\xff<hewo",        6,  0,  HELP_OPTION_FILE },
    { "\xff<hjgfhg",      8,  1,  HELP_LINE },
    { "5471`\xff<}{;}",   11, 5,  HELP_OPTION_FILE },
  };

  for(auto &d : data)
  {
    enum help_line_type ret = help_line_type(d.input, d.len, d.pos);
    ASSERTEQ(ret, d.expected, "\"%s\"[%zu]+%zu", d.input, d.len, d.pos);
  }
}

struct help_pos_data
{
  const char *input;
  size_t len;
  size_t pos;
  size_t expected;
};

UNITTEST(help_prev_line_pos)
{
  static constexpr help_pos_data data[] =
  {
    { "",                   0,  0,  1 },
    { "",                   1,  0,  1 },
    { "duhh",               4,  0,  1 },
    { "duhh",               4,  1,  1 },
    { "duhh",               4,  4,  1 },
    { "\x01hewo\nwowld\n",  13, 1,  1 },
    { "\x01hewo\nwowld\n",  13, 0,  1 },
    { "\x01hewo\nwowld\n",  13, 5,  1 },
    { "\x01hewo\nwowld\n",  13, 10, 6 },
    { "\x01hewo\nwowld\n",  13, 12, 6 },
    { "\x01hewo\nwowld\n",  13, 13, 12 },
    { "\x01hewo\nwowld\n",  13, 99, 12 },
    { "\x01\n\n\n\n\n",     7,  0,  1 },
    { "\x01\n\n\n\n\n",     7,  1,  1 },
    { "\x01\n\n\n\n\n",     7,  2,  1 },
    { "\x01\n\n\n\n\n",     7,  3,  2 },
    { "\x01\n\n\n\n\n",     7,  4,  3 },
    { "\x01\n\n\n\n\n",     7,  5,  4 },
    { "\x01\n\n\n\n\n",     7,  6,  5 },
    { "\x01\n\n\n\n\n",     7,  7,  6 },
    { "\x01\n\n\n\n\n",     7,  10, 6 },
    { "\n\n",               3,  0,  1 },
    { "\n\n",               3,  1,  1 },
    { "\n\n",               3,  2,  1 },
    { "\n\n",               3,  3,  2 },
    { "\n\n",               3,  SIZE_MAX, 2 },
    { "a\nb\nc\n",          7,  0,  1 },
    { "a\nb\nc\n",          7,  1,  1 },
    { "a\nb\nc\n",          7,  2,  1 },
    { "a\nb\nc\n",          7,  3,  2 },
    { "a\nb\nc\n",          7,  4,  2 },
    { "a\nb\nc\n",          7,  5,  4 },
    { "a\nb\nc\n",          7,  6,  4 },
    { "a\nb\nc\n",          7,  7,  6 },
  };

  for(const help_pos_data &d : data)
  {
    size_t ret = help_prev_line_pos(d.input, d.len, d.pos);
    ASSERTEQ(ret, d.expected, "\"%s\"[%zu]+%zu", d.input, d.len, d.pos);
  }
}

UNITTEST(help_next_line_pos)
{
  static constexpr help_pos_data data[] =
  {
    { "",                   0,  0,  0 },
    { "",                   1,  0,  1 },
    { "",                   1,  1,  1 },
    { "",                   1,  20, 1 },
    { "barf",               4,  0,  4 },
    { "barf",               4,  2,  4 },
    { "\x01help\nfile\n",   12, 0,  6 },
    { "\x01help\nfile\n",   12, 1,  6 },
    { "\x01help\nfile\n",   12, 5,  6 },
    { "\x01help\nfile\n",   12, 6,  11 },
    { "\x01help\nfile\n",   12, 10, 11 },
    { "\x01help\nfile\n",   12, 11, 12 },
    { "\x01help\nfile\n",   12, 99, 12 },
    { "\x01q\nw\ne\nr\nt",  11, 0,  3 },
    { "\x01q\nw\ne\nr\nt",  11, 1,  3 },
    { "\x01q\nw\ne\nr\nt",  11, 2,  3 },
    { "\x01q\nw\ne\nr\nt",  11, 3,  5 },
    { "\x01q\nw\ne\nr\nt",  11, 4,  5 },
    { "\x01q\nw\ne\nr\nt",  11, 5,  7 },
    { "\x01q\nw\ne\nr\nt",  11, 6,  7 },
    { "\x01q\nw\ne\nr\nt",  11, 7,  9 },
    { "\x01q\nw\ne\nr\nt",  11, 8,  9 },
    { "\x01q\nw\ne\nr\nt",  11, 9,  11 },
    { "\x01q\nw\ne\nr\nt",  11, 10, 11 },
    { "\x01q\nw\ne\nr\nt",  11, 20, 11 },
    { "\n\n\n",             4,  0,  1 },
    { "\n\n\n",             4,  1,  2 },
    { "\n\n\n",             4,  2,  3 },
    { "\n\n\n",             4,  3,  4 },
    { "\n\n\n",             4,  SIZE_MAX, 4 },
    { "\n\nab\n",           5,  2,  5 },
  };

  for(const help_pos_data &d : data)
  {
    size_t ret = help_next_line_pos(d.input, d.len, d.pos);
    ASSERTEQ(ret, d.expected, "\"%s\"[%zu]+%zu", d.input, d.len, d.pos);
  }
}

UNITTEST(help_last_cursor_pos)
{
  static constexpr help_pos_data data[] =
  {
    { "",                   0,  0,  1 },
    { "",                   1,  0,  1 },
    { "awawa",              6,  0,  1 },
    { "\x01some\ndata\n",   6,  0,  1 },
    { "\x01some\ndata\n",   12, 0,  6 },
    { "\x01some\ndata\n2",  13, 0,  11 },
    { "\x01some\ndata\n3\n",14, 0,  11 },
    { "\n\n",               3,  0,  1 },
    { "\n\n\n",             4,  0,  2 },
    { "\n\n\n\n",           5,  0,  3 },
    { "\n\n\n\n\n",         6,  0,  4 },
  };

  for(const help_pos_data &d : data)
  {
    size_t ret = help_last_cursor_pos(d.input, d.len);
    ASSERTEQ(ret, d.expected, "\"%s\"[%zu]", d.input, d.len);
  }
}


struct help_get_label_data
{
  const char *input;
  size_t len;
  size_t pos;
  size_t label_max;
  boolean expected;
  const char *expected_label;
};

struct help_get_file_label_data
{
  const char *input;
  size_t len;
  size_t pos;
  size_t file_max;
  size_t label_max;
  boolean expected;
  const char *expected_file;
  const char *expected_label;
};

struct help_find_label_data
{
  const char *input;
  size_t len;
  const char *label;
  size_t expected;
};

UNITTEST(help_get_label)
{
  static constexpr help_get_label_data data[] =
  {
    { "",                                 0,  0,  13, false,  "" },
    { "",                                 1,  0,  13, false,  "" },
    { "\x01\xff>",                        3,  0,  13, false,  "" },
    { "\xffg",                            3,  0,  13, false,  "" },
    { "\xff>g",                           4,  0,  13, false,  "" },
    { "padpadpadpad\xff>\t123\0hewo\n",   25, 12, 13, false,  "" },
    { "padpad\xff>\x03waw\tawa\n",        18, 6,  13, false,  "" },
    { "\xff>\x03""123\0hewo\n",           13, 20, 13, false,  "" },
    { "\xff>\x03""123\0hewo\n",           13, 1,  13, false,  "" },
    { "\xff<\x03""123\0hewo\n",           13, 0,  13, false,  "" },
    { "\xff>\x03""123\0hewo\n",           13, 0,  13, true,   "123" },
    { "padpadpad\xff>\x03""456\0hewo\n",  22, 9,  13, true,   "456" },
    { "\x01\xff>\x05valid\0option\n",     18, 1,  13, true,   "valid" },
    { "\xff>\x0cvalidval.idv\0opt\n",     21, 0,  13, true,   "validval.idv" },
    /* Anything over the size limit fails after copy truncation for now. */
    { "\xff>\x10labelmaxmaxmax!1\0lol\n", 24, 0,  13, false,  "labelmaxmaxm" },
    { "\xff>\x10labelmaxmaxmax!1\0lol\n", 24, 0,  64, true,   "labelmaxmaxmax!1" },
  };
  char label[128];

#define MESG "\"%s\"[%zu]+%zu (max %zu)", d.input, d.len, d.pos, d.label_max
  for(const help_get_label_data &d : data)
  {
    memset(label, '\0', sizeof(label));
    boolean ret = help_get_label(d.input, d.len, d.pos, label, d.label_max);
    ASSERTEQ(ret, d.expected, MESG);
    ASSERTCMP(label, d.expected_label, MESG);
  }
#undef MESG
}

UNITTEST(help_get_file_label)
{
  static constexpr help_get_file_label_data data[] =
  {
    { "",
      0,  0,  13, 13, false,  "", "" },
    { "",
      1,  0,  13, 13, false,  "", "" },
    { "\x01\xff<",
      4,  0,  13, 13, false,  "", "" },
    { "\xff{",
      3,  0,  13, 13, false,  "", "" },
    { "\xff<w",
      4,  0,  13, 13, false,  "", "" },
    { "padpadpadpad\xff<\r123:456\0\n",
      25, 12, 13, 13, false,  "", "" },
    { "padpadpad\xff<\x06stropy\0\n",
      21, 9,  13, 13, false,  "", "" },
    { "pad\xff<\x07qwe:rty\n\n",
      16, 3,  13, 13, false,  "", "" },
    { "\xff<\x10""filename.ext:012\0disp\n",
      26, 16, 13, 13, false,  "", "" },
    { "\xff<\x10""filename.ext:012\0disp\n",
      26, 1,  13, 13, false,  "", "" },
    { "\xff>\x10""filename.ext:012\0disp\n",
      26, 0,  13, 13, false,  "", "" },
    { "\xff<\x10""filename.ext:012\0disp\n",
      26, 0,  13, 13, true,   "filename.ext", "012" },
    { "pad\xff<\x14jhgfdsa:labellab.ell\0disp\n",
      33, 3,  13, 13, true,   "jhgfdsa", "labellab.ell" },
    { "\x01\xff<\x0fvalid.fil:label\0ok\n",
      24, 1,  13, 13, true,   "valid.fil", "label" },
    /* Anything over the size limit fails after copy truncation for now. */
    { "\xff<\x14""filemaxmaxmax!!1:789\0hi\n",
      28, 0,  13, 13, false,  "filemaxmaxma", "" },
    { "\xff<\x14""filemaxmaxmax!!1:789\0hi\n",
      28, 0,  13, 64, false,  "filemaxmaxma", "" },
    { "\xff<\x14""fil:labelmaxmaxmax!1\0hi\n",
      28, 0,  13, 13, false,  "fil",  "labelmaxmaxm" },
    { "\xff<\x14""fil:labelmaxmaxmax!1\0hi\n",
      28, 0,  64, 13, false,  "fil",  "labelmaxmaxm" },
    { "\xff<\x14""filemaxmaxmax!!1:789\0hi\n",
      28, 0,  64, 64, true,   "filemaxmaxmax!!1", "789" },
    { "\xff<\x14""fil:labelmaxmaxmax!1\0hi\n",
      28, 0,  64, 64, true,   "fil",  "labelmaxmaxmax!1" },
    { "\xff<\x21""filemaxmaxmax!!1:labelmaxmaxmax!1\0hi\n",
      41, 0,  64, 13, false,  "filemaxmaxmax!!1", "labelmaxmaxm" },
    { "\xff<\x21""filemaxmaxmax!!1:labelmaxmaxmax!1\0hi\n",
      41, 0,  64, 64, true,   "filemaxmaxmax!!1", "labelmaxmaxmax!1" },
  };
  char file[128];
  char label[128];

#define MESG "\"%s\"[%zu]+%zu (max %zu/%zu)", d.input, d.len, d.pos, d.file_max, d.label_max
  for(const help_get_file_label_data &d : data)
  {
    memset(file, '\0', sizeof(file));
    memset(label, '\0', sizeof(label));
    boolean ret = help_get_file_label(d.input, d.len, d.pos,
     file, d.file_max, label, d.label_max);

    ASSERTEQ(ret, d.expected, MESG);
    ASSERTCMP(file, d.expected_file, MESG);
    ASSERTCMP(label, d.expected_label, MESG);
  }
#undef MESG
}

UNITTEST(help_find_label)
{
  static constexpr help_find_label_data data[] =
  {
    { "",
      0,  "label", 0 },
    { "",
      1,  "label", 0 },
    { "\x01\n",
      3,  "label", 0 },
    { "\x01label\nlabel\nlabel\nlabel",
      25, "label", 0 },
    { "\x01\xff$center\n\xff$label\n\xff$center\n",
      28, "label", 0 },
    { "\x01\xff>\x05label\0text\n\xff<\x05xy:zw\0text 2\n",
      32, "label", 0 },
    { "\x01\xff:",
      4,  "label", 0 },
    { "\x01qwerty\n\xff:",
      11, "label", 0 },
    { "\x01uiop\n\xff",
      8,  "label", 0 },
    { "\x01\xff:\x05label\0text\n",
      12, "label", 1 },
    { "\x01\xff:\x05Label\0text\n",
      12, "label", 0 },
    { "\x01testing\xff:\x05label\0\n",
      19, "label", 0 },
    { "\x01testing\n\xff:\x05label\0\n",
      20, "label", 9 },
    { "\x01\xff:\x05label",
      9,  "label", 0 },
    { "\x01\xff:\x05label",
      10, "label", 1 },
    { "\x01wawawawa\n\xff:\x05label",
      19, "label", 10 },
    { "\x01\xff:\x05label\0\n\xff:\x0awronglabel\0\n\xff:\x0arightlabel\0hi\n",
      44, "rightlabel", 26 },
    /* Technically permitted, I guess */
    { "\x01zerolabel\n\xff:\0\0wtf\nlmao\n",
      25, "", 11 },
    { "\x01junk\n\xff:\x08}{2oyt\xfe\x1a\0text\nlabel\n",
      30, "}{2oyt\xfe\x1a", 6 },
  };

  for(const help_find_label_data &d : data)
  {
    size_t ret = help_find_label(d.input, d.len, d.label);
    ASSERTEQ(ret, d.expected, "\"%s\"[%zu] \"%s\"", d.input, d.len, d.label);
  }
}


static constexpr char help_file_data[] =
{
  /* 2 help files */
  "\x02\0"
  "filename.ext\0" "\x6a\0\0\0" "\x94\0\0\0"
  "another1.fil\0" "\xfe\0\0\0" "\x96\0\0\0"
  /* 5 context links */
  "\x05\0"
  "\x6a\0\0\0" "\x94\0\0\0" "\x01\0\0\0"
  "\xfe\0\0\0" "\x96\0\0\0" "\x01\0\0\0"
  "\xfe\0\0\0" "\0\0\x02\0" "\x31\0\0\0" /* length 131072 is a lie, clamp it */
  "\xfe\0\0\0" "\x96\0\0\0" "\0\0\0\x42" /* start endian-reversed, clamp it */
  "\0\x10\0\0" "\0\0\0\x01" "\0\0\0\x02" /* clamp length, then start */

  /* filename.ext */
  "\x01\xff:\x03""000\0\n"
  "\xff$da help fil\n"
  "\n"
  "som help text yah\n"
  "\n"
  "\xff<\x10""another1.fil:001\0context link 1\n"
  "\xff<\x10""another1.fil:002\0context link 2\n"
  "\n"
  "\xff>\x03""000\0back to the index i guess\n"
  "\0"

  /* another1.fil */
  "\x01\xff:\x03""001\0\n"
  "\xff$woah another 1\n"
  "\n"
  "some text or whatever\n"
  "\xff:\x03""002\0\n"
  "\xff$the second link\n"
  "\n"
  "\xff:\x03""003\0blah lbahl blahlbl\n"
  "\n"
  "\xff<\x10""filename.ext:000\0back to the index i guess\n"
  "\0"
};

/* Weird name values */
static constexpr char help_file_weird_filename_data[] =
{
  /* 7 help files */
  "\x07\0"
  "no_file_sep\0\0" "\x01\0\0\0" "\x02\0\0\0" /* no period required */
  "\0\0\0\0\0\0\0\0\0\0\0\0\0" "\x03\0\0\0" "\x04\0\0\0" /* blank string works */
  "NEWINVER.HLP*" "\x05\0\0\0" "\x06\0\0\0" /* last name byte will be terminated */
  "caseinse.nsi\0" "\x07\0\0\0" "\x08\0\0\0" /* name match is case-sensitive */
  "CASEINSE.NSI\0" "\x09\0\0\0" "\x0a\0\0\0"
  "hewwolol.owo\0" "\0\00\x80\0" "\x0b\0\0\0" /* no clamp */
  "noticess.ize\0" "\x0c\0\0\0" "\0\0\x40\0" /* clamp length */
  "nomatch.me\0\0\0" "\x0d\0\0\0" "\x0e\0\0\0" /* past table length, ignore */
};

/* EOF in file count */
static constexpr char help_file_eof_filenum_data[] =
{
  /* ? help files, count truncated */
  ""
};

/* EOF in file table name */
static constexpr char help_file_eof_filename_data[] =
{
  /* 3 help files */
  "\x03\0"
  "filename.ext\0" "\x01\0\0\0" "\x02\0\0\0"
  "NEWINVER.HL" /* truncated */
};

/* EOF in file table numeric data */
static constexpr char help_file_eof_filevalue_data[] =
{
  /* 3 help files */
  "\x03\0"
  "MAIN.HLP\0\0\0\0\0" "\x01\0\0\0" "\x02\0\0\0"
  "HELPONHE.HLP\0" "\x03\0\0\0" "\x04\0" /* truncated */
};

/* EOF in context count */
static constexpr char help_file_eof_labelnum_data[] =
{
  /* 1 help file */
  "\x01\0"
  "placehol.der\0" "\x01\0\0\0" "\x02\0\0\0"

  /* ? context links, count truncated */
  ""
};

/* EOF in context numeric data--first returns valid info, second onward EOF */
static constexpr char help_file_eof_label_data[] =
{
  /* 1 help file */
  "\x01\0"
  "placehol.der\0" "\x01\0\0\0" "\x02\0\0\0"

  /* 4 context links */
  "\x04\0"
  "\x03\0\0\0" "\x05\0\0\0" "\x04\0\0\0"
  "\x06\0\0\0" "\x08\0\0\0" "\x07\0" /* truncated */
};

class vfile_buffer
{
  vfile *vf;
  std::vector<char> buffer;

public:
  template<int N>
  vfile_buffer(const char (&buf)[N]): vf(nullptr)
  {
    buffer.resize(N);
    memcpy(buffer.data(), buf, N);

    vf = vfile_init_mem(buffer.data(), N, "rb");
    ASSERT(vf, "");
  }

  vfile_buffer(std::vector<char> &&b): vf(nullptr), buffer(b)
  {
    vf = vfile_init_mem(buffer.data(), buffer.size(), "rb");
    ASSERT(vf, "");
  }

  vfile_buffer(vfile_buffer &v) = delete;
  vfile_buffer operator=(vfile_buffer &v) = delete;

  ~vfile_buffer()
  {
    vfclose(vf);
  }

  operator vfile *()
  {
    return vf;
  }
};

#define DEF 0xbaadbaad

struct help_read_context_index_data
{
  int context;
  boolean expected;
  size_t expected_offset;
  size_t expected_len;
  size_t expected_start;
};

UNITTEST(help_read_context_index)
{
  const auto &fn = [](const help_read_context_index_data &d, vfile_buffer &vf)
  {
    size_t offset = DEF;
    size_t len = DEF;
    size_t start = DEF;

    boolean ret = help_read_context_index(&offset, &len, &start, d.context, vf);
    ASSERTEQ(ret, d.expected, "%d", d.context);
    ASSERTEQ(offset, d.expected_offset, "%d", d.context);
    ASSERTEQ(len, d.expected_len, "%d", d.context);
    ASSERTEQ(start, d.expected_start, "%d", d.context);
  };

  SECTION(Valid)
  {
    static constexpr help_read_context_index_data data[] =
    {
      { -1,       false,  DEF,    DEF,                          DEF },
      { 0,        true,   0x6a,   0x94,                         0x01 },
      { 2,        true,   0xfe,   HELP_FILE_MAX /* clamped */,  0x31 },
      { 1,        true,   0xfe,   0x96,                         0x01 },
      { 3,        true,   0xfe,   0x96,                         0x96 /* clamped */ },
      { 4,        true,   0x1000, HELP_FILE_MAX /* clamped */,  HELP_FILE_MAX /* clamped */ },
      { 5,        false,  DEF,    DEF,                          DEF },
      { INT_MIN,  false,  DEF,    DEF,                          DEF },
      { INT_MAX,  false,  DEF,    DEF,                          DEF },
    };
    vfile_buffer vf(help_file_data);

    test_data_set(fn, data, std::ref(vf));
  }

  SECTION(EOFNum)
  {
    static constexpr help_read_context_index_data data[] =
    {
      { 0,        false,  DEF,  DEF,  DEF },
      { 1,        false,  DEF,  DEF,  DEF },
      { 2,        false,  DEF,  DEF,  DEF },
    };
    vfile_buffer vf(help_file_eof_labelnum_data);

    test_data_set(fn, data, std::ref(vf));
  }

  SECTION(EOFValue)
  {
    static constexpr help_read_context_index_data data[] =
    {
      { 0,        true,   3,            5,            4 },
      { 1,        false,  6,            8,            (size_t)EOF },
      { 2,        false,  (size_t)EOF,  (size_t)EOF,  (size_t)EOF },
      { 3,        false,  (size_t)EOF,  (size_t)EOF,  (size_t)EOF },
      { 4,        false,  DEF,          DEF,          DEF },
    };
    vfile_buffer vf(help_file_eof_label_data);

    test_data_set(fn, data, std::ref(vf));
  }
}

struct help_read_file_index_data
{
  const char *filename;
  boolean expected;
  size_t expected_offset;
  size_t expected_len;
};

UNITTEST(help_read_file_index)
{
  const auto &fn = [](const help_read_file_index_data &d, vfile_buffer &vf)
  {
    size_t offset = DEF;
    size_t len = DEF;

    boolean ret = help_read_file_index(&offset, &len, d.filename, vf);
    ASSERTEQ(ret, d.expected, "%s", d.filename);
    ASSERTEQ(offset, d.expected_offset, "%s", d.filename);
    ASSERTEQ(len, d.expected_len, "%s", d.filename);
  };

  SECTION(Valid)
  {
    static constexpr help_read_file_index_data data[] =
    {
      { "filename.ext", true,   0x6a, 0x94 },
      { "another1.fil", true,   0xfe, 0x96 },
      { "FILENAME.ext", false,  DEF,  DEF },
      { "another1.fi",  false,  DEF,  DEF },
      { "",             false,  DEF,  DEF },
    };
    vfile_buffer vf(help_file_data);

    test_data_set(fn, data, std::ref(vf));
  }

  SECTION(WeirdFilename)
  {
    static constexpr help_read_file_index_data data[] =
    {
      { "no_file_sep",  true,   1,        2 },
      { "",             true,   3,        4 },
      { "NEWINVER.HLP", true,   5,        6 },
      { "NEWINVER.HL",  false,  DEF,      DEF },
      { "caseinse.nsi", true,   7,        8 },
      { "CASEINSE.NSI", true,   9,        10 },
      { "Caseinse.Nsi", false,  DEF,      DEF },
      { "hewwolol.owo", true,   0x800000, 11 },
      { "noticess.ize", true,   12,       HELP_FILE_MAX }, /* clamped */
      { "ytoiott",      false,  DEF,      DEF },
      { "nomatch.me",   false,  DEF,      DEF },
    };
    vfile_buffer vf(help_file_weird_filename_data);

    test_data_set(fn, data, std::ref(vf));
  }

  SECTION(EOFNum)
  {
    static constexpr help_read_file_index_data data[] =
    {
      { "filename.ext", false,  DEF,  DEF },
      { "MAIN.HLP",     false,  DEF,  DEF },
      { "awjtijgrfgd",  false,  DEF,  DEF },
      { "",             false,  DEF,  DEF },
    };
    vfile_buffer vf(help_file_eof_filenum_data);

    test_data_set(fn, data, std::ref(vf));
  }

  SECTION(EOFFilename)
  {
    static constexpr help_read_file_index_data data[] =
    {
      { "filename.ext", true,   1,    2 },
      { "NEWINVER.HLP", false,  DEF,  DEF },
      { "NEWINVER.HL",  false,  DEF,  DEF },
      { "djkfgjsf",     false,  DEF,  DEF },
      { "",             false,  DEF,  DEF },
    };
    vfile_buffer vf(help_file_eof_filename_data);

    test_data_set(fn, data, std::ref(vf));
  }

  SECTION(EOFValue)
  {
    static constexpr help_read_file_index_data data[] =
    {
      { "MAIN.HLP",     true,   1,    2 },
      { "HELPONHE.HLP", false,  3,    (size_t)EOF },
      { "NEWINVER.HLP", false,  DEF,  DEF },
      { "",             false,  DEF,  DEF },
    };
    vfile_buffer vf(help_file_eof_filevalue_data);

    test_data_set(fn, data, std::ref(vf));
  }
}
#undef DEF

struct help_read_file_data
{
  size_t offset;
  size_t length;
  const char *label;
  size_t expected_start;
};

UNITTEST(help_read_file)
{
  char buffer[256];
  size_t buffer_len;
  boolean ret;

  SECTION(Valid)
  {
    static constexpr help_read_file_data data[] =
    {
      { 0x6a, 0x94, "000", 1 },
      { 0xfe, 0x96, "001", 1 },
      { 0xfe, 0x96, "002", 0x31 },
    };
    vfile_buffer vf(help_file_data);

    const auto &fn = [&buffer, &buffer_len, &vf](const help_read_file_data &d)
    {
      boolean ret = help_read_file(buffer, &buffer_len, d.offset, d.length, vf);
      ASSERTEQ(ret, true, "%zu %zu \"%s\"", d.offset, d.length, d.label);
      ASSERTEQ(buffer_len, d.length, "%zu %zu \"%s\"", d.offset, d.length, d.label);
      ASSERTMEM(buffer, help_file_data + d.offset, d.length,
       "%zu %zu \"%s\"", d.offset, d.length, d.label);

      size_t pos = help_find_label(buffer, buffer_len, d.label);
      ASSERTEQ(pos, d.expected_start, "%zu %zu \"%s\"", d.offset, d.length, d.label);
    };

    test_data_set(fn, data);
  }

  SECTION(Over64k)
  {
    /* This function doesn't prevent buffers >64k. */
    std::vector<char> dest(70000);
    std::vector<char> src;

    src.reserve(70000);
    for(size_t i = 0; i < 70000; i++)
      src.emplace_back(i);

    vfile_buffer vf(std::move(src));
    ret = help_read_file(dest.data(), &buffer_len, 1337, 65536 + 2048, vf);
    ASSERTEQ(ret, true, "");
    ASSERTEQ(buffer_len, 65536 + 2048, "");

    for(size_t j = 0; j < 65536 + 2048; j++)
      ASSERTEQ(dest[j], (uint8_t)(j + 1337), "");
  }

  SECTION(InvalidShort)
  {
    /* Files <3 bytes are invalid */
    vfile_buffer vf(help_file_data);

    boolean ret = help_read_file(buffer, &buffer_len, 128, 2, vf);
    ASSERTEQ(ret, false, "");
  }

  SECTION(EOF)
  {
    /* Read truncation: truncated files <3 bytes are still invalid */
    vfile_buffer vf(help_file_data);

    /* Far past end */
    ret = help_read_file(buffer, &buffer_len, 1000, 32, vf);
    ASSERTEQ(ret, false, "");

    /* Near end */
    ret = help_read_file(buffer, &buffer_len, sizeof(help_file_data) - 2, 32, vf);
    ASSERTEQ(ret, false, "");
  }

  SECTION(Truncated)
  {
    /* Read truncation: truncated files >=3 bytes load successfully. */
    vfile_buffer vf(help_file_data);

    ret = help_read_file(buffer, &buffer_len, sizeof(help_file_data) - 17, 32, vf);
    ASSERTEQ(ret, true, "");
    ASSERTEQ(buffer_len, 17, "");
    ASSERTMEM(buffer, help_file_data + sizeof(help_file_data) - 17, 17, "");

    ret = help_read_file(buffer, &buffer_len, sizeof(help_file_data) - 3, 32, vf);
    ASSERTEQ(ret, true, "");
    ASSERTEQ(buffer_len, 3, "");
    ASSERTMEM(buffer, help_file_data + sizeof(help_file_data) - 3, 3, "");
  }
}
