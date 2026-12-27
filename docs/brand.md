# TIGA Brand

Parked here until the brand is settled. It will grow to hold colours, fonts, logo and voice assets. Reasoning for these choices is in [`design.md`](design.md). **All values are drafts to confirm.**

## Colour

Two palettes. Dark is the default on the watch and in the app. Light is for print, reports and the website.

| Role | Dark | Light |
|---|---|---|
| Background | `#0A0A0A` | `#F1EFE8` |
| Surface (cards) | `#151515` | `#FFFFFF` |
| Text | `#F5F5F0` | `#1A1A1A` |
| Muted text | `#888888` | `#6B6B66` |
| Accent (all is well, primary action) | `#4ADE80` | `#15803D` |
| Warning | `#FB923C` | `#C2410C` |
| Danger (true emergencies only) | `#EF4444` | `#B91C1C` |

The light accent is darker than the dark one so text stays readable on cream. Check contrast before use: aim for 4.5:1 for text.

## Type
App text: the system font stack, as in the April app versions (v01-v04):
`-apple-system, BlinkMacSystemFont, "SF Pro Text", "Segoe UI", Roboto, system-ui, sans-serif`.
Wordmark: Söhne or Inter (to confirm).

**Weights - three only.** Keep the type light and calm; size and colour carry emphasis, not weight.
- **400 Regular**: body text, notes, metadata.
- **500 Medium**: labels, tabs, chips, list titles, secondary controls.
- **600 Semibold**: headings, primary buttons, at-a-glance numbers, SOS.

Never use 700/800, and never use intermediate weights such as 650: Segoe UI on Windows has no 650, so the browser renders it as full Bold and the whole app looks fat.

**Sizes - two base sizes, one rem scale.** Regular mode sets the root to **16 px**; large mode sets the root to **20 px**, so every size below grows with it. These numbers are the v07 app scale (confirmed Dec 2026).

| Element | Weight | Regular (16 px base) | Large (20 px base) |
|---|---|---|---|
| Page title (h1) | 600 | 1.6 rem (26 px) | 1.6 rem (32 px) |
| Card heading (h2) | 600 | 1.1 rem (18 px) | 1.1 rem (22 px) |
| Sub-heading (h3) | 600 | 1 rem (16 px) | 1 rem (20 px) |
| Body text | 400 | 1 rem (16 px) | 1 rem (20 px) |
| At-a-glance numbers (tile value) | 600 | 1.5 rem (24 px) | 1.5 rem (30 px) |
| Big countdown / tap counter | 600 | 2.4 rem (38 px) | 2.4 rem (48 px) |
| Labels, tabs, chips, list titles | 500 | 0.72-0.82 rem (12-13 px) | 0.72-0.82 rem (14-16 px) |
| Small meta, captions | 400 | 0.75-0.82 rem (12-13 px) | 0.75-0.82 rem (15-16 px) |
| Uppercase section labels | 500 | 0.72 rem (12 px) | 0.72 rem (14 px) |

Line height 1.25 for headings, 1.5 for body. Letter-spacing tight (-0.01 em) on the page title only; 0.04 em on small uppercase labels; normal elsewhere. Nothing below 0.72 rem (about 12 px in regular mode). Size and colour carry emphasis, never weight above 600.

## Logo
Not made yet.
