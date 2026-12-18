# MegaZeux on Amiga/AmigaOS 4/MorphOS/etc.

MegaZeux has tentative, incomplete support for Amiga m68k, AmigaOS 4, MorphOS,
and similar platforms. Each of these environments has its own unique
portability issues, see below.

Packaging and other niceties are not yet complete for these platforms, and
until this is done, these ports should be considered TESTING ONLY!

--Lachesis


## Amiga m68k

This port targets Motorola 68030 and later chips. It may be too slow
to even work on the 68030 (untested on hardware). It targets libnix and SDL 1.2
with modular builds disabled for now. MegaZeux must be run from Workbench.

1) Install a [prebuilt AmigaDev toolchain](https://github.com/AmigaPorts/m68k-amigaos-gcc)
  to e.g. `/opt/m68k-amigaos` and add its executables to `PATH`.
2) MegaZeux's dependency building Makefiles in `scripts/deps/` support Amiga
  m68k; extract the prebuilt bundle into `scripts/deps/` or build them manually.
  Export `[megazeux path]/script/deps/amigaos3/m68k` as `AMIGAOS3_PREFIX`.
3) Run `arch/amiga/CONFIG.AMIGAOS3` to configure MegaZeux with preset options,
  or run `./config.sh --platform amigaos3 --prefix "$AMIGAOS3_PREFIX" [options...]`.
4) Run `make`, then `make archive`.

### Known issues

* Minimum Workbench version is unknown. MegaZeux itself should support
  Workbench 2.04+, but SDL may require later versions.
* Can probably be updated to use newer SDL versions.
* Runs in a window and requires a screen resolution >=640x480. For smaller
  resolutions, configure with `--enable-gp2x` and select the `gp2x` renderer.
* The units run mostly fine, with a few exceptions:
  * The render unit requires >8MiB RAM and currently fails.
  * The zip unit's Zip64 test requires >8MiB RAM and is currently skipped.
  * The vio unit currently fails due to incomplete Amiga path support.
* Several editor functions are inaccessible, and the Alt key combinations
  require trial and error to find the correct Alt or Amiga key that works.


## AmigaOS 4

This port targets AmigaOS 4.x on the PowerPC architecture. Historically,
this was the only Amiga variant that was supported by MegaZeux. This port is
still recovering from a state of bitrot; due to the illusiveness of a modern
toolchain that compiles with no issue, and the bourgeoisie prices of real
hardware, it may be a while before this port is fully fixed. MegaZeux must
be run from AmigaOS 4.

See the original README file in this directory for historical information.

1) [amigaos-cross-toolchain](https://github.com/adtools/amigaos-cross-toolchain)
  mostly compiles MegaZeux, and is roughly equivalent to the toolchain that
  is linked in the old README. This toolchain requires slight modifications to
  dependency URLs to build; I used a Debian 8.11 i386 QEMU KVM to compile it.
  Install it somewhere like `/opt/ppc-amigaos` and add its executables to `PATH`.
2) MegaZeux's dependency building Makefiles in `scripts/deps/` support
  AmigaOS 4 dependencies except for SDL. Build these and supply an external SDL.
  Export `[megazeux path]/script/deps/amigaos4/ppc` as `AMIGAOS4_PREFIX`.
3) Run `arch/amiga/CONFIG.AMIGAOS4` to configure MegaZeux with preset options,
  or run `./config.sh --platform amigaos4 --prefix "$AMIGAOS4_PREFIX" [opions...]`.
4) Run `make`, then `make archive`.

### Known issues

* I haven't completed a build with this toolchain, but it should be possible.
* A newer toolchain would be preferable eventually.


## MorphOS

This port targets MorphOS on the PowerPC architecture. Unlike AmigaOS 4, this
operating system also supports other PowerPC computers like PowerMacs. It
targets libnix and SDL 1.2 with modular builds disabled for now.

1) [ppc-morphos-gcc](https://github.com/AmigaPorts/ppc-morphos-gcc) should
  compile a MorphOS toolchain based on the latest SDK with no issue. Install
  it to e.g. `/opt/ppc-morphos` and add its executables to `PATH`.
2) MegaZeux's dependency building Makefiles in `scripts/deps/` support MorphOS;
  extract the prebuilt bundle into `scripts/deps/` or build them manually.
  Export `[megazeux path]/script/deps/morphos/ppc` as `MORPHOS_PREFIX`.
3) Run `arch/amiga/CONFIG.MORPHOS` to configure MegaZeux with preset options,
  or run `./config.sh --platform morphos --prefix "$MORPHOS_PREFIX" [options...]`.
4) Run `make`, then `make archive`.

### Known issues

* MorphOS provides prebuilt dynamic libraries for zlib, libpng, and SDL 2 that
  MegaZeux should be able to target. I haven't attempted this yet.
* There's probably no reason to prefer tremor-lowmem over Vorbis or stb_vorbis.
* The units currently do not run.


## AROS

MegaZeux's Amiga port should theoretically be able to target AROS with a
configuration line similar to the following:

`./config.sh --platform amiga --host x86_64-aros --prefix [path]`

This is untested, and MegaZeux does not have an AROS dependency Makefile, but
some aspects like a `NewStackSwap` wrapper for `main` are already implemented.
