> Replaces #11687. The branch moved to a new fork (`nicolaudosbrinquedos/armbian-build`), made directly from `armbian/build`. The review of #11687 (comments and requested changes) was already addressed in this branch; see that PR for the discussion.

## Goal
Find the NVMe SSD after every warm reset.

## Result
The driver always asserts PERST#, restarts the LTSSM and waits for the link.
Before: the root port sometimes had no device behind it.

## Tested
- Orange Pi 4 Pro, root on NVMe (15b7:5019, Gen3 x1): 6 of 6 warm reboots find the SSD.
- Cold starts: no count yet.
- Tested without patch 0013 (MSI-X). The patch applies on top of 0013.


🤖 Generated with [Claude Code](https://claude.com/claude-code)


<!-- This is an auto-generated comment: release notes by coderabbit.ai -->

<!-- coderabbit-ai-generated:v1 -->

## Summary by CodeRabbit

* **Bug Fixes**
  * Improved PCIe link initialization during startup, including reset handling and link-status checks. Systems now report an error if the link fails to come up, and link-speed changes occur only after a successful connection.

<!-- end of auto-generated comment: release notes by coderabbit.ai -->

