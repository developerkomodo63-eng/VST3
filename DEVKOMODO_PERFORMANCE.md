# DevKomodo Performance Policy

DevKomodo is designed around a large collection of **low-CPU audio plugins**.

## Rules
1. No allocation in steady-state audio processing when it can reasonably be avoided.
2. Avoid rebuilding DSP coefficient objects every block.
3. Use oversampling only around nonlinear stages that materially benefit from it.
4. Prefer short, cache-friendly algorithms over unnecessarily complex models.
5. Keep UI lightweight so opening many plugin windows does not become a second CPU/memory problem.
6. Test at 44.1, 48 and 96 kHz and at small DAW buffer sizes.
7. Evaluate CPU with many simultaneous instances, not only one plugin in isolation.

## Current pass
The following known per-block coefficient rebuilds were removed from the steady-state path:

- Distortion Guitar
- Distortion Bass
- AmpSim
- EQ

These plugins still rebuild coefficients when the relevant controls change. A later pass can move those updates to a safer parameter-change/update mechanism if profiling shows automation-heavy sessions need it.
