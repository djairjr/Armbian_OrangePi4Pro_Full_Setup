# sun60iw2: pcie: reset the NVMe endpoint on every boot

## Goal
Find the NVMe SSD after every warm reset.

## Result
The driver always asserts PERST#, restarts the LTSSM and waits for the link.
Before: the root port sometimes had no device behind it.

## Tested
- Orange Pi 4 Pro, root on NVMe (15b7:5019, Gen3 x1): 6 of 6 warm reboots find the SSD.
- Cold starts: no count yet.
- Tested without patch 0013 (MSI-X). The patch applies on top of 0013.
