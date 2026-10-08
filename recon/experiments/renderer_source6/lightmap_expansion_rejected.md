# Rejected lightmap-pages expansion addendum

Scope: private candidate `d3d_lightmap_pages.cpp` only. This proposal was not published and remains a rejected scratch artifact.

The expanded rectangle scan has a semantic error in `d3d_AssignWorldPolyLightmap`: when the inner X loop finds a free rectangle, it sets `found` and breaks only that inner loop. The outer `for` loop still performs its `y += 4` increment before its `!found` condition is checked again. The caller therefore uses the next row (`y + 4`) instead of the row that was tested and found free. The original `d3d_FindLightmapRect` stores the current `y` and returns immediately on success. This changes the assigned lightmap position and can make the subsequent lock, occupancy, and UV work target the wrong rectangle.

The whole-TU comparison recorded by the integrator at `recon/results/20261008T030556640735Z-renderer-source-6-4676554fdabb.json` showed no residual improvement for `d3d_FreeLightmapPages` (197 B2 bytes / 164 SDK bytes still differ) or `d3d_PageInLightmaps` (816 B2 / 746 SDK bytes still differ). `d3d_AssignWorldPolyLightmap` worsened from 1815 to 1895 B2 bytes and from 1940 to 1961 SDK bytes. The proposal is rejected on both semantic and comparison evidence; these results were measured by the integrator, not by this addendum author.

Next discriminator: preserve the helper’s immediate-success/current-Y behavior while seeking a new native-grounded explanation for the residual code shape. Do not treat helper expansion or loop rearrangement alone as evidence of convergence, and do not publish this candidate.
