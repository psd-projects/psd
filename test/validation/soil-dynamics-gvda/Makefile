SHELL = /bin/bash
export LC_ALL = C

NP ?= 4
SHOW_PLOTS ?= 1
START ?= 0
END ?= 311.99
DAMPING ?= 0.05
OUTPUT ?= runs
CASE_DIR ?= $(OUTPUT)
PROFILE ?= baseline
SHEAR_SPEEDS ?= 175., 200., 320.
WINDOW ?= 0
ARCHIVE ?= cache/Dataset501m_10082016.tar.xz
TUTORIAL_DATA ?= prepared
MESH = $(CURDIR)/../../../data/meshes/2D/Geo-Files/Gmsh/gvda-22m.geo
EVENT = prelim_gvda501_datasets/evid14607652
HORIZONTAL = cache/SB_GVA05_HNL_06.csv
VERTICAL = cache/SB_GVDA_HNZ_06.csv
RECORD = cache/record
solver_options = -ksp_type cg -pc_type jacobi -ksp_rtol 1e-12 -ksp_atol 1e-30 -ksp_error_if_not_converged

run: run-baseline run-softened run-transient

run-baseline: $(HORIZONTAL) $(RECORD)
	$(MAKE) run-case CASE_DIR="$(OUTPUT)" PROFILE=baseline WINDOW=0

run-softened: $(HORIZONTAL) $(RECORD)
	$(MAKE) run-case CASE_DIR="$(OUTPUT)/softened" PROFILE=softened WINDOW=1 SHEAR_SPEEDS="149.975, 184.6, 309.12"

run-transient: $(HORIZONTAL) $(RECORD)
	$(MAKE) run-case CASE_DIR="$(OUTPUT)/transient" PROFILE=transient WINDOW=2

run-case:
	$(MAKE) preprocess
	$(MAKE) solve
	$(MAKE) check
	$(MAKE) plot

data: $(HORIZONTAL)

data-vertical: $(VERTICAL)

$(ARCHIVE):
	mkdir -p "$$(dirname "$(ARCHIVE)")"
	curl -fL --retry 2 -o "$(ARCHIVE).part" https://nees.ucsb.edu/portalData/datasets/Dataset501m_10082016.tar.xz
	mv "$(ARCHIVE).part" "$(ARCHIVE)"

$(HORIZONTAL): $(ARCHIVE)
	mkdir -p cache
	tar -xJOf "$(ARCHIVE)" "$(EVENT)/SB_GVA05_HNL_06.csv" > "$(HORIZONTAL).part"
	mv "$(HORIZONTAL).part" "$(HORIZONTAL)"

$(VERTICAL): $(ARCHIVE)
	mkdir -p cache
	tar -xJOf "$(ARCHIVE)" "$(EVENT)/SB_GVDA_HNZ_06.csv" > "$(VERTICAL).part"
	mv "$(VERTICAL).part" "$(VERTICAL)"

build-record: $(RECORD)

$(RECORD): record.cpp
	mkdir -p cache
	$(CXX) $(CPPFLAGS) $(CXXFLAGS) -std=c++17 -O2 -Wall -Wextra record.cpp -o "$(RECORD)"

tutorial-data: $(HORIZONTAL) $(VERTICAL) $(RECORD)
	@set -eu -o pipefail; \
	scratch=$$(mktemp -d); \
	trap 'rm -rf -- "$$scratch"' EXIT; \
	for component in horizontal vertical; do \
	    case "$$component" in \
	        horizontal) input="$(CURDIR)/$(HORIZONTAL)"; dt=0.005; start=40; end=80 ;; \
	        vertical) input="$(CURDIR)/$(VERTICAL)"; dt=0.002; start=5; end=22 ;; \
	    esac; \
	    dest="$(TUTORIAL_DATA)/$$component"; \
	    mkdir -p "$$dest"; \
	    (cd "$$scratch" && "$(CURDIR)/$(RECORD)" prepare "$$input" "$$dt" "$$start" "$$end" "$$component"); \
	    awk -v start="$$start" 'BEGIN { print "record_time_s,obs_0" } \
	        { printf "%.12g,%.12g\n", start+$$1, $$2 }' "$$scratch/observed.txt" > "$$dest/recorded.csv"; \
	    cp "$$scratch/motion.txt" "$$dest/"; \
	done

