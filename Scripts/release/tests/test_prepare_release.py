#!/usr/bin/env python3
"""Unit tests for Scripts/release/prepare_release.py."""

from __future__ import annotations

import hashlib
import io
import subprocess
import sys
import tempfile
import unittest
import zipfile
from pathlib import Path
from unittest import mock

RELEASE_DIR = Path(__file__).resolve().parents[1]
REPO_ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(RELEASE_DIR))

import prepare_release as release  # noqa: E402


INFO_PLIST = """<?xml version="1.0" encoding="UTF-8"?>
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
<plist version="1.0">
<dict>
  <key>CFBundleExecutable</key>
  <string>Matrix-Simulator</string>
  <key>CFBundleIdentifier</key>
  <string>com.tensquaresoftware.MatrixSimulator.test</string>
  <key>CFBundleName</key>
  <string>Matrix-Simulator</string>
  <key>CFBundlePackageType</key>
  <string>APPL</string>
</dict>
</plist>
"""


def write_repo(root: Path, version: str = "1.4.0") -> None:
    (root / "CMakeLists.txt").write_text(
        f"project(Matrix-Simulator VERSION {version})\n", encoding="utf-8"
    )
    (root / "LICENSE").write_text("Test LICENSE\n", encoding="utf-8")
    manuals = root / "Documentation" / "Manuals" / "PDF"
    manuals.mkdir(parents=True)
    (manuals / "Matrix-Simulator-User-Manual.pdf").write_bytes(b"%PDF-en")
    (manuals / "Matrix-Simulator-Manuel-Utilisateur.pdf").write_bytes(b"%PDF-fr")


def platform_from_zip_path(path: Path) -> str:
    return release.platform_from_zip_name(path.name)


def write_release_zip(path: Path, version: str = "1.4.0", platform: str | None = None) -> None:
    resolved = platform if platform is not None else platform_from_zip_path(path)
    folder = release.stage_folder_name(version, resolved)
    app = release.APP_NAMES[resolved]
    with zipfile.ZipFile(path, "w") as archive:
        if resolved == "macos":
            archive.writestr(f"{folder}/{app}/Contents/MacOS/Matrix-Simulator", b"mac")
        else:
            archive.writestr(f"{folder}/{app}", b"bin")
        archive.writestr(f"{folder}/LICENSE", "LICENSE")
        archive.writestr(f"{folder}/README.txt", "README")
        archive.writestr(
            f"{folder}/Documentation/Matrix-Simulator-User-Manual.pdf", b"%PDF-en"
        )
        archive.writestr(
            f"{folder}/Documentation/Matrix-Simulator-Manuel-Utilisateur.pdf",
            b"%PDF-fr",
        )


def write_fake_zip(path: Path, payload: bytes = b"zip-bytes") -> None:
    write_release_zip(path)


def make_fake_macos_app(root: Path, universal: bool = True) -> Path:
    app = root / "Matrix-Simulator.app"
    macos = app / "Contents" / "MacOS"
    macos.mkdir(parents=True)
    source = root / "stub.c"
    source.write_text("int main(void) { return 0; }\n", encoding="utf-8")
    binary = macos / "Matrix-Simulator"
    command = ["clang", "-o", str(binary), str(source)]
    if universal:
        command[1:1] = ["-arch", "arm64", "-arch", "x86_64"]
    subprocess.run(command, check=True)
    (app / "Contents" / "Info.plist").write_text(INFO_PLIST, encoding="utf-8")
    return app


def zip_member_names(zip_path: Path) -> list[str]:
    with zipfile.ZipFile(zip_path) as archive:
        return archive.namelist()


class ValidateTagTests(unittest.TestCase):
    def test_happy_path_tag_matches_cmake(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root, "1.4.0")
            self.assertEqual(release.validate_tag("1.4.0", root / "CMakeLists.txt"), "1.4.0")

    def test_tag_mismatch_fails_closed(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root, "1.4.0")
            with self.assertRaises(release.ReleaseError) as raised:
                release.validate_tag("1.5.0", root / "CMakeLists.txt")
            self.assertIn("does not match CMake version", str(raised.exception))

    def test_v_prefix_and_prerelease_are_rejected(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root, "1.4.0")
            cmake = root / "CMakeLists.txt"
            with self.assertRaises(release.ReleaseError):
                release.validate_tag("v1.4.0", cmake)
            with self.assertRaises(release.ReleaseError):
                release.validate_tag("1.4.0-rc1", cmake)


