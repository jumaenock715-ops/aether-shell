# Aether OS Debian installation image

This branch packages the current `development/core-foundation` desktop source into an amd64 Debian 13 (Trixie) live image with Debian Installer.

## Build

The GitHub Actions workflow **Build Aether OS installation ISO** compiles the shell, creates the Debian package, builds a hybrid BIOS/UEFI ISO, verifies its boot metadata and SHA-256 checksum, and uploads the image as the `aether-os-amd64-iso` artifact.

This is an engineering preview. A successful image build does not replace testing in both BIOS and UEFI virtual machines and on representative physical hardware.
