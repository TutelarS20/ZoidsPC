"""Find local decal changes with an undecorated donor in another original skin."""

from collections import deque

import numpy as np
from PIL import Image, ImageFilter


def components(mask):
    remaining = set(zip(*np.nonzero(mask)))
    for seed in zip(*np.nonzero(mask)):
        if seed not in remaining:
            continue
        remaining.remove(seed)
        queue = deque([seed])
        points = [seed]
        while queue:
            y, x = queue.popleft()
            for pt in ((y-1, x), (y+1, x), (y, x-1), (y, x+1)):
                if pt in remaining:
                    remaining.remove(pt)
                    points.append(pt)
                    queue.append(pt)
        yield np.array(points).T


def texture_energy(rgb):
    return (np.abs(np.diff(rgb, axis=0)).mean() + np.abs(np.diff(rgb, axis=1)).mean()) / 2


def legacy_candidates(originals, regions, reference, legacy):
    """Revisit old decal masks when a matching skin provides a clean patch."""
    for ys, xs in components(legacy[..., 3] > 0):
        y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
        if not (24 <= len(xs) <= 1500 and 4 <= min(y1-y0, x1-x0) and
                3 <= x0 and x1 <= 509 and 3 <= y0 and y1 <= 509):
            continue
        window = np.s_[y0-3:y1+3, x0-3:x1+3]
        known = legacy[window][..., 3] > 0
        valid = regions[window] != 0
        if (known & valid).sum() < len(xs) * 0.85:
            continue
        ring = valid & ~known
        if ring.sum() < 24:
            continue
        current = originals[reference][window]
        marked_energy = texture_energy(current)
        for donor, original in enumerate(originals):
            if donor == reference:
                continue
            rgb = original[window]
            diff = np.abs(rgb-current).max(axis=2)
            clean_energy = texture_energy(rgb)
            if (np.quantile(diff[ring], .9) <= 9 and (diff[known] > 18).sum() >= 24
                    and clean_energy <= 10 and marked_energy >= 1.75 * clean_energy + 2):
                yield window, known, donor, None
                break


def locate(originals, regions, reference, local_mean):
    """Keep compact changes surrounded by the same texels on both skins."""
    src = originals[reference]
    for variant, other in enumerate(originals):
        if variant == reference:
            continue
        difference = np.abs(src - other).mean(axis=2)
        changed = difference > 19
        sparse = changed & (local_mean(changed, 20) < 0.40) & (regions > 0)
        for ys, xs in components(sparse):
            y0, y1, x0, x1 = ys.min(), ys.max() + 1, xs.min(), xs.max() + 1
            h, w = y1 - y0, x1 - x0
            if not (28 <= len(xs) <= 1100 and 8 <= min(h, w) <= max(h, w) <= 48):
                continue
            if not (0.22 <= len(xs) / (h*w) <= 0.88 and
                    3 <= x0 and x1 <= 509 and 3 <= y0 and y1 <= 509):
                continue
            window = np.s_[y0-3:y1+3, x0-3:x1+3]
            region = regions[y0, x0]
            if region <= 0 or np.any(regions[window] != region):
                continue
            ring = np.ones((h+6, w+6), dtype=bool)
            ring[3:-3, 3:-3] = False
            if np.quantile(difference[window][ring], 0.90) > 7:
                continue
            bounds = np.s_[y0:y1, x0:x1]
            a, b = texture_energy(src[bounds]), texture_energy(other[bounds])
            if min(a, b) > 12 or max(a, b) < 2 * min(a, b) + 4:
                continue
            yield window, changed[window], (reference if a < b else variant), None


def separate(model, originals, letters, regions, reference, local_mean, legacy):
    cleaned = np.zeros(regions.shape, dtype=bool)
    decals = np.zeros((*originals.shape[:3], 4), dtype=np.uint8)
    albedo = originals.copy()
    regions_found = []
    candidates = []
    if model == "a03" and set("ABCDEFG").issubset(letters):
        # A and E have an undecorated canopy. A shares the canopy colour
        # used by the five marked skins and supplies the clean detail.
        canopy = np.s_[454:481, 8:37]
        marked = [letters.index(v) for v in "BCDFG"]
        donor = letters.index("A")
        changed = np.any(np.abs(originals[marked, canopy[0], canopy[1]] -
                                originals[donor][canopy]) > 12, axis=(0, 3))
        outline = np.asarray(Image.fromarray(changed.astype(np.uint8)).filter(ImageFilter.MaxFilter(3))) > 0
        candidates.append((canopy, outline, donor, marked))
    if model == "a08" and set("BC").issubset(letters):
        # B has the same unmarked gold plate as C. This atlas patch is
        # outside the primary mesh's UVs, so use the verified texture bounds.
        plate = np.s_[422:456, 208:240]
        b, c = letters.index("B"), letters.index("C")
        mark = np.abs(originals[c][plate] - originals[b][plate]).max(axis=2) > 12
        candidates.append((plate, mark, b, [c]))
    candidates.extend(legacy_candidates(originals, regions, reference, legacy))
    candidates.extend(locate(originals, regions, reference, local_mean))
    for window, outline, donor, marked in candidates:
        if np.any(cleaned[window] & outline):
            continue
        donor_rgb = originals[donor][window]
        allowed = outline if marked is not None else outline & (regions[window] != 0)
        if not np.any(allowed):
            continue
        selected = []
        ring = ~outline
        for index, original in enumerate(originals):
            if index == donor or (marked is not None and index not in marked):
                continue
            delta = np.abs(original[window] - donor_rgb).max(axis=2)
            if marked is None and (not np.any(ring) or np.quantile(delta[ring], .9) > 9):
                continue
            mask = allowed & (delta > 12)
            if mask.sum() < 16:
                continue
            selected.append(index)
            # Pad straight decal RGB to preserve coloured edges when filtered.
            fringe = np.asarray(Image.fromarray(mask.astype(np.uint8)).filter(ImageFilter.MaxFilter(3))) > 0
            layer = decals[index][window]
            layer[fringe, :3] = original[window][fringe]
            layer[mask, 3] = 255
            albedo[index][window][allowed] = donor_rgb[allowed]
        if selected:
            cleaned[window] |= allowed
            regions_found.append({"bounds": [s.start for s in window] + [s.stop for s in window],
                                  "donor": letters[donor], "variants": [letters[i] for i in selected]})
    return albedo, cleaned, decals, regions_found