class DefaultPathTests(unittest.TestCase):
    def test_default_artefact_cli_paths_match_spec(self) -> None:
        parser = release.build_parser()
        for platform, expected in (
            (
                "macos",
                "Builds/macOS/Universal/Release/Matrix-Simulator_artefacts/"
                "Release/Matrix-Simulator.app",
            ),
            (
                "windows",
                "Builds/Windows/Matrix-Simulator_artefacts/Release/Matrix-Simulator.exe",
            ),
            (
                "linux",
                "Builds/Linux/Release/Matrix-Simulator_artefacts/Release/Matrix-Simulator",
            ),
        ):
            args = parser.parse_args(["pack", "--platform", platform])
            self.assertIsNone(args.app)
            self.assertEqual(
                release.default_app_path(REPO_ROOT, platform),
                REPO_ROOT / expected,
            )


class PackTests(unittest.TestCase):
    def test_missing_user_manual_fails_pack(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root)
            (root / "Documentation/Manuals/PDF/Matrix-Simulator-User-Manual.pdf").unlink()
            binary = root / "Matrix-Simulator"
            binary.write_bytes(b"linux-binary")
            with self.assertRaises(release.ReleaseError) as raised:
                release.pack_release(root, "linux", "1.4.0", binary, root / "out")
            self.assertIn("Missing user manual", str(raised.exception))
            self.assertFalse(any((root / "out").glob("*.zip")))

    def test_missing_artefact_fails_pack(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root)
            missing = root / "missing-app"
            with self.assertRaises(release.ReleaseError) as raised:
                release.pack_release(root, "linux", "1.4.0", missing, root / "out")
            self.assertIn("Missing linux artefact", str(raised.exception))
            self.assertFalse(any((root / "out").glob("*.zip")))

    def test_macos_pack_off_darwin_fails_with_clear_error(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root)
            app = root / "Matrix-Simulator.app"
            app.mkdir()
            with mock.patch.object(release, "host_is_darwin", return_value=False):
                with self.assertRaises(release.ReleaseError) as raised:
                    release.pack_release(root, "macos", "1.4.0", app, root / "out")
            self.assertIn("Darwin", str(raised.exception))
            self.assertFalse(any((root / "out").glob("*.zip")))

    def test_linux_zip_contains_app_license_and_readme(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root)
            binary = root / "Matrix-Simulator"
            binary.write_bytes(b"linux-binary")
            zip_path = release.pack_release(root, "linux", "1.4.0", binary, root / "out")
            names = zip_member_names(zip_path)
            self.assertTrue(any(name.endswith("Matrix-Simulator") for name in names))
            self.assertTrue(any(name.endswith("LICENSE") for name in names))
            self.assertTrue(any(name.endswith("README.txt") for name in names))
            self.assertTrue(
                any(name.endswith("Matrix-Simulator-User-Manual.pdf") for name in names)
            )
            self.assertTrue(
                any(
                    name.endswith("Matrix-Simulator-Manuel-Utilisateur.pdf")
                    for name in names
                )
            )
            self.assertEqual(zip_path.name, "Matrix-Simulator-1.4.0-Linux.zip")

    def test_windows_zip_name_and_contents(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root)
            exe = root / "Matrix-Simulator.exe"
            exe.write_bytes(b"windows-exe")
            zip_path = release.pack_release(root, "windows", "1.4.0", exe, root / "out")
            names = zip_member_names(zip_path)
            self.assertTrue(any(name.endswith("Matrix-Simulator.exe") for name in names))
            self.assertTrue(any(name.endswith("LICENSE") for name in names))
            self.assertTrue(any(name.endswith("README.txt") for name in names))
            self.assertEqual(zip_path.name, "Matrix-Simulator-1.4.0-Windows.zip")

    @unittest.skipUnless(sys.platform == "darwin", "Darwin pack/sign runs on macOS")
    def test_darwin_pack_signs_and_verifies_without_mocking_codesign(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root)
            app = make_fake_macos_app(root)
            out_dir = root / "out"
            zip_path = release.pack_release(root, "macos", "1.4.0", app, out_dir)
            staged = out_dir / "Matrix-Simulator-1.4.0-macOS" / "Matrix-Simulator.app"
            subprocess.run(
                ["codesign", "--verify", "--deep", "--strict", str(staged)],
                check=True,
            )
            extract_dir = root / "extract"
            subprocess.run(
                ["ditto", "-x", "-k", str(zip_path), str(extract_dir)],
                check=True,
            )
            extracted = extract_dir / "Matrix-Simulator-1.4.0-macOS" / "Matrix-Simulator.app"
            subprocess.run(
                ["codesign", "--verify", "--deep", "--strict", str(extracted)],
                check=True,
            )
            names = zip_member_names(zip_path)
            self.assertTrue(any("Matrix-Simulator.app/" in name for name in names))
            self.assertTrue(any(name.endswith("LICENSE") for name in names))
            self.assertTrue(any(name.endswith("README.txt") for name in names))
            self.assertEqual(zip_path.name, "Matrix-Simulator-1.4.0-macOS.zip")

    @unittest.skipUnless(sys.platform == "darwin", "Universal lipo check runs on macOS")
    def test_non_universal_macos_pack_fails(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root)
            app = make_fake_macos_app(root, universal=False)
            with self.assertRaises(release.ReleaseError) as raised:
                release.pack_release(root, "macos", "1.4.0", app, root / "out")
            self.assertIn("Universal", str(raised.exception))
            self.assertFalse(any((root / "out").glob("*.zip")))

    def test_default_cli_pack_writes_zip_under_local_releases(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root)
            artefact = release.default_app_path(root, "linux")
            artefact.parent.mkdir(parents=True)
            artefact.write_bytes(b"linux-binary")
            code = release.main(["--repo-root", str(root), "pack", "--platform", "linux"])
            self.assertEqual(code, 0)
            zip_path = root / "_local" / "releases" / "1.4.0" / "Matrix-Simulator-1.4.0-Linux.zip"
            self.assertTrue(zip_path.is_file())
            names = zip_member_names(zip_path)
            self.assertTrue(any(name.endswith("Matrix-Simulator") for name in names))
            self.assertTrue(any(name.endswith("LICENSE") for name in names))
            self.assertTrue(any(name.endswith("README.txt") for name in names))