preprocess: $(HORIZONTAL) $(RECORD)
	@set -eu -o pipefail; \
	for refinement in 1 2; do \
	    ( \
	    mkdir -p "$(CASE_DIR)/refinement-$$refinement"; \
	    cd "$(CASE_DIR)/refinement-$$refinement"; \
	    dt=$$(awk -v n="$$refinement" 'BEGIN {print 0.01/n}'); \
	    "$(CURDIR)/$(RECORD)" prepare "$(CURDIR)/$(HORIZONTAL)" "$$dt" "$(START)" "$(END)"; \
	    gmsh -2 "$(MESH)" -setnumber refinement "$$refinement" -format msh2 -o column.msh > gmsh.log 2>&1; \
	    PSD_PreProcess -problem soildynamics -dimension 2 -lagrange 1 \
	        -multimaterial 3 -timediscretization newmark_beta -withRayleighDamping -pointprobe > preprocess.log 2>&1 || { cat preprocess.log >&2; exit 1; }; \
	    sed -i -E \
	        -e 's@^ *string ThName = .*@  string ThName = "column.msh";@' \
	        -e 's@^( *real\[int\] materialRho *=).*@\1 [2000., 2000., 2200.];@' \
	        -e 's@^( *real\[int\] materialCs *=).*@\1 [$(SHEAR_SPEEDS)];@' \
	        -e 's@^( *real\[int\] materialCp *=).*@\1 [1225., 1525., 1600.];@' \
	        -e '/^ *real tmax *=/,/^ *dt *=/c\  ifstream motion("motion.txt");\n  int samples;\n  real dt;\n  motion >> samples >> dt;\n  real[int] imposed(samples);\n  for (int i=0; i<samples; ++i) motion >> imposed[i];\n  real t = dt, tmax = (samples - 0.5)*dt;' \
	        -e '/^ *int *\[int\] *PAlabels *=/,/\];/c\  int[int] PAlabels = [99];' \
	        -e 's@^ *func v1in = .*@  func v1in = 0.;@' \
	        -e 's@^ *int *\[int\] *LoadLabels *=.*@  int[int] LoadLabels = [99];@' \
	        -e '/^ *real *\[int,int\] *ProbePointCord *=/,/\];/c\  real[int,int] ProbePointCord = [[1.,0.], [1.,-6.], [1.,-15.], [1.,-22.]];' \
	        ControlParameters.edp; \
	    sed -i -E 's@^ *real rayleighMass = .*@  real rayleighMass = 2*$(DAMPING)*(5*pi)*(15*pi)/(20*pi), rayleighStiffness = 2*$(DAMPING)/(20*pi);@' ControlParameters.edp; \
	    sed -i -E '/^;[[:space:]]*$$/i\  + on(4, du1=0) + on(5, du=imposed[int(tt/dt+0.5)])' VariationalFormulations.edp; \
	    sed -i -E \
	        -e '/endProcedure.*Finding point probe indicies/a\  for (int j=0; j<PrankGlobal.n; ++j)\n    assert(PrankGlobal[j] >= 0);\n  if (mpirank == 0)\n    cout << "GVDA MPI ranks: " << mpisize << endl;' \
	        -e 's@^ *set\(A,sparams *=.*@  set(A,sparams="$(solver_options)");@' \
	        LinearFormBuilderAndSolver.edp; \
	    if [ "$(PROFILE)" = transient ]; then \
	    sed -i -E \
	        -e '/^ *macro mu /,/\/\//c\  real gvdaWeakening = 0.;\n  macro mu 1.*(rho*cs^2*(1.-gvdaWeakening*(0.143*(region==11)+0.077*(region==22)+0.034*(region==33)))^2) //' \
	        -e '/^ *macro lambda /,/\/\//c\  macro lambda 1.*(rho*cp^2-2.*mu) //' \
	        ControlParameters.edp; \
	    sed -i -E '/^ *tt  = t;/a\  if (int(t/dt+0.5) % int(0.25/dt+0.5) == 1) {\n    real elapsed = $(START)+t-49.;\n    real weakening = elapsed <= 6. ? max(0.,elapsed/6.) : max(0.,1.-(elapsed-6.)/236.);\n    if (abs(weakening-gvdaWeakening)>1e-12) {\n      gvdaWeakening = weakening;\n      ALoc = soildynamics(Vh,Vh,solver=CG,sym=1);\n      A = ALoc;\n      set(A,sparams="$(solver_options)");\n    }\n  }' \
	        LinearFormBuilderAndSolver.edp; \
	    fi; \
	    ); \
	done

