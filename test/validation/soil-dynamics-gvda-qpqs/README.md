# Garner Valley with separate P- and S-wave damping

This case uses the same 22 m geometry and sensor positions as the [Rayleigh case](../soil-dynamics-gvda/README.md). It sets \(Q_P=15\) and \(Q_S=10\) in each of the top three layers and uses Kelvin–Voigt damping at a 5 Hz reference frequency. The constant elastic profile and the quality factors are from the published site model. [Bonilla et al. (2002), Table 2](https://archuleta.faculty.geol.ucsb.edu/library/pdf/2002-FBetal-BSSA.pdf#page=5)

## Solver verification

The harmonic tests replace the layers with one homogeneous medium with \(V_P=160\) m/s and \(V_S=80\) m/s. They drive horizontal and vertical motion separately in the 22 m strip, ramp the base displacement over 4 s, and compare the acceleration at each probe over 18–24 s. The analytical solution uses the exact spatial solution for the same Newmark time discretization and the same free surface and prescribed base. This comparison checks the combined amplitude and phase.

```sh
make -C test/validation/soil-dynamics-gvda-qpqs verify
```

Both tests ran on four MPI ranks. The maximum relative L2 error over the four probes was **1.29% for the shear wave** and **0.37% for the compressional wave**.

## Recorded motion

The field tests prescribe the recorded horizontal displacement along $x$ or vertical displacement along $y$ at the base at $y=-22$ m. The horizontal case fixes vertical displacement on the strip sides, and the vertical case fixes horizontal displacement there. Both have a traction-free surface at $y=0$. The surface, 6 m, and 15 m accelerations on the centerline at $x=1$ m are held out for comparison. [UCSB event data](https://nees.ucsb.edu/curated-datasets/)

The horizontal run covers archive time 40–80 s at 5 ms. The vertical run covers 5–22 s at 2 ms. Both use the 0.5 m mesh. The original refinement study also ran the 1 m mesh at 10 ms for horizontal motion and 4 ms for vertical motion. The 11–18 s early vertical window precedes the large later arrivals. Its comparison tests an early vertical response and may include phases besides the direct P arrival.

| Surface metric | Horizontal, 40–80 s | Early vertical, 11–18 s |
| --- | ---: | ---: |
| Recorded PGA (m/s²) | 0.29447 | 0.001772 |
| PSD PGA (m/s²) | 0.34925 | 0.001853 |
| Waveform relative L2 error | 99.17% | 34.15% |
| Zero-lag normalized correlation | 0.598 | 0.945 |
| Original mesh/time refinement difference over the simulated window | 3.42% | 0.27% |

Over the same 40–80 s window, the Rayleigh case had an 80.93% horizontal waveform error. Doubling $Q_P$ to 30 changed the predicted early vertical waveform by 1.86% and reduced the error against the recording from 34.15% to 33.94%. The early vertical comparison has limited ability to constrain $Q_P$ in this shallow column. The harmonic tests verify the two damping terms in controlled conditions.

## Reproduce

The [tutorial input instructions](../soil-dynamics-gvda/README.md#regenerate-the-tutorial-inputs) cover regenerating the prepared horizontal and vertical records used in the documentation.

Build the updated PSD preprocessor, and use the same tools as the [Rayleigh case](../soil-dynamics-gvda/README.md). The new test shares the source accelerogram archive and record-preparation program with that case. Its Makefile and outputs are separate.

```sh
make -C test/validation/soil-dynamics-gvda-qpqs run
```

This solves both recorded components on the 0.5 m mesh, runs both harmonic checks on the same mesh at 5 ms, and writes two acceleration PNGs with Gnuplot. With a display, Gnuplot also opens both figures in persistent windows. Use `SHOW_PLOTS=0` for PNGs only. A plain `make` runs the same set. Use `run-horizontal` or `run-vertical` for one recorded case, or `verify` for the two harmonic checks.

Make sure `PSD_PreProcess` and `PSD_Solve` are on your `PATH`. Use `make gnuplot` to replot both recorded components.

Set `QP`, `QS`, or `QUALITY_HZ` on the Make command line to change the quality factors or reference frequency. Set `OUTPUT` to a separate directory to retain the default results when checking sensitivity. The recorded cases write a two-panel acceleration PNG and comparison CSVs under `runs/recorded-horizontal/` and `runs/recorded-vertical/`. The vertical case also writes `arrival.csv`.
