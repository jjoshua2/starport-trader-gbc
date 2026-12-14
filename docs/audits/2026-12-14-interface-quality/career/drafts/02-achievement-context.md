# Distinguish the profile-only achievement view from an absent career

**Type:** misleading status message. **Suggested priority:** normal/minor. Integrated shipping ROM; main `0cf671be0039e02a9bec41dffc7ac3752ef7e2e0` production sources.

## Problem and reproduction

The selected slot has a genuinely created and saved active career. Career Menu displays its captain and **A Continue**. Open Down: Records → Select: Achievements → Exploration → Explorer. Its detail says **Current career / No active career**. Resume that same saved career, then open Commander Career → Left: Achievements → Exploration → Explorer. The detail correctly shows **Current career / 1/30**. The saved game has not changed between these views; the audit verified all four SRAM banks were identical.

The reader intentionally exposes only profile information from Records and current-career values from the live Career page. That inexpensive, read-only policy is reasonable. The text currently presents missing view context as a fact that no active career exists.

## Evidence

- `achievements/context-active-career-menu.png`: active saved captain and A Continue.
- `achievements/context-title-explorer.png`: misleading No active career message.
- `achievements/context-career-explorer.png`: same captain's actual 1/30 progress after Continue.
- `comparisons/achievement-context-native.png` and `comparisons/achievement-context-2x.png`.
- `achievement-context.log`; reproducible with `audit_capture.py achievement_context` after the existing production browser/trade fixture run.
- Source: `src/achievement_live.c:299–318` clears current-career context when building a profile-only view; `src/achievement_ui.c:95–107` renders No active career for that context. `src/achievement_browser_gb.c:11–15` captures the view once when opening.
- The existing context distinction is documented in `docs/ACHIEVEMENT_LAB.md:286`.

## Acceptance criteria

- A resumable selected career must not be described as absent solely because the browser was opened from Records. Use clear context text such as Resume for progress or View from Career, or another equally accurate formulation.
- Preserve genuine empty/completed-profile semantics, earned/hidden states, lifetime progress, eligibility messaging, and the selected player's isolation. Cover both numeric current-career goals and whole-career eligibility details that currently use this message.
- Preserve the current profile-only loading policy unless separately justified; a wording fix does not require automatically loading gameplay, changing progress, acknowledging awards, writing SRAM, or adding a new screen/button.
- Native checks should compare Records and live Career entry for the same active slot, plus an empty slot and a completed career; assert all-bank passive navigation remains unchanged and Back returns to the correct caller.

Evidence paths are relative to `build/quality-career/` in `starport-navigation-controls`.