class ChecksumAndPublishTests(unittest.TestCase):
    def _stage_three_zips(self, directory: Path) -> list[Path]:
        paths = []
        for platform in release.PLATFORMS:
            path = directory / release.zip_filename("1.4.0", platform)
            write_release_zip(path, "1.4.0", platform)
            paths.append(path)
        return paths

    def test_checksums_write_real_sha256_lines(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            zips = self._stage_three_zips(directory)
            checksum_path = release.write_checksums(directory, "1.4.0")
            lines = checksum_path.read_text(encoding="utf-8").splitlines()
            self.assertEqual(len(lines), 3)
            for path, line in zip(zips, lines):
                digest = hashlib.sha256(path.read_bytes()).hexdigest()
                self.assertEqual(line, f"{digest}  {path.name}")

    def test_checksums_reject_non_zip_payload(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            self._stage_three_zips(directory)
            bogus = directory / "Matrix-Simulator-1.4.0-Linux.zip"
            bogus.write_text("not a zip\n", encoding="utf-8")
            with self.assertRaises(release.ReleaseError) as raised:
                release.write_checksums(directory, "1.4.0")
            self.assertIn("invalid or incomplete", str(raised.exception))

    def test_checksums_reject_truncated_and_empty_zip(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            self._stage_three_zips(directory)
            truncated = directory / "Matrix-Simulator-1.4.0-Linux.zip"
            payload = truncated.read_bytes()
            truncated.write_bytes(payload[: max(4, len(payload) // 3)])
            with self.assertRaises(release.ReleaseError):
                release.write_checksums(directory, "1.4.0")
            empty = directory / "Matrix-Simulator-1.4.0-Windows.zip"
            empty.write_bytes(b"")
            with self.assertRaises(release.ReleaseError):
                release.write_checksums(directory, "1.4.0")

    def test_checksums_reject_zip_missing_members(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            directory = Path(tmp)
            self._stage_three_zips(directory)
            incomplete = directory / "Matrix-Simulator-1.4.0-Linux.zip"
            with zipfile.ZipFile(incomplete, "w") as archive:
                archive.writestr("README.txt", "only-readme")
            with self.assertRaises(release.ReleaseError) as raised:
                release.write_checksums(directory, "1.4.0")
            self.assertIn("invalid or incomplete", str(raised.exception))

    def test_cli_checksums_rejects_unstable_or_mismatched_version(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root, "1.4.0")
            stage = root / "_local" / "releases" / "1.5.0"
            stage.mkdir(parents=True)
            stderr = io.StringIO()
            with mock.patch.object(sys, "stderr", stderr):
                mismatch = release.main(
                    ["--repo-root", str(root), "checksums", "--version", "1.5.0"]
                )
                unstable = release.main(
                    ["--repo-root", str(root), "checksums", "--version", "v1.4.0"]
                )
            self.assertEqual(mismatch, 1)
            self.assertEqual(unstable, 1)
            self.assertFalse((stage / "SHA256SUMS.txt").exists())

    def test_publish_rewrites_stale_checksums_and_builds_full_gh_argv(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root)
            directory = root / "out"
            directory.mkdir()
            zips = self._stage_three_zips(directory)
            stale = directory / "SHA256SUMS.txt"
            stale.write_text("deadbeef  stale.zip\n", encoding="utf-8")
            captured: list[list[str]] = []

            def fake_run(argv: list[str], check: bool = False) -> subprocess.CompletedProcess[str]:
                captured.append(list(argv))
                return subprocess.CompletedProcess(argv, 0)

            with mock.patch.object(release.subprocess, "run", side_effect=fake_run):
                argv = release.publish_release(root, "1.4.0", directory)

            refreshed = stale.read_text(encoding="utf-8")
            self.assertNotIn("deadbeef", refreshed)
            for path in zips:
                digest = hashlib.sha256(path.read_bytes()).hexdigest()
                self.assertIn(f"{digest}  {path.name}", refreshed)
            self.assertEqual(argv[0:4], ["gh", "release", "create", "1.4.0"])
            self.assertIn("--verify-tag", argv)
            self.assertIn("--title", argv)
            for path in zips:
                self.assertIn(str(path), argv)
            self.assertIn(str(stale), argv)
            self.assertEqual(captured, [argv])
            self.assertIn("Universal", release.release_notes("1.4.0"))
            self.assertIn("README.txt", release.release_notes("1.4.0"))
            self.assertIn("user manuals", release.release_notes("1.4.0"))
            self.assertIn("first-open", release.release_notes("1.4.0"))

    def test_missing_zip_blocks_publish(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root)
            directory = root / "out"
            directory.mkdir()
            write_fake_zip(directory / "Matrix-Simulator-1.4.0-macOS.zip")
            write_fake_zip(directory / "Matrix-Simulator-1.4.0-Windows.zip")
            with mock.patch.object(release.subprocess, "run") as run_mock:
                with self.assertRaises(release.ReleaseError) as raised:
                    release.publish_release(root, "1.4.0", directory)
            self.assertIn("Missing required ZIP", str(raised.exception))
            run_mock.assert_not_called()

    def test_cli_validate_tag_mismatch_exits_nonzero(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root, "1.4.0")
            stderr = io.StringIO()
            with mock.patch.object(sys, "stderr", stderr):
                code = release.main(
                    ["--repo-root", str(root), "validate-tag", "--tag", "1.5.0"]
                )
            self.assertEqual(code, 1)
            self.assertIn("does not match", stderr.getvalue())

    def test_default_cli_publish_reads_local_releases(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            write_repo(root)
            directory = root / "_local" / "releases" / "1.4.0"
            directory.mkdir(parents=True)
            zips = self._stage_three_zips(directory)
            captured: list[list[str]] = []

            def fake_run(argv: list[str], check: bool = False) -> subprocess.CompletedProcess[str]:
                captured.append(list(argv))
                return subprocess.CompletedProcess(argv, 0)

            with mock.patch.object(release.subprocess, "run", side_effect=fake_run):
                code = release.main(["--repo-root", str(root), "publish", "--tag", "1.4.0"])
            self.assertEqual(code, 0)
            self.assertEqual(len(captured), 1)
            argv = captured[0]
            self.assertEqual(argv[0:4], ["gh", "release", "create", "1.4.0"])
            self.assertIn("--verify-tag", argv)
            resolved = [str(path.resolve()) for path in zips]
            for path in resolved:
                self.assertIn(path, argv)
            self.assertIn(str((directory / "SHA256SUMS.txt").resolve()), argv)


class GuardHelperTests(unittest.TestCase):
    def _git(self, repo: Path, *args: str) -> str:
        result = subprocess.run(
            ["git", *args],
            cwd=repo,
            check=True,
            capture_output=True,
            text=True,
        )
        return result.stdout.strip()

    def test_commit_on_main_passes_and_off_main_fails(self) -> None:
        with tempfile.TemporaryDirectory() as tmp:
            repo = Path(tmp)
            self._git(repo, "init")
            self._git(repo, "config", "user.email", "test@example.com")
            self._git(repo, "config", "user.name", "Test")
            (repo / "README").write_text("main\n", encoding="utf-8")
            self._git(repo, "add", "README")
            self._git(repo, "commit", "-m", "main")
            self._git(repo, "branch", "-M", "main")
            main_sha = self._git(repo, "rev-parse", "HEAD")
            release.require_commit_on_main(main_sha, "main", repo)
            self._git(repo, "checkout", "-b", "topic")
            (repo / "README").write_text("topic\n", encoding="utf-8")
            self._git(repo, "add", "README")
            self._git(repo, "commit", "-m", "topic")
            topic_sha = self._git(repo, "rev-parse", "HEAD")
            with self.assertRaises(release.ReleaseError) as raised:
                release.require_commit_on_main(topic_sha, "main", repo)
            self.assertIn("not on origin/main", str(raised.exception))

    def test_latest_ci_success_vs_later_failure_or_unfinished(self) -> None:
        success_then_fail = [
            ("2026-12-24T10:00:00Z", "success"),
            ("2026-12-24T11:00:00Z", "failure"),
        ]
        with self.assertRaises(release.ReleaseError):
            release.require_latest_ci_success(success_then_fail)
        unfinished = [
            ("2026-12-24T10:00:00Z", "success"),
            ("", ""),
        ]
        with self.assertRaises(release.ReleaseError):
            release.require_latest_ci_success(unfinished)
        fail_then_success = [
            ("2026-12-24T10:00:00Z", "failure"),
            ("2026-12-24T11:00:00Z", "success"),
        ]
        self.assertEqual(release.require_latest_ci_success(fail_then_success), "success")

    def test_job_results_success_vs_skipped_or_failed(self) -> None:
        release.require_job_success(
            {
                "validate-tag": "success",
                "require-ci-success": "success",
                "build-release": "success",
            }
        )
        with self.assertRaises(release.ReleaseError):
            release.require_job_success(
                {
                    "validate-tag": "success",
                    "require-ci-success": "skipped",
                    "build-release": "success",
                }
            )
        with self.assertRaises(release.ReleaseError):
            release.require_job_success(
                {
                    "validate-tag": "success",
                    "require-ci-success": "success",
                    "build-release": "failure",
                }
            )


class WorkflowContractTests(unittest.TestCase):
    def setUp(self) -> None:
        workflow = REPO_ROOT / ".github" / "workflows" / "release.yml"
        self.text = workflow.read_text(encoding="utf-8")

    def test_missing_ci_success_blocks_release(self) -> None:
        self.assertIn("require-ci-success", self.text)
        self.assertIn("prepare_release.py require-ci-success", self.text)
        self.assertIn("gh api --paginate", self.text)

    def test_commit_not_on_main_blocks_release(self) -> None:
        self.assertIn("prepare_release.py require-on-main", self.text)
        self.assertIn("origin/main", self.text)

    def test_failed_release_leg_blocks_publish(self) -> None:
        self.assertIn("prepare_release.py require-jobs", self.text)
        self.assertIn("if: ${{ always() && !cancelled() }}", self.text)

    def test_release_compiles_user_manuals_before_pack(self) -> None:
        self.assertIn("typst-community/setup-typst@v5", self.text)
        self.assertIn("Documentation/Manuals/compile-fr.sh", self.text)
        self.assertIn("Documentation/Manuals/compile-en.sh", self.text)
        self.assertIn(
            "test -s Documentation/Manuals/PDF/Matrix-Simulator-User-Manual.pdf",
            self.text,
        )


class HappyPathNameTests(unittest.TestCase):
    def test_required_zip_names_for_1_4_0(self) -> None:
        self.assertEqual(
            release.required_zip_names("1.4.0"),
            [
                "Matrix-Simulator-1.4.0-macOS.zip",
                "Matrix-Simulator-1.4.0-Windows.zip",
                "Matrix-Simulator-1.4.0-Linux.zip",
            ],
        )


if __name__ == "__main__":
    unittest.main()
