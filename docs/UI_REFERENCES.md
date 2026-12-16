# Mobile sports UI reference patterns

Research source: [Game UI Database](https://www.gameuidatabase.com/), using its browsed screen taxonomy and index pages. The database is copyrighted material owned by the respective game makers; this is an interaction-pattern study only. No screenshots/art are copied. The 20 rows below are explicit screen-pattern references/categories, not claims that 20 named football games/screenshots were opened. Category URLs are query links into the reference index.

| # | Reference category | Source link | Homti Foot application |
|---:|---|---|---|
| 1 | Gameplay HUD | [All Gameplay & HUDs](https://www.gameuidatabase.com/index.php?set=1&scrn=904) | Reserve field area; keep essential score/time visible. |
| 2 | Buttons & Controls | [Controls screens](https://www.gameuidatabase.com/index.php?set=1&scrn=907) | Large, color-coded thumb controls with strong pressed feedback. |
| 3 | Mobile-platform filter | [Mobile screen index](https://www.gameuidatabase.com/index.php?set=1&scrn=904&plat=2) | Prioritize portrait-safe sizing and landscape match HUD behavior. |
| 4 | Title screen | [Title screens](https://www.gameuidatabase.com/index.php?set=1&scrn=1) | Clear identity and one primary play action. |
| 5 | Main menu | [Main menu screens](https://www.gameuidatabase.com/index.php?set=1&scrn=901) | Keep secondary destinations grouped below Play. |
| 6 | Mode select | [Mode & screen select](https://www.gameuidatabase.com/index.php?set=1&scrn=2) | Separate Quick Match from progression and challenges. |
| 7 | Game difficulty | [Difficulty screens](https://www.gameuidatabase.com/index.php?set=1&scrn=4) | Human-readable Easy/Normal/Hard choices. |
| 8 | Settings menu | [Settings](https://www.gameuidatabase.com/index.php?set=1&scrn=26) | Categorize graphics, controls, audio, language and access. |
| 9 | Display options | [Display settings](https://www.gameuidatabase.com/index.php?set=1&scrn=28) | Quality tier and resolution scaling in one place. |
| 10 | Audio options | [Audio settings](https://www.gameuidatabase.com/index.php?set=1&scrn=29) | Independent ambience, voice, music and effect levels. |
| 11 | UI/accessibility options | [Accessibility settings](https://www.gameuidatabase.com/index.php?set=1&scrn=30) | Text scale, reduced motion and color-blind cues. |
| 12 | Language selection | [Language settings](https://www.gameuidatabase.com/index.php?set=1&scrn=27) | Explicit Arabic/French/English choice and RTL preview. |
| 13 | Guided tutorial | [Tutorial screens](https://www.gameuidatabase.com/index.php?set=1&scrn=152) | One short instruction at a time, in context. |
| 14 | Level/stage select | [Stage select](https://www.gameuidatabase.com/index.php?set=1&scrn=42) | Street cards with readable location mood and unlock state. |
| 15 | World map | [World map screens](https://www.gameuidatabase.com/index.php?set=1&scrn=6) | Career neighborhood nodes and a clear current objective. |
| 16 | Custom game rules | [Custom rules](https://www.gameuidatabase.com/index.php?set=1&scrn=45) | Compact toggles for house rules, not dense forms. |
| 17 | Pause overlay | [Pause screens](https://www.gameuidatabase.com/index.php?set=1&scrn=44) | Resume is dominant; restart/settings are secondary. |
| 18 | Results screen | [Results](https://www.gameuidatabase.com/index.php?set=1&scrn=53) | Score first, then MVP and 2–3 useful stats. |
| 19 | Rewards/experience | [Rewards](https://www.gameuidatabase.com/index.php?set=1&scrn=54) | Brief reward reveal, then rematch without friction. |
| 20 | Post-game menu | [Post-game menu](https://www.gameuidatabase.com/index.php?set=1&scrn=48) | Rematch, next match and menu actions are distinct. |

## HUD sketch rules derived from these patterns

- Keep match HUD beneath 18% of the landscape screen; use safe-area insets.
- Score/time at top center, pause separated at left, controls at bottom-right, movement at bottom-left.
- Use shapes and icons plus color so team/action meaning is not color-only.
- Touch target should be at least 48 CSS px; large actions should be nearer the right thumb.
- Use motion to confirm actions, not to delay them. Result and goal transitions must be skippable/reduced-motion aware.
