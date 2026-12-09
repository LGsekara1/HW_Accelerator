"""Refresh the repository overview and SAD Platform Designer reference."""

import argparse
from pathlib import Path, PurePosixPath
import re
import xml.etree.ElementTree as ET


ROOT = Path(__file__).resolve().parents[1]
README = ROOT / "README.md"
OVERVIEW = ROOT / "docs" / "obsidian" / "Project Overview.md"
SAD_README = ROOT / "SAD" / "README.md"
SAD_SYSTEM = ROOT / "SAD" / "SAD.qsys"


def project_overview():
    title, _, body = OVERVIEW.read_text(encoding="utf-8").partition("\n")
    if not title.startswith("# ") or not body.strip():
        raise ValueError("The vault project overview must have a title and content")
    vault = PurePosixPath(OVERVIEW.parent.relative_to(ROOT).as_posix())

    def rebase_link(match):
        target = match[1]
        if re.match(r"(?:[a-zA-Z][a-zA-Z0-9+.-]*:|/|#)", target):
            return match[0]
        parts = list(vault.parts)
        for part in PurePosixPath(target).parts:
            if part == "..":
                if not parts:
                    raise ValueError(f"Overview link escapes the repository: {target}")
                parts.pop()
            else:
                parts.append(part)
        return "](" + "/".join(parts) + ")"

    return f"#{title}\n\n" + re.sub(r"\]\(([^)\s]+)\)", rebase_link, body.strip())


def parameter(element, name):
    item = element.find(f"parameter[@name='{name}']")
    if item is None:
        raise ValueError(f"Missing {name} parameter in {SAD_SYSTEM.name}")
    return item.get("value", item.text)


def sad_platform():
    system = ET.parse(SAD_SYSTEM).getroot()
    cpu = system.find("module[@name='Niosv']")
    accelerator = system.find("module[@name='stereo_sad_accel_0']")
    width, height, window, lanes, strips = (
        int(parameter(accelerator, key)) for key in ("IMG_W", "IMG_H", "K", "LANES", "N")
    )
    spans = {
        slave.attrib["name"]: int(slave.attrib["end"], 0) - int(slave.attrib["start"], 0)
        for slave in ET.fromstring(parameter(cpu, "dataSlaveMapParam"))
    }
    labels = {
        "sram_0.avalon_sram_slave": "External SRAM",
        "Onchip_Memory.s1": "On-chip RAM",
        "Niosv.dm_agent": "Debug module",
        "Niosv.timer_sw_agent": "Timer and software interrupt",
        "DEBUG.avalon_jtag_slave": "JTAG UART",
        "stereo_sad_accel_0.csr": "SAD control and status",
    }
    managers = ("Niosv.instruction_manager", "Niosv.data_manager", "stereo_sad_accel_0.memory")
    addresses = {}
    for connection in system.findall("connection[@kind='avalon']"):
        manager, port = connection.attrib["start"], connection.attrib["end"]
        base = int(parameter(connection, "baseAddress"), 0)
        addresses.setdefault(port, {})[manager] = base
    rows = [
        f"**FPGA** `{parameter(system, 'device')}` · **Clock** "
        f"{int(parameter(cpu, 'clockFrequency')) / 1e6:g} MHz · "
        f"**SAD** {width} × {height}, {window} × {window} window, "
        f"{lanes} disparity candidates, {strips} strip{'s' if strips != 1 else ''}.",
        "",
        "The Nios V reset target is `" + parameter(cpu, "resetSlave") + "`. "
        f"The first complete search ends at `({window + lanes - 2}, {window - 1})` "
        "in bottom-right window coordinates.",
        "",
        "| Target | Span | Instruction base | Data base | SAD memory base |",
        "| --- | ---: | --- | --- | --- |",
    ]
    for port, bases in sorted(addresses.items(), key=lambda item: min(item[1].values())):
        size = spans.get(port)
        if size is None:
            span = "—"
        elif size >= 2**20 and size % 2**20 == 0:
            span = f"{size // 2**20} MiB"
        elif size >= 2**10 and size % 2**10 == 0:
            span = f"{size // 2**10} KiB"
        else:
            span = f"{size} B"
        columns = [f"`0x{bases[m]:08X}`" if m in bases else "—" for m in managers]
        rows.append("| " + " | ".join([labels.get(port, f"`{port}`"), span, *columns]) + " |")
    return "\n".join(rows)


def render_section(path, section, content):
    readme = path.read_bytes()
    begin = f"<!-- BEGIN {section} -->".encode()
    end = f"<!-- END {section} -->".encode()
    before, start, remainder = readme.partition(begin)
    _, finish, after = remainder.partition(end)
    if not (start and finish and readme.count(begin) == readme.count(end) == 1):
        raise ValueError(f"{path.relative_to(ROOT)} needs one ordered pair of {section} markers")
    body = f"\n{content}\n".encode("utf-8")
    if remainder.startswith(b"\r\n"):
        body = body.replace(b"\n", b"\r\n")
    return readme, before + start + body + finish + after


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="check without writing")
    args = parser.parse_args()
    try:
        sections = [
            (README, "PROJECT OVERVIEW", project_overview()),
            (SAD_README, "SAD PLATFORM", sad_platform()),
        ]
        stale = {}
        for path, section, content in sections:
            current, updated = render_section(path, section, content)
            if updated != current:
                stale[path] = updated
    except (AttributeError, OSError, ValueError, ET.ParseError) as exc:
        parser.exit(1, f"Documentation sync failed: {exc}\n")
    if stale and args.check:
        paths = ", ".join(path.relative_to(ROOT).as_posix() for path in stale)
        parser.exit(1, f"{paths} out of sync. Run python scripts/sync_docs.py.\n")
    for path, content in stale.items():
        path.write_bytes(content)


if __name__ == "__main__":
    main()
