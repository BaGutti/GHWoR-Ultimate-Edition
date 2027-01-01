#!/usr/bin/env python3
"""Builds a pack of HD textures for native_x_renderer_hd_textures from the player's own copy of the game.

Every color texture of the game's files (and of the mods') is enlarged by Real-ESRGAN and written as a BC7 DDS file
named by the hash the renderer knows it by. See docs/technical/hd-textures.md. The pack holds the game's art: it is for
the machine it was made on, not to be shared.
"""

import argparse
import collections
import os
import shutil
import struct
import subprocess
import sys
import time
import zlib
from concurrent.futures import ProcessPoolExecutor
from pathlib import Path

import etcpak
import numpy as np
import xxhash
from PIL import Image

DICTIONARY = b"\xfa\xce\xca\xa7"  # a .tex file's first word
IMAGE = b"\x0a\x28\x11\x00"  # an .img file's
# The Xenos formats enlarged (DXT1, DXT2/3, DXT4/5): the bytes of a 4x4 block and Pillow's decoder.
FORMATS = {18: (8, 1), 19: (16, 2), 20: (16, 3)}
PAD = 16  # texels around a texture while it is enlarged, so that its edges have neighbors
SCALE = 4  # the network's
DETAIL = 0.7  # how much of the original's detail the network smoothed away is added back
BATCH = 192


def be32(data, at):
    return struct.unpack_from(">I", data, at)[0]


def inflate(data):
    """A file of the game's: CHNK chunks one after another, one raw deflate stream, or as it is."""
    if data[:4] != b"CHNK":
        try:
            return zlib.decompress(data, -15)
        except zlib.error:
            return data
    out = bytearray()
    at = 0
    while data[at : at + 4] == b"CHNK":
        header, packed, on_disk, _, _, place = (be32(data, at + 4 * i) for i in range(1, 7))
        try:
            chunk = zlib.decompressobj(-15).decompress(data[at + header : at + header + packed])
        except zlib.error:
            break
        place = min(place, len(out))
        out[place : place + len(chunk)] = chunk
        if on_disk in (0, 0xFFFFFFFF):
            break
        at += on_disk
    return bytes(out)


def files_of(folders):
    """Each file that can hold textures: (path, offset, size), those of an archive one by one."""
    for folder in folders:
        for path in sorted(Path(folder).rglob("*.xen")):
            name = path.name.lower()
            if name.endswith((".fsb.xen", ".bik.xen")):
                continue
            index = path.with_name(path.name[: -len(".pab.xen")] + ".pak.xen")
            if name.endswith(".pab.xen") and path.parent.name == "archive" and index.exists():
                entries = index.read_bytes()
                for i in range(0, len(entries) - 31, 32):
                    if be32(entries, i) == 0:
                        break
                    if be32(entries, i + 8):
                        yield str(path), be32(entries, i + 4), be32(entries, i + 8)
            else:
                yield str(path), 0, 0


def read_file(source):
    path, offset, size = source
    with open(path, "rb") as f:
        f.seek(offset)
        return inflate(f.read(size) if size else f.read())


_tiled = {}


