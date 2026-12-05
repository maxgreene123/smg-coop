"""Make a contact sheet from Dolphin PNG frame dumps.

Usage: python scripts/frames.py FRAMES_DIR OUT.png [COUNT] [FIRST] [LAST]

Picks COUNT (default 8) evenly spaced frames between frame numbers FIRST
and LAST (default: all complete frames), shrinks them and tiles them 4 per
row with the frame number in the corner.
"""
import os
import re
import sys

from PIL import Image, ImageDraw


def main(frames_dir, out_path, count=8, first=None, last=None):
    numbers = sorted(int(m[1]) for f in os.listdir(frames_dir)
                     if (m := re.fullmatch(r'framedump_(\d+)\.png', f)))
    if not numbers:
        sys.exit('no frames in ' + frames_dir)
    numbers = numbers[:-1] or numbers  # the newest frame may be cut off by the kill
    first = numbers[0] if first is None else first
    last = numbers[-1] if last is None else last
    pool = [n for n in numbers if first <= n <= last]
    step = max(1, (len(pool) - 1) / max(1, count - 1))
    picks = sorted({pool[min(len(pool) - 1, round(i * step))] for i in range(count)})

    thumbs = []
    for n in picks:
        im = Image.open(os.path.join(frames_dir, f'framedump_{n}.png')).convert('RGB')
        im.thumbnail((320, 240))
        ImageDraw.Draw(im).text((4, 4), str(n), fill=(255, 255, 0))
        thumbs.append(im)
    w, h = thumbs[0].size
    cols = min(4, len(thumbs))
    rows = (len(thumbs) + cols - 1) // cols
    sheet = Image.new('RGB', (cols * w, rows * h))
    for i, im in enumerate(thumbs):
        sheet.paste(im, ((i % cols) * w, (i // cols) * h))
    sheet.save(out_path)
    print(f'{out_path}: frames {picks}')


if __name__ == '__main__':
    args = sys.argv[1:]
    main(args[0], args[1], *(int(a) for a in args[2:]))
