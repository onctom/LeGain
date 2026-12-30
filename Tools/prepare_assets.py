#!/usr/bin/env python3
"""Builds the embedded panel bitmap from the supplied 1024 x 1024 artwork.

The original photograph already contains a gorgeous knob, an amber pilot lamp
and a printed centre label "0" above the scale.  For the live editor the knob
and lamp are replaced by sharp vector controls at the same coordinates, and the
printed "0" is removed so it can become a live numeric gain readout.

Only the small "0" label is retouched here.  The rest of the panel is copied
byte-for-byte (as decoded RGB pixels) from the supplied artwork.  The vector
knob covers the photographed knob; the live lamp sits inside the photographed
bezel.

Usage:
    python3 Tools/prepare_assets.py
    python3 Tools/prepare_assets.py --source path/to/Gain_skin.jpg --output Assets/LeGainPanel.png
"""
from __future__ import annotations

import argparse
from pathlib import Path

import numpy as np
from PIL import Image, ImageFilter

ROOT = Path(__file__).resolve().parents[1]
DEFAULT_SOURCE = ROOT / "Assets" / "artwork" / "Gain_skin.jpg"
DEFAULT_OUTPUT = ROOT / "Assets" / "LeGainPanel.png"

# Region containing the printed "0" scale label at the top of the dial.
LABEL_REGION = (490, 534, 335, 383)  # left, right, top, bottom
FEATHER_PX = 5
TEXTURE_SHIFT_PX = 60


def _smooth_row_means(values: np.ndarray) -> np.ndarray:
    """Applies a tiny 1-D blur along the row axis to avoid colour banding."""
    kernel = np.array([1.0, 2.0, 3.0, 2.0, 1.0], dtype=np.float32)
    kernel /= kernel.sum()
    result = np.empty_like(values)
    for channel in range(values.shape[1]):
        padded = np.pad(values[:, channel], (2, 2), mode="edge")
        result[:, channel] = np.convolve(padded, kernel, mode="valid")
    return result


def erase_printed_zero(rgb: np.ndarray) -> np.ndarray:
    """Removes the baked "0" label and rebuilds the brushed metal behind it.

    The enclosure has a horizontal brushed finish, so interpolating each row
    between the untouched pixels on the left and right, then adding the
    high-frequency streaks copied from a neighbouring clean patch, restores the
    surface without a visible seam at this scale.
    """
    x0, x1, y0, y1 = LABEL_REGION
    region = rgb[y0:y1, x0:x1].copy()
    height, width = region.shape[:2]

    left_mean = rgb[y0:y1, x0 - 18 : x0 - 2].mean(axis=1)
    right_mean = rgb[y0:y1, x1 + 2 : x1 + 18].mean(axis=1)
    left_mean = _smooth_row_means(left_mean)
    right_mean = _smooth_row_means(right_mean)

    ramp = np.linspace(0.0, 1.0, width, dtype=np.float32)[None, :, None]
    base = left_mean[:, None, :] * (1.0 - ramp) + right_mean[:, None, :] * ramp

    shifted = rgb[y0:y1, x0 - TEXTURE_SHIFT_PX : x1 - TEXTURE_SHIFT_PX]
    blurred = Image.fromarray(np.clip(shifted, 0, 255).astype(np.uint8)).filter(
        ImageFilter.GaussianBlur(6)
    )
    texture = shifted - np.asarray(blurred, dtype=np.float32)

    distance_x = np.minimum(np.arange(width), np.arange(width)[::-1]).astype(np.float32)
    distance_y = np.minimum(np.arange(height), np.arange(height)[::-1]).astype(np.float32)
    mask_x = np.clip(distance_x / FEATHER_PX, 0.0, 1.0)
    mask_y = np.clip(distance_y / FEATHER_PX, 0.0, 1.0)
    mask = (mask_y[:, None] * mask_x[None, :])[..., None]

    rebuilt = np.clip(base + texture * 0.9, 0.0, 255.0)
    output = rgb.copy()
    output[y0:y1, x0:x1] = region * (1.0 - mask) + rebuilt * mask
    return output


def prepare(source: Path, output: Path) -> None:
    if not source.is_file():
        raise SystemExit(f"Source artwork not found: {source}")

    image = Image.open(source).convert("RGB")

    if image.size != (1024, 1024):
        raise SystemExit(
            f"Expected a 1024 x 1024 artwork, got {image.width} x {image.height}. "
            "Update LABEL_REGION and the layout constants if the artwork changes."
        )

    rgb = np.asarray(image, dtype=np.float32)
    cleaned = erase_printed_zero(rgb)
    result = Image.fromarray(np.clip(cleaned + 0.5, 0, 255).astype(np.uint8), "RGB")

    output.parent.mkdir(parents=True, exist_ok=True)
    result.save(output, optimize=True)
    print(f"Wrote {output} ({output.stat().st_size:,} bytes, {result.width} x {result.height})")


def main() -> None:
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("--source", type=Path, default=DEFAULT_SOURCE, help="Supplied 1024 x 1024 artwork")
    parser.add_argument("--output", type=Path, default=DEFAULT_OUTPUT, help="Destination PNG for the embedded panel")
    args = parser.parse_args()

    prepare(args.source, args.output)


if __name__ == "__main__":
    main()
