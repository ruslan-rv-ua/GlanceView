---
updated_date: '2026-12-31T06:10:58Z'
id: decision-6
title: >-
  Large images: screen-size first, full resolution later, reduce above the GPU
  limit
date: '2026-12-30T23:03:06Z'
status: accepted
---
## Context

<!-- SECTION:CONTEXT:BEGIN -->
Direct2D cannot create a bitmap with a side longer than `GetMaximumBitmapSize()` (usually 16384 px, less on old hardware). A 50 MP image takes 200 MB as 32-bit pixels, and keeping both a CPU and a GPU copy doubles that. Decoding at full resolution also delays the first frame.
<!-- SECTION:CONTEXT:END -->

## Decision

<!-- SECTION:DECISION:BEGIN -->
- **Two steps:** first decode to screen size (`IWICBitmapSourceTransform` where the codec supports it, otherwise `IWICBitmapScaler`) and show it; then decode the full resolution in the background for the loupe. If the loupe is used earlier, it shows the screen-size version and sharpens when the full one arrives, without changing geometry.
- The original image size, not the size of the decoded buffer, is the basis for all geometry and for the HUD.
- **Too large for the GPU:** if a side exceeds `GetMaximumBitmapSize()`, reduce the image proportionally with WIC (Fant) to that limit and show `↓` in the HUD.
- **Memory:** release the CPU buffer once it is uploaded to the GPU. Operations that need pixels later (clipboard copy, lost device) decode again.
- Memory limits, such as the one for prefetch, are set in megabytes, not in number of images.
- Later (DRAFT-10): evaluate `ID2D1DeviceContext2::CreateImageSourceFromWic` to show such images at full resolution.
<!-- SECTION:DECISION:END -->

## Consequences

<!-- SECTION:CONSEQUENCES:BEGIN -->
Positive: fast first frame, panoramas and scans open instead of failing, predictable memory use. Negative: two decodes per image; in v0.1 the loupe does not reach real pixels on images above the GPU limit.
<!-- SECTION:CONSEQUENCES:END -->

## Alternatives

<!-- SECTION:ALTERNATIVES:BEGIN -->
Own tiling in v0.1: full resolution for any size, but too much work for the first version. Always decode only at full resolution: simpler, but slow first frame.
<!-- SECTION:ALTERNATIVES:END -->

