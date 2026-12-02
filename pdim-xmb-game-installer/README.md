# PDIM XMB GAME INSTALLER 0.5B — native HTTPS cover to USB (test)

**Experimental branch:** `feature/xmb-v05b-usb-https-cover-worker`. **R2** launches a separate verified-time wolfSSL worker to fetch one selected Game ID cover from pinned HTTPS sources into `mass0:/PDIM_XMB/ART/` using FAT exclusive create, `.PART` readback and rename. The installer remains independent of the network stack.

**APA read-only first:** X and TRIANGLE are disabled in the initial test. R2 can write a new **USB PNG only**. Never overwrite an existing cover or modify the DVR ISO, `PP.DVRISO`, or an XMB shortcut. R1 still reads game metadata from USB cache; direct HTTPS metadata transfer is **not yet implemented**.

**Guide (Polish):** [Native HTTPS v0.5B DESR test](docs/TEST_V05B_USB_HTTPS_PL.md). Hardware-verified 0.4 and 0.5A USB-first remain unchanged.

---

# PDIM XMB GAME INSTALLER 0.5A — USB FIRST (experimental)

The standalone ELF, game metadata, 140x200 PNG covers and Game ID indexes can all live under `mass0:/PDIM_XMB/` on one FAT32 USB device. Existing USB Manager 1.2 files under `mass0:/DESR_DVR/` are supported as fallback. No metadata or artwork needs to be copied into `PP.DVRISO`.

**Important:** GAME ISOs stay in the Sony DVR area and game launchers still reference shared Neutrino modules on the existing `PP.DVRISO`; **do not remove** that partition. Only the creation of a new `PP.<GAMEID>` shortcut and its XMB registration write to APA/PFS, with the established confirmations. The 0.4 hardware-verified baseline is unchanged.

**First hardware test:** use the `USB_READ_ONLY` ELF, not the experimental write beta. See [USB-first setup and test guide (Polish)](docs/USB_FIRST_V05A_TEST_PL.md). Native HTTPS downloading of game data/art directly on the DESR is a future 0.5B milestone, not implemented in this 0.5A experiment.

---

## Earlier 0.5A PFS cache documentation (historical)
# PDIM XMB GAME INSTALLER 0.5A — ONLINE METADATA (M1 TEST)

**Development only — branch `feature/xmb-v05-online-metadata-m1`.** The experimental PC helper fetches a PSXDatacenter record via HTTPS by Game ID and writes a strict `PDIM_META_V1` cache file. Copy it to `PP.DVRISO/GAME_DATA/` and use **R1** in the standalone installer to inspect it **read-only**. The previously tested XMB installation and boot chain from 0.4 has not been changed.

**Not yet implemented:** native PSX HTTPS download of metadata or missing covers, automatic XMB `res/info.sys` upgrades, and a 0.5 hardware test. Neither 0.5A build should be considered an official release. Use the `READ_ONLY` ELF for the first hardware test; the `WRITE_BETA` artifact is not intended for initial testing.

See [0.5A setup and hardware test (Polish)](docs/TEST_V05A_METADATA_PL.md), [0.5 roadmap](docs/ROADMAP_V05_GAME_METADATA_PL.md), and [0.4 hardware PASS (three games)](docs/TEST_V04_NEW_SHORTCUT_PL.md).

---

## Preserved 0.4 reference documentation
# PDIM XMB GAME INSTALLER 0.4 BETA — guarded per-game XMB shortcut installer

**Development branch:** `feature/xmb-v04-safe-test-v05-metadata-plan`. GitHub Actions compiles separate `READ_ONLY` (`SAFE_RO=1`) and `WRITE_BETA` (`SAFE_RO=0`) ELFs. **Hardware PASS on Sony PSX DESR-7000 (December 2, 2026): BLACK, Killzone, and Cold Fear (3/3) passed SQUARE before/after installation, appear in XMB, and boot successfully from their XMB shortcuts.** KELF reconstruction was previously hardware-tested as PASS. The backup requirement for any *new* APA write remains in force. [Test evidence and limits](docs/TEST_V04_NEW_SHORTCUT_PL.md).

