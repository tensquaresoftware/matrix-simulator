#!/usr/bin/env python3
"""Validate release tags, pack OS ZIPs, refresh checksums, and publish.

Usage:
  python3 Scripts/release/prepare_release.py validate-tag --tag 1.4.0
  python3 Scripts/release/prepare_release.py require-on-main --sha SHA
  python3 Scripts/release/prepare_release.py require-ci-success
  python3 Scripts/release/prepare_release.py require-jobs --validate-tag success ...
  python3 Scripts/release/prepare_release.py pack --platform macos
  python3 Scripts/release/prepare_release.py checksums --version 1.4.0
  python3 Scripts/release/prepare_release.py publish --tag 1.4.0
"""

from __future__ import annotations

import argparse
import hashlib
import re
import shutil
import subprocess
import sys
import zipfile
from pathlib import Path

STABLE_TAG_RE = re.compile(r"^[0-9]+\.[0-9]+\.[0-9]+$")
CMAKE_VERSION_RE = re.compile(
    r"project\s*\(\s*Matrix-Simulator\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)\s*\)"
)
PLATFORMS = ("macos", "windows", "linux")
ZIP_LABEL = {"macos": "macOS", "windows": "Windows", "linux": "Linux"}
DEFAULT_ARTEFACTS = {
    "macos": Path(
        "Builds/macOS/Universal/Release/Matrix-Simulator_artefacts/Release/"
        "Matrix-Simulator.app"
    ),
    "windows": Path(
        "Builds/Windows/Matrix-Simulator_artefacts/Release/Matrix-Simulator.exe"
    ),
    "linux": Path(
        "Builds/Linux/Release/Matrix-Simulator_artefacts/Release/Matrix-Simulator"
    ),
}
APP_NAMES = {
    "macos": "Matrix-Simulator.app",
    "windows": "Matrix-Simulator.exe",
    "linux": "Matrix-Simulator",
}
MANUAL_PDFS = (
    (
        Path("Documentation/Manuals/PDF/Matrix-Simulator-User-Manual.pdf"),
        Path("Documentation/Matrix-Simulator-User-Manual.pdf"),
    ),
    (
        Path("Documentation/Manuals/PDF/Matrix-Simulator-Manuel-Utilisateur.pdf"),
        Path("Documentation/Matrix-Simulator-Manuel-Utilisateur.pdf"),
    ),
)
ZIP_LABEL_TO_PLATFORM = {label: platform for platform, label in ZIP_LABEL.items()}


class ReleaseError(Exception):
    """Fail-closed release error."""


def repo_root_from_script() -> Path:
    return Path(__file__).resolve().parents[2]


def host_is_darwin() -> bool:
    return sys.platform == "darwin"


def parse_cmake_version(cmake_lists: Path) -> str:
    text = cmake_lists.read_text(encoding="utf-8")
    match = CMAKE_VERSION_RE.search(text)
    if match is None:
        raise ReleaseError(f"Could not read project VERSION from {cmake_lists}")
    return match.group(1)


def validate_tag(tag: str, cmake_lists: Path) -> str:
    if STABLE_TAG_RE.fullmatch(tag) is None:
        raise ReleaseError(
            f"Tag {tag!r} is not a stable X.Y.Z tag without a v prefix."
        )
    cmake_version = parse_cmake_version(cmake_lists)
    if tag != cmake_version:
        raise ReleaseError(
            f"Tag {tag} does not match CMake version {cmake_version}."
        )
    return cmake_version


def default_app_path(root: Path, platform: str) -> Path:
    try:
        relative = DEFAULT_ARTEFACTS[platform]
    except KeyError as exc:
        raise ReleaseError(f"Unknown platform {platform!r}") from exc
    return root / relative


def zip_filename(version: str, platform: str) -> str:
    return f"Matrix-Simulator-{version}-{ZIP_LABEL[platform]}.zip"


def required_zip_names(version: str) -> list[str]:
    return [zip_filename(version, platform) for platform in PLATFORMS]


def stage_root(root: Path, version: str) -> Path:
    return root / "_local" / "releases" / version


