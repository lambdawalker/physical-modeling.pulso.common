# SPDX-License-Identifier: MIT
from pathlib import Path
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "tools"))
from audit import audit
from check_vst3 import module_path
from generate_includes import generate_source, write_files


class Tools(unittest.TestCase):
    def setUp(self):
        work = tempfile.TemporaryDirectory()
        self.addCleanup(work.cleanup)
        self.root = Path(work.name)
        self.project = self.root / "Test"
        self.src = self.project / "Source"
        self.src.mkdir(parents=True)
        (self.project / "VERSION").write_text("1.2.3\n")
        (self.src / "DistrhoPluginInfo.h").write_text('''#define DISTRHO_PLUGIN_BRAND "Test"
#define DISTRHO_PLUGIN_UNIQUE_ID TstM
#define DISTRHO_PLUGIN_URI "urn:test:multi"
#define DISTRHO_PLUGIN_NUM_OUTPUTS 8
#define DISTRHO_PLUGIN_UNIQUE_ID TstS
#define DISTRHO_PLUGIN_URI "urn:test:stereo"
#define DISTRHO_PLUGIN_NUM_OUTPUTS 2
''')
        (self.src / "Test.cpp").write_text('''d_version(1,2,3)
void initPortGroup() {const char* names[]={"a","b","c","Room"};}
DISTRHO_PLUGIN_NUM_OUTPUTS==8''')
        (self.src / "Controls.hpp").write_text("constexpr int maxSlots=3;")
        (self.src / "Engine.hpp").write_text(
            'if(multi)for(int i=0;i<8;i++)std::fill_n(out[i],frames,0.f);out[6][t]=out[7][t]=0;')
        (self.src / "Scene.hpp").write_text(
            'namespace test {\nstruct Mesh {};\n// One offscreen context\nclass Renderer {};\n}\n')

    def test_audit_and_routing_regression(self):
        p, = audit(self.root)["projects"]
        self.assertEqual(p["issues"], [])
        self.assertEqual(p["room_pair"], 4)
        engine = self.src / "Engine.hpp"
        engine.write_text('if(multi)for(int i=0;i<16;i++)std::fill_n(out[i],frames,0.f);'
                          'out[14][t]=out[15][t]=0;')
        issues = " ".join(audit(self.project)["projects"][0]["issues"])
        self.assertIn("clears 16", issues)
        self.assertIn("out[15]", issues)

    def test_shared_files_and_identity_collision(self):
        import shutil
        shutil.copytree(self.project, self.root / "Copy")
        report = audit(self.root)
        self.assertEqual(len(report["issues"]), 4)
        self.assertTrue(any(item["source"] == "Source/Engine.hpp" for item in report["shared"]))

    def test_pulso_consumer_workflow_pin(self):
        from unittest.mock import patch
        flow = self.project / ".github/workflows/release.yml"
        flow.parent.mkdir(parents=True)
        uses = "uses: lambdawalker/physical-modeling.pulso.common/.github/workflows/build-vst.yml@"
        with patch("audit.pins", return_value={"Source/vendor/pulso/common": "a" * 40}):
            flow.write_text(uses + "a" * 40)
            self.assertFalse(audit(self.root)["projects"][0]["issues"])
            flow.write_text(uses + "b" * 40)
            self.assertIn("Common Git link", " ".join(audit(self.root)["projects"][0]["issues"]))

    def test_assets(self):
        files = generate_source(self.project)
        self.assertIn("using Test=Engine;", files["voice.inc"])
        self.assertEqual(files["mesh.inc"], "namespace test {\nstruct Mesh {};\n}\n")
        out = self.root / "work"
        write_files(out, files)
        ts = (out / "voice.inc").stat().st_mtime_ns
        write_files(out, files)
        self.assertEqual(ts, (out / "voice.inc").stat().st_mtime_ns)
        self.assertFalse((self.src / "voice.inc").exists())
        with self.assertRaises(ValueError):
            generate_source(self.project, alias='Other;')
        with self.assertRaises(ValueError):
            generate_source(self.project, namespace="wrong")

    def test_direct_art_header_needs_no_generated_geometry(self):
        (self.src / "Art.hpp").write_text('#include "vendor/pulso/art/congas.hpp"\n')
        (self.src / "Scene.hpp").write_text('#include "Art.hpp"\n')
        self.assertEqual(set(generate_source(self.project)), {"voice.inc"})

    def test_bundles(self):
        bundle = self.root / "DemoMulti.vst3"
        for key, filename in (("linux", "x86_64-linux/DemoMulti.so"),
                              ("win32", "x86_64-win/DemoMulti.vst3"),
                              ("darwin", "MacOS/DemoMulti")):
            binary = bundle / "Contents" / filename
            binary.parent.mkdir(parents=True)
            binary.touch()
            with self.assertRaises(ValueError):
                module_path(bundle, key)
            binary.write_bytes(b"x")
            self.assertEqual(module_path(bundle, key), binary)


if __name__ == "__main__":
    unittest.main()
