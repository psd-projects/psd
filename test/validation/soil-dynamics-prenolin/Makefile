SHELL := /bin/bash
.SHELLFLAGS := -eu -o pipefail -c
.ONESHELL:
.DEFAULT_GOAL := run
export LC_ALL := C

PSD_PREPROCESS ?= PSD_PreProcess
PSD_SOLVE ?= PSD_Solve
NP ?= 4
STOCK_CG ?= 0
OUTPUT ?= $(if $(filter 1,$(STOCK_CG)),runs-stock,runs)

case_dir := $(CURDIR)
output_dir := $(abspath $(OUTPUT))
mesh := $(abspath ../../../data/meshes/2D/Geo-Files/Gmsh/prenolin-p1.geo)
refinements := 1 2 4
preprocess_targets := $(addprefix preprocess-,$(refinements))
solve_targets := $(addprefix solve-,$(refinements))

.PHONY: run preprocess solve gnuplot check clean $(preprocess_targets) $(solve_targets)

run: solve
	$(MAKE) gnuplot
	$(MAKE) check

preprocess: $(preprocess_targets)

$(preprocess_targets): preprocess-%:
	mkdir -p "$(output_dir)/refinement-$*"
	cd "$(output_dir)/refinement-$*"
	gmsh -2 "$(mesh)" -setnumber refinement $* -format msh2 -o column.msh > gmsh.log 2>&1
	"$(PSD_PREPROCESS)" -problem soildynamics -dimension 2 -lagrange 1 \
	    -multimaterial 2 -timediscretization newmark_beta -pointprobe > preprocess.log 2>&1
	sed -i -E \
	    -e 's@^ *string ThName = .*@  string ThName = "column.msh";@' \
	    -e 's@^( *real\[int\] materialRho *=).*@\1 [2000., 2500.];@' \
	    -e 's@^( *real\[int\] materialCs *=).*@\1 [300., 1000.];@' \
	    -e 's@^( *real\[int\] materialCp *=).*@\1 [700., 1900.];@' \
	    -e '/^ *real tmax *=/,/^ *dt *=/c\  real dt = getARGV("-dt", 0.001), t = dt, tmax = 3.0 + 0.5*dt;' \
	    -e '/^ *int *\[int\] *PAlabels *=/,/\];/c\  int[int] PAlabels = [5];' \
	    -e '/^\/\/ v1in :/c\// v1in is the full outcrop velocity, with the pulse centered at 0.365 s at the base.' \
	    -e '/^\/\/ *which exists for time/d' \
	    -e 's@^ *func v1in = .*@  func v1in = (tt - 0.365)*exp(-(4*pi*(tt - 0.365))^2);@' \
	    -e '/^ *real *\[int,int\] *ProbePointCord *=/,/\];/c\  real[int,int] ProbePointCord = [[20., 2.], [0., 2.], [20., 0.]];' \
	    ControlParameters.edp
	# Keep the first point-probe macro. The duplicate declares its arguments on separate lines.
	sed -i -E '/^ *macro GetPointProbeIndicies\([[:space:]]*$$/,/^ *\/\/[[:space:]]*$$/d' Macros.edp
	sed -i -E '/^;[[:space:]]*$$/i\  + on(4, du=0)' VariationalFormulations.edp
	sed -i -E \
	    -e 's/(mpirank==|<< )Prank\[j\]/\1PrankGlobal[j]/g' \
	    -e '/ofstream writeprobe\(.*append\);/a\      writeprobe.precision(15);' \
	    -e '/endProcedure.*Finding point probe indicies/a\  for (int j=0; j<PrankGlobal.n; ++j)\n    assert(PrankGlobal[j] >= 0);\n  if (mpirank == 0)\n    cout << "PRENOLIN MPI ranks: " << mpisize << endl;' \
	    LinearFormBuilderAndSolver.edp
	if [[ "$(STOCK_CG)" != 1 ]]; then
	    sed -i -E 's@^ *set\(A,sparams *=.*@  set(A,sparams="-ksp_type cg -pc_type jacobi -ksp_rtol 1e-12 -ksp_atol 1e-30 -ksp_error_if_not_converged");@' \
	        LinearFormBuilderAndSolver.edp
	fi

