"""Generates the LabelPrinter logo: src/app.ico (multi-size) and logo.png.

Usage: python tools/make_logo.py   (requires Pillow)
Each icon size is drawn separately with 8x supersampling; small sizes use a coarser label grid
so they stay crisp.
"""
from pathlib import Path

from PIL import Image, ImageDraw, ImageFilter

ROOT = Path(__file__).resolve().parent.parent
SS = 8  # supersampling factor

BLUE_TOP = (47, 128, 237)
BLUE_BOTTOM = (22, 75, 178)
SHEET = (255, 255, 255)
CELL = (214, 226, 245)
CELL_DONE = (255, 159, 28)
SHADOW = (8, 30, 80, 110)


def render(size: int) -> Image.Image:
    n = size * SS
    img = Image.new("RGBA", (n, n), (0, 0, 0, 0))

    # Rounded square with a vertical gradient
    grad = Image.new("RGBA", (n, n))
    gd = ImageDraw.Draw(grad)
    for y in range(n):
        t = y / (n - 1)
        gd.line([(0, y), (n, y)], fill=tuple(round(a + (b - a) * t) for a, b in zip(BLUE_TOP, BLUE_BOTTOM)) + (255,))
    mask = Image.new("L", (n, n), 0)
    inset = round(n * (0.02 if size >= 32 else 0.0))
    ImageDraw.Draw(mask).rounded_rectangle([inset, inset, n - 1 - inset, n - 1 - inset], radius=round(n * 0.22), fill=255)
    img.paste(grad, (0, 0), mask)

    # A4 sheet (1 : 1.414) with a soft shadow
    sh = 0.74 if size >= 32 else 0.80
    sw = sh / 1.414
    x0, y0 = (1 - sw) / 2 * n, (1 - sh) / 2 * n
    x1, y1 = x0 + sw * n, y0 + sh * n
    if size >= 32:
        shadow = Image.new("RGBA", (n, n), (0, 0, 0, 0))
        off = n * 0.025
        ImageDraw.Draw(shadow).rectangle([x0 + off, y0 + off, x1 + off, y1 + off], fill=SHADOW)
        shadow = shadow.filter(ImageFilter.GaussianBlur(n * 0.02))
        img.alpha_composite(shadow)
    d = ImageDraw.Draw(img)
    d.rectangle([x0, y0, x1, y1], fill=SHEET)

    # Label grid; the first labels are "printed" (orange)
    if size <= 16:
        cols, rows, done = 2, 3, 2
    elif size <= 24:
        cols, rows, done = 2, 4, 3
    elif size <= 48:
        cols, rows, done = 3, 5, 4
    else:
        cols, rows, done = 3, 6, 5
    m = (x1 - x0) * (0.12 if size > 16 else 0.16)
    gap = (x1 - x0) * (0.06 if size > 24 else 0.10)
    cw = ((x1 - x0) - 2 * m - (cols - 1) * gap) / cols
    ch = ((y1 - y0) - 2 * m - (rows - 1) * gap) / rows
    for i in range(cols * rows):
        r, c = divmod(i, cols)
        cx0 = x0 + m + c * (cw + gap)
        cy0 = y0 + m + r * (ch + gap)
        d.rounded_rectangle([cx0, cy0, cx0 + cw, cy0 + ch], radius=min(cw, ch) * 0.18,
                            fill=CELL_DONE if i < done else CELL)

    return img.resize((size, size), Image.LANCZOS)


def main() -> None:
    sizes = [256, 128, 64, 48, 32, 24, 16]
    frames = [render(s) for s in sizes]
    ico = ROOT / "src" / "app.ico"
    frames[0].save(ico, format="ICO", sizes=[(s, s) for s in sizes], append_images=frames[1:])
    frames[0].save(ROOT / "logo.png")
    print(f"written {ico} and {ROOT / 'logo.png'}")


if __name__ == "__main__":
    main()
