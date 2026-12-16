"""Map Separador UV v3 piezas.png to workshop channels from a solid reference pack."""
import argparse
from pathlib import Path

import numpy as np
from PIL import Image


def compile_regions(pieces, reference):
    with Image.open(pieces) as image:
        if image.size != (512, 512) or image.mode != "RGB":
            raise ValueError("Expected RGB 512x512 piezas.png")
        regions = np.asarray(image, dtype=np.int32) @ [1, 256, 65536]
    weights = np.dstack([np.array(Image.open(reference / f"mask{i}.png")) for i in range(2)])
    fixed = np.array(Image.open(reference / "fixed.png"))[..., 3] == 255
    active = ~fixed & (weights.sum(2) > 0)
    if weights.shape != (512, 512, 8) or np.any(weights[active].max(1) != 255):
        raise ValueError("Use a solid eight-channel reference pack")
    original = weights.argmax(2).astype(np.uint8) + 1
    # Compact sparse RGB identifiers before counting votes.
    _, ids = np.unique(regions, return_inverse=True)
    ids = ids.reshape(regions.shape)
    votes = np.bincount(ids[active] * 8 + original[active] - 1,
                        minlength=int(ids.max()+1)*8).reshape(-1, 8)
    result = (votes.argmax(1).astype(np.uint8) + 1)[ids]
    # Keep uncovered texels and small accents that lost every region vote.
    covered = active & (regions != 0)
    keep = ~covered | ~np.isin(original, result[covered])
    result[keep] = original[keep]
    result[~active] = 0
    return Image.fromarray(result)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ("pieces", "reference", "output"):
        parser.add_argument(name, type=Path)
    args = parser.parse_args()
    args.output.parent.mkdir(parents=True, exist_ok=True)
    compile_regions(args.pieces, args.reference).save(args.output)
