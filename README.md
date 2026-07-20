# WebKitGTK JPEG XL for Ubuntu Noble

This is a small packaging overlay for Ubuntu 24.04 Noble. Noble's WebKitGTK source package disables
the upstream JPEG XL decoder with `-DUSE_JPEGXL=OFF`; this repository changes that one option to `ON`
and rebuilds the current Ubuntu source package locally.

It does not contain WebKit source code or binary packages. Ubuntu 26.04 enables JPEG XL in its stock
WebKitGTK packages, so this overlay must not be used there.

## Build and install

The script must run as root on Noble:

```bash
sudo ./build-install --force
```

The build uses every available processor and a disk-backed directory under `/var/tmp`. It installs
rebuilt versions only for packages from `src:webkit2gtk` that are already installed, gives them a
`+jxl1` version suffix, and holds them through both apt/dpkg and aptitude.

Without `--force`, the script builds only when Ubuntu publishes a newer WebKitGTK version, the stock
package has replaced the local build, or the overlay revision changes:

```bash
sudo ./build-install
```

Source archives, build products, and temporary apt source definitions are removed on every exit.

## Build packages without installing them

Repository automation can build the complete binary package set as an unprivileged user. The caller
must provide an existing empty output directory and an existing build root; required build
dependencies and Noble source indices must already be configured:

```bash
mkdir -p /var/lib/sav-apt/{output,work}
./build-install --build-only /var/lib/sav-apt/output \
  --build-root /var/lib/sav-apt/work --jobs 2
```

This mode writes the binary `.changes` file and every `.deb` it references to the output directory.
It does not update APT, install dependencies or packages, change package holds, or require root. Its
source path is always `BUILD_ROOT/webkit2gtk`, and it preserves the caller's `CCACHE_DIR`,
`CCACHE_BASEDIR`, `CCACHE_COMPILERCHECK`, and `CCACHE_NOHASHDIR` environment.
Ubuntu's source-package fallback cache remains available when `CCACHE_DIR` is unset. Build commands
use a minimal environment and the system toolchain path so an activated Python or Ruby environment
cannot substitute its own CMake or other packaging tools. The documented ccache variables are
copied into that environment explicitly.

## Verify decoding

After a successful build, compile the probe and create a one-pixel JPEG XL image:

```bash
cc -Wall -Wextra -Werror verify-jxl.c -o /tmp/verify-webkitgtk-jxl \
  $(pkg-config --cflags --libs webkit2gtk-4.1)
convert -size 1x1 xc:red /tmp/webkitgtk-jxl.ppm
cjxl /tmp/webkitgtk-jxl.ppm /tmp/webkitgtk-jxl.jxl
xvfb-run -a /tmp/verify-webkitgtk-jxl /tmp/webkitgtk-jxl.jxl
```

The final command succeeds and prints `decoded 1x1` when WebKitGTK's JPEG XL decoder is active.

## Updating the overlay

`c_overlay_revision` in `build-install` is the local packaging revision. Increment it only when an
overlay change requires rebuilding the same Ubuntu source version. Downstream automation should pin a
reviewed commit of this repository.