def stage_folder_name(version: str, platform: str) -> str:
    return f"Matrix-Simulator-{version}-{ZIP_LABEL[platform]}"


def readme_text(version: str, platform: str) -> str:
    folder = stage_folder_name(version, platform)
    header = f"Matrix-Simulator {version} ({ZIP_LABEL[platform]})\n\n"
    if platform == "macos":
        body = (
            "This ZIP is a Universal build for Apple Silicon and Intel Macs.\n"
            "Extract with Finder, Archive Utility, or ditto -x -k. Do not use "
            "the unzip CLI; it can break the ad-hoc signature.\n"
            f"Open {folder}/Matrix-Simulator.app to launch.\n\n"
            "First open after a download:\n"
            "macOS may block the app because it is not notarized. Open System "
            "Settings, go to Privacy & Security, then choose Open Anyway.\n"
        )
    elif platform == "windows":
        body = (
            f"Enter the extracted {folder} folder, then run Matrix-Simulator.exe.\n\n"
            "First open after a download:\n"
            "Windows SmartScreen may warn about an unrecognized app. Choose "
            "More info, then Run anyway.\n"
        )
    else:
        body = (
            f"Enter the extracted {folder} folder, then launch:\n"
            "  chmod +x Matrix-Simulator\n"
            "  ./Matrix-Simulator\n"
        )
    footer = (
        "\nUser manuals: Documentation/Matrix-Simulator-User-Manual.pdf and "
        "Documentation/Matrix-Simulator-Manuel-Utilisateur.pdf.\n"
        "Official binaries are free to use, including commercial music "
        "production. See LICENSE for terms, including redistribution limits.\n"
    )
    return header + body + footer


def require_artefact(path: Path, platform: str) -> None:
    if platform == "macos":
        if not path.is_dir():
            raise ReleaseError(f"Missing macOS app bundle: {path}")
        return
    if not path.is_file():
        raise ReleaseError(f"Missing {platform} artefact: {path}")


def copy_macos_app(source: Path, destination: Path) -> None:
    if destination.exists():
        shutil.rmtree(destination)
    subprocess.run(["ditto", str(source), str(destination)], check=True)


def adhoc_sign_macos_app(app: Path) -> None:
    subprocess.run(
        ["codesign", "--force", "--deep", "--sign", "-", str(app)],
        check=True,
    )
    verify_macos_app(app)


def verify_macos_app(app: Path) -> None:
    subprocess.run(
        ["codesign", "--verify", "--deep", "--strict", str(app)],
        check=True,
    )


def require_universal_macos_app(app: Path) -> None:
    binary = app / "Contents" / "MacOS" / "Matrix-Simulator"
    try:
        archs = subprocess.check_output(["lipo", "-archs", str(binary)], text=True)
    except (subprocess.CalledProcessError, FileNotFoundError) as exc:
        raise ReleaseError(f"Could not read architectures of {binary}") from exc
    names = set(archs.split())
    if "arm64" not in names or "x86_64" not in names:
        raise ReleaseError(
            f"macOS pack requires a Universal binary with arm64 and x86_64, got {archs.strip()!r}."
        )


def copy_user_manuals(folder: Path, root: Path) -> None:
    destination_dir = folder / "Documentation"
    destination_dir.mkdir(parents=True, exist_ok=True)
    for source_rel, dest_rel in MANUAL_PDFS:
        source = root / source_rel
        if not source.is_file() or source.stat().st_size == 0:
            raise ReleaseError(
                f"Missing user manual: {source}. Compile with "
                "Documentation/Manuals/compile-en.sh and compile-fr.sh."
            )
        shutil.copy2(source, folder / dest_rel)


def write_stage_docs(folder: Path, root: Path, version: str, platform: str) -> None:
    license_src = root / "LICENSE"
    if not license_src.is_file():
        raise ReleaseError(f"Missing LICENSE at {license_src}")
    shutil.copy2(license_src, folder / "LICENSE")
    (folder / "README.txt").write_text(
        readme_text(version, platform), encoding="utf-8"
    )
    copy_user_manuals(folder, root)


