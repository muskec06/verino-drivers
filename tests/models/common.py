"""Shared helpers for the chip models: replay-script lines and generated test headers."""
import sys
from pathlib import Path


def hexs(b):
    return " ".join(f"{x:02X}" for x in b)


def c_string(lines):
    """Replay-script lines as one C string literal, one line per source line."""
    return "\n".join(f'    "{line}\\n"' for line in lines)


def write_header(path: Path, text: str, check: bool) -> int:
    """Write a generated header, or with check=True compare and report drift (exit status)."""
    if check:
        if not path.is_file() or path.read_text() != text:
            print(f"{path}: out of date, run the model again", file=sys.stderr)
            return 1
        return 0
    path.write_text(text)
    print(f"wrote {path}")
    return 0