def tiled_offsets(width, height, pitch, block_bytes):
    """Where each block of a tiled texture is, by rows (the SDK's texture_util::GetTiledOffset2D)."""
    key = (width, height, pitch, block_bytes)
    if key not in _tiled:
        y, x = np.mgrid[0 : (height + 3) // 4, 0 : (width + 3) // 4]
        x, y = x.ravel(), y.ravel()
        log2 = {8: 3, 16: 4}[block_bytes]
        aligned = (max(1, pitch // 4) + 31) & ~31
        macro = ((x >> 5) + (y >> 5) * (aligned >> 5)) << (log2 + 7)
        micro = ((x & 7) + ((y & 0xE) << 2)) << log2
        offset = macro + ((micro & ~0xF) << 1) + (micro & 0xF) + ((y & 1) << 4)
        _tiled[key] = (
            ((offset & ~0x1FF) << 3)
            + ((y & 16) << 7)
            + ((offset & 0x1C0) << 2)
            + (((((y & 8) >> 2) + (x >> 3)) & 3) << 6)
            + (offset & 0x3F)
        )
    return _tiled[key]


def texture_at(data, header, start, size):
    """The texture of a D3D header: (format, width, height, blocks, its hashes), or None."""
    if header + 52 > len(data) or start >= len(data):
        return None
    d0, d1, d2 = (be32(data, header + 28 + 4 * i) for i in range(3))
    width, height, form = (d2 & 0x1FFF) + 1, ((d2 >> 13) & 0x1FFF) + 1, d1 & 63
    if form not in FORMATS or not d0 >> 31 or min(width, height) < 32 or max(width, height) < 64:
        return None
    if width & 3 or height & 3:
        return None
    block = FORMATS[form][0]
    at = tiled_offsets(width, height, ((d0 >> 22) & 0x1FF) * 32, block)
    end = int(at.max()) + block
    if start + end > len(data):
        return None
    raw = np.frombuffer(data, np.uint8, end, start)[at[:, None] + np.arange(block)]
    endian = (d1 >> 6) & 3
    if endian == 1:
        raw = raw.reshape(-1, 2)[:, ::-1]
    elif endian == 2:
        raw = raw.reshape(-1, 4)[:, ::-1]
    # The renderer hashes the base level's memory, whole pages of it.
    pages = (end + 4095) // 4096 * 4096
    hashes = {f"{xxhash.xxh3_64_intdigest(data[start : start + n]):016X}" for n in {pages, size} if n}
    return form, width, height, raw.tobytes(), hashes


def textures_in(data):
    at = -1
    while (at := data.find(DICTIONARY, at + 1)) >= 0:
        if at + 16 > len(data):
            break
        count, table = struct.unpack_from(">H", data, at + 6)[0], be32(data, at + 8)
        for i in range(count):
            entry = at + table + 40 * i
            if entry + 40 > len(data):
                break
            yield at + be32(data, entry + 28), at + be32(data, entry + 36), be32(data, entry + 32)
    at = -1
    while (at := data.find(IMAGE, at + 1)) >= 0:
        if at + 40 <= len(data):
            yield at + be32(data, at + 28), at + be32(data, at + 36), be32(data, at + 32)


def scan(source):
    """The textures of one file: (their content's hash, where they are, the hashes the renderer knows them by)."""
    data = read_file(source)
    found = []
    for header, start, size in textures_in(data):
        texture = texture_at(data, header, start, size)
        if texture:
            form, width, height, blocks, hashes = texture
            content = xxhash.xxh3_64_hexdigest(blocks + struct.pack("<3I", form, width, height))
            found.append((content, (source, header, start, size), width * height, hashes))
    return found


def decode(form, width, height, blocks):
    return np.asarray(Image.frombytes("RGBA", (width, height), blocks, "bcn", FORMATS[form][1]))


def pixels(place):
    if isinstance(place, str):  # a texture the renderer dumped (native_x_renderer_texture_dump)
        data = Path(place).read_bytes()
        height, width = struct.unpack_from("<2I", data, 12)
        form = {b"DXT1": 18, b"DXT3": 19, b"DXT5": 20}[data[84:88]]
        return decode(form, width, height, data[128:])
    source, header, start, size = place
    return decode(*texture_at(read_file(source), header, start, size)[:4])


def is_normal_map(rgb):
    v = rgb.astype(np.float32) / 127.5 - 1
    return rgb[..., 2].mean() > 170 and (np.abs(np.linalg.norm(v, axis=-1) - 1) < 0.15).mean() > 0.8


def padded(image):
    """With PAD texels around it: the opposite edge's where the texture repeats, else its own reflected."""
    rgb = image[..., :3].astype(np.float32)
    across = np.abs(rgb[:, 0] - rgb[:, -1]).mean() < 3 * (np.abs(np.diff(rgb, axis=1)).mean() + 1)
    down = np.abs(rgb[0] - rgb[-1]).mean() < 3 * (np.abs(np.diff(rgb, axis=0)).mean() + 1)
    image = np.pad(image, ((0, 0), (PAD, PAD), (0, 0)), "wrap" if across else "reflect")
    return np.pad(image, ((PAD, PAD), (0, 0), (0, 0)), "wrap" if down else "reflect")


def resized(image, width, height, how):
    planes = [Image.fromarray(image[..., c].astype(np.float32)) for c in range(image.shape[2])]
    return np.stack([np.asarray(p.resize((width, height), how)) for p in planes], -1)


def prepare(job):
    content, place, work = job
    image = pixels(place)
    if image[..., :3].std() < 3 or is_normal_map(image[..., :3]):  # one flat color, or not colors
        return content, False
    image = padded(image)
    np.save(f"{work}/{content}.npy", image)
    Image.fromarray(image[..., :3]).save(f"{work}/in/{content}.png", compress_level=1)
    return content, True


def dds(levels):
    height, width = levels[0].shape[:2]
    size = width // 4 * 16 * (height // 4)
    header = struct.pack("<4s7I44x", b"DDS ", 124, 0xA1007, height, width, size, 0, len(levels))
    header += struct.pack("<2I4s5I", 32, 4, b"DX10", 0, 0, 0, 0, 0)
    header += struct.pack("<5I", 0x401008, 0, 0, 0, 0) + struct.pack("<5I", 98, 3, 0, 1, 0)
    params = etcpak.BC7CompressBlockParams()
    out = [header]
    for level in levels:
        h, w = level.shape[:2]
        if h & 3 or w & 3:
            level = np.pad(level, ((0, -h % 4), (0, -w % 4), (0, 0)), "edge")
            h, w = level.shape[:2]
        out.append(etcpak.compress_bc7(level.tobytes(), w, h, params))
    return b"".join(out)


def finish(job):
    content, hashes, work, pack, largest = job
    enlarged = Path(f"{work}/out/{content}.png")
    if not enlarged.exists():
        return False
    original = np.load(f"{work}/{content}.npy").astype(np.float32)
    big = np.asarray(Image.open(enlarged).convert("RGB")).astype(np.float32)
    height, width = original.shape[:2]
    # What the network changed, seen at the original's size, partly undone: skin and cloth keep their grain.
    lost = np.clip(original[..., :3] - resized(big, width, height, Image.BOX), -24, 24)
    big = big + DETAIL * resized(lost, width * SCALE, height * SCALE, Image.BICUBIC)
    alpha = resized(original[..., 3:], width * SCALE, height * SCALE, Image.BICUBIC)
    edge = PAD * SCALE
    big = np.concatenate([big, alpha], -1)[edge:-edge, edge:-edge]
    height, width = height - 2 * PAD, width - 2 * PAD
    # Up to `largest` on its longer side, and at least twice the original's (up to 2048).
    side = max(width, height)
    scale = min(SCALE, max(2, largest // side), max(1, 2048 // side))
    if scale < SCALE:
        big = resized(big, width * scale, height * scale, Image.BOX)
    levels = [np.clip(big + 0.5, 0, 255).astype(np.uint8)]
    while max(levels[-1].shape[:2]) > 1:
        h, w = levels[-1].shape[:2]
        half = Image.fromarray(levels[-1], "RGBA")
        planes = [p.resize((max(1, w // 2), max(1, h // 2)), Image.BOX) for p in half.split()]
        levels.append(np.stack([np.asarray(p) for p in planes], -1))
    data = dds(levels)
    first = None
    for name in sorted(hashes):
        target = Path(pack) / name[:2] / f"{name}.dds"
        target.parent.mkdir(parents=True, exist_ok=True)
        part = target.with_suffix(".part")
        part.unlink(missing_ok=True)
        try:
            if first is None:
                raise OSError
            os.link(first, part)  # the same image under another hash
        except OSError:
            part.write_bytes(data)
        part.replace(target)
        first = first or target
    return True


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--game", required=True, help="the game's folder (the one with default.xex)")
    parser.add_argument("--mods", help="the mods' folder (userdata/Mods)")
    parser.add_argument("--captured", help="a texture_dump folder: textures the game puts together as it runs")
    parser.add_argument("--upscaler", required=True, help="the realesrgan-ncnn-vulkan program")
    parser.add_argument("--model", default="realesrgan-x4plus")
    parser.add_argument("--out", required=True, help="the pack's folder (hd_textures next to the game's executable)")
    parser.add_argument("--work", help="a folder for temporary files (default: <out>.work)")
    parser.add_argument("--largest", type=int, default=1024, help="the longer side enlarged to: 1024 or 2048")
    parser.add_argument("--jobs", type=int, default=max(1, (os.cpu_count() or 2) - 3))
    parser.add_argument("--limit", type=int, default=0, help="stop after this many textures")
    parser.add_argument("--while-true", metavar="COMMAND", help="go on only while this command succeeds")
    args = parser.parse_args()

    pack, work = Path(args.out).resolve(), Path(args.work or f"{args.out}.work").resolve()
    upscaler = Path(args.upscaler).resolve()
    pack.mkdir(parents=True, exist_ok=True)
    work.mkdir(parents=True, exist_ok=True)
    skipped_list = work / "skipped.txt"  # flat ones and normal maps, not looked at again
    skipped = set(skipped_list.read_text().split()) if skipped_list.exists() else set()
    if hasattr(os, "nice"):  # not on Windows
        os.nice(10)

    with ProcessPoolExecutor(args.jobs) as pool:
        places, hashes, texels = {}, collections.defaultdict(set), {}
        for path in sorted(Path(args.captured).glob("*.dds")) if args.captured else []:
            name, form, size = path.stem.split(" ")
            width, height = map(int, size.split("x"))
            if "DXT" not in form or min(width, height) < 32 or max(width, height) < 64 or width & 3 or height & 3:
                continue
            places[name], texels[name] = str(path), width * height
            hashes[name].add(name)
        folders = [Path(args.game) / "data"] + ([args.mods] if args.mods else [])
        for found in pool.map(scan, files_of(folders), chunksize=8):
            for content, place, count, names in found:
                places.setdefault(content, place)
                texels[content] = count
                hashes[content] |= names
        # A captured texture that is in the files too is made once.
        known = {name for content, names in hashes.items() if content not in names for name in names}
        have = {p.stem for p in pack.rglob("*.dds")}
        todo = [c for c in places if c not in skipped and not hashes[c] <= have and not (c in known)]
        total = sum(texels[c] for c in todo)
        print(f"{len(places)} textures, {len(todo)} to make ({total / 1e6:.0f} million texels)", flush=True)
        if args.limit:
            todo = todo[: args.limit]

        started, done = time.time(), 0
        batches = [todo[i : i + BATCH] for i in range(0, len(todo), BATCH)]

        def start(number):
            folder = work / str(number % 3)
            shutil.rmtree(folder, ignore_errors=True)
            (folder / "in").mkdir(parents=True)
            (folder / "out").mkdir()
            return folder, [pool.submit(prepare, (c, places[c], str(folder))) for c in batches[number]]

        ahead = start(0) if batches else None
        finishing = []
        for number, batch in enumerate(batches):
            folder, prepared = ahead
            results = [f.result() for f in prepared]
            with skipped_list.open("a") as f:
                f.writelines(c + "\n" for c, usable in results if not usable)
            [f.result() for f in finishing]  # the last batch's files are read before their folder is used again
            if args.while_true and subprocess.run(args.while_true, shell=True).returncode:
                print("stopped; run it again to go on", flush=True)
                break
            ahead = start(number + 1) if number + 1 < len(batches) else None
            if any(usable for _, usable in results):
                command = [str(upscaler), "-i", "in", "-o", "out", "-n", args.model, "-s", str(SCALE), "-j", "4:2:4"]
                command += ["-m", str(upscaler.parent / "models")]
                run = subprocess.run(command, cwd=folder, stdout=subprocess.DEVNULL, stderr=subprocess.PIPE, text=True)
                if run.returncode:
                    sys.exit(f"{upscaler.name} failed:\n{run.stderr[-2000:]}")
            finishing = [
                pool.submit(finish, (c, hashes[c], str(folder), str(pack), args.largest))
                for c, usable in results
                if usable
            ]
            done += sum(texels[c] for c in batch)
            spent = time.time() - started
            print(
                f"{min((number + 1) * BATCH, len(todo))} of {len(todo)}, {spent / 60:.1f} min, "
                f"about {spent / done * (sum(texels[c] for c in todo) - done) / 60:.0f} left",
                flush=True,
            )
        [f.result() for f in finishing]
    for number in range(3):
        shutil.rmtree(work / str(number), ignore_errors=True)
    print(f"{sum(1 for _ in pack.rglob('*.dds'))} textures in {pack}")


if __name__ == "__main__":
    main()
