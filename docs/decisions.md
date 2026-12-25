Here will be written crucial decisions regarding the code, for future references.

## ADR-004: Mantissa width of the short float

**Status:** accepted (2026-12-25)

**Criterion:** max |dE/E0| <= 1e-6 for N = 256 until t = 1, with the least DSP blocks.
If more widths pass, the one with the least work (blocks, force evaluations) wins.
Note: written down after the first sweep, not before it.

**Results** (equal masses, seeds 1-2; blocks and forces for seed 1):

| Mantissa | max dE/E0 | DSP/chain (estimate) | blocks | forces |
| --- | --- | --- | --- | --- |
| double | 1.2e-7 | - | 1524 | 33120 |
| 12 | 3.1e-6 | 21 | 52865 | 348300 |
| 14 | 3.7e-7 | 21 | 25050 | 158274 |
| 16 | 9.0e-8 | 21 | 3474 | 35597 |
| 23 | 7.2e-8 | 41 | 1523 | 33119 |

**Decision:** 16 bits.

**Why not 14:** It passes the energy limit and uses the same number of DSP blocks,
but rounding noise in the forces is amplified in the higher derivatives. The Aarseth
criterion then picks shorter timesteps, so the simulation needs almost 5x more force
evaluations than with double.

**Why not 18 or more:** The significand no longer fits into a single DSP48E1 multiplier,
so each chain needs about twice as many DSP blocks and only half as many chains fit
on the chip. The energy error does not improve for equal masses.

**Price of 16 bits:** 2.3x more blocks than double, but only 7% more force evaluations.
With a Kroupa IMF (N = 256, t = 2, one seed) the energy error is about 5x larger than
with double (1.9e-6 vs 3.9e-7).

**Not tested:** N > 256, more than 2 seeds, long runs. With the IMF, 18 bits gave a
3x smaller error than 16, so this should be checked again for clusters with a wide mass range.