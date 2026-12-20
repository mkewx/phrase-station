# EasyFlash .CRT pipeline — verified on Commodore 64 Ultimate hardware

Everything marked **TESTED** below was confirmed booting on Jason's real C64
Ultimate. Everything marked **UNTESTED** is reasoning from the spec and should
be treated as a hypothesis, not a finding.

---

## 1. Toolchain

**cc65's own tools only — `ca65` + `ld65`.** No `cartconv`, no `exomizer`, no
EasyFlash-specific utility. Two things worth knowing up front:

- **cc65 ships no C64 cartridge linker config.** Check `/usr/share/cc65/cfg/`:
  you get `c64.cfg` and `c64-overlay.cfg` and that's it. You must write your own.
- **The `.crt` container builder is ~60 lines of Python.** Writing it is easier
  than fighting a general-purpose tool, and you get exact control over bank
  layout.

### Linker configs (complete, as used)

`hi.cfg` — bank 0 HIROM, the Ultimax reset bank:

```
MEMORY {
  HI:   start = $E000, size = $1FFA, type = ro, file = %O, fill = yes, fillval = $FF;
  VECT: start = $FFFA, size = $0006, type = ro, file = %O, fill = yes, fillval = $FF;
}
SEGMENTS {
  CODE:    load = HI,   type = ro;
  VECTORS: load = VECT, type = ro;
}
```

`lo.cfg` — bank 0 LOROM, the CBM80 entry bank:

```
MEMORY {
  LO: start = $8000, size = $2000, type = ro, file = %O, fill = yes, fillval = $FF;
}
SEGMENTS { CODE: load = LO, type = ro; }
```

`cart.cfg` — code that gets relocated to RAM before it runs:

```
MEMORY { M: start = $C000, size = $0400, type = ro, file = %O, fill = no; }
SEGMENTS { CODE: load = M, type = ro; }
```

### Build commands

```sh
ca65 hi.s      -o hi.o      && ld65 -C hi.cfg   hi.o      -o hi.bin      # 8192 B
ca65 main.s    -o main.o    && ld65 -C cart.cfg main.o    -o main.bin    # relocatable
ca65 lo_game.s -o lo_game.o && ld65 -C lo.cfg   lo_game.o -o lo_game.bin # 8192 B
python3 crtbuild.py                                                      # emits .crt
```

`lo_game.s` pulls the relocatable blob in with `.incbin "main.bin"`.

### `.crt` container format

64-byte header, then one CHIP packet per 8KB half-bank. **All multi-byte fields
are big-endian** — this is the single easiest thing to get wrong.

```python
EASYFLASH_TYPE = 32          # hardware type ID for EasyFlash
BANK_SIZE      = 0x2000

hdr  = b'C64 CARTRIDGE   '            # 16 bytes, note trailing spaces
hdr += struct.pack('>I', 0x40)        # header length
hdr += struct.pack('>H', 0x0100)      # version 1.0
hdr += struct.pack('>H', EASYFLASH_TYPE)
hdr += bytes([0, 1])                  # EXROM=0, GAME=1  -> ultimax at reset
hdr += b'\x00' * 6
hdr += name.encode('ascii')[:32].ljust(32, b'\x00')
# total exactly 0x40 bytes

def chip(bank, addr, data):           # addr = 0x8000 (LOROM) or 0xA000 (HIROM)
    return (b'CHIP' + struct.pack('>I', 16 + len(data)) +
            struct.pack('>H', 2) +    # 2 = flash ROM
            struct.pack('>H', bank) +
            struct.pack('>H', addr) +
            struct.pack('>H', len(data)) + data)
```

---

## 2. Memory map and the $DF00 question

### Registers we actually use — **TESTED**

| Address | Name | Notes |
|---|---|---|
| `$DE00` | bank register | write bank number 0–63 |
| `$DE02` | control register | see bit layout below |

`$DE02` bits:

| Bit | Meaning |
|---|---|
| 7 | LED |
| 2 | MODE — **0 = Ultimax boot mode**, 1 = GAME/EXROM driven by bits 1/0 |
| 1 | EXROM (1 = asserted) |
| 0 | GAME (1 = asserted) |

Values used in the shipped cartridge:

- `$06` = MODE 1, EXROM 1, GAME 0 → **8K cartridge at `$8000`, KERNAL visible**
- `$04` = MODE 1, EXROM 0, GAME 0 → **cartridge off, `$8000–$9FFF` is plain RAM**

At power-on `$DE02` reads as 0, so MODE = 0 and the machine comes up in Ultimax.

### On `$DF00–$DFFF` — **UNTESTED, and this is the honest answer**

