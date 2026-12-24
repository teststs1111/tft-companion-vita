# Vita ELF build note

The VitaSDK vita-elf-create tool appends SCE import metadata to LOAD segment 0. Depending on the final text/rodata size modulo the 64 KiB segment boundary, the tool can fail with:

`Cannot allocate N bytes for SCE data at end of segment 0; segment 1 overlaps`

This is a segment-layout edge case, not necessarily a source-code or memory-usage defect. The app currently keeps a referenced 32 KiB read-only padding object in `.rodata.vita_padding` to move the first segment away from the failing boundary. The object is read at startup so linker garbage collection cannot discard it.

Keep this workaround documented and re-check VPK creation whenever the executable's linked size changes substantially. Do not interpret a successful cross-compile alone as a successful VPK build.
