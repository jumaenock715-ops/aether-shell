# Aether OS Debian live installer (amd64)

This directory builds the first bootable Aether OS installation image from the
Aether Shell source on the `feature/system-bridge-wifi` line of development.

The image is Debian 13 (trixie), amd64, BIOS/UEFI bootable. It starts a live
session with Aether Shell as the graphical session and includes the Debian
Installer in live mode. This is an engineering preview, not a production
release: hardware support, firmware coverage, installer branding and
installation-to-first-boot behaviour still require VM and physical-machine
validation.

## Build

Run `.github/workflows/aether-iso.yml` manually or push to
`release/debian-installer-amd64`. The workflow compiles the shell against
Debian 13 Qt 6 packages, creates a local Debian package, builds the live ISO
with live-build, checks the ISO exists and is non-empty, then uploads it.

The resulting artifact is named `aether-os-amd64-iso`.

## Test

Test the ISO in a VM first (at least 4 GB RAM and 2 CPU cores recommended).
Boot the live session, check the Aether desktop and network/audio controls,
then test the Debian Installer using a disposable virtual disk. Do not install
to a drive containing data you need to keep.

The image is amd64 only. ARM64 and device-specific images are separate targets.
