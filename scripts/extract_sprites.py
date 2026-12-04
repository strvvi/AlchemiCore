#!/usr/bin/env python3
"""Extract clean RGBA character sprites (preserving weapons on 1-3, Momonga only on 4)
and prepare 1280x720 arena_bg.png & menu_bg.png."""

import os
import cv2
import numpy as np
from PIL import Image, ImageEnhance, ImageFilter

UPLOADS = [
    "/Users/vixuscheng/.gemini/antigravity/brain/2f539e05-e0c4-4017-b8f8-b73108d3258d/.user_uploaded/media_1796127216020_6f333b58.jpg",
    "/Users/vixuscheng/.gemini/antigravity/brain/2f539e05-e0c4-4017-b8f8-b73108d3258d/.user_uploaded/media_1796127301332_31c04df8.jpg",
    "/Users/vixuscheng/.gemini/antigravity/brain/2f539e05-e0c4-4017-b8f8-b73108d3258d/.user_uploaded/media_1796127511357_093b450e.jpg",
    "/Users/vixuscheng/.gemini/antigravity/brain/2f539e05-e0c4-4017-b8f8-b73108d3258d/.user_uploaded/media_1796127559164_e9261948.jpg",
]

ARENA_SRC = "/Users/vixuscheng/.gemini/antigravity/brain/2f539e05-e0c4-4017-b8f8-b73108d3258d/arena_bg_1796127888175.jpg"
OUT_DIR = "/Users/vixuscheng/Desktop/AlchemiCore:/assets/sprites"
os.makedirs(OUT_DIR, exist_ok=True)


def smooth_crop_and_pad(rgb, mask, size=256):
    mask_u8 = (mask > 0).astype(np.uint8) * 255
    ys, xs = np.where(mask_u8 > 16)
    y0, y1 = max(0, ys.min() - 4), min(rgb.shape[0], ys.max() + 5)
    x0, x1 = max(0, xs.min() - 4), min(rgb.shape[1], xs.max() + 5)

    crop_rgb = rgb[y0:y1, x0:x1]
    crop_a = cv2.GaussianBlur(mask_u8[y0:y1, x0:x1], (3, 3), 0.6)

    h, w = crop_rgb.shape[:2]
    scale = (size * 0.90) / max(h, w)
    nw, nh = max(1, int(round(w * scale))), max(1, int(round(h * scale)))

    res_rgb = cv2.resize(crop_rgb, (nw, nh), interpolation=cv2.INTER_AREA)
    res_a = cv2.resize(crop_a, (nw, nh), interpolation=cv2.INTER_AREA)

    canvas = np.zeros((size, size, 4), dtype=np.uint8)
    ox = (size - nw) // 2
    oy = (size - nh) // 2
    canvas[oy:oy + nh, ox:ox + nw, :3] = res_rgb
    canvas[oy:oy + nh, ox:ox + nw, 3] = res_a
    return canvas


