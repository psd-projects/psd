# PRENOLIN P1 seismic site response

This case reproduces the linear-elastic, elastic-base configuration of PRENOLIN P1 with a 4 Hz Ricker pulse. Régnier et al. (2016) compare the free-surface acceleration from participating numerical codes with a Haskell–Thomson solution in Figure 7. The quantitative reference here is the independent, lossless SH-wave solution for the published profile. The study approximated the elastic limit with a high quality factor. [PRENOLIN verification paper, Table 1, Eqs. (8)–(10), Figure 7](https://www.nuquake.eu/Publications/Regnier_etal_BSSA_2016.pdf#page=12)

| Region | Thickness in mesh | Density (kg/m³) | S-wave speed (m/s) | P-wave speed (m/s) |
| --- | ---: | ---: | ---: | ---: |
| Soil | 20 m | 2,000 | 300 | 700 |
| Bedrock | 10 m | 2,500 | 1,000 | 1,900 |

The 4 m wide strip uses Gmsh P1 triangles. In the PSD coordinate system, up is +x and the incident motion is polarized along y. Fixing x displacement on both sides permits the 1D shear solution. The soil–rock interface is conforming, the surface is traction free, and PSD's paraxial boundary continues the rock as a half-space at normal incidence. The 10 m rock buffer gives that boundary the rock-side impedance using PSD's existing material-region mechanism.

For outcrop velocity $v_\mathrm{out}=2v_\mathrm{incident}$, the physical base traction is $Z_b(v_\mathrm{out}-v)$, where $Z_b=\rho_b V_{S,b}$. PSD supplies $-Z_b v$ through the absorbing term and $Z_b v_\mathrm{out}$ through `v1in`. The pulse peaks at 0.365 s at the bottom of the rock buffer and reaches the interface at 0.375 s. The time origin was selected to align approximately with Figure 7.

At the free surface, the analytical response consists of copies of the outcrop acceleration delayed by $(2n+1)H/V_S$ and weighted by
$$
\frac{2Z_b}{Z_s+Z_b}\left(\frac{Z_s-Z_b}{Z_s+Z_b}\right)^n,\qquad n=0,1,2,\ldots
$$
The interface solution uses the corresponding upgoing and downgoing delays. The comparison uses each complete 3 s acceleration history and reports $100\lVert a_\mathrm{PSD}-a_\mathrm{ref}\rVert_2/\lVert a_\mathrm{ref}\rVert_2$. The chosen acceptance criteria require decreasing waveform errors on the three jointly refined meshes and time steps, with less than 0.1% waveform and peak ground acceleration error on the finest run. The peak timing must agree within 1 ms. The two lateral probes and the normal component also check that the strip realizes the expected plane shear motion.

## Run

From the repository root, run

```sh
make -C test/validation/soil-dynamics-prenolin run
```

This uses `PSD_PreProcess` and `PSD_Solve` on your PATH and launches four MPI ranks. To use the local build in this workspace, run

```sh
make -C test/validation/soil-dynamics-prenolin run \
  PSD_PREPROCESS="$PWD/src/psd-preprocessor/PSD_PreProcess" \
  PSD_SOLVE="$PWD/../install/bin/PSD_Solve"
```

The [Makefile](Makefile) uses the [Gmsh geometry](../../../data/meshes/2D/Geo-Files/Gmsh/prenolin-p1.geo) in the repository mesh collection.

| Target | Action |
| --- | --- |
| `preprocess` | Generate the meshes and FreeFEM files, then edit the generated files with `sed`. |
| `solve` | Preprocess and run all three refinements in MPI, verify the rank count, align probe samples, and write the acceleration and convergence CSVs. |
| `gnuplot` | Replot existing results using [response.gnu](response.gnu) and its lines-and-points style. |
| `check` | Check waveform convergence, peak amplitude and timing, and plane-wave consistency. |
| `run` | Solve, plot, and check. |

Each refinement folder under `runs/` contains the generated `column.msh`, FreeFEM inputs, logs, MPI probe files, and `acceleration.csv`. The combined results go to `runs/convergence.csv` and `runs/response.png`. Set `NP` to change the MPI rank count, `STOCK_CG=1` to use the generated PETSc settings and write under `runs-stock/`, or `OUTPUT` to choose another output location. The `preprocess-2` and `solve-2` targets select the 0.5 m mesh.

## Results

The case passed with four MPI ranks, Gmsh 4.14, and FreeFEM 4.17 with PETSc. Halving both mesh spacing and time step reduced the waveform error by about a factor of four.

| Mesh spacing (m) | Time step (ms) | Triangles | Surface waveform error | Interface waveform error |
| ---: | ---: | ---: | ---: | ---: |
| 1.00 | 2.0 | 240 | 0.04645% | 0.04004% |
| 0.50 | 1.0 | 960 | 0.01161% | 0.01001% |
| 0.25 | 0.5 | 3,840 | 0.00290% | 0.00250% |

The finest mesh predicted a peak surface acceleration of 1.902273 m/s$^2$, compared with 1.902238 m/s$^2$ analytically. Both sampled peaks occur at 0.446 s. The peak amplitude error is 0.00182%.

## Comparison with the published waveform

The first three extrema read approximately from the overlapping curves in Figure 7 are shown below. The raster readings are approximate. The full-history error uses the analytical solution evaluated at the solver time stamps.

| Free-surface extremum | Figure 7 time (s) | Figure 7 acceleration (m/s$^2$) | PSD time (s), 0.5 m mesh | PSD acceleration (m/s$^2$), 0.5 m mesh |
| --- | ---: | ---: | ---: | ---: |
| First negative lobe | 0.34 | −0.70 | 0.344 | −0.716 |
| Peak ground acceleration | 0.44 | 1.89 | 0.446 | 1.902 |
| Second negative lobe | 0.56 | −1.62 | 0.568 | −1.631 |

## Solver changes indicated by this case

With the generated PETSc settings on four MPI ranks, the surface waveform error increased from 17.86% to 65.39% to 323.46% as the mesh and time step were refined. On the 0.5 m mesh, the PETSc settings in the Makefile reduced the surface and interface errors from 65.39% and 118.61% to 0.01161% and 0.01001%. Both runs used the same mesh, time step, boundary conditions, and probe ownership.

- In `LinearFormBuilderAndSolver.edp`, configure PETSc CG with Jacobi preconditioning, a relative tolerance of `1e-12`, an absolute tolerance of `1e-30`, and `-ksp_error_if_not_converged`. Displacement solve errors carry into the Newmark acceleration update, which scales displacement increments by $1/(\beta\Delta t^2)$. Set `STOCK_CG=1` to keep the generated PETSc settings.
- In `Macros.edp`, remove the second `GetPointProbeIndicies` definition, which causes compilation to fail with `-pointprobe`. In `LinearFormBuilderAndSolver.edp`, use the already reduced `PrankGlobal[j]` to select one writer per probe and write its time history after `updateFields` with 15-digit precision.
- In `VariationalFormulations.edp`, add `+ on(4, du=0)` before the final semicolon. Label 4 is the strip's sides, and `du` is the x component. Leave the shear component along y free.
- For a generator-level fix, emit the probe macro once in [the soil dynamics macros template](../../../src/psd-preprocessor/Macros/SoilDynamics.hpp), use the global writer rank and expose PETSc solver settings in [the parallel solver template](../../../src/psd-preprocessor/LinearFormBuilderAndSolver/SoilDynamics.hpp), and emit user-configurable component constraints in [the variational-form template](../../../src/psd-preprocessor/VariationalFormulation/SoilDynamics.hpp).
