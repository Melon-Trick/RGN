"""Lossless storage of completed reports, including failed campaigns."""

import hashlib
import os
from pathlib import Path
import shutil
from zipfile import ZIP_DEFLATED, ZipFile


def _digest(stream):
    digest = hashlib.sha256()
    for chunk in iter(lambda: stream.read(1024 * 1024), b""):
        digest.update(chunk)
    return digest.hexdigest()


def _is_link(path):
    return path.is_symlink() or getattr(path, "is_junction", lambda: False)()


def _report_files(source):
    def unreadable(error):
        raise error

    files = []
    for directory, folders, names in os.walk(source, followlinks=False, onerror=unreadable):
        for name in folders + names:
            path = Path(directory) / name
            if _is_link(path):
                raise ValueError(f"Links are not report evidence: {path}")
        for name in names:
            path = Path(directory) / name
            if not path.is_file():
                raise ValueError(f"Expected a regular report file: {path}")
            files.append(path)
    return sorted(files)


def archive_reports(source: Path, destination: Path) -> dict:
    """Publish an exclusive ZIP only after every archived file is verified.

    The caller must stop report writers first. Source files are never removed;
    callers can retire their own temporary directory after successful return.
    Links are refused so evidence cannot accidentally include external files.
    """
    source, destination = Path(source), Path(destination)
    if _is_link(source) or not source.is_dir():
        raise ValueError(f"Expected a regular report directory: {source}")
    source = source.resolve()
    destination = destination.absolute()
    if destination.resolve().is_relative_to(source):
        raise ValueError("Archive must be outside its source directory")
    files = _report_files(source)
    partial = destination.with_name(destination.name + ".partial")
    if destination.exists():
        raise FileExistsError(destination)
    records = {}
    with ZipFile(partial, "x", compression=ZIP_DEFLATED, compresslevel=1) as archive:
        for path in files:
            name = path.relative_to(source).as_posix()
            with path.open("rb") as original:
                before = _digest(original)
                original.seek(0)
                with archive.open(name, "w", force_zip64=True) as entry:
                    shutil.copyfileobj(original, entry, length=1024 * 1024)
            records[name] = before
    with ZipFile(partial) as archive:
        for path in files:
            name = path.relative_to(source).as_posix()
            with archive.open(name) as entry, path.open("rb") as original:
                if _digest(entry) != records[name] or _digest(original) != records[name]:
                    raise ValueError(f"Report changed or archive is corrupt: {path}")
        size = sum(info.file_size for info in archive.infolist())
    if _report_files(source) != files:
        raise ValueError("Report files changed during archival")
    # Exclusive publication: never replace an earlier campaign or a racing writer.
    try:
        with destination.open("xb") as output, partial.open("rb") as data:
            shutil.copyfileobj(data, output, length=1024 * 1024)
    except FileExistsError:
        raise
    except BaseException:
        destination.unlink(missing_ok=True)
        raise
    partial.unlink()
    return {"files": len(files), "source_bytes": size,
            "archive_bytes": destination.stat().st_size}