def extract_chiikawa(rgb):
    """Image 1 (736x419): Chiikawa + pink Sasumata weapon."""
    h, w = rgb.shape[:2]
    r, g, b = rgb[:, :, 0].astype(np.int16), rgb[:, :, 1].astype(np.int16), rgb[:, :, 2].astype(np.int16)

    roi = np.zeros((h, w), dtype=bool)
    roi[68:398, 155:525] = True

    white = roi & (r > 232) & (g > 228) & (b > 222) & ((g - b) < 14) & (np.abs(r - g) < 16)
    white[:145, :275] = False
    pink = roi & (r > 195) & ((r - g) > 25) & (b > 140)

    interior = (white | pink).astype(np.uint8)
    interior = cv2.morphologyEx(interior, cv2.MORPH_CLOSE, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (7, 7)))

    num_l, labels, stats, _ = cv2.connectedComponentsWithStats(interior)
    clean_int = np.zeros_like(interior)
    for idx in range(1, num_l):
        if stats[idx, cv2.CC_STAT_AREA] >= 35:
            clean_int[labels == idx] = 1

    dark_outline = roi & (r < 125) & (g < 105) & (b < 100)
    near_interior = cv2.dilate(clean_int, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (17, 17))) > 0
    mask = (clean_int > 0) | (dark_outline & near_interior)

    mask_u8 = mask.astype(np.uint8) * 255
    mask_u8 = cv2.morphologyEx(mask_u8, cv2.MORPH_CLOSE, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (9, 9)))
    contours, _ = cv2.findContours(mask_u8, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    filled = np.zeros_like(mask_u8)
    for cnt in contours:
        if cv2.contourArea(cnt) > 800:
            cv2.drawContours(filled, [cnt], -1, 255, thickness=cv2.FILLED)

    grass_bg = ((g - r) > 8) & (g > 155)
    grass_bg = cv2.erode(grass_bg.astype(np.uint8), cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (3, 3))) > 0
    grass_restore = cv2.dilate(grass_bg.astype(np.uint8), cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (5, 5))) > 0
    not_outline = ~((r < 125) & (g < 105) & (b < 100))
    filled[grass_restore & not_outline] = 0

    return smooth_crop_and_pad(rgb, filled)


