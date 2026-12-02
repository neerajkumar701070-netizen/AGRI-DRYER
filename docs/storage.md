# Session, calibration and history storage

## Two distinct stores

- **Internal flash / emulated EEPROM:** 24-byte calibration record with marker and CRC32;
  signed HX711 counts/gram, offset, tared/calibrated flags. Writes occur only on accepted tare
  or calibration. A failed commit is reported to the operator; RAM may work until reboot.
- **External AT24C32:** session recipe/locked mass/active seconds plus 64 records of retained
  process history. Absent/failed storage degrades visibly to **RAM only**; the controller may
  still operate, but a power loss loses all RAM-only work.

CRC detects many accidental corruptions; it is not authentication, error correction or a
guarantee against common-mode power/bus failures. Do not use this journal as an immutable
food-safety audit trail. Export CSV before clearing a batch.

## Byte layout, version 3

| Offset | Length | Purpose |
| --- | --- | --- |
| 0 | 128 | Header A |
| 128 | 128 | Header B |
| 256 | 1,792 | Bank 0: 64 ×28-byte records |
| 2,048 | 1,792 | Bank 1: 64 ×28-byte records |
| 3,840 | 256 | Reserved; not another logical record bank |

Headers contain `AGD3` magic, version, record size, generation, latest sequence, record
count, bank selector, compaction exponent, saved phase/recipe/locked mass/active seconds,
and CRC32 at bytes 124–127. Byte order is explicit little-endian; floats use 32-bit IEEE
representations on the supported platforms. Older experimental version-2 ring headers are
not migrated automatically. A missing/unrecognized header starts a new journal.

Each 28-byte record contains sequence, UTC epoch (zero means unknown), active seconds,
weight, inside/outside centi-degrees Celsius, inside RH, commanded heater duty, phase, a
sensor-valid flag and CRC32. Unknown UTC is exported as null/empty, never as 1970. Schema-2
status is a protocol version separate from the storage-format version.

## Commit order and recovery

1. Append to a free slot in the current bank; write/read back the record.
2. Write/read back the **other** header with incremented generation and CRC.
3. Only a valid newer header selects the new count/metadata after reboot.

The last committed header remains untouched until the new data is verified. A power cut
can lose the most recent uncommitted reading/action; it does not authorize restarting heat.
Recovered interrupted drying/paused/fault states become **paused**, wait for fresh sensors,
and require deliberate resume. Finished/setup remain non-heating. The exact previous fault
code and arbitrary sub-second active time are not retained in the header.

Header CRC/structure and saved recipe/mass/time are validated. Each referenced record is
also checked; damaged records are flagged and omitted rather than silently trusted. If a
write/readback fails during operation, persistence is disabled for that boot and logging
continues in RAM. The UI reports mode and damaged entries; it cannot repair a failed device.

## Interval-doubling compaction

Sampling begins at **5 minutes of loop wall time while actively drying**, plus phase-change
records. At 64 entries:

1. Keep the first record, every other interior record, and the latest record (normally 33).
2. Write them to the **inactive bank**, verify each, then commit the new bank header.
3. Double the future periodic log interval (5 →10 →20 →40 minutes …; exponent capped at 12).
4. Append the new record and commit again.

This retains a coarse beginning plus recent detail without overwriting the only committed
bank in place. Old intermediate readings **and state transitions can be thinned**. Timestamps
remain the original recorded active time; no measurements are interpolated or invented.
The capacity is **64 retained records**, not 128 simultaneously available records. Two banks
exist for transactional safety, not to double the visible history.

Starting a new batch clears metadata, resets interval to 5 minutes and selects the other
bank. Bytes are not securely erased. If clear loses power before commit, the previous batch
may recover. CSV belongs to the currently retained batch and may change after compaction.

The embedded application removes heater duty before potentially blocking flash/EEPROM work.
A storage operation that delays the loop beyond sensor freshness limits may result in a
fault on return; safe power interruption still depends on external hardware if the MCU hangs.

## Wear, time and limits

Header locations are alternated, not comprehensively wear-leveled. Frequent setting changes,
state transitions and records can exhaust EEPROM endurance. Review the actual part's data
sheet, temperature/lifetime derating and access pattern before long-term use. There is no
SD card, cloud backup, multi-batch archive or guaranteed power-fail hold-up circuit here.

Host tests inject failures at every byte boundary of a full-bank compaction/append and of
header clear, plus CRC damage and torn headers. Those tests validate the byte protocol under
the modeled I/O contract, **not real EEPROM power-loss timing, electrical reliability or wear**.
See [testing](testing.md) and [commissioning](../production/commissioning.md).
