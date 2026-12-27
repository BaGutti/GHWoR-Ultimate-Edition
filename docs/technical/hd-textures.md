# HD textures: a pack made from the player's own game

**Settings > Graphics > HD textures** (`native_x_renderer_hd_textures`, off by default; the pause menu has it too and it
applies at once) draws the game's textures from the `hd_textures` folder next to the game. The folder is not part of the
game: `scripts/hd_textures/build_pack.py` makes it from the player's copy. **It holds the game's art: do not share it.**

## Making the pack

1. Python 3.11 or later with `pip install -r scripts/hd_textures/requirements.txt`.
2. [Real-ESRGAN's ncnn program](https://github.com/xinntao/Real-ESRGAN/releases/tag/v0.2.5.0) for your system (BSD
   3-Clause), unpacked with its `models` folder. It needs Vulkan.
3. From the repository's folder:

```sh
python scripts/hd_textures/build_pack.py --game <the game's folder> --mods <userdata>/Mods \
    --upscaler <realesrgan-ncnn-vulkan> --out <next to the executable>/hd_textures
```

It can be stopped and run again: what is made is not made twice. After importing more characters or venues, run it again.

| Option | |
|---|---|
| `--largest 2048` | up to 2048 texels on a side instead of 1024: about twice the size on disk, for 1440p and 4K |
| `--captured <folder>` | also the textures the game puts together as it runs (painted clothes, some of the menus): play with `native_x_renderer_texture_dump = true`, then give it the `texture_dump` folder next to the executable |

## How it works

- **Finding them.** The game's `.pak.xen` files, and the `.pab.xen` archives with their index, are inflated and searched
  for `.tex` dictionaries (`FACECAA7`) and `.img` images (`0A281100`): the DXT1, DXT3 and DXT5 ones of 64 texels or more.
- **Naming them.** The renderer knows a texture by the XXH3 of its base level in guest memory, in whole 4 KB pages, and
  the game loads that memory from the file as it is: the same bytes give the same hash without running the game. In a
  check with two venues, 359 of the 455 textures the renderer dumped were found so; most others were under 64 texels or
  put together as the game runs.
- **Enlarging them.** Four times by `realesrgan-x4plus`, with 16 texels around each so that repeating textures still
  meet at their edges. 0.7 of the detail the network smoothed away is added back: without it skin lost its grain. Then
  down to 1024 texels, or to twice the original's size where that is larger. Alpha is enlarged with a bicubic filter.
- **Left out:** flat colors and normal maps.
- The renderer's side is NativeXRenderer's D-next-25: memory budget, reading while playing.