def extract_hachiware(rgb):
    """Image 2 (565x526): Hachiware + blue Sasumata weapon."""
    h, w = rgb.shape[:2]
    r, g, b = rgb[:, :, 0].astype(np.int16), rgb[:, :, 1].astype(np.int16), rgb[:, :, 2].astype(np.int16)

    # Cream background is warm (r>242, g>238, b in 210..242, r - b >= 12)
    bg_like = (r > 238) & (g > 234) & ((r - b) >= 12)
    fg = (~bg_like).astype(np.uint8) * 255

    # Remove left white JPEG border (x < 10) and left floating speed lines (x < 65, y < 260)
    fg[:, :10] = 0
    fg[:260, :70] = 0

    # Remove grey oval ground shadow on bottom-right (around x in [395, 505], y in [390, 460])
    shadow = (r > 125) & (r < 205) & (np.abs(r - g) < 16) & (np.abs(g - b) < 22)
    outline = (r < 110) & (g < 100) & (b < 95)
    ys_grid, xs_grid = np.ogrid[:h, :w]
    shadow_zone = (ys_grid > 385) & (xs_grid > 392) & shadow & (~outline)
    fg[shadow_zone] = 0

    fg = cv2.morphologyEx(fg, cv2.MORPH_CLOSE, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (7, 7)))
    num_l, labels, stats, _ = cv2.connectedComponentsWithStats(fg)
    best = 1 + np.argmax(stats[1:, cv2.CC_STAT_AREA])
    main_mask = (labels == best).astype(np.uint8) * 255

    # Fill internal holes inside Hachiware's head/body while preserving the open gap inside the Sasumata fork!
    # Head/body region is x > 215: fill holes there!
    body_part = main_mask.copy()
    body_part[:, :215] = 0
    cnts, _ = cv2.findContours(body_part, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    for cnt in cnts:
        if cv2.contourArea(cnt) > 1000:
            cv2.drawContours(main_mask, [cnt], -1, 255, thickness=cv2.FILLED)

    return smooth_crop_and_pad(rgb, main_mask)


def extract_usagi(rgb):
    """Image 3 (400x400): Usagi + yellow spinning staff weapon."""
    h, w = rgb.shape[:2]
    r, g, b = rgb[:, :, 0].astype(np.int16), rgb[:, :, 1].astype(np.int16), rgb[:, :, 2].astype(np.int16)

    # Sample background color in clean cream area (e.g., top-right [20:80, 340:395])
    bg_med = np.median(rgb[20:80, 340:395].reshape(-1, 3), axis=0)  # ~ [250, 244, 230]
    diff_bg = np.linalg.norm(rgb.astype(np.float32) - bg_med[None, None, :], axis=2)

    # Usagi's butter-yellow body has B ~ 198..214 (diff_bg > 17), staff is golden (diff_bg > 60),
    # outlines are dark brown (diff_bg > 150), cheeks/ears are pink (diff_bg > 22)!
    fg = (diff_bg > 14.5).astype(np.uint8) * 255

    # Exclude top-left stray feet (y < 36, x < 230), left green bush (y in [80, 162], x < 46),
    # and grey ground shadow under feet (y > 340, x in [225, 345], neutral grey)
    fg[:36, :230] = 0
    fg[80:162, :46] = 0
    outline = (r < 120) & (g < 105) & (b < 95)
    shadow = (r > 105) & (r < 185) & (np.abs(r - g) < 18) & (np.abs(g - b) < 22)
    ys_grid, xs_grid = np.ogrid[:h, :w]
    fg[(ys_grid > 338) & (xs_grid > 220) & (xs_grid < 350) & shadow & (~outline)] = 0

    # Exclude thin horizontal background speed lines (very small height components outside body/staff)
    fg = cv2.morphologyEx(fg, cv2.MORPH_CLOSE, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (5, 5)))
    num_l, labels, stats, _ = cv2.connectedComponentsWithStats(fg)
    clean = np.zeros_like(fg)
    for idx in range(1, num_l):
        area = stats[idx, cv2.CC_STAT_AREA]
        x, y, cw, ch, _ = stats[idx]
        # Skip horizontal speed lines (ch <= 8 and cw > 20) or tiny specks
        if area >= 200 and ch > 10:
            clean[labels == idx] = 255

    # Fill Usagi's head/body & ears completely so eyes/face/cream highlights have zero holes
    usagi_body = clean.copy()
    usagi_body[:, :155] = 0
    cnts, _ = cv2.findContours(usagi_body, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    for cnt in cnts:
        if cv2.contourArea(cnt) > 1500:
            cv2.drawContours(clean, [cnt], -1, 255, thickness=cv2.FILLED)

    # Keep single main connected component (Usagi + attached spinning staff)
    num_l2, labels2, stats2, _ = cv2.connectedComponentsWithStats(clean)
    best2 = 1 + np.argmax(stats2[1:, cv2.CC_STAT_AREA])
    clean = (labels2 == best2).astype(np.uint8) * 255

    return smooth_crop_and_pad(rgb, clean)


def extract_momonga(rgb):
    """Image 4 (736x736): Momonga only (fluffy white body + blue tail)."""
    h, w = rgb.shape[:2]
    r, g, b = rgb[:, :, 0].astype(np.int16), rgb[:, :, 1].astype(np.int16), rgb[:, :, 2].astype(np.int16)

    white_fur = (r > 245) & (g > 245) & (b > 244) & (np.abs(r - b) <= 6)
    blue_parts = ((b - r) > 14) & (b > 205) & (g > 195)
    pink_cheeks = (r > 225) & ((r - g) > 30) & (b > 175)

    # Mask out bottom-left rainbow bubble arc before seeding
    ys_grid, xs_grid = np.ogrid[:h, :w]
    bubble_arc = (ys_grid > 585) & (xs_grid < 250)

    seed = ((white_fur | blue_parts | pink_cheeks) & (~bubble_arc)).astype(np.uint8) * 255
    seed = cv2.morphologyEx(seed, cv2.MORPH_CLOSE, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (15, 15)))

    num_l, labels, stats, _ = cv2.connectedComponentsWithStats(seed)
    best = 1 + np.argmax(stats[1:, cv2.CC_STAT_AREA])
    core = (labels == best).astype(np.uint8) * 255

    contours, _ = cv2.findContours(core, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
    core_filled = np.zeros_like(core)
    cv2.drawContours(core_filled, contours, -1, 255, thickness=cv2.FILLED)

    fur_strokes = (r < 125) & (g < 115) & (b < 110)
    near_core = cv2.dilate(core_filled, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (31, 31))) > 0

    sparkle_zone = np.zeros((h, w), dtype=bool)
    sparkle_zone[:120, :150] = True
    sparkle_zone[:230, 555:] = True
    sparkle_zone[410:560, :110] = True
    sparkle_zone[590:, 515:] = True
    sparkle_zone[560:, :245] = True

    full_mask = (core_filled > 0) | (fur_strokes & near_core & (~sparkle_zone))
    full_u8 = full_mask.astype(np.uint8) * 255
    full_u8 = cv2.morphologyEx(full_u8, cv2.MORPH_CLOSE, cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (7, 7)))

    # Keep only main connected component so zero detached specks remain
    num_l2, labels2, stats2, _ = cv2.connectedComponentsWithStats(full_u8)
    best2 = 1 + np.argmax(stats2[1:, cv2.CC_STAT_AREA])
    clean = (labels2 == best2).astype(np.uint8) * 255

    # Keep single main connected component (Usagi + attached spinning staff)
    num_l2, labels2, stats2, _ = cv2.connectedComponentsWithStats(clean)
    best2 = 1 + np.argmax(stats2[1:, cv2.CC_STAT_AREA])
    clean = (labels2 == best2).astype(np.uint8) * 255

    return smooth_crop_and_pad(rgb, clean)


