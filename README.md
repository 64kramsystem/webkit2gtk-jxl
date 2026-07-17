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
