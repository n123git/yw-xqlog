# yw-xqlog

[![Release](https://img.shields.io/github/v/release/n123git/yw-xqlog)](../../releases)
[![License: MIT](https://img.shields.io/github/license/n123git/yw-xqlog)](LICENSE.md)
[![C++23](https://img.shields.io/badge/C%2B%2B-C%2B%2B23-blue)](https://en.cppreference.com/w/cpp/23)
[![Downloads](https://img.shields.io/github/downloads/n123git/yw-xqlog/total)](../../releases)
[![Issues](https://img.shields.io/github/issues/n123git/yw-xqlog)](../../issues)

A set of `code.ips` patches restoring DebugPrint functionality (XQ instruction 500) for supported Yo-kai Watch games, along with `yw-xqlog`, an optional tool for more accurate viewing on emulator.
You can use any of the patches by themselves, but I recommend `yw-xqlog` for reading the output if you're using an emulator. 

> [!TIP]
> The game's Japanese text is often written in such a way that rubbish will be shown instead without `yw-xqlog` (encoded as CP932).
> `yw-xqlog` automatically detects and handles this for you.

## Supported games

| Game                             | Region / version    | TitleID            | Patch                              |
| -------------------------------- | ------------------- | ------------------ | ---------------------------------- |
| Yo-kai Watch 2: Psychic Specters | EUR                 | `00040000001B2900` | `patches/yw2-ps-eur/code.ips`      |
| Yo-kai Watch 2: Psychic Specters | NA                  | `00040000001B2700` | `patches/yw2-ps-na/code.ips`       |
| Yo-kai Watch 3                   | EUR (English, v1.0) | `00040000001D6800` | `patches/yw3-eur-en-v1.0/code.ips` |
| Yo-kai Watch 3                   | NA (v1.0)           | `00040000001D6700` | `patches/yw3-na-v1.0/code.ips`     |

> [!IMPORTANT]
> Make sure your game, region, language and version match the patch you choose. In particular, the Yo-kai Watch 3 patches are for v1.0 only, and the EUR patch is for the English version (`00040000001D6800`) only. Other EUR languages have different TitleIDs.

## Requirements

- A copy of one of the supported games and versions listed above.
- On a 3DS: Luma3DS with game patching enabled (and NTR CFW for debugging, otherwise you won't be able to see the logs).
- On an emulator: nothing.
- To run `yw-xqlog`: you must be running either Windows (x64/x86), or Linux x64. Prebuilt binaries are attached to releases, or you can build from source.

> [!NOTE]
> Citra *is* supported, and should work in theory, though I have not tested it. Citra is outdated - you should ideally be using Azahar anyway.

## Application

### On 3DS (Luma3DS)

1. Copy the `code.ips` from the matching patch folder to your SD card as:
   ```path
   sdmc:/luma/titles/<TitleID>/code.ips
   ```
   For example, for Yo-kai Watch 2: Psychic Specters (EUR), use:
   ```path
   sdmc:/luma/titles/00040000001B2900/code.ips
   ```

2. Hold SELECT while turning on your 3DS to open the Luma3DS configuration, enable Enable game patching, and save.
3. Open the game.

> [!NOTE]
> On 3DS, you'll need to setup a debugger, I will write a guide on how to do this at a later date.

### On emulator (Azahar/AzaharPlus)

1. Find the emulator's user folder. On PC, click File > Open Azahar Folder. <!-- TODO: cover mobile -->
2. Copy the `code.ips` from the matching patch folder into:
   ```text
   <USER>/load/mods/<TitleID>/code.ips
   ```
   Use the TitleID from the table above.
   Note: if `<USER>/load/mods/<TitleID>/exefs/code.ips` already exists, Azahar loads that file instead of the one above and ignores the outside copy. Merge the patches into a single `exefs/code.ips`, or temporarily remove the existing one while using this mod.
3. Enable log output if not already enabled (see the next section for a guide on how to do this).
4. Restart the game (if open).
5. Run `yw-xqlog`, if you wish to use it.

> [!IMPORTANT]
> If it doesn't work, make *sure* your game, region, language, version and TitleID match the patch you chose. You can check the TitleID against the table above.

### Enable log output

In your emulator of choice, open Emulation > Configure... > Debug:

- Add `Debug.Emulated:Debug` to the Global Log Filter input.
  - For example, it may look like this after: `*:Info Debug.Emulated:Debug`.
- Optionally, enable Flush log output on every message. You don't strictly *need* to for it to work but if you don't the logs will be heavily delayed.

Furthermore, if `yw-xqlog` can't find your log folder, you may manually provide it with your user folder or log file through your terminal (though this shouldn't occur in practice):

On Windows, this may look like:
```powershell
.\yw-xqlog.exe "C:\path\to\azahar_log.txt"
.\yw-xqlog.exe "C:\Users\you\AppData\Roaming\AzaharPlus"
.\yw-xqlog.exe "C:\Users\you\AppData\Roaming\AzaharPlus\log"
```

Or like so on Linux:
```bash
./yw-xqlog /path/to/azahar_log.txt
./yw-xqlog ~/.local/share/azahar-emu
./yw-xqlog ~/.local/share/azahar-emu/log
```

#### Without yw-xqlog

You still need the matching patch and the emulator settings above, but you can open the emulator log directly.
In Azahar, access this through Emulation > Configure... > Debug > Show Log output in Console. Then, click Open Log Location in the same panel.

Ensure you ignore any lines which don't have `XQ500` in them.
However, as stated earlier, the game's Japanese text is often written in such a way that rubbish will be shown instead without `yw-xqlog`, so this method isn't recommended.

## Building from source

You need CMake 3.20+ and a C++23 compiler. On non-Windows systems, iconv with CP932 support is also required (though note that glibc should provide it!).

### Windows x64/x86 (MSVC)

```bash
cmake -S . -B build/win-x64 -G "Visual Studio 17 2022" -A x64
cmake --build build/win-x64 --config Release

cmake -S . -B build/win-x86 -G "Visual Studio 17 2022" -A Win32
cmake --build build/win-x86 --config Release
```

The binaries are written to `build/win-x64/Release/yw-xqlog.exe` and `build/win-x86/Release/yw-xqlog.exe`.

### Linux x64

```bash
cmake -S . -B build/linux-x64 -DCMAKE_BUILD_TYPE=Release
cmake --build build/linux-x64
```

The binary is written to `build/linux-x64/yw-xqlog`.

## Q/A & Roadmap
- Will you add support for other games, and localisations? More games and localisations are planned, yes.
- Can this work with other mods, and patches? Usually, yes, that's why I opted for these `code.ips` patches, rather than a plugin.
- Will you add macOS support to `yw-xqlog`? Unless someone asks for it specifically, no, if you don't have one it is really annoying to develop and test them.
- Will you restore CExpression DebugPrint? Yes, I plan to.
- Will you restore any other debug features? That is not the intended scope of this project, although, if you have any in particular, feel free to make an Issue describing it! No guarantees though - I *am* really lazy!
- Will you add Windows ARM, Linux x86 or Linux ARM support? Unless someone asks for it specifically, no.
- Can I suggest a feature request? Absolutely! Make an Issue on this repository describing your feature request. No guarantees though - I *am* really lazy :p

## Contributing

Issues and pull requests are welcome.

> [!NOTE]
> If AI is used to assist any contributions, please disclose usage.
> Alternatively, you can create an Issue describing the bug or feature request without disclosure, as long as there is no submitted code or content that will directly make its way into the project.
> For example, helping write a feature suggestion, or translate text if you do not speak English is perfectly fine, and needs no disclosure.
> Although, please review any AI-generated text for accuracy before submitting if possible.

## License

This project is MIT licensed. Future versions of this project will *never* become copyleft or closed source, though they may be relicensed to public domain. Forks may do anything the MIT license permits. See `LICENSE.md`.