$(solve_targets): solve-%: preprocess-%
	if [[ ! "$(NP)" =~ ^([2-9]|[1-9][0-9]+)$$ ]]; then
	    printf 'The benchmark requires at least two MPI ranks.\n' >&2
	    exit 1
	fi
	cd "$(output_dir)/refinement-$*"
	read -r h dt < <(awk 'BEGIN {print 1/$*, 0.002/$*}')
	printf 'Solving h=%s m, dt=%s s on %s MPI ranks\n' "$$h" "$$dt" "$(NP)"
	rm -f -- probe_[012]_rank_*.data
	"$(PSD_SOLVE)" -np "$(NP)" Main.edp -v 0 -ns -nw -dt "$$dt" > solve.log 2>&1 || {
	    printf 'PSD_Solve failed. See %s/solve.log\n' "$$PWD" >&2
	    exit 1
	}
	awk -v ranks="$(NP)" '$$0 == "PRENOLIN MPI ranks: " ranks { found = 1 } END { exit !found }' solve.log
	shopt -s nullglob
	probes=()
	for probe in 0 1 2; do
	    files=(probe_$${probe}_rank_*.data)
	    if (( $${#files[@]} != 1 )); then
	        printf 'Expected one output file for probe %s in %s\n' "$$probe" "$$PWD" >&2
	        exit 1
	    fi
	    probes+=("$${files[0]}")
	done
	paste "$${probes[@]}" | awk '\
	    /^#/ { next } \
	    NF != 21 || $$1 != $$8 || $$1 != $$15 { \
	        print "Incomplete or misaligned MPI probe output at line " NR > "/dev/stderr"; exit 1 \
	    } \
	    { print $$1, $$7, $$14, $$21, $$6 }' > response.txt
	triangles=$$(awk '\
	    $$0 == "$$Elements" { getline; remaining = $$1; next } \
	    remaining > 0 { if ($$2 == 2) triangles++; remaining-- } \
	    END { print triangles + 0 }' column.msh)
	awk -v h="$$h" -v dt="$$dt" -v triangles="$$triangles" -v csv=acceleration.csv \
	    -f "$(case_dir)/compare.awk" response.txt > metrics.csv

solve: $(solve_targets)
	printf '%s\n' 'h_m,dt_s,triangles,surface_relative_l2_pct,interface_relative_l2_pct,surface_pga_m_s2,reference_pga_m_s2,pga_relative_error_pct,pga_time_s,reference_pga_time_s,max_normal_m_s2,max_surface_edge_difference_m_s2' > "$(output_dir)/convergence.csv"
	cat $(foreach refinement,$(refinements),"$(output_dir)/refinement-$(refinement)/metrics.csv") >> "$(output_dir)/convergence.csv"

gnuplot:
	gnuplot -c response.gnu "$(output_dir)/refinement-4/acceleration.csv" "$(output_dir)/response.png"

check:
	awk -F, '\
	    function absolute(value) { return value < 0 ? -value : value } \
	    NR == 2 { surfaceFirst = $$4; interfaceFirst = $$5 } \
	    NR == 3 { surfaceSecond = $$4; interfaceSecond = $$5 } \
	    NR == 4 { \
	        printf "Surface waveform error: %.5f%% -> %.5f%% -> %.5f%%\n", surfaceFirst, surfaceSecond, $$4; \
	        printf "Interface waveform error: %.5f%% -> %.5f%% -> %.5f%%\n", interfaceFirst, interfaceSecond, $$5; \
	        decreasing = surfaceFirst > surfaceSecond && surfaceSecond > $$4 && interfaceFirst > interfaceSecond && interfaceSecond > $$5; \
	        accurate = $$4 < 0.1 && $$5 < 0.1 && $$8 < 0.1 && absolute($$9 - $$10) <= 0.001; \
	        plane = $$11 < 1e-4 && $$12 < 1e-4 \
	    } \
	    END { \
	        if (NR != 4 || !decreasing || !accurate || !plane) { \
	            print "FAIL: convergence, peak acceleration, timing, or plane-wave check" > "/dev/stderr"; exit 1 \
	        } \
	        print "PASS: " FILENAME \
	    }' "$(output_dir)/convergence.csv"

clean:
	rm -rf -- runs runs-stock