solve:
	@set -eu -o pipefail; \
	if [ "$(NP)" -lt 2 ]; then printf 'Use at least two MPI ranks.\n' >&2; exit 1; fi; \
	for refinement in 1 2; do \
	    ( \
	    cd "$(CASE_DIR)/refinement-$$refinement"; \
	    dt=$$(awk -v n="$$refinement" 'BEGIN {print 0.01/n}'); \
	    printf 'Solving Rayleigh %s with dt=%s s on %s MPI ranks\n' "$(PROFILE)" "$$dt" "$(NP)"; \
	    rm -f -- probe_[0123]_rank_*.data; \
	    PSD_Solve -np "$(NP)" Main.edp -v 0 -ns -nw > solve.log 2>&1 || { \
	        printf 'PSD_Solve failed. See %s/solve.log\n' "$$PWD" >&2; \
	        exit 1; \
	    }; \
	    awk -v ranks="$(NP)" '$$0 == "GVDA MPI ranks: " ranks { found = 1 } END { exit !found }' solve.log; \
	    paste probe_0_rank_*.data probe_1_rank_*.data probe_2_rank_*.data probe_3_rank_*.data | awk -v col="6" '\
	        /^#/ { next } \
	        NF != 28 || $$1 != $$8 || $$1 != $$15 || $$1 != $$22 { \
	            print "Incomplete or misaligned MPI probe output at line " NR > "/dev/stderr"; exit 1 \
	        } \
	        { print $$1, $$col, $$(col+7), $$(col+14), $$(col+21) }' > predicted.txt; \
	    "$(CURDIR)/$(RECORD)" compare "$$dt" "$(START)"; \
	    ); \
	done

gnuplot:
	$(MAKE) plot CASE_DIR="$(OUTPUT)" PROFILE=baseline WINDOW=0
	$(MAKE) plot CASE_DIR="$(OUTPUT)/softened" PROFILE=softened WINDOW=1
	$(MAKE) plot CASE_DIR="$(OUTPUT)/transient" PROFILE=transient WINDOW=2

plot:
	show="$(SHOW_PLOTS)"; \
	if [ -z "$$DISPLAY$$WAYLAND_DISPLAY" ]; then show=0; fi; \
	gnuplot -p -e "show_plot=$$show; plot_window=$(WINDOW)" -c response.gnu \
	    "$(CASE_DIR)/refinement-2" "$(CASE_DIR)/refinement-2/response.png" "$(PROFILE)"

sensitivity-plot:
	show="$(SHOW_PLOTS)"; \
	if [ -z "$$DISPLAY$$WAYLAND_DISPLAY" ]; then show=0; fi; \
	gnuplot -p -e "show_plot=$$show; plot_window=2" -c response.gnu \
	    "$(OUTPUT)/transient/refinement-2" "$(OUTPUT)/sensitivity.png" "Transient softening"

check:
	# Compare the coarse surface trace with the fine trace at common time stamps.
	awk -F, '\
	    FNR == 1 { next } \
	    NR == FNR { coarse[FNR-1] = $$3; stamp[FNR-1] = $$1; count++; next } \
	    FNR % 2 == 0 { \
	        i = FNR/2; if (!(i in coarse) || stamp[i] != $$1) { invalid = 1; exit }; \
	        error += (coarse[i]-$$3)^2; norm += $$3^2; matched++ \
	    } \
	    END { \
	        if (invalid || matched != count || norm <= 0) exit 1; \
	        printf "Surface mesh/time refinement difference: %.4f%%\n", 100*sqrt(error/norm); \
	        if (error/norm > 0.05^2) exit 1 \
	    }' "$(CASE_DIR)/refinement-1/waveforms.csv" "$(CASE_DIR)/refinement-2/waveforms.csv"
	cat "$(CASE_DIR)/refinement-2/metrics.csv"
	awk -F, '\
	    FNR == 1 { next } \
	    $$2 > 0 && $$3 > 0 { n++; error += log($$3/$$2)^2 } \
	    END { if (!n) exit 1; printf "PSA RMS log-ratio: %.4f\n", sqrt(error/n) }' \
	    "$(CASE_DIR)/refinement-2/spectra.csv"

clean:
	rm -rf -- runs
