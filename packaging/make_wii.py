"""Build the standalone experimental SD folder from the pinned Wii release."""
import hashlib
from pathlib import Path
import sys
import xml.etree.ElementTree as ET
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

ROOT = Path(__file__).resolve().parents[1]
UPSTREAM = "c2c7c9c5dad247c48f561a2b08f74359227e09271104dec814dbab4ad97e68d3"
UPSTREAM_APP = "apps/d2x-cios-installer/"
VARIANTS = {
    "--profiles-ab": (253, "d2x-v11-2CB", "profiles-ab", "Auto Profiles AB", "profiles-ab.md"),
    "--profiles": (251, "d2x-v11-2CA", "profiles", "Auto Profiles", "profiles.md"),
    "--classic": (252, "d2x-v11-2C", "wii", "Wii test", "README.md"),
    "--pointer": (253, "d2x-v11-2CP", "pointer", "Pointer", "pointer.md"),
    "--sideways": (251, "d2x-v11-2CS", "sideways", "Sideways L3+R3", "sideways.md"),
}
VARIANT = sys.argv[2] if len(sys.argv) == 3 else "--classic"
SLOT, PROFILE, FOLDER, LABEL, README = VARIANTS[VARIANT]
APP = f"apps/fakemote-2c-{FOLDER}/"
SUFFIX = {"--profiles-ab": "-profiles-ab", "--sideways": "-sticks", "--profiles": "-profiles"}.get(VARIANT, "")
TARGET = ROOT / f"fakemote-2c-wii-{SLOT}{SUFFIX}.zip"


def check(ok, message):
    if not ok:
        raise ValueError(message)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def assemble(release, module):
    check(digest(release.read_bytes()) == UPSTREAM, "Expected wiidev d2x-v11-beta3.zip for Wii")
    check(module.startswith(b"\x7fELF\x01\x02"), "Expected big-endian ELF32 stripios output")
    with ZipFile(release) as archive:
        def read(name):
            return archive.read(UPSTREAM_APP + name)

        app = {name: read(name) for name in ("boot.dol", "icon.png", "Changelog.txt")}
        # Selectable slot table in sources/main.c of the installer.
        slots = bytes(i for i in range(200, 256) if i not in (202, 222, 223, 224, 242, 254))
        check(slots in app["boot.dol"] and SLOT in slots, "Unexpected slot table")
        meta = ET.fromstring(read("meta.xml"))
        meta.find("name").text = f"FAKEMOTE 2C - {LABEL}"
        meta.find("short_description").text = f"Experimental d2x installer for slot {SLOT}"
        meta.find("long_description").text = (
            f"Original Wii only. Select {PROFILE}, base 58, slot {SLOT}, revision 65535. "
            "Read README.md before replacing a previous build. Do not use batch mode.")
        app["meta.xml"] = ET.tostring(meta, encoding="utf-8", xml_declaration=True)

        tree = ET.fromstring(read("ciosmaps.xml"))
        group, = tree.findall("ciosgroup")
        check(group.get("name") == "d2x-v11-beta3", "Unexpected d2x profile")
        base, = group.findall("base[@ios='58']")
        check(base.get("version") == "6175", "Wrong base version")
        for other in list(group):
            if other is not base:
                group.remove(other)
        group.set("name", PROFILE)
        group.set("basescount", "1")
        contents = base.findall("content")
        ids = {int(c.get("id"), 16) for c in contents}
        check(len(ids) == len(contents) == 25 and max(ids) == 0x1d, "Unexpected IOS58 map")
        for c in base.findall("content[@module]"):
            name = c.get("module") + ".app"
            app[PROFILE + "/" + name] = read("d2x-v11-beta3/" + name)
        ET.SubElement(base, "content", id=hex(max(ids)+1), module="FAKEMOTE", tmdmoduleid="-1")
        base.set("contentscount", "26")
        base.set("modulescount", "7")
        app[PROFILE + "/FAKEMOTE.app"] = module
        ET.indent(tree, space="\t")
        app["ciosmaps.xml"] = ET.tostring(tree, encoding="utf-8", xml_declaration=True)
    return {APP + name: data for name, data in app.items()}


def main():
    build = ROOT / "build-2c"
    if VARIANT != "--classic":
        build /= FOLDER
    module = (build / "FAKEMOTE.app").read_bytes()
    known = {
        "--classic": "778bb9caf4f0aaf6379aa63b67435dfbe9606d768f5c86aedc1fb2b470dd8aad",
        "--pointer": "1e09725f875d9918c8af5e45f596124958584427c1685b9be4869a02302c04b4",
    }
    if VARIANT in known:
        check(digest(module) == known[VARIANT], "Preserve the working builds in 252 and 253")
    else:
        flags = (build / "CMakeFiles/fakemote.dir/flags.make").read_text()
        auto = VARIANT in ("--profiles", "--profiles-ab")
        check(("-DULTIMATE2C_PROFILES" in flags) == auto and
              ("-DULTIMATE2C_SIDEWAYS" in flags) != auto and
              (b"/shared2/fm2c.dat" in module) == auto and digest(module) not in known.values(),
              "Unexpected build variant")
    files = assemble(Path(sys.argv[1]), module)
    files["README.md"] = (ROOT / "packaging" / README).read_bytes()
    files["LICENSE.txt"] = (ROOT / "LICENSE.txt").read_bytes()
    files["SHA256SUMS"] = "".join(f"{digest(data)}  {name}\n" for name, data in sorted(files.items())).encode()
    with ZipFile(TARGET, "w") as out:
        for name, data in sorted(files.items()):
            info = ZipInfo(name)
            info.external_attr = 0o100644 << 16
            out.writestr(info, data, compress_type=ZIP_DEFLATED)
    with ZipFile(TARGET) as out:
        check(out.testzip() is None, "ZIP verification failed")
        for name, data in files.items():
            check(out.read(name) == data, name)
    print(digest(TARGET.read_bytes()), TARGET.name)


if __name__ == "__main__":
    main()