def prepare_stage_folder(
    root: Path,
    destination_root: Path,
    version: str,
    platform: str,
    artefact: Path,
) -> Path:
    folder = destination_root / stage_folder_name(version, platform)
    if folder.exists():
        shutil.rmtree(folder)
    folder.mkdir(parents=True)
    destination = folder / APP_NAMES[platform]
    if platform == "macos":
        copy_macos_app(artefact, destination)
        require_universal_macos_app(destination)
        adhoc_sign_macos_app(destination)
    else:
        shutil.copy2(artefact, destination)
        if platform == "linux":
            destination.chmod(destination.stat().st_mode | 0o111)
    write_stage_docs(folder, root, version, platform)
    return folder


def archive_stage_folder(folder: Path, zip_path: Path, platform: str) -> None:
    zip_path.parent.mkdir(parents=True, exist_ok=True)
    partial = zip_path.with_name(zip_path.name + ".partial")
    if partial.exists():
        partial.unlink()
    try:
        if platform == "macos":
            subprocess.run(
                ["ditto", "-c", "-k", "--keepParent", str(folder), str(partial)],
                check=True,
            )
        else:
            write_zip_archive(folder, partial)
        require_zip_payload(partial, version_from_zip_name(zip_path.name), platform)
        partial.replace(zip_path)
    except Exception:
        if partial.exists():
            partial.unlink()
        if zip_path.exists():
            zip_path.unlink()
        raise


def write_zip_archive(folder: Path, zip_path: Path) -> None:
    with zipfile.ZipFile(zip_path, "w", compression=zipfile.ZIP_DEFLATED) as archive:
        for path in sorted(folder.rglob("*")):
            if path.is_file():
                archive.write(path, path.relative_to(folder.parent).as_posix())


def pack_release(
    root: Path,
    platform: str,
    version: str,
    artefact: Path | None = None,
    out_dir: Path | None = None,
) -> Path:
    if platform not in PLATFORMS:
        raise ReleaseError(f"Unknown platform {platform!r}")
    validate_tag(version, root / "CMakeLists.txt")
    if platform == "macos" and not host_is_darwin():
        raise ReleaseError("macOS pack requires Darwin (codesign and ditto).")
    source = artefact if artefact is not None else default_app_path(root, platform)
    require_artefact(source, platform)
    destination_root = out_dir if out_dir is not None else stage_root(root, version)
    destination_root.mkdir(parents=True, exist_ok=True)
    folder = prepare_stage_folder(
        root, destination_root, version, platform, source
    )
    zip_path = destination_root / zip_filename(version, platform)
    archive_stage_folder(folder, zip_path, platform)
    return zip_path


def version_from_zip_name(name: str) -> str:
    prefix = "Matrix-Simulator-"
    if not name.startswith(prefix) or not name.endswith(".zip"):
        raise ReleaseError(f"Unexpected ZIP name: {name}")
    stem = name[len(prefix) : -4]
    version, _, label = stem.rpartition("-")
    if label not in ZIP_LABEL_TO_PLATFORM or not version:
        raise ReleaseError(f"Unexpected ZIP name: {name}")
    return version


def platform_from_zip_name(name: str) -> str:
    version_from_zip_name(name)
    label = name[len("Matrix-Simulator-") : -4].rpartition("-")[2]
    return ZIP_LABEL_TO_PLATFORM[label]


def zip_has_member(names: list[str], folder: str, member: str) -> bool:
    prefix = f"{folder}/{member}"
    for name in names:
        trimmed = name.rstrip("/")
        if trimmed == prefix or trimmed.startswith(prefix + "/"):
            return True
    return False


