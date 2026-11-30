# Static libraries and a static C runtime, so x16emu.exe needs no other files.
# midi.c loads FluidSynth at runtime, so that one has to be a DLL.
set(VCPKG_TARGET_ARCHITECTURE arm64)
set(VCPKG_CRT_LINKAGE static)
set(VCPKG_LIBRARY_LINKAGE static)

if(PORT STREQUAL "fluidsynth")
    set(VCPKG_LIBRARY_LINKAGE dynamic)
endif()
