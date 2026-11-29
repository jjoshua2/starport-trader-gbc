# Chromatic cartridge verification

**Hardware result pending.** Record the checks below on the target handheld and writable cartridge before tagging a hardware-verified release.

| Record | Result |
| --- | --- |
| ROM filename, source commit, build run and SHA-256 | |
| Chromatic model and firmware | |
| Flash cartridge model, programmer and firmware | |
| Save origin and version, if testing an upgrade | |
| Tester and date | |

Use a cartridge and programmer that support the build’s MBC5 mapper, 256 KiB ROM and 8 KiB battery-backed SRAM. Follow the cartridge maker’s programming instructions and back up existing SRAM before replacing either the ROM or a saved career. Keep the checked ROM and a copy of its SRAM together.

| Check | Pass condition | Result |
| --- | --- | --- |
| Cold boot | The title art and animation display. Title SELECT opens commander setup, Down opens rankings, and B toggles audible sound. | |
| Start and trade | Allocate commander points and start a career. Buy water, confirm that the credits and cargo change, then sell it through the market’s Sell tab. | |
| Port save | Record current system, credits, day, fuel and cargo. Press START at the spaceport, wait for the screen to settle, then turn the handheld off and back on. Continue restores the recorded values. | |
| Warp | Confirm a reachable route. Observe the planetary approach, skip it with A or B on another trip, and verify the destination and fuel. | |
| Encounter save | Start a combat round. Record the opponent and both hull values. Save without finishing combat, then power cycle. Continue restores the same contact and hull values. | |
| Services | Open Bank → Coverage with Right and install a pod, then enable the policy. Save and power cycle. Verify that both services persist and a completed warp increases Fees paid. | |
| Legacy crew | With a separate v7 expanded-preview SRAM backup containing an active contract, open Shipyard → Crew. Check the active role, skill and wages. Dismiss the legacy crew member, then power cycle and verify the contract is gone. | |
| Pod recovery | Lose the hull of a ship with a pod fitted. Verify that the career continues with a replacement hull and that the pod, policy, cargo and equipment are removed. | |
| Career save | Confirm retirement on a disposable career, record the score, then power cycle. The title offers **A: LAST RESULT**. Open it and verify the ending and score, then check that the rankings show the score once. | |
| Archived settlement | With a separate v7 expanded-preview SRAM backup containing a completed charter, select **A: LAST RESULT** and verify that the archived result, balance and ranking survive a cold boot. | |
| Replace career | Start a new career with a saved one present. Cancel the first confirmation, then confirm on a second attempt. Power cycle and verify the new career and the prior rankings. | |
| Upgrade | On a backed-up older career supported by the candidate, program the candidate ROM while preserving the SRAM. Continue, save and power cycle. Verify that the migrated career and any pre-existing rankings remain available. The v9 preview loads v5–v8. | |

For a campaign preview with Dock Services, include the following checks.

| Check | Pass condition | Result |
| --- | --- | --- |
| Contract state | At the spaceport press SELECT then A for Dock Services, open Contracts and accept Relay Survey. Save and power cycle. Verify the contract status and destination before and after reboot. Complete the survey, return to the issuing port and check that the Fuel Compactor stays fitted after another cold boot. | |
| Special contact | During Cold Courier, open the Morning Tern contact. Save and power cycle before recovering the recorder. Continue to the same contact, recover the recorder, and verify the contract is ready to report. | |
| Crew and beacon | Hire a named crew member from a hull with a berth. Register the current port in Nav Beacon, fly away, then save and power cycle. Check crew, beacon destination and balance, jump back, and verify the beacon was used and the new arrival appears in Port News. | |
| Flight settings | At the title, mute sound. Open Flight Controls and enable reduced motion and disable music. Power cycle. The title stays static and muted, and Flight Controls shows both choices. | |

Link the recorded result from the release issue. Include the failing step, observed behavior and affected ROM or SRAM if a check fails.

## Independent emulator smoke test

The SameBoy test uses a CGB-E model and an independent engine from the PyBoy CI tests. It boots a ROM in CGB mode, uses the controller to start a career and buy Water, exports 8 KiB of battery RAM and boots a fresh instance with only those bytes. The exact port screen must match after Continue. The programmer, power cycle and cartridge checks above still require the handheld.

Build the SameBoy v1.0.3 core and extract `cgb_boot.bin` from its Windows SDL release archive. Run these commands from the Starport Trader checkout with paths to the SameBoy source, boot ROM and candidate ROM. [SameBoy v1.0.3 release](https://github.com/LIJI32/SameBoy/releases/tag/v1.0.3)

```sh
make -C "$sameboy_src" lib CC=cc
mkdir -p build
cc -std=c11 -O2 -Wall -Wextra -Werror -I"$sameboy_src/Core" \
  scripts/emulator_sameboy_test.c "$sameboy_src/build/lib/libsameboy.a" \
  -lm -o build/emulator-sameboy-test
build/emulator-sameboy-test "$candidate_rom" "$cgb_boot_rom"
```
