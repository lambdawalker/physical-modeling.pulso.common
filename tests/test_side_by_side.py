# SPDX-License-Identifier: MIT
"""Run the packaged hooks against a synthetic VST3 tree without invoking dpkg as root."""
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest


@unittest.skipUnless(sys.platform == "linux", "Debian hooks")
class Upgrade(unittest.TestCase):
    def test_legacy_and_versioned_upgrades(self):
        for suffix in ("", "-1.2.0"):
            for keep in ("true", "false"):
                with self.subTest(suffix=suffix, keep=keep), tempfile.TemporaryDirectory() as work:
                    self.upgrade(Path(work), suffix, keep)

    def upgrade(self, root, suffix, keep):
        hooks = Path(__file__).resolve().parents[1] / "tools/build/debian"
        control = root / "DEBIAN"
        control.mkdir()
        subprocess.run(["sh", hooks / "hooks.sh", root, "Cuero", "cuero-congas", "1.3.0"], check=True)
        src = root / "usr/lib/cuero-congas/vst3"
        state = root / "var/lib/cuero-congas"
        folder = root / "Música and FX"
        for parent in [src, state, folder]:
            parent.mkdir(parents=True)
        (state / "vst3-dir").write_text(str(folder) + "\n")
        sentinel = folder / "Unrelated.vst3"
        sentinel.write_text("keep")
        for stem in ["Cuero", "CueroMulti"]:
            old = stem + suffix + ".vst3"
            (src / old).mkdir()
            (src / old / "binary").write_text("old")
            (folder / old).symlink_to(src / old)
        debconf = root / "stub"
        debconf.write_text(f'''db_get() {{ case "$1" in */vst3-dir) RET='{folder}' ;; *) RET={keep} ;; esac; }}
db_set() {{ :; }}
db_fset() {{ :; }}
db_stop() {{ :; }}
''')
        def run(hook, *args):
            script = (control / hook).read_text().replace("/usr/share/debconf/confmodule", str(debconf))
            script = script.replace("/usr/lib/", str(root) + "/usr/lib/").replace("/var/lib/", str(root) + "/var/lib/")
            subprocess.run(["sh", "-c", script, hook, *args], check=True)
        run("preinst", "upgrade", "1.2.0", "1.3.0")
        for stem in ["Cuero", "CueroMulti"]:
            old = src / (stem + suffix + ".vst3")
            (old / "binary").unlink()
            old.rmdir()
            new = src / (stem + "-1.3.0.vst3")
            new.mkdir()
            (new / "binary").write_text("new")
        run("postinst", "configure", "1.2.0")
        for stem in ["Cuero", "CueroMulti"]:
            prior = folder / (stem + suffix + ".vst3")
            if keep == "true":
                self.assertEqual((prior / "binary").read_text(), "old")
            else:
                self.assertFalse(prior.is_symlink())
            self.assertEqual((folder / (stem + "-1.3.0.vst3") / "binary").read_text(), "new")
        if suffix and keep == "false":
            # A missing versioned pair must never cause cleanup of a legacy pair.
            legacy = state / "retained/Cuero.vst3"
            legacy.mkdir()
            (legacy.parent / "Cuero.vst3.version").write_text("1.0.0\n")
            (folder / legacy.name).symlink_to(legacy)
            run("postinst", "configure", "1.2.0")
            self.assertTrue((folder / legacy.name).is_dir())
        run("postrm", "remove")
        self.assertEqual(sentinel.read_text(), "keep")
        self.assertFalse((folder / "Cuero-1.3.0.vst3").is_symlink())
