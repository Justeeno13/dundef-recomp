"""Unpacks the player's Xbox 360 packages for DunDef Recomp. No game data inside."""
import argparse, os, shutil, struct, subprocess, sys

TITLE_ID = 0x58410B6D
ARCADE, DLC, UPDATE = 0x000D0000, 0x00000002, 0x000B0000
BLOCK, PER_TABLE = 0x1000, 170


class Package:
    def __init__(self, path, content_type, what):
        self.f = open(path, "rb")
        head = self.f.read(0x400)
        if len(head) < 0x400 or head[:4] not in (b"LIVE", b"PIRS", b"CON "):
            raise ValueError(f"{what}: this is not an original Xbox 360 package file")
        if struct.unpack_from(">I", head, 0x360)[0] != TITLE_ID:
            raise ValueError(f"{what}: this file is for a different game")
        if struct.unpack_from(">I", head, 0x344)[0] != content_type:
            raise ValueError(f"{what}: wrong kind of file for this box")
        if not head[0x37B] & 1:
            raise ValueError(f"{what}: unsupported package layout")
        self.base = (struct.unpack_from(">I", head, 0x340)[0] + 0xFFF) & ~0xFFF
        self.table_count = struct.unpack_from("<H", head, 0x37C)[0]
        self.table_block = int.from_bytes(head[0x37E:0x381], "little")

    def read_at(self, offset, size):
        self.f.seek(offset)
        data = self.f.read(size)
        if len(data) != size:
            raise ValueError("A package file is incomplete or damaged")
        return data

    def offset(self, index):
        block, span = index, PER_TABLE
        for _ in range(3):
            block += (index + span) // span
            if index < span:
                break
            span *= PER_TABLE
        return self.base + block * BLOCK

    def next_block(self, index):
        table = 0
        if index >= PER_TABLE:
            table = (index // PER_TABLE) * (PER_TABLE + 1) + index // PER_TABLE**2 + 1
            if index >= PER_TABLE**2:
                table += 1
        entry = self.read_at(self.base + table * BLOCK + (index % PER_TABLE) * 0x18, 0x18)
        return int.from_bytes(entry[0x15:0x18], "big")

    def chain(self, start, count, contiguous):
        block = start
        for i in range(count):
            yield block
            if i + 1 < count:
                block = block + 1 if contiguous else self.next_block(block)

    def entries(self):
        out = []
        for block in self.chain(self.table_block, self.table_count, False):
            data = self.read_at(self.offset(block), BLOCK)
            for pos in range(0, BLOCK, 0x40):
                e = data[pos:pos + 0x40]
                length = e[0x28] & 0x3F
                if not length:
                    return out
                name = e[:length].decode("latin-1")
                if name in (".", "..") or any(c in name for c in '/\\:'):
                    raise ValueError("A package holds an unsafe file name")
                out.append({
                    "name": name,
                    "dir": bool(e[0x28] & 0x80),
                    "contiguous": bool(e[0x28] & 0x40),
                    "blocks": int.from_bytes(e[0x29:0x2C], "little"),
                    "start": int.from_bytes(e[0x2F:0x32], "little"),
                    "parent": struct.unpack_from(">h", e, 0x32)[0],
                    "size": struct.unpack_from(">I", e, 0x34)[0],
                })
        return out

    def extract(self, out_dir):
        entries = self.entries()

        def path(i):
            e = entries[i]
            parent = out_dir if e["parent"] < 0 else path(e["parent"])
            return os.path.join(parent, e["name"])

        for i, e in enumerate(entries):
            target = path(i)
            if e["dir"]:
                os.makedirs(target, exist_ok=True)
                continue
            os.makedirs(os.path.dirname(target), exist_ok=True)
            left = e["size"]
            count = (left + BLOCK - 1) // BLOCK
            with open(target, "wb") as out:
                for block in self.chain(e["start"], count, e["contiguous"]):
                    size = min(BLOCK, left)
                    out.write(self.read_at(self.offset(block), size))
                    left -= size


def find_update(picked):
    """Looks for the title update next to the files the player picked."""
    found = []
    for folder in dict.fromkeys(os.path.dirname(os.path.abspath(p)) for p in picked):
        for name in os.listdir(folder):
            path = os.path.join(folder, name)
            if not os.path.isfile(path):
                continue
            try:
                Package(path, UPDATE, "Title update").f.close()
            except (ValueError, OSError):
                continue
            found.append(path)
    if not found:
        raise ValueError("Title update not found: put it in the same folder as your game file")
    if len(found) > 1:
        raise ValueError("More than one title update found: keep only one beside your game file")
    return found[0]


def play():
    """Starts the game with the folders double-click setup made."""
    install = os.path.dirname(os.path.abspath(sys.executable))
    subprocess.Popen([os.path.join(install, "dundef.exe"),
                      f"--title.game_root={os.path.join(install, 'game')}",
                      f"--title.update_root={os.path.join(install, 'update')}",
                      f"--user_data_root={os.path.join(install, 'saves')}",
                      "--kernel.license_mask=1"], cwd=install)


def wizard():
    """Double-click setup: ask for the files and use the launcher's folder layout."""
    import tkinter
    from tkinter import filedialog, messagebox
    window = tkinter.Tk()
    window.withdraw()
    install = os.path.dirname(os.path.abspath(sys.executable if getattr(sys, "frozen", False) else __file__))
    saves = os.path.join(install, "saves")
    game = filedialog.askopenfilename(title="Choose your game file")
    if not game:
        return
    dlc = list(filedialog.askopenfilenames(title="Choose your DLC files (select all 4 together)"))
    try:
        try:
            update = find_update([game] + dlc)
        except ValueError:
            update = filedialog.askopenfilename(title="Choose your title update file")
            if not update:
                return
        args = [f"--game={game}", f"--update={update}",
                f"--game-out={os.path.join(install, 'game')}",
                f"--update-out={os.path.join(install, 'update')}",
                f"--dlc-out={os.path.join(saves, '0000000000000000', '58410B6D', '00000002')}"]
        main(args + [f"--dlc={path}" for path in dlc])
        # A copy of this program under a "Play" name starts the game (see play()).
        if getattr(sys, "frozen", False):
            shutil.copyfile(sys.executable, os.path.join(install, "Play DunDef.exe"))
        messagebox.showinfo("DunDef Recomp", 'Setup finished. Start the game with "Play DunDef.exe".')
    except (ValueError, OSError) as error:
        messagebox.showerror("DunDef Recomp", str(error))


def main(argv=None):
    p = argparse.ArgumentParser()
    p.add_argument("--game", required=True)
    p.add_argument("--update")
    p.add_argument("--dlc", action="append", default=[])
    p.add_argument("--game-out", required=True)
    p.add_argument("--update-out", required=True)
    p.add_argument("--dlc-out", required=True)
    a = p.parse_args(argv)
    a.dlc = [path for path in a.dlc if path]  # skipped DLC boxes

    update = a.update or find_update([a.game] + a.dlc)
    jobs = [(a.game, ARCADE, "Game file", a.game_out),
            (update, UPDATE, "Title update", a.update_out)]
    for n, path in enumerate(a.dlc, 1):
        jobs.append((path, DLC, f"DLC file {n}",
                     os.path.join(a.dlc_out, os.path.basename(path))))

    # Check every file before writing anything.
    opened = [(Package(src, kind, what), what, dst) for src, kind, what, dst in jobs]
    for n, (package, what, dst) in enumerate(opened):
        print(f"progress {n / len(opened):.2f} Unpacking {what}", flush=True)
        package.extract(dst)
    # The game only starts with the update's patch beside default.xex.
    patch = os.path.join(a.update_out, "default.xexp")
    if not os.path.isfile(patch):
        raise ValueError("Title update: default.xexp is missing")
    shutil.copyfile(patch, os.path.join(a.game_out, "default.xexp"))
    print("progress 1 Done", flush=True)


if __name__ == "__main__":
    try:
        if os.path.basename(sys.executable).lower().startswith("play"):
            play()
        elif len(sys.argv) == 1:
            wizard()
        else:
            main()
    except (ValueError, OSError) as error:
        print(error, flush=True)
        sys.exit(1)