def require_zip_payload(path: Path, version: str, platform: str) -> None:
    try:
        with zipfile.ZipFile(path) as archive:
            bad = archive.testzip()
            names = archive.namelist()
    except (zipfile.BadZipFile, OSError) as exc:
        raise ReleaseError(f"Required payload is not a ZIP archive: {path.name}") from exc
    if bad is not None:
        raise ReleaseError(f"ZIP archive failed integrity check: {path.name}")
    folder = stage_folder_name(version, platform)
    required = (
        APP_NAMES[platform],
        "LICENSE",
        "README.txt",
        "Documentation/Matrix-Simulator-User-Manual.pdf",
        "Documentation/Matrix-Simulator-Manuel-Utilisateur.pdf",
    )
    missing = [member for member in required if not zip_has_member(names, folder, member)]
    if missing:
        raise ReleaseError(
            f"ZIP {path.name} is missing required members: {', '.join(missing)}"
        )


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for chunk in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def require_release_zips(directory: Path, version: str) -> list[Path]:
    paths: list[Path] = []
    missing: list[str] = []
    invalid: list[str] = []
    for name in required_zip_names(version):
        path = directory / name
        if not path.is_file():
            missing.append(name)
            continue
        try:
            require_zip_payload(path, version, platform_from_zip_name(name))
        except ReleaseError:
            invalid.append(name)
            continue
        paths.append(path)
    if missing:
        raise ReleaseError("Missing required ZIP: " + ", ".join(missing))
    if invalid:
        raise ReleaseError("Required ZIP is invalid or incomplete: " + ", ".join(invalid))
    return paths


def write_checksums(directory: Path, version: str) -> Path:
    zips = require_release_zips(directory, version)
    lines = [f"{sha256_file(path)}  {path.name}" for path in zips]
    checksum_path = directory / "SHA256SUMS.txt"
    checksum_path.write_text("\n".join(lines) + "\n", encoding="utf-8")
    return checksum_path


def release_notes(tag: str) -> str:
    return (
        f"Matrix-Simulator {tag} standalone builds: macOS Universal "
        "(Apple Silicon and Intel), Windows, and Linux. Each ZIP contains "
        "the platform app, LICENSE, README.txt, and the English and French "
        "user manuals. See README.txt for first-open steps."
    )


def require_commit_on_main(
    sha: str, main_ref: str = "origin/main", cwd: Path | None = None
) -> None:
    result = subprocess.run(
        ["git", "merge-base", "--is-ancestor", sha, main_ref],
        cwd=cwd,
        capture_output=True,
        text=True,
    )
    if result.returncode != 0:
        raise ReleaseError("Release blocked: tagged commit is not on origin/main.")


def parse_ci_success_rows(text: str) -> list[tuple[str, str]]:
    rows: list[tuple[str, str]] = []
    for raw in text.splitlines():
        line = raw.strip()
        if not line:
            continue
        completed, _, conclusion = line.partition("\t")
        rows.append((completed, conclusion))
    return rows


def latest_ci_success_conclusion(rows: list[tuple[str, str]]) -> str:
    if not rows:
        return ""
    def sort_key(row: tuple[str, str]) -> tuple[bool, str]:
        completed, _conclusion = row
        return (completed == "", completed)
    return sorted(rows, key=sort_key)[-1][1]


def require_latest_ci_success(rows: list[tuple[str, str]]) -> str:
    conclusion = latest_ci_success_conclusion(rows)
    if conclusion != "success":
        raise ReleaseError("Release blocked: ci-success is not green on this commit.")
    return conclusion


def require_job_success(results: dict[str, str]) -> None:
    if any(result != "success" for result in results.values()):
        raise ReleaseError("Release blocked: a required job did not succeed.")


def gh_release_create_argv(tag: str, files: list[Path]) -> list[str]:
    return [
        "gh",
        "release",
        "create",
        tag,
        "--title",
        f"Matrix-Simulator {tag}",
        "--notes",
        release_notes(tag),
        "--verify-tag",
        *[str(path) for path in files],
    ]


