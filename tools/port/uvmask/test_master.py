"""Round-trip checks for an exported paint master, using disposable output."""
import sys
import tempfile
from pathlib import Path
from zipfile import ZipFile

import numpy as np
from PIL import Image

sys.path.insert(0, str(Path(__file__).resolve().parent))
from paint_master import COLORS, compile_pack, load_image, png, read_layer, read_layers


def verify(project, tmp):
    source = project / "Fuente"
    for edited in ("Editar.ora", "PNG"):
        out = tmp / (edited + "-out")
        compile_pack(project, project / edited, out)
        assert all((out / f.name).read_bytes() == f.read_bytes() for f in source.iterdir())

    # Simulate a brush stroke on one channel and one independent shading edit.
    edited = tmp / "brush.ora"
    with ZipFile(project / "Original.ora") as archive, ZipFile(edited, "w") as copy:
        for path in archive.namelist():
            data = archive.read(path)
            if path in ("data/Base.png", "data/ID.png"):
                with read_layers(project / "Original.ora") as layers:
                    image = read_layer(layers[Path(path).stem])
                if path == "data/ID.png":
                    channel = next(i for i, c in enumerate(COLORS) if tuple(c) != image.getpixel((120, 120))[:3])
                    image.paste(tuple(COLORS[channel]) + (255,), (120, 120, 124, 124))
                else:
                    image.paste((200, 200, 200, 255), (160, 160, 164, 164))
                data = png(image)
            copy.writestr(path, data)
    out = tmp / "edited"
    compile_pack(project, edited, out)
    def weights(folder):
        return np.dstack([load_image(folder / f"mask{i}.png", "RGBA") for i in range(2)])
    before, after = weights(source), weights(out)
    assert np.argwhere((before != after).any(2)).tolist() == [[30, 30]]
    assert after[30, 30, channel] == 255 and after[30, 30].sum() == 255
    diff = load_image(source / "base.png", "L") != load_image(out / "base.png", "L")
    assert np.argwhere(diff).tolist() == [[40, 40]]
    for f in source.iterdir():
        if f.name not in ("base.png", "mask0.png", "mask1.png"):
            assert (out / f.name).read_bytes() == f.read_bytes()


if __name__ == "__main__":
    with tempfile.TemporaryDirectory() as tmp:
        verify(Path(sys.argv[1]), Path(tmp))
    print("Unedited ORA and PNG match the source. ID and shading edits are localized.")
