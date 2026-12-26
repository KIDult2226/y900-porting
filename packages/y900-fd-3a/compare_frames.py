#!/usr/bin/env python3
"""Compare IFE980 FD NV12 and Braun v4l2 YUYV captures on the host."""
import sys
from pathlib import Path
import numpy as np
from PIL import Image, ImageFilter


def detect_nv12_bpl(data, w, h):
    if len(data) == w * h * 3 // 2:
        return w
    if len(data) % (h * 3 // 2) == 0:
        bpl = len(data) // (h * 3 // 2)
        if bpl >= w and len(data) >= bpl * h * 3 // 2:
            return bpl
    raise ValueError(f'NV12 size {len(data)} does not match {w}x{h} contiguous/padded')


def planes_to_rgb(y, u, v, full=True):
    if full:
        # Full-range BT.601 (IFE980 CST120 and broker BGRA->YUY2 are full-range).
        r = np.clip(y + 1.402 * v, 0, 255)
        g = np.clip(y - 0.344136 * u - 0.714136 * v, 0, 255)
        b = np.clip(y + 1.772 * u, 0, 255)
    else:
        c = (y - 16) * 1.164
        r = np.clip(c + 1.596 * v, 0, 255)
        g = np.clip(c - 0.392 * u - 0.813 * v, 0, 255)
        b = np.clip(c + 2.017 * u, 0, 255)
    return np.stack([r, g, b], axis=2).astype(np.uint8)


def nv12_to_rgb(data, w, h, bpl=None, full=True):
    bpl = bpl or detect_nv12_bpl(data, w, h)
    raw = np.frombuffer(data, dtype=np.uint8)
    y = raw[:bpl * h].reshape(h, bpl)[:, :w].astype(np.float32)
    uvoff = bpl * h
    uv = raw[uvoff:uvoff + bpl * (h // 2)].reshape(h // 2, bpl)[:, :w]
    uv = uv.reshape(h // 2, w // 2, 2).astype(np.float32)
    u = np.repeat(np.repeat(uv[:, :, 0] - 128, 2, axis=0), 2, axis=1)
    v = np.repeat(np.repeat(uv[:, :, 1] - 128, 2, axis=0), 2, axis=1)
    return planes_to_rgb(y, u, v, full=full)


def yuyv_to_rgb(data, w, h, full=True):
    a = np.frombuffer(data[:w * h * 2], dtype=np.uint8).reshape(h, w // 2, 4).astype(np.float32)
    y0, u, y1, v = a[:, :, 0], a[:, :, 1] - 128, a[:, :, 2], a[:, :, 3] - 128
    y = np.empty((h, w), dtype=np.float32)
    y[:, 0::2] = y0
    y[:, 1::2] = y1
    U = np.repeat(u, 2, axis=1)
    V = np.repeat(v, 2, axis=1)
    return planes_to_rgb(y, U, V, full=full)


def rotate180_rgb(rgb):
    return rgb[::-1, ::-1, :].copy()


def unsharp_rgb(rgb, amount=0.8, sigma=1.2):
    """Luma-only unsharp mask for preview/evaluation (not a HW ISP path)."""
    if amount <= 0.0:
        return rgb
    f = rgb.astype(np.float32)
    y = 0.299 * f[:, :, 0] + 0.587 * f[:, :, 1] + 0.114 * f[:, :, 2]
    blur = np.asarray(
        Image.fromarray(np.clip(y, 0, 255).astype(np.uint8)).filter(ImageFilter.GaussianBlur(sigma)),
        dtype=np.float32,
    )
    delta = (y - blur)[:, :, None] * amount
    return np.clip(f + delta, 0, 255).astype(np.uint8)


def stats(name, rgb):
    print(f'{name}: shape={rgb.shape} mean={rgb.mean(axis=(0, 1)).round(2)} std={rgb.std():.2f} '
          f'gray_mean={rgb.mean():.2f}')
    gray = rgb.astype(np.float32).mean(axis=2)
    print(f'  gray std={gray.std():.2f} p05={np.percentile(gray, 5):.1f} '
          f'p50={np.percentile(gray, 50):.1f} p95={np.percentile(gray, 95):.1f}')


def main():
    args = sys.argv[1:]
    rotate = False
    sharpen = 0.0
    sigma = 1.2
    rng = 'full'
    pos = []
    i = 0
    while i < len(args):
        if args[i] == '--rotate' and i + 1 < len(args):
            rotate = args[i + 1] == '180'
            i += 2
        elif args[i] == '--sharpen' and i + 1 < len(args):
            sharpen = float(args[i + 1])
            i += 2
        elif args[i] == '--sigma' and i + 1 < len(args):
            sigma = float(args[i + 1])
            i += 2
        elif args[i] in ('full', 'limited') and len(pos) >= 5:
            rng = args[i]
            i += 1
        else:
            pos.append(args[i])
            i += 1
    if len(pos) < 5:
        raise SystemExit(
            'usage: compare_frames.py fd.nv12 braun.yuyv W H out_prefix '
            '[full|limited] [--rotate 180] [--sharpen AMOUNT] [--sigma SIGMA]'
        )
    fd_path, br_path = Path(pos[0]), Path(pos[1])
    w, h = int(pos[2]), int(pos[3])
    prefix = Path(pos[4])
    full = rng != 'limited'
    fd_raw = fd_path.read_bytes()
    fd = nv12_to_rgb(fd_raw, w, h, full=full)
    fd_bpl = detect_nv12_bpl(fd_raw, w, h)
    print(f'IFE980_FD_nv12_bpl={fd_bpl} range={rng} rotate180={rotate} sharpen={sharpen} sigma={sigma}')
    if rotate:
        fd = rotate180_rgb(fd)
    if sharpen > 0.0:
        fd = unsharp_rgb(fd, sharpen, sigma)
    br = yuyv_to_rgb(br_path.read_bytes(), w, h, full=full)
    stats('IFE980_FD_raw', fd)
    stats('Braun_v4l2_raw', br)
    Image.fromarray(fd).save(prefix.with_name(prefix.name + '-fd.png'))
    Image.fromarray(br).save(prefix.with_name(prefix.name + '-braun.png'))
    # Braun preview is mirrored for front camera; provide flipped FD for visual match.
    fd_flip = fd[:, ::-1, :]
    Image.fromarray(fd_flip).save(prefix.with_name(prefix.name + '-fd-flipped.png'))
    stats('IFE980_FD_flipped', fd_flip)
    # Coarse luma correlation on a 16x downscale, useful only when framing/scene matches.
    def small(x):
        g = x.astype(np.float32).mean(axis=2)
        gh, gw = g.shape[0] // 16 * 16, g.shape[1] // 16 * 16
        return g[:gh, :gw].reshape(gh // 16, 16, gw // 16, 16).mean(axis=(1, 3))
    a, b = small(fd_flip), small(br)
    a0, b0 = a - a.mean(), b - b.mean()
    den = float(np.sqrt((a0 * a0).sum() * (b0 * b0).sum()))
    corr = float((a0 * b0).sum() / den) if den > 0 else 0.0
    print(f'coarse_luma_corr_fd_flipped_vs_braun={corr:.3f}')


if __name__ == '__main__':
    main()