def publish_release(root: Path, tag: str, directory: Path | None = None) -> list[str]:
    validate_tag(tag, root / "CMakeLists.txt")
    target = directory if directory is not None else stage_root(root, tag)
    zips = require_release_zips(target, tag)
    checksums = write_checksums(target, tag)
    argv = gh_release_create_argv(tag, [*zips, checksums])
    subprocess.run(argv, check=True)
    return argv


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(description="Prepare Matrix-Simulator GitHub Release ZIPs")
    parser.add_argument("--repo-root", default=None, help="Repository root")
    sub = parser.add_subparsers(dest="command", required=True)

    validate = sub.add_parser("validate-tag", help="Check tag format and CMake version")
    validate.add_argument("--tag", required=True)

    on_main = sub.add_parser("require-on-main", help="Fail unless SHA is on origin/main")
    on_main.add_argument("--sha", required=True)
    on_main.add_argument("--main-ref", default="origin/main")

    sub.add_parser(
        "require-ci-success",
        help="Read ci-success TSV rows from stdin and require latest success",
    )

    jobs = sub.add_parser("require-jobs", help="Fail unless every required job succeeded")
    jobs.add_argument("--validate-tag", required=True)
    jobs.add_argument("--require-ci-success", required=True)
    jobs.add_argument("--build-release", required=True)

    pack = sub.add_parser("pack", help="Stage, sign if needed, and ZIP one OS build")
    pack.add_argument("--platform", required=True, choices=PLATFORMS)
    pack.add_argument("--version", default=None)
    pack.add_argument("--app", default=None, help="Override the default artefact path")
    pack.add_argument("--out-dir", default=None)

    checksums = sub.add_parser("checksums", help="Rewrite SHA256SUMS.txt from ZIP bytes")
    checksums.add_argument("--version", required=True)
    checksums.add_argument("--dir", default=None)

    publish = sub.add_parser("publish", help="Create the GitHub Release from staged ZIPs")
    publish.add_argument("--tag", required=True)
    publish.add_argument("--dir", default=None)
    return parser


def resolve_root(args: argparse.Namespace) -> Path:
    if args.repo_root:
        return Path(args.repo_root).resolve()
    return repo_root_from_script()


def run_command(args: argparse.Namespace) -> int:
    root = resolve_root(args)
    if args.command == "validate-tag":
        version = validate_tag(args.tag, root / "CMakeLists.txt")
        print(f"Tag {args.tag} matches CMake version {version}.")
        return 0
    if args.command == "require-on-main":
        require_commit_on_main(args.sha, args.main_ref, root)
        print(f"Commit {args.sha} is on {args.main_ref}.")
        return 0
    if args.command == "require-ci-success":
        conclusion = require_latest_ci_success(parse_ci_success_rows(sys.stdin.read()))
        print(f"ci-success conclusion={conclusion}")
        return 0
    if args.command == "require-jobs":
        require_job_success(
            {
                "validate-tag": args.validate_tag,
                "require-ci-success": args.require_ci_success,
                "build-release": args.build_release,
            }
        )
        print("Required release legs passed.")
        return 0
    if args.command == "pack":
        version = args.version or parse_cmake_version(root / "CMakeLists.txt")
        artefact = Path(args.app).resolve() if args.app else None
        out_dir = Path(args.out_dir).resolve() if args.out_dir else None
        zip_path = pack_release(root, args.platform, version, artefact, out_dir)
        print(f"Packed {zip_path}")
        return 0
    if args.command == "checksums":
        validate_tag(args.version, root / "CMakeLists.txt")
        directory = Path(args.dir).resolve() if args.dir else stage_root(root, args.version)
        path = write_checksums(directory, args.version)
        print(f"Wrote {path}")
        return 0
    if args.command == "publish":
        directory = Path(args.dir).resolve() if args.dir else stage_root(root, args.tag)
        publish_release(root, args.tag, directory)
        print(f"Created GitHub Release {args.tag}")
        return 0
    raise ReleaseError(f"Unknown command {args.command!r}")


def main(argv: list[str] | None = None) -> int:
    parser = build_parser()
    args = parser.parse_args(argv)
    try:
        return run_command(args)
    except ReleaseError as exc:
        print(str(exc), file=sys.stderr)
        return 1
    except subprocess.CalledProcessError as exc:
        print(f"Command failed: {exc}", file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
