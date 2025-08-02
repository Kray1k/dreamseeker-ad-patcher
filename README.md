# Dreamseeker Ad Patcher

**Dreamseeker Ad Patcher** is a Windows command-line tool designed to patch the `dreamseeker.exe` client (BYOND 516+) to reduce the advertisement waiting time. It automatically detects the client's version and modifies the corresponding section of the binary, minimizing the ad delay.

## Features

- **Automatic detection** of `dreamseeker.exe` version.
- **Targeted patching** for supported versions via an offset table.
- **Experimental "patch-all" mode:** searches and patches all ad-delay code patterns (using the Boyer-Moore-Horspool algorithm).
- **Backup creation** before mass patching.
- **File authenticity check:** ensures you are patching the real `dreamseeker.exe`.

## Usage

1. **Copy** the patcher into the same folder as your `dreamseeker.exe`.
2. **Run** the patcher.
3. **Follow the on-screen prompts**:
    - The tool will auto-detect the `dreamseeker.exe` version and attempt to patch it directly.
    - If your version is newer or not explicitly supported, you will be prompted to try patching using the newest known offset.
    - If that fails, you'll be offered a mass-patch mode, which tries to patch all occurrences (use with caution!).

**Note:** In multi-patch mode, a backup `dreamseeker.exe.bak` will be created in the same folder.

## Supported Versions

- **BYOND Dreamseeker**: 516.1649 through 516.1666
- Newer versions *may* be patched using the last known working offset.
- If the ad code changes in future client updates, you will need to update the patch tables in the source.
- Versions older than 516 unsupported.

## Building

**Requirements:**  
- WinAPI
- C compiler (MSVC, MinGW, etc.)

**Build example:**

```bash
g++ dreamseeker_ad_patcher.c -Os -flto -ffunction-sections -fdata-sections -Wl,--gc-sections -s -static -lversion -o dreamseeker_ad_patcher.exe
```
