"""Convert the supplied logo into transparent square PNGs and a Windows ICO.

Optional development tool: requires Pillow; builds use the pre-generated patch.
"""
import argparse
import base64
from pathlib import Path

from PIL import Image, ImageOps

ROOT = Path(__file__).resolve().parents[1]


def generate(source, output):
    output.mkdir(parents=True, exist_ok=True)
    with Image.open(source) as image:
        image = ImageOps.exif_transpose(image).convert("RGBA")
        # Keep the entire emblem and its aspect ratio, with a little breathing room.
        fitted = ImageOps.contain(image, (480, 480), Image.Resampling.LANCZOS)
    square = Image.new("RGBA", (512, 512), (0, 0, 0, 0))
    square.alpha_composite(fitted, ((512 - fitted.width) // 2, (512 - fitted.height) // 2))
    for size in (256, 512):
        square.resize((size, size), Image.Resampling.LANCZOS).save(
            output / f"denimulator3-{size}.png", optimize=True)
    square.save(output / "denimulator3.ico", sizes=[(n, n) for n in
                (16, 20, 24, 32, 40, 48, 64, 128, 256)])
    encoded = base64.b64encode((output / "denimulator3-512.png").read_bytes()).decode("ascii")
    (output / "denimulator3.svg").write_text(
        '<svg xmlns="http://www.w3.org/2000/svg" width="512" height="512" viewBox="0 0 512 512">'
        '<image width="512" height="512" href="data:image/png;base64,' + encoded + '"/></svg>\n',
        encoding="utf-8")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, default=ROOT / "assets/branding/source.png")
    parser.add_argument("--output", type=Path, default=ROOT / "assets/branding")
    args = parser.parse_args()
    generate(args.source, args.output)
