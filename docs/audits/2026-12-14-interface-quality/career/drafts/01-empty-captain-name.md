# Explain or disable Accept for an empty custom captain name

**Type:** usability bug. **Suggested priority:** normal/minor. Reproduced in ordinary and integrated shipping ROMs whose production sources match main `0cf671be0039e02a9bec41dffc7ac3752ef7e2e0`.

## Problem and reproduction

From an empty selected slot, open Career Menu → Select: Commander → Select: Name → Select: Custom. Use Left/Right to visit each name cell and Up/Down to change all 20 cells to spaces. The footer still advertises the circular **A Accept** action. Press A: the entire native image is unchanged, the editor remains open, and no validation message explains the refusal. Entering one `A` immediately makes acceptance work. All four SRAM banks remain unchanged throughout the rejected attempt and editor navigation.

This is a missing explanation, not an invalid name reaching a save. Duplicate names already get a visible `NAME ALREADY USED` message.

## Evidence

- Native before/after: `opening/ordinary-empty-before-a.png`, `opening/ordinary-empty-after-a.png`; corresponding integrated files reproduce the same behavior.
- Native comparison: `comparisons/blank-name-native.png`.
- Exact nearest-neighbor 2× comparison: `comparisons/blank-name-2x.png`.
- Controller log/sequence and state assertion: `opening/summary.json`, `opening.log`, `audit_capture.py opening`.
- Source: `src/captain_name_ui.c:94–102` short-circuits a failed `st_career_copy_name(candidate,draft)` without setting feedback; `:157–167` always renders Accept for custom mode.

## Acceptance criteria

- A blank/all-space draft visibly states that a name is required, or removes/disables the offered Accept action with a clear explanation.
- One valid non-space character restores the usable Accept action. Preserve the existing valid-name rules, trimming, 20-character limit, generated picker, duplicate-name rejection, and name uniqueness across retained records.
- B retains its current cancel behavior; pressing A on an invalid draft must not write SRAM, change the retained commander name, or leave stale duplicate/required-name feedback after editing.
- Verify ordinary, integrated double-speed, and integrated loading-only ROMs with actual controller input and native 160×144 captures. Keep the current title/registry art, footer ownership, and partial editor update behavior.

All evidence paths are relative to the audit evidence root `build/quality-career/` in `starport-navigation-controls`.
