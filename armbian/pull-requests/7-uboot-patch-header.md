## tl;dr
Follow-up to #11730: add the `git format-patch` header to `0003-video-sunxi-hdmi-top-phy-...patch`. 2 added lines, patch content unchanged.

## Why
@iav noted on #11730 that the file had no `From <sha>` line, so the Armbian patcher reads it as a bare diff and drops the author. #11730 was merged before the fix landed. The header has the same form as the other sun60iw2 patches.

## Tested
Only the two header lines changed; the diff against the merged patch is these two lines.
