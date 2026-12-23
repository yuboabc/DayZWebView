"""Build the two shared DayZ textures used for dots, halos and soft shadows."""
from pathlib import Path
import numpy as np
from PIL import Image

project = Path(__file__).resolve().parents[2]
textures = project / 'workspace' / 'art'
assert textures.resolve() == textures
textures.mkdir(exist_ok=True, parents=True)
white = textures / 'white_co.tga'
mask = textures / 'distance_gs.tga'
assert white.resolve() == white and mask.resolve() == mask

# The color comes from ImageWidget.SetColor. A radial distance in the
# uncompressed grayscale channel lets DayZ smooth the edge at any scale.
n = 256
y, x = np.indices((n, n), dtype=np.float32) + (0.5 - n / 2)
radius = np.clip(np.hypot(x, y) / (n / 2), 0, 1)
levels = np.rint(radius * 255).astype(np.uint8)
Image.fromarray(np.repeat(levels[:, :, None], 4, axis=2)).save(mask)
Image.new("RGB", (8, 8), "white").save(white)
