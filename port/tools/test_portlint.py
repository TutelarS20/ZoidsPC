"""PortLint unit tests; run with python -I port/tools/test_portlint.py."""

import argparse
from pathlib import Path
import runpy
import shutil
import tempfile
import unittest


P = argparse.Namespace(**runpy.run_path(str(Path(__file__).with_name("portlint.py"))))


class PortLintTests(unittest.TestCase):
    def test_layout_excludes_nested_rows(self):
        text = """
*** Dumping AST Record Layout
         0 | struct Outer
         0 |   struct Inner child
         0 |     int x
         8 |   u32 flags
           | [sizeof=16, align=8]
"""
        layout = P.parse_layouts(text)["Outer"]
        self.assertEqual(layout.size, 16)
        self.assertEqual(layout.fields, {"child": P.Field(0, "struct Inner"), "flags": P.Field(8, "u32")})

    def test_ghidra_byte_vs_element_offsets(self):
        found = P.ghidra_accesses(
            "x = param_1[2]; y = *(short *)(param_2 + 0x1c); z = mgI._12426_2_;",
            {"param_1": 4, "param_2": None})
        self.assertEqual(dict(found), {"param_1": {(8, 4)}, "param_2": {(28, 2)}, "mgI": {(12426, 2)}})

    def test_extractor_width_alignment_and_double_swap(self):
        make = lambda *runs: P.Schema("dummy", "dummy_fields", 32, runs)
        self.assertEqual(P.pointer_permutation(make((0, 2, 3, 1)), 4, 2), (True, False))
        self.assertEqual(P.pointer_permutation(make((0, 2, 2, 1)), 0, 4), (False, False))
        self.assertEqual(P.pointer_permutation(make((0, 4, 1, 1)), 0, 2), (False, False))
        self.assertEqual(P.pointer_permutation(make((0, 4, 1, 1), (0, 4, 1, 2)), 0, 4), (False, True))
        self.assertEqual(P.pointer_permutation(make((16, 4, 1, 1)), 0, 4), (False, True))

    def test_game_specific_schemas(self):
        e = P.Extractor(P.ROOT)
        self.assertEqual(e.lookup("etc/AI/ai_%04d.dat", "vs3").stride, 0x160)
        self.assertEqual(e.lookup("etc/AI/ai_%04d.dat", "bl").stride, 0x148)
        self.assertEqual(P.pointer_permutation(e.lookup("zoid/x.prm", "bl"), 0x310, 4), (False, True))
        self.assertEqual(P.pointer_permutation(e.lookup("zoid/x.prm", "vs3"), 0x310, 4), (True, False))

    @unittest.skipUnless(shutil.which("x86_64-w64-mingw32-clang"), "clang driver not installed")
    def test_actual_clang_accesses_and_variant_filter(self):
        source = b"""
unsigned char *sReadFile(const char *);
int sReadLenPtr(const char *, void *, unsigned int, unsigned int);
extern int port_game;
#define PORT_IS_VS3 (port_game == 1)
#define P64SZ(a,b) (b)
struct X { void *ptr; float scale; };
float load(struct X *x) {
    unsigned char *q = (unsigned char *)x;
    if (PORT_IS_VS3) return ((float *)q)[1];
    return *(float *)(q + P64SZ(4, 8));
}
int decoded(void) {
    unsigned char *p = sReadFile("menu/bgm.dat");
    return (p[0] << 8) | p[1];
}
int unconverted(void) {
    unsigned char *p = sReadFile("stage/file.unhandled");
    unsigned char *q = p + 8;
    return *(unsigned short *)(q + 4);
}
int width_mismatch(void) {
    unsigned char *p = sReadFile("menu/bgm.dat");
    return *(unsigned int *)p;
}
int into(void) {
    unsigned short scalar;
    sReadLenPtr("stage/file.unhandled", &scalar, 16, 2);
    return scalar;
}
struct Person { unsigned char name[104]; };
int address_of_field(void) {
    struct Person *p = (struct Person *)sReadFile("etc/n_person.dat");
    return *(short *)&p[1].name[0x20];
}
"""
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "example.c"
            path.write_bytes(source)
            entry = {"arguments": ["x86_64-w64-mingw32-clang", "-c", str(path)], "directory": tmp}
            pc, ast = P.host_ast(entry, None)
            gc = {"X": P.Layout(8, {"ptr": P.Field(0, "void *"), "scale": P.Field(4, "float")})}
            args = {"path": path.name, "source": source, "pc": pc, "gc": gc, "common": ({}, {}),
                    "extractor": P.Extractor(P.ROOT), "originals": {"vs3": Path(tmp), "bl": Path(tmp)}}
            unit = P.Unit(**args, vs3_only=False)
            unit.vs3_zoid = {}
            unit.analyze(list(P.definitions(ast)))
            raw = [f for f in unit.findings if f.check == "raw-offset" and f.confidence != "low"]
            self.assertEqual([(f.code, f.gc_offset, f.pc_offset, f.game) for f in raw],
                             [("((float *)q)[1]", 4, 8, "vs3")])
            endian = {f.function: f for f in unit.findings if f.check == "endian"}
            self.assertIn("repeats", endian["decoded"].why)
            self.assertEqual(endian["unconverted"].gc_offset, 12)
            self.assertIn("different width", endian["width_mismatch"].why)
            self.assertEqual(endian["into"].gc_offset, 16)
            self.assertNotIn("address_of_field", endian)
            unit = P.Unit(**args, vs3_only=True)
            unit.vs3_zoid = {}
            unit.analyze(list(P.definitions(ast)))
            self.assertEqual([f.function for f in unit.findings], ["load"])


if __name__ == "__main__":
    unittest.main()
