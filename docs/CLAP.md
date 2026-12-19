# CLAP builds

The shared Makefile builds VST3 and CLAP using the same DPF adapter and editor.
`make -C Source clap-versioned` builds stereo and `make -C Source MULTI=1 clap-versioned` builds
Multi. Each product declares distinct versioned `music.pulso.<product>.vX.Y.Z` and `.multi.vX.Y.Z`
CLAP identifiers; VST3 identities and parameter indices are unchanged.

Native installers include CLAP at `/usr/lib/clap` on Debian/Ubuntu,
`%LOCALAPPDATA%\Programs\Common\CLAP` on Windows, and
`~/Library/Audio/Plug-Ins/CLAP` on macOS. Separate Linux, Windows and universal
macOS CLAP ZIPs allow manual installation into a different scan location.
The suite delegates Linux/Windows installation to the product installers and
collects CLAP bundles from macOS product disk images when present. Older
product releases without CLAP remain installable.

`tools/check_clap.cpp` is a minimal CLAP host that loads the actual binary,
checks discovery and ports, changes a parameter, saves/restores state and
renders a MIDI note. Compile with the product's `Source/DPF/distrho/src`
include directory and `-ldl` on Linux. Pass the binary path, first MIDI note
and optional expected output channel count. It complements DAW tests and
does not validate the graphical editor or claim advanced per-note modulation.

CLAP bundles and host IDs include the exact instrument version, so multiple
versions can coexist and DAW projects can recall the version they used. Windows
and macOS updates retain old versioned CLAP files; remove an old version manually
only after migrating projects. Debian package upgrades replace package-owned
files; use the versioned CLAP ZIPs in `~/.clap` to keep multiple Linux versions.
VST3 identity and existing VST3 installer behavior are unchanged.