**Our cartridge never touches I/O2.** Verified by grepping the sources: there is
no reference to any `$DFxx` address anywhere in the boot code, the copier, or
the game. So the shipped `.crt` provides zero evidence either way about whether
the Ultimate maps EasyFlash's 256-byte RAM there.

What the spec says: real EasyFlash hardware does expose 256 bytes of RAM at
`$DF00–$DFFF` (I/O2), and it is available during **normal cartridge execution**,
not only while flashing. It is a general-purpose scratchpad — commonly used
precisely because it survives bank switches.

So the assumption in the question ("only relevant during flashing") is probably
**wrong** on real hardware. Whether the Ultimate's FPGA implementation maps it
is a separate question I cannot answer from what we built.

**How to settle it in about ten minutes**, using the diagnostic pattern from
section 4: from cartridge code, write `$5A` to `$DF00`, read it back, and set
the border green on match and red on mismatch. If it reads back, EasyFlash RAM
is mapped and the conflict in section 3 is real. If it does not, I/O2 is free.
Do this before designing anything around either answer.

---

## 3. Ultimate Command Interface coexistence — **UNTESTED**

We never called the UCI while the EasyFlash cartridge was running, so there is
no empirical result to report.

What I can say from the memory map, and it is a genuine warning rather than
reassurance:

- EasyFlash decodes **I/O1** (`$DE00–$DEFF`) for its two registers. The UCI
  lives in **I/O2** (`$DFxx`), so there is no conflict with `$DE00`/`$DE02`.
- The conflict risk is entirely about **EasyFlash's I/O2 RAM**. If the Ultimate
  maps that RAM at `$DF00–$DFFF` while an EasyFlash cart is active, then it and
  the UCI are contending for the same address space, and the outcome depends on
  which one the FPGA gives priority. That could plausibly present as UCI writes
  appearing to succeed (they land in EasyFlash RAM) while the interface never
  responds — which is exactly the failure mode that is maddening to debug.

**Test order I would recommend:** run the `$DF00` read-back test above *first*.
Only if I/O2 turns out to be free should you assume UCI works normally under
EasyFlash. If I/O2 *is* occupied, test the UCI handshake directly under an
active cart before building anything on top of it, and be prepared to fall back
to Magic Desk (which uses only `$DE00`) if the two cannot coexist.

---

## 4. Boot sequence — this is where both previous attempts almost certainly died

Three separate traps, in the order you hit them.

### Trap 1: EasyFlash resets into Ultimax mode

Because `$DE02` is 0 at power-on, MODE = 0 and the machine boots into **Ultimax**:
bank 0's HIROM appears at `$E000–$FFFF`, **the KERNAL is not present**, and the
CPU takes its reset vector from your cartridge.

So bank 0 HIROM must carry real vectors at `$FFFA/$FFFC/$FFFE`. That is what
`hi.cfg`'s separate `VECT` memory area is for.

### Trap 2: the mode switch pulls the ROM out from under the PC

Writing `$06` to `$DE02` un-maps the very ROM your code is executing from. The
switch **must run from RAM**. RAM is readable and writable in Ultimax, so copy a
short stub down and `JMP` to it. We use the tape buffer at `$0334`:

```asm
coldstart:
        sei
        cld
        ldx #$ff
        txs
        lda #$02
        sta $d020               ; STAGE 1 marker (see diagnostic ladder below)
        ldx #stubLen-1
@cp:    lda stub,x
        sta $0334,x
        dex
        bpl @cp
        jmp $0334

stub:   .byte $A9,$2F, $85,$00          ; lda #$2F : sta $00   CPU port DDR
        .byte $A9,$37, $85,$01          ; lda #$37 : sta $01   BASIC+KERNAL+I/O
        .byte $A9,$06, $8D,$02,$DE      ; lda #$06 : sta $DE02 leave Ultimax
        .byte $6C,$FC,$FF               ; jmp ($FFFC)          KERNAL reset
stubLen = * - stub
```

`$01 = $37` gives LORAM + HIRAM + CHAREN all high: BASIC ROM, KERNAL ROM and I/O
all visible. `$00 = $2F` sets the port's data direction first, which matters
because the KERNAL has not initialised it yet.

Handing control to `JMP ($FFFC)` — the KERNAL reset — is deliberate: it means
the KERNAL then finds your CBM80 signature and enters the cartridge through the
normal path.

### Trap 3 — **this is the black screen bug, and it is the important one**

The KERNAL reset routine checks for CBM80 and jumps to the cartridge at `$FCEC`,
which is **before** it initialises any hardware:

