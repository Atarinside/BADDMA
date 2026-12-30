# BADDMA 2.7

(c) 2026 - Atarinside.com. Licensed under the GNU GPL v2 or later.

*Version française : [LISEZMOI.md](LISEZMOI.md)*

BADDMA looks for the "bad DMA" fault of the Atari STE, **without writing any data to your disks**.
It answers two questions:

1. **Does your DMA chip have the fault?**
2. **Can your hard disk driver trigger it?**

It takes both to lose data.

<p align="center">
<img src="screenshots/ok_en.png" width="49%" alt="BADDMA window: no fault seen, driver safe">
<img src="screenshots/fault_en.png" width="49%" alt="BADDMA window: fault found, driver at risk">
</p>
<p align="center"><i>Left: a healthy chip and a safe driver. Right: a faulty chip and a driver at risk
(STE in the Hatari emulator, modified to imitate the fault).</i></p>

## The fault in short

On some STE, the old DMA chip (`C025913-38`) releases one of its signals too late. When a hard disk driver
sends its commands with 32-bit accesses, the DMA address counter moves forward on its own: a **write** to the disk then
loses a few bytes. Reads are not affected. It often shows up only when the machine is hot.

The cause was found and measured by Christian Zietz in 2023:
[New Atari STE "bad DMA" investigation](https://www.chzsoft.de/site/hardware/new-atari-ste-bad-dma-investigation/).
The software fix is to use 16-bit accesses instead.

[Reylan (Arnaud / NeoN) checked it](https://www.atari-forum.com/viewtopic.php?p=508624#p508624) in December 2026 on a real 1040 STE which has the fault, using both methods in turn
for 110 minutes:

| Commands sent with | Writes | Damaged |
|---|---|---|
| 32-bit accesses | 12,648 | 6,702 |
| 16-bit accesses, two variants | 12,648 each | 0 |

The first damaged write came after almost 32 minutes. At 64 minutes, a whole batch of 100 writes failed for the first time.
Each damaged write lost 2 to 12 bytes, more and more as the machine warmed up.

### Which machines?

| Machine | What is known | BADDMA |
|---|---|---|
| STE | Proven on some machines | Tests it |
| Mega STE | No documented case. Possible in theory with the old chip: same memory controller as the STE | Tests it |
| ST, STF, Mega ST | Never proven. DMA problems were reported on some STF, with no proof that it is this fault | Tests it |
| TT, Falcon | No documented case | Does not test it |

## How to use it

1. Download [`BADDMA.PRG`](https://github.com/Atarinside/BADDMA/raw/main/bin/BADDMA.PRG), or the floppy disk image
   [`BADDMA.ST`](https://github.com/Atarinside/BADDMA/raw/main/bin/BADDMA.ST) (Gotek, real floppy). Both are in the `bin` folder.
2. Run `BADDMA.PRG` and click **Test**. It takes a few seconds.
3. Read **In short**, at the bottom of the window: it tells you what to do.
4. No fault seen? Click **Watch** and leave the machine on. It watches until you stop it. The fault can take more than
   30 minutes to show up: 2 hours are advised.

**As a desk accessory**: it is the same file. Copy it to the root of the boot drive as `BADDMA.ACC` and reboot. It then
watches the chip while you use the desktop. The regular program keeps the machine busy while it is watching.

The interface is in French on a French TOS, and in English on all the others. The **Français / English** button in the help
switches by hand.

| Key | Action |
|---|---|
| T | Test |
| W | Watch until you stop it (S in French) |
| D | Details: raw figures |
| H | Help (A in French) |
| C | Credits |
| Q or Esc | Quit |
| Arrows, space | Change page in the help |

## What the result means

| Chip | |
|---|---|
| **Fault found** | Old DMA chip, too slow on this machine |
| **No fault seen** | Recent chip, or an old one which still copes |
| **Test not valid** | The chip does not answer as expected (unmodified emulator, for example) |

| Driver | |
|---|---|
| **At risk** | It uses 32-bit accesses: harmless with a healthy chip, dangerous with a faulty one |
| **Safe** | It uses 16-bit accesses, even a faulty chip works |
| **Not concerned** | This drive does not use the ACSI port |

### If your chip has the fault

Stop writing to the disk while the driver is "at risk". Then choose one of these, and run BADDMA again:

- a recent development version of [EmuTOS](https://emutos.sourceforge.io) (version 1.4 does not have the fix);
- [the patched ICD Pro](https://forums.atariage.com/topic/384066-icd-tools-possible-patch-for-bad-dma/);
- HDDRIVER patched with [DMA Bliss](https://github.com/mikrosk/hddriver-patch);
- [HDACSIST](https://flab.se/hdacsist/), a free driver, safe as shipped (it needs a disk with PC-style partitions);
- a `C398739` DMA chip, or a [DMA Changer](https://forum.atari-home.de/index.php?topic=17461.20).

Keep these software fixes for faulty machines: nobody has checked that 16-bit accesses suit the very first DMA chips
(`C025913-20`, 1985 ST).

## How it works

**The chip.** BADDMA sets the DMA address counter to a known value, makes 10,000 accesses to the DMA registers, then reads
the counter back. If it moved, the fault is there. No command is sent to the disk. On a Mega STE, the test runs at 8 MHz,
then at 16 MHz. A check makes sure that the counter does move when it should.

**The driver.** BADDMA asks the driver to **read** one sector from each drive, follows it step by step (68000 trace mode)
and counts its 32-bit and 16-bit accesses to the DMA chip.

Drivers tried so far, as shipped and with a fix when there is one:

| Driver | As shipped | With a fix |
|---|---|---|
| HDDRIVER 11.02 and 11.03 | At risk | Not tried |
| HDDRIVER 13.02 (demo) | At risk | **Safe** once patched with DMA Bliss 0.2 |
| ICD Pro 6.5.5 | At risk | **Safe** once patched by CyranoJ |
| AHDI 6.061 | At risk | No fix known |
| P. Putnik's driver (2013) | At risk | Not tried |
| EmuTOS 1.4 | At risk | **Safe** in the development version of 24 December 2026 |
| HDACSIST 1.3.1 | **Safe** | Not needed |
| CosmosEx (`CE_DD`) | **Safe** | Not needed |

## Could it be something else?

BADDMA only looks for this fault. Even with no fault seen, or with a safe driver, there is still **about a 10% risk** of DMA
errors caused by another problem: tired power supply, cable or bad contact, motherboard resistors, failing board or disk.

**This figure is an estimate, not a measurement**: no measured percentage was found. It leaves room for what the
known cause does not explain:

- exxos reports [other factors](https://www.exxosforum.co.uk/forum/viewtopic.php?t=6277) (power supply, bus noise, motherboard
  revision), and a few failures even with 16-bit accesses;
- [read errors on hot STEs](https://www.atari-forum.com/viewtopic.php?t=16745) were reported in late 2026, while this fault only
  hits writes.

Always keep a copy of your data.

## Results on real machines

| Machine | Result |
|---|---|
| STE with the fault | Nothing when cold. After about 15 minutes, **19,993 errors out of 20,000 tries** (30 December 2026, version 2.7) |
| STE with the newer C398739 chip | No fault seen, as expected |
| Mega STE | No fault seen, 2,348,000 tries in 11 minutes |

BADDMA was also tried in an emulator modified to imitate the fault. The figures of the 32-bit and 16-bit writes, higher up on
this page, come from another program, written by Reylan.

## Limits

- **Only one faulty STE has been tested so far.** Your result is welcome:
  [open an issue](https://github.com/Atarinside/BADDMA/issues).
- No program can read the part number of the chip. "No fault seen" does not prove that the chip is a recent one.
- The driver is observed during a read. BADDMA assumes that it sends its write commands in the same way, which was checked
  with eight drivers.
- The desk accessory has only been tried in an emulator.

## Building

Python 3 and a m68k GCC. On Debian or Ubuntu: `apt install gcc-m68k-linux-gnu`, then `python3 build.py`.
The result is `bin/BADDMA.PRG`.

## Credits

- Cause of the fault: Christian Zietz ([czietz](https://www.atari-forum.com/memberlist.php?mode=viewprofile&u=24978),
  [chzsoft.de](https://www.chzsoft.de)).
- Measurements on a real faulty STE: [Reylan](https://www.atari-forum.com/memberlist.php?mode=viewprofile&u=29097) (Arnaud / NeoN). His figures showed that 30 minutes of
  watching were not enough.
- Idea of testing the driver too: the STEDMA program by [exxos](https://www.atari-forum.com/memberlist.php?mode=viewprofile&u=304)
  ([exxosforum.co.uk](https://www.exxosforum.co.uk)).
- DMA Bliss: Nerve / Ephidrena ([version 0.1](https://github.com/kareandersen/hddriver-patch)) and
  [mikro](https://www.atari-forum.com/memberlist.php?mode=viewprofile&u=2009) ([version 0.2](https://github.com/mikrosk/hddriver-patch)).
- HDACSIST: Ninjabuffy, from a driver by Orion_ ([Fredrik Lindholm's repository](https://github.com/flindholm-lab/HDACSIST)).
- ICD Pro patch: [CyranoJ](https://forums.atariage.com/profile/11520-cyranoj/).
- DMA Changer: Robert ([12MHz](https://www.atari-forum.com/memberlist.php?mode=viewprofile&u=33775),
  [R^2](https://forum.atari-home.de/index.php?action=profile;u=4180)).
- The authors of [EmuTOS](https://emutos.sourceforge.io) and [Hatari](https://hatari.tuxfamily.org), used for the tests.
- Made with the help of [Claude](https://claude.com), by Anthropic.

BADDMA comes without any warranty: see the [LICENSE](LICENSE) file.