**Hardware baseline:** installer **0.1 HARDWARE PASS** on Sony PSX DESR-7000. The user successfully installed and launched **Killzone** from XMB. The earlier manual ICO XMB shortcut also worked.

**Version 0.3 is a separate untested multi-method scanner build.** Test its read-only menu/SQUARE preflight before using its X or TRIANGLE write actions. Never use either write action without a full, verified, recoverable sector-level HDD backup.

**Baseline kept intact:** [v0.1 code](https://github.com/adamix95-lab/PSX_DVR_ISO_MANAGER/tree/feature/xmb-game-shortcuts/pdim-xmb-game-installer). [Official PDIM 1.2](https://github.com/adamix95-lab/PSX_DVR_ISO_MANAGER/releases/tag/1.2) is unchanged.

Builds a **separate PlayStation 2 ELF**. It scans `dvr_pfs0:/ISO/` with the already tested DESR drivers, reads game IDs and downloaded PNG covers from the existing `PP.DVRISO/COVERS.IDX` and `PP.DVRISO/ART/`, and proposes a **new** `PP.<GAMEID>` partition (for example `PP.SCUS97402`) for each recognized title. The visible XMB title remains the game name. Existing `PP.<TITLE>-<GAMEID>` shortcuts are never renamed or overwritten.

### What is reused

- IOP reset, PSDVR module order, BDM/USB/PAD timeout and two-stage confirmation from the tested [PDIM HDD 1.2 installer](../pdim-hdd-v1.2-installer/).
- Existing HDD 1.2 `BOOT.ELF` (OSDMenu) and signed `EXECUTE.ELF` (XMB KELF) embedded into this installer during CI.
- Shared `PP.DVRISO` Neutrino FIX95 and `config/modules` **read-only**.
- `PSXCOV1` cover index and PNG images already downloaded by PDIM 1.2 HTTPS, converted on-console to PNG8 XMB jackets in 140x200 and 74x108 sizes.
- `pdim12_ppaa_plan` for the three 512-byte PPAA attribute sectors. Each selected game's partition must be new and matched by immutable identity before PPAA writes.

### Stage 0.4 BETA: write-enabled only after verified 0.4 RO KELF test

Sony PSX DESR hardware confirmed `KELF ZCHECK: PASS` and `KELF DECODE INIT=60A08352 NOW=60A08352 PASS` on 0.4 RO. The new WRITE BETA is a separate build, allowing X (create a new partition) and TRIANGLE (register XMB) after independent two-stage L1+R1+X confirmations. The KELF source must pass pinned CRC `60A08352` before SQUARE preflight, before APA creation, before writing `EXECUTE.ELF`, and immediately before XMB header writes. The target must still be absent at the moment of APA creation.

**Only perform further APA-write hardware testing after a verified sector-by-sector backup of the Sony PSX HDD**. The new 0.4 short-named Killzone shortcut, BLACK and Cold Fear were confirmed booting from XMB. The next separate development milestone is 0.5 metadata and cover retrieval; do not introduce experimental network code into the hardware-verified 0.4 baseline.

### Stage 0.4: protected KELF loading and fail-closed checks

**Hardware finding:** The 0.3.4 ELF stored the correct signed 2,026,464-byte original KELF on disk, but its writable .data reference differed in EE RAM already at main entry (CRC `85E7163A` instead of pinned `60A08352`). The existing Killzone shortcut still boots.

**Fix:** build-time zlib compression stores approximately 190 KiB in CONST `.rodata`. Only after IOP/controller initialization does the installer decompress it to a new `.bss` buffer and verify exact original size and CRC. This is the original signed KELF, not a modified or re-signed executable.

Before **ANY APA partition creation, PFS KELF copy, or XMB header registration**, the loader verifies the compressed source and decoded runtime buffer. Invalid source returns `FAIL -69` and blocks all writes. Existing shortcuts are never overwritten. Legacy 0.1 XMB shortcuts may still fail an exact-pinned comparison even when games launch; do not reinstall them solely for that reason.

**Hardware result:** the compressed-KELF `ZCHECK` and `DECODE` path has **PASS on the physical DESR-7000** (INIT and NOW CRC `60A08352`). The **new-shortcut write/APA workflow has NOT yet passed its own hardware test**. For this stage CI provides separate read-only and guarded-write ELFs; use the write build only with a full, verified, recoverable sector-level HDD image backup. The old working Killzone shortcut remains unchanged. See [v0.4 hardware test steps](docs/TEST_V04_NEW_SHORTCUT_PL.md) and [v0.5 metadata/cover roadmap](docs/ROADMAP_V05_GAME_METADATA_PL.md).

### Stage 0.3.2: detailed, read-only EXECUTE.ELF integrity

Physical Killzone observation: launching from Sony XMB works, but v0.3.1 SQUARE reports `DIAG: EXECUTE.ELF MISSING/DIFFERENT`. This proves an exact-byte fingerprint mismatch or unreadability, **not** that the installed KELF is broken.

The updated SQUARE-only diagnostic differentiates directory enumeration errors, a genuinely missing file, file open/read errors, size mismatches, and CRC-32 mismatches. It prints both reference and actual size/CRC, using a bounded 16 MiB read-only scan. A different KELF revision may still be functional. **XMB registration continues to require strict byte-for-byte matching**, and this tool does not validate a KELF cryptographic signature. No automatic replacement, repair, or partition writes are performed by SQUARE.

### Stage 0.3: Sony DVR ISO multi-method scanner

The game library directory is unchanged: `dvr_pfs0:/ISO/` is the Sony DVR `xcontent/ISO` view. The `pfs1:/` mount is **only** the existing `PP.DVRISO` application partition, never the ISO storage.

**Exact Game ID lookup precedence:**
1. `PP.DVRISO/COVERS.IDX`: verified exact ISO filename to Game ID mapping; then confirm local PNG cover exists.
2. If absent, `COVERS.BAK` using the same PSXCOV1 parser.
3. If still absent, `COVER_SCAN.LOG` using the PDIM PSXCOVSCAN1 parser, only for recognized status labels and valid Game IDs.
4. Only when a selected game lacks all cached IDs, **SQUARE** attempts a live ISO scan to recover the ID. This avoids reading hundreds of large ISOs at menu startup.

**Live ISO methods:** standard ISO9660 (2048-byte sectors), raw 2352-byte sectors with +16 Mode1 or +24 Mode2 user-data offsets; parse `SYSTEM.CNF` and its `BOOT2` field, otherwise accept only one unambiguous root executable ID. All validation uses the existing PDIM `cover_index.c` helpers. A failing `fileXioLseek` triggers a fresh open and bounded sequential reads (maximum 8 MiB), including the case where seek *appears* to succeed but data reads fail.

**Read-only SQUARE diagnostics:**
- `PASS (1)`: existing matching shortcut and an ISO Game ID match;
- `PASS (2)`: existing shortcut verified, ISO ID not detectable, uses PDIM index;
- `PASS (3)`: new target, ISO ID not detectable, PNG validated, uses PDIM index;
- `PASS (4)`: existing shortcut verified, DVR random read unsupported, uses PDIM index;
- `PASS (5)`: new target, DVR random read unsupported, uses PDIM index.
- `FAIL -62`: selected ISO **cannot be opened** or an ISO-only Game ID cannot be rechecked.
- `FAIL -63`: a *positively detected different* ISO ID than the saved mapping.

Never invent a Game ID from a human ISO filename or a random PNG filename. An unsupported DVR seek or sector read is **not equivalent to a missing game file**; original v0.1 launched Killzone and many other games with the cached mapping. A game whose ID is recovered only from a live ISO must remain repeatably identifiable before write operations.

### Fix 0.2.1: PDIM COVERS.IDX fallback (Killzone regression)

- Source of each Game ID remains the hardware-proven **`PP.DVRISO/COVERS.IDX`** record matched to the **exact ISO filename**. Cover files are located at `PP.DVRISO/ART/<Game_ID>_COV.png`.
- The additional live ISO scan uses the same `cover_index.c` validators as PDIM: parse `SYSTEM.CNF/BOOT2` when available, otherwise accept a unique root executable ID. It is a **best-effort cross-check**, not a compulsory source of IDs.
- **SQUARE preflight returns PASS (2)** for an existing verified shortcut if the ISO is readable but its boot ID is not detectable. **PASS (3)** for a new, free target with a fully validated source PNG. Both explicitly show `COVERS.IDX FALLBACK`.
- **A positively detected different Game ID remains FAIL (-63)**, and physical I/O failures remain FAIL (-62). No APA write occurs on either failure.
- The previous 0.2 error `-62` for unidentifiable but otherwise readable games such as Killzone was an unintended regression; original 0.1 is untouched and was tested on physical hardware. Version 0.2.1 still requires physical verification before any writes.

### New checks in version 0.2

- Enforce Neutrino FIX95-compatible ISO filenames: maximum 95 ASCII bytes, no traversal (`..`), control characters or `=` which would corrupt the boot argument.
- **Re-read the actual Game ID from the ISO**, preferring its `SYSTEM.CNF/BOOT2` (with the same unique-executable fallback as the 1.2 Manager). Reject if `COVERS.IDX` is stale or mismatched.
- Refuse **ambiguous duplicate partition names**. From 0.4, two ISO files with the same Game ID resolve to the same `PP.<GAMEID>` target and are blocked; old `PP.<TITLE>-<GAMEID>` targets for that serial are also detected and block new creation. The full 128 MiB target must fit below the 137.44 GB LBA28 address ceiling tested on DESR-7000 (not an unrelated 40 GB cap).
- Decode and validate the entire source PNG (140 × 200) **before creating a partition**. Bad artwork never triggers a new APA allocation.
- The exact 1.2 `PP.DVRISO` is mounted **read-only**; existing target partitions are never formatted or overwritten. PPAA writes are checked against the selected target, the original 3 sectors and the immutable per-game marker.

### Stage 0.1 hardware validation

On the physical Sony PSX DESR-7000 **test READ-ONLY scan / SQUARE first** and report the exact displayed game ID and suggested target. The v0.1 create/XMB path was confirmed by the Killzone hardware test; the stricter v0.2 path still needs its own hardware regression test. They require a complete, verified, restorable sector-level HDD backup. XMB Stage 2 on `PP.ICO` was already proven with manual wLE injection; it does NOT guarantee this generic installer.

### Controls

- UP/DOWN, LEFT/RIGHT: select game / page
- SELECT: SYSTEM / ENGLISH mode to bake into a fixed per-game `BOOT.CNF`
- SQUARE: inspect target, no writes
- X: create **new** 128 MiB PFS partition + copy/verify independent OSDMenu, XMB assets, generated CNFs
- TRIANGLE: verify the exact matching partition and assets, then register XMB (three PPAA sectors)
- CIRCLE: exit

Both **X and TRIANGLE** require a two-stage confirmation; hold L1+R1 and press X on the second screen. An existing target partition, any foreign marker or anything other than the exact new `PP.<GAMEID>` name will prevent installation. A pre-existing legacy `PP.<TITLE>-<GAMEID>` target produces `FAIL -68` (no new allocation). The original Sony game ISO, `PP.DVRISO` Neutrino, and the 1.2 release remain untouched.

**Cover prerequisite:** current 0.1 uses already downloaded PNGs. If absent, first use PDIM 1.2 TRIANGLE -> HTTPS to download art. Native HTTPS and PSXDatacenter descriptions/screenshot scraping are **NOT yet integrated in this ELF**.

### Known limits

- The small `res/info.sys` metadata comes from the selected filename and Game ID. Rich PSXDatacenter descriptions/screenshots require a separate network metadata module.
- The 3-3-2 indexed palette conversion may look less faithful than the manually prepared ICO Stage 2 icons.
- No automatic deletion, partition resizing or updating existing shortcuts.
- A failed new partition format/write leaves the created partition intact for manual inspection; no automatic cleanup.
- Each shortcut consumes a separate 128 MiB partition, while ISO remains in the Sony DVR filesystem.
