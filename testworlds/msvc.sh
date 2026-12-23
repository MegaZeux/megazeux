#!/usr/bin/bash

# MSVC can launch C:\msys64\usr\bin\bash.exe without -l (keeps CWD, no
# environment) or with -l (doesn't keep CWD, has environment). Getting both
# requires a nested bash invocation, and Github actions mangles the one-liner
# version of this. Putting the quoted parts in this script fixes this.

set -e
/usr/bin/bash -l -c "set -e; cd '$(pwd)'; testworlds/run.sh msvc"
