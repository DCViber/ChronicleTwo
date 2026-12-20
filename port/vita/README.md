# Dark Chronicle on the PS Vita

Build with VitaSDK on Linux or WSL:

```sh
export VITASDK=~/vitasdk
tools/kazarov/tools/vita/deps.sh          # once: zstd, libiconv and FFmpeg in .kazarov/vita
CT_VITA_RENDERER=vgl port/vita/build.sh   # or null: runs the game without drawing anything
```

The result is `port/build/vita/port/darkchronicle.vpk` (and `darkchronicle.self`, which is the `eboot.bin`).

## The vitaGL renderer (`CT_VITA_RENDERER=vgl`)

`src/gfx_vgl.cpp` is sycorange's renderer from the Chronicle (Dark Cloud) Vita port, with ChronicleTwo's newer
renderer calls added at the end (presentation pacing, canonical images and tracing, which the GL thread's own pacing
replaces). It needs:

- vitaGL built from source (commit 86a0c90 or later), in `external/vitaGL`. VitaSDK's packaged vitaGL lacks
  `vglSetupRenderTargetScenesNum` and `vglSetFramebufferStoreLoadMode`. `CT_VITA_VITAGL` names another copy.

  ```sh
  git clone https://github.com/Rinnegatamante/vitaGL external/vitaGL
  git -C external/vitaGL checkout a226645
  git -C external/vitaGL apply ../../port/vita/patches/vitaGL.patch
  make -C external/vitaGL -j8 NO_SPLASHSCREEN=1
  ```

  `patches/vitaGL.patch` makes a renderbuffer attached to several framebuffers really share one depth buffer
  (unpatched vitaGL gives each framebuffer its own hidden depth, so characters drawn into the outline target
  were depth-tested against garbage), and adds `vgl_no_tile_clip` for the renderer's hunt modes.

- A vitaShaRK as new as that vitaGL (it calls `shark_set_shader_association_path`), which in turn needs the taihen
  and SceShaccCgExt packages:

  ```sh
  for p in taihen SceShaccCgExt; do
      curl -fsSL https://github.com/vitasdk/packages/releases/download/master/$p.tar.xz | tar -xJ -C "$VITASDK/arm-vita-eabi"
  done
  git clone https://github.com/Rinnegatamante/vitaShaRK external/vitaShaRK
  make -C external/vitaShaRK -j8 && make -C external/vitaShaRK install
  ```

- On the Vita, `ur0:data/libshacccg.suprx` (the system's shader compiler, extracted with ShaRKBR33D). Without it
  the game runs and draws nothing; the log says so.

Not yet drawn as the PS2 did: point lights, specular highlights, additive colour and reflection mapping on Prog0
meshes; depth and frame readbacks (lens flare visibility, photos) return nothing.

## Memory

The newlib heap is 270 MB (`KZ_VITA_HEAP_MB`). vitaGL takes the free user memory but 12 MB at start-up, and the
CDRAM. See `PERFORMANCE.md` for what the heap holds.