```
FCE7  JSR $FD02      ; check for CBM80 signature
FCEC  JMP ($8000)    ; <-- your cartridge is entered HERE
FCF2  JSR $FDA3      ; IOINIT   never runs
FCF5  JSR $FD50      ; RAMTAS   never runs
FCF8  JSR $FD15      ; RESTOR   never runs
FCFB  JSR $FF5B      ; CINT     never runs  <- VIC and screen editor
```

A cartridge is therefore entered on a machine whose **VIC-II has never been
configured**. Our first build wrote text into `$0400` and got a completely black
screen with no sound — which looked like a total boot failure but was actually a
successful boot with no video setup.

The cartridge must call those four routines itself:

```asm
entry:
        sei
        lda #$07
        sta $d020               ; STAGE 2: CBM80 handoff reached
        jsr $FDA3               ; IOINIT  - CIAs, SID, IRQ setup
        jsr $FD50               ; RAMTAS  - zero page, screen pointers, RAM top
        jsr $FD15               ; RESTOR  - default I/O vectors
        jsr $FF5B               ; CINT    - VIC-II + screen editor
        sei                     ; CINT re-enables interrupts; take that back
        lda #$05
        sta $d020               ; STAGE 3: machine initialised
```

### The bank-0 LOROM header

```asm
        .segment "CODE"
        .word entry             ; $8000 cold-start vector
        .word entry             ; $8002 warm-start vector
        .byte $C3,$C2,$CD,$38,$30   ; $8004 "CBM80"
entry:  ...
```

### Two more facts that shaped the design

- **Code at `$8000` disappears when you switch banks** — same window. Anything
  touching `$DE00` must already be running from RAM.
- **Writes to `$8000–$9FFF` land in the RAM underneath even with the cart
  mapped.** The cartridge is read-only, so the address decoding sends writes to
  RAM. This is what lets you copy a whole program *through* the cartridge window
  into the RAM it occupies, then switch the cart off and run from pure RAM.

### The diagnostic ladder — steal this

The first failed build reported nothing useful. Fix that by writing a distinct
border colour at each boot stage, so a failure names its own step:

| `$D020` | Stage reached |
|---|---|
| `$02` red | Ultimax coldstart entered (reset vector works, mode switch has not) |
| `$07` yellow | CBM80 handoff worked, KERNAL init pending |
| `$05` green | IOINIT/RAMTAS/RESTOR/CINT completed |
| `$0E` lt blue | relocation to RAM worked |
| `$01` white | bank switching verified, everything works |

Pair it with a bank read-back test: put a distinct marker byte at `$8000` in
banks 1–4, then read each one and print it. If you see `1234`, the container
format, boot path, mode switch, relocation and bank switching are all proven at
once. **That is how we confirmed the pipeline on real hardware.**

---

## 5. Size and headroom — **TESTED**

Final shipped cartridge:

```
file size        98,560 bytes
CHIP packets     12
banks used       0–5  (6 of 64)
utilisation      9.4%
```

Each bank is 16KB (8KB LOROM at `$8000` + 8KB HIROM at `$A000`), so the ceiling
is **64 × 16KB = 1,048,576 bytes**. We are using under a tenth of it while
carrying a complete game: engine, 20 rooms, three songs, all artwork.

Against Magic Desk's practical ~128KB: EasyFlash's headroom is real, and the
`.crt` is not padded to full size — it is only as large as the banks you
populate, so an under-filled EasyFlash image costs nothing.

One caveat that matters for a sequencer more than a game: **flash writes are not
automatically persisted on the Ultimate.** Per its documentation, after the
program writes to flash you press F5 in a writable directory and choose *Save
Cartridge*. On physical EasyFlash hardware persistence is automatic. If the
QY64 wants to save patterns or songs to cartridge, that manual step needs to be
in the UI, or saves should go to disk instead.

---

## Summary of the failure modes, in likelihood order

1. **Not calling `IOINIT`/`RAMTAS`/`RESTOR`/`CINT`.** Black screen, no sound,
   looks totally dead, is actually running fine. Almost certainly what killed
   the earlier attempts.
2. **No reset vector in bank 0 HIROM.** Nothing happens at all — Ultimax needs
   `$FFFC` to come from the cartridge.
3. **Switching `$DE02` from code running at `$8000` or `$E000`.** The ROM
   vanishes mid-instruction-stream; execution goes anywhere.
4. **Little-endian `.crt` header fields.** The image will not be recognised.
5. **Forgetting the cartridge is still mapped** when the program's variables
   live in `$8000–$9FFF`. Reads return ROM, not your data.