def prepare_backgrounds():
    if os.path.exists(ARENA_SRC):
        arena = Image.open(ARENA_SRC).convert("RGB").resize((1280, 720), Image.Resampling.LANCZOS)
        # Slightly darken & enrich contrast so bright elemental projectiles pop vividly
        arena_game = ImageEnhance.Brightness(arena).enhance(0.78)
        arena_game = ImageEnhance.Contrast(arena_game).enhance(1.08)
        arena_game.save(os.path.join(OUT_DIR, "arena_bg.png"))

        # Create a dreamy blurred twilight version with a deep indigo vignette for menu/UI screens
        menu_bg = arena.filter(ImageFilter.GaussianBlur(radius=6))
        arr = np.array(menu_bg, dtype=np.float32)
        yy, xx = np.mgrid[0:720, 0:1280]
        dist = np.sqrt(((xx - 640.0) / 640.0) ** 2 + ((yy - 340.0) / 420.0) ** 2)
        vignette = np.clip(1.0 - 0.55 * (dist ** 1.4), 0.28, 0.85)[:, :, None]
        # Tint gently toward deep midnight-blue/teal
        tint = np.array([0.62, 0.74, 0.95], dtype=np.float32)[None, None, :]
        menu_arr = np.clip(arr * vignette * tint, 0, 255).astype(np.uint8)
        Image.fromarray(menu_arr).save(os.path.join(OUT_DIR, "menu_bg.png"))
        print("Saved arena_bg.png and menu_bg.png (1280x720)")


def main():
    extractors = [
        ("char_chiikawa.png", extract_chiikawa),
        ("char_hachiware.png", extract_hachiware),
        ("char_usagi.png", extract_usagi),
        ("char_momonga.png", extract_momonga),
    ]
    sprites = []
    for path, (name, fn) in zip(UPLOADS, extractors):
        rgb = np.array(Image.open(path).convert("RGB"))
        rgba = fn(rgb)
        out_path = os.path.join(OUT_DIR, name)
        Image.fromarray(rgba).save(out_path)
        sprites.append(rgba)
        print("Saved:", out_path, rgba.shape)

    prepare_backgrounds()

    sheet = np.zeros((280, 280 * 4, 3), dtype=np.uint8)
    sheet[:, :] = [20, 28, 42]
    for i, sp in enumerate(sprites):
        ox = i * 280 + 12
        oy = 12
        a = sp[:, :, 3:4].astype(np.float32) / 255.0
        bg = sheet[oy:oy + 256, ox:ox + 256].astype(np.float32)
        sheet[oy:oy + 256, ox:ox + 256] = (sp[:, :, :3] * a + bg * (1.0 - a)).astype(np.uint8)

    preview_path = "/Users/vixuscheng/.gemini/antigravity/brain/2f539e05-e0c4-4017-b8f8-b73108d3258d/scratch/sprites_preview_v2.png"
    Image.fromarray(sheet).save(preview_path)
    print("Preview:", preview_path)


if __name__ == "__main__":
    main()
