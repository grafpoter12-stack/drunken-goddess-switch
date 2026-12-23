# Track B — Static Recompilation Research (`x86-64 -> AArch64`)

## 1. Discipline & Definitions
To avoid conflating techniques (TZ v4.1 §2.B):
- **Static Recompilation (AOT):** Pre-translating compiled x86-64 PE machine code (`.text` + `.rdata`/`.data`) offline into AArch64 object code or C IR targeting Horizon/ARM64 ABI, then linking against native/shimmed APIs.
- **Dynamic Binary Translation (DBT):** Runtime JIT/dynarec block translation (e.g. `Box64`, `FEX` inside Autorun).
- **Static Analysis / Decompilation:** Structural recovery of control-flow, data tables, and UE5 reflection metadata without emitting runnable binary translations (`pefile`, `capstone`, `CUE4Parse`, Ghidra, `rea-agents`).
- **Native Reconstruction (Track D):** Clean C11/libnx runtime reimplementing exact game state machines and rendering extracted original UE5 meshes/textures/videos/audio.

## 2. Target PE32+ Structural Audit
Measured directly via `pefile` (`2024.8.26`) on the unmodified Steam installation:

| Binary | Size (B) | `.text` VirtualSize | `.pdata` Entries | Imports (Hard / Delay) | TLS Callbacks |
|---|---:|---:|---:|---:|---:|
| `PUKEY_GODDESS_SHOT_TRICK.exe` | `736,048` | `0x15020` (~84 KiB) | `398` | `6` / `0` | `0` |
| `PUKEY_GODDESS_SHOT_TRICK-Win64-Shipping.exe` | `151,393,064` | `0x68efbac` (~104.9 MiB) | `458,625` | `41` / `13` | `0` |

Key runtime/ABI surfaces in `Win64-Shipping.exe`:
- **Exception Handling (`.pdata`):** `458,625` MSVC x64 `RUNTIME_FUNCTION` unwind descriptors (`0x53fa0c` bytes) heavily exercised at runtime (`RtlUnwindEx` SEH + C++ EH + thread naming exception `0x406d1388`).
- **Graphics & Platform APIs:** `dxgi.dll`, `d3d11.dll`, `d3d12.dll`, `OPENGL32.dll`, `GFSDK_Aftermath_Lib.x64.dll`, `XINPUT1_4.dll`, `XAudio2_9.dll`, `DSOUND.dll`, `MFPlat.DLL`, `MFReadWrite.dll`, `MF.dll`, `steam_api64.dll`, `EOSSDK-Win64-Shipping.dll`, `UIAutomationCore.DLL`.
- **Execution Scale:** MSVC shrink-wrapped/split basic blocks across `458k` UE5 functions + indirect C++ `UObject` vtables and delegate jump tables.

## 3. Viable Static Lifting Approaches Evaluated
1. **LLVM IR Lifters (`Remill`, `McSema`, `llvm-mctoll`) & `RetDec`:** Can lift self-contained leaf/algorithmic functions accurately, but whole-binary lifting of `104.9 MiB` C++20/UE5 `.text` produces multi-gigabyte unoptimizable IR due to implicit x86 flags (`EFLAGS`), non-local SEH unwind frames, MSVC GS cookies (`gs:[0x10]`/`__security_cookie`), and unresolved indirect virtual calls (`call [rax+offset]`).
2. **Scoped Function Lifting (`pefile` + `capstone` -> AAPCS64 C / AArch64 ELF):** Viable for isolated cryptographic, hash, or gameplay helper subroutines when paired with host equivalence tests.

## 4. Minimal Static Recompilation Prototype (`tools/research/static_recomp_proto.py`)
We extracted a genuine 31-byte MS x64 leaf function at `RVA 0x11560e0..0x11560ff` (`Slice SHA-256: <generated in artifacts>`) from `PUKEY_GODDESS_SHOT_TRICK-Win64-Shipping.exe` (`.pdata` unwind `0x8176ad0`):
- **Extracted x86-64 (`artifacts/prototypes/static_recomp_x64_arm64/x64_extracted_disasm.txt`):**
  `push rbx; sub rsp, 0x40; mov rbx, rcx; xor eax, eax; mov ecx, 0x80000001; lock cmpxchg dword ptr [rbx + 0x24], ecx; je +8; xor al, al; add rsp, 0x40; pop rbx; ret`
- **Statically Lifted C/AAPCS64 (`lifted_fn_1411560e0.c`) & Cross-Compiled Cortex-A57 ELF (`arm64_disasm.txt`):**
  Compiled with `aarch64-none-elf-gcc -march=armv8-a+crc+crypto -mtune=cortex-a57 -O2`, producing genuine ARMv8 LL/SC (`ldaxr w2, [x0]` / `stlxr w3, w1, [x0]` / `cset w0, eq` / `ret`).
- **Verification:** Host equivalence binary `test_lifted_host` compiled with `-Wall -Wextra -Werror` and passed assertions (`r1==1 -> 0x80000001u`, `r2==0`).

## 5. Blockers & Boundary of Applicability
Full AOT static recompilation of the `104.9 MiB` UE5.8 engine + D3D12/MFPlat runtime to standalone `libnx` C/ARM64 is **infeasible** because:
- Re-hosting `458,625` Windows SEH unwind records and Win32 VirtualAlloc/Direct3D12/MFPlat contracts statically requires implementing a full Windows NT/DX12 userland anyway (which is Track A's Wine approach).
- Indirect Blueprint/GameplayAbility dispatch resolves through UE5 cooked reflection tables (`.uasset`/`.uexp` + Zen IoStore `.utoc`/`.ucas`), which are directly parseable at asset level via **Track C (REA)** without needing to recompile UE5's engine C++ binaries.

**Track B Decision:** Keep static recompilation strictly scoped to auditing/lifting small self-contained PE subroutines when needed, while using Track C (REA) + Track D (native Switch C11/GLES3/FFmpeg runtime) for full game delivery.
