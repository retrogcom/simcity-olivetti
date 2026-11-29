"""Reproduce the DOS installer tools and data from the distributed sources."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess

PROFILES = ("E110", "M110", "E112", "M112", "M24INST", "M24110")


def sha(data):
    return hashlib.sha256(data).hexdigest()


def assemble(yasm, source, output, **defines):
    args = [str(yasm), "-f", "bin", "-I", str(source.parent) + "/"]
    args.extend(f"-D{key}={value}" for key, value in defines.items())
    subprocess.run([*args, "-o", str(output), str(source)], cwd=output.parent, stdout=subprocess.DEVNULL, check=True)
    return output.read_bytes()


def recipe(model, payload, blocks):
    header = bytes.fromhex(model["mz_header_hex"])
    ops = model["operations"]
    result = bytearray(model["magic"].encode("ascii") + b"\0")
    result.extend(struct.pack("<HIH", len(header), model["raw_bytes"], len(ops)))
    result.extend(header)
    for op in ops:
        at, size, kind = op["at"], op["size"], op["kind"]
        result.extend(struct.pack("<BHHH", kind, at & 15, at >> 4, size))
        if kind == 1:
            if "payload_offset" in op:
                offset = op["payload_offset"]
                data = payload[offset:offset+size]
            elif "block" in op:
                data = blocks[op["block"]]
            else:
                data = bytes.fromhex(op["hex"])
            assert len(data) == size
            result.extend(data)
        elif kind == 2:
            src = op["source"]
            result.extend(struct.pack("<HH", src & 15, src >> 4))
        elif kind == 3:
            result.append(op["font"])
        else:
            raise ValueError(kind)
    return bytes(result)


def native_parts(src, out, ident, model, yasm):
    native = src / "native" / ident
    out.mkdir(parents=True, exist_ok=True)
    blob = assemble(yasm, native / "backend.asm", out / "backend.bin")
    assert sha(blob) == model["backend_sha256"]
    shim = model["shim_offset"]
    assert len(blob) <= shim
    payload = blob.ljust(shim, b"\0") + bytes.fromhex(model["shim_hex"])
    blocks = {}
    if "tile_offset" in model:
        common = src / "native" / "e112-common"
        for name in ("mouse_release", "keyboard"):
            payload += bytes((-len(payload)) & 15)
            payload += assemble(yasm, common / (name+".asm"), out / (name+".bin"),
                                LOAD_OFFSET=len(payload))
        blocks["map"] = assemble(yasm, common / "map.asm", out / "map.bin",
                                 TILE_OFF=model["tile_offset"], TILE_SEG=0x43aa)
        blocks["overview"] = assemble(yasm, common / "overview.asm", out / "overview.bin")
    if model.get("keyboard_e110"):
        payload += bytes((-len(payload)) & 15)
        payload += assemble(yasm, src/"native/e112-common/keyboard.asm", out/"keyboard.bin",
                            LOAD_OFFSET=len(payload), E110=1)
    if model.get("colour_picture"):
        blocks["picture"] = assemble(yasm, src/"native/colour-picture/picture.asm", out/"picture.bin")
    if "mono_art" in model:
        payload += bytes((-len(payload)) & 15)
        payload += assemble(yasm, src/"native/m110-art/art.asm", out/"art.bin",
                            LOAD_OFFSET=len(payload), **model["mono_art"])
    return payload, blocks


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--assembler", required=True, type=Path)
    parser.add_argument("--out", required=True, type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parent
    out, yasm = args.out.resolve(), args.assembler.resolve()
    assert root != out and not root.is_relative_to(out)
    manifest = json.loads((root / "source-manifest.json").read_text())
    for name, digest in manifest["files"].items():
        assert sha((root / name).read_bytes()) == digest, name
    for ident in PROFILES:
        model = json.loads((root / "recipe-source" / (ident+".json")).read_text())
        payload, blocks = native_parts(root, out/ident, ident, model, yasm)
        data = recipe(model, payload, blocks)
        assert sha(data) == model["recipe_sha256"], ident
        (out / (ident+".DAT")).write_bytes(data)
        asm = "scminst.asm" if ident in ("M107","M110","M112") else "scinst.asm"
        com = assemble(yasm, root/"dos"/ident/asm, out/(ident+".COM"))
        assert sha(com) == model["installer_sha256"], ident
    for name in ("SCINST","SCMINST"):
        com = assemble(yasm, root/"dos"/name/"dispatch.asm", out/(name+".COM"))
        assert sha(com) == manifest["dispatch"][name]
    checker = assemble(yasm, root/"native/e112-common/keyboard.asm", out/"MUSCHECK.COM", CHECKER=1)
    assert sha(checker) == manifest["checker"]
    for name, f in {"SETTINGS":"settings.asm", "SIMCITY":"launch.asm"}.items():
        binary = assemble(yasm, root/"dos/front"/f, out/(name+".COM"))
        assert sha(binary) == manifest["front"][name]
    print("Verified six renderer profiles, CPU selection, Settings, launcher and MUSCHECK.")


if __name__ == "__main__":
    main()
