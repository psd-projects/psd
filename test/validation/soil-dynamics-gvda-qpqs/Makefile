SHELL = /bin/bash
export LC_ALL = C

NP ?= 4
SHOW_PLOTS ?= 1
QUALITY_HZ ?= 5
QP ?= 15
QS ?= 10
OUTPUT ?= runs
CASE_DIR ?= $(OUTPUT)/recorded-horizontal
COMPONENT ?= horizontal
INPUT ?= recorded
START ?= 40
END ?= 80
STEP ?= 0.01
REFINEMENTS ?= 1 2
COLUMN ?= 6
SIDE ?= du1
DRIVEN ?= du
SPEED ?= 80
QUALITY ?= $(QS)
CHANNEL ?= SB_GVA05_HNL_06.csv
RHO ?= 2000., 2000., 2200.
VP ?= 1225., 1525., 1600.
VS ?= 175., 200., 320.
MESH = $(CURDIR)/../../../data/meshes/2D/Geo-Files/Gmsh/gvda-22m.geo
RAYLEIGH = $(CURDIR)/../soil-dynamics-gvda
RECORD = $(RAYLEIGH)/cache/record

run: run-horizontal run-vertical verify

run-horizontal: data build-record
	$(MAKE) run-case COMPONENT=horizontal CASE_DIR="$(OUTPUT)/recorded-horizontal"
	$(MAKE) plot-horizontal

run-vertical: data build-record
	$(MAKE) run-case COMPONENT=vertical CASE_DIR="$(OUTPUT)/recorded-vertical" \
	    START=5 END=22 STEP=0.004 COLUMN=7 SIDE=du DRIVEN=du1 CHANNEL=SB_GVDA_HNZ_06.csv
	$(MAKE) arrival CASE_DIR="$(OUTPUT)/recorded-vertical"
	$(MAKE) plot-vertical

run-case:
	$(MAKE) preprocess
	$(MAKE) solve
	$(MAKE) check

verify: verify-horizontal verify-vertical

verify-horizontal: build-record
	$(MAKE) harmonic COMPONENT=horizontal CASE_DIR="$(OUTPUT)/harmonic-horizontal"

verify-vertical: build-record
	$(MAKE) harmonic COMPONENT=vertical CASE_DIR="$(OUTPUT)/harmonic-vertical" \
	    COLUMN=7 SIDE=du DRIVEN=du1 SPEED=160 QUALITY="$(QP)"

harmonic:
	$(MAKE) preprocess INPUT=harmonic STEP=0.01 REFINEMENTS=2 \
	    RHO="2000., 2000., 2000." VP="160., 160., 160." VS="80., 80., 80."
	$(MAKE) solve INPUT=harmonic STEP=0.01 REFINEMENTS=2

data:
	$(MAKE) -C ../soil-dynamics-gvda data data-vertical

build-record:
	$(MAKE) -C ../soil-dynamics-gvda build-record

preprocess:
	@set -eu -o pipefail; \
	for refinement in $(REFINEMENTS); do \
	    ( \
	    mkdir -p "$(CASE_DIR)/refinement-$$refinement"; \
	    cd "$(CASE_DIR)/refinement-$$refinement"; \
	    dt=$$(awk -v n="$$refinement" 'BEGIN {print $(STEP)/n}'); \
	    if [ "$(INPUT)" = harmonic ]; then \
	    awk -v dt="$$dt" -v freq="$(QUALITY_HZ)" 'BEGIN { \
	        pi=atan2(0,-1); steps=int(24/dt+0.5); printf "%d %.16g\n", steps+1, dt; \
	        for (i=0;i<=steps;i++) { \
	            t=i*dt; ramp=t<4 ? (1-cos(pi*t/4))/2 : 1; \
	            printf "%.16g\n", 0.001*ramp*cos(2*pi*freq*t) \
	        } \
	    }' > motion.txt; \
	    else \
	        "$(RECORD)" prepare "$(RAYLEIGH)/cache/$(CHANNEL)" "$$dt" "$(START)" "$(END)" "$(COMPONENT)"; \
	    fi; \
	    gmsh -2 "$(MESH)" -setnumber refinement "$$refinement" -format msh2 -o column.msh > gmsh.log 2>&1; \
	    PSD_PreProcess -problem soildynamics -dimension 2 -lagrange 1 \
	        -multimaterial 3 -timediscretization newmark_beta -withQualityFactorDamping -pointprobe > preprocess.log 2>&1 || { cat preprocess.log >&2; exit 1; }; \
	    sed -i -E \
	        -e 's@^ *string ThName = .*@  string ThName = "column.msh";@' \
	        -e 's@^( *real\[int\] materialRho *=).*@\1 [$(RHO)];@' \
	        -e 's@^( *real\[int\] materialCs *=).*@\1 [$(VS)];@' \
	        -e 's@^( *real\[int\] materialCp *=).*@\1 [$(VP)];@' \
	        -e 's@^ *real qualityFrequency = .*@  real qualityFrequency = $(QUALITY_HZ);@' \
	        -e 's@^ *real\[int\] materialQP = .*@  real[int] materialQP = [$(QP), $(QP), $(QP)];@' \
	        -e 's@^ *real\[int\] materialQS = .*@  real[int] materialQS = [$(QS), $(QS), $(QS)];@' \
	        -e '/^ *real tmax *=/,/^ *dt *=/c\  ifstream motion("motion.txt");\n  int samples;\n  real dt;\n  motion >> samples >> dt;\n  real[int] imposed(samples);\n  for (int i=0; i<samples; ++i) motion >> imposed[i];\n  real t = dt, tmax = (samples - 0.5)*dt;' \
	        -e '/^ *int *\[int\] *PAlabels *=/,/\];/c\  int[int] PAlabels = [99];' \
	        -e 's@^ *func v1in = .*@  func v1in = 0.;@' \
	        -e 's@^ *int *\[int\] *LoadLabels *=.*@  int[int] LoadLabels = [99];@' \
	        -e '/^ *real *\[int,int\] *ProbePointCord *=/,/\];/c\  real[int,int] ProbePointCord = [[1.,0.], [1.,-6.], [1.,-15.], [1.,-22.]];' \
	        ControlParameters.edp; \
	    sed -i -E '/^;[[:space:]]*$$/i\  + on(4, $(SIDE)=0) + on(5, $(DRIVEN)=imposed[int(tt/dt+0.5)])' VariationalFormulations.edp; \
	    sed -i -E \
	        -e '/endProcedure.*Finding point probe indicies/a\  for (int j=0; j<PrankGlobal.n; ++j)\n    assert(PrankGlobal[j] >= 0);\n  if (mpirank == 0)\n    cout << "GVDA MPI ranks: " << mpisize << endl;' \
	        -e 's@^ *set\(A,sparams *=.*@  set(A,sparams="-ksp_type cg -pc_type jacobi -ksp_rtol 1e-12 -ksp_atol 1e-30 -ksp_error_if_not_converged");@' \
	        LinearFormBuilderAndSolver.edp; \
	    ); \
	done

solve:
	@set -eu -o pipefail; \
	if [ "$(NP)" -lt 2 ]; then printf 'Use at least two MPI ranks.\n' >&2; exit 1; fi; \
	for refinement in $(REFINEMENTS); do \
	    ( \
	    cd "$(CASE_DIR)/refinement-$$refinement"; \
	    dt=$$(awk -v n="$$refinement" 'BEGIN {print $(STEP)/n}'); \
	    printf 'Solving %s %s with dt=%s s on %s MPI ranks\n' "$(INPUT)" "$(COMPONENT)" "$$dt" "$(NP)"; \
	    rm -f -- probe_[0123]_rank_*.data; \
	    PSD_Solve -np "$(NP)" Main.edp -v 0 -ns -nw > solve.log 2>&1 || { \
	        printf 'PSD_Solve failed. See %s/solve.log\n' "$$PWD" >&2; \
	        exit 1; \
	    }; \
	    awk -v ranks="$(NP)" '$$0 == "GVDA MPI ranks: " ranks { found = 1 } END { exit !found }' solve.log; \
	    paste probe_0_rank_*.data probe_1_rank_*.data probe_2_rank_*.data probe_3_rank_*.data | awk -v col="$(COLUMN)" '\
	        /^#/ { next } \
	        NF != 28 || $$1 != $$8 || $$1 != $$15 || $$1 != $$22 { \
	            print "Incomplete or misaligned MPI probe output at line " NR > "/dev/stderr"; exit 1 \
	        } \
	        { print $$1, $$col, $$(col+7), $$(col+14), $$(col+21) }' > predicted.txt; \
	    if [ "$(INPUT)" = harmonic ]; then \
	        "$(RECORD)" harmonic "$$dt" "$(QUALITY_HZ)" "$(SPEED)" "$(QUALITY)"; \
	        cat harmonic.csv; \
	    else \
	        "$(RECORD)" compare "$$dt" "$(START)"; \
	    fi; \
	    ); \
	done

gnuplot: plot-horizontal plot-vertical

plot-horizontal:
	show="$(SHOW_PLOTS)"; \
	if [ -z "$$DISPLAY$$WAYLAND_DISPLAY" ]; then show=0; fi; \
	gnuplot -p -e "show_plot=$$show; plot_window=3" -c "$(RAYLEIGH)/response.gnu" \
	    "$(OUTPUT)/recorded-horizontal/refinement-2" "$(OUTPUT)/recorded-horizontal/refinement-2/response.png" "horizontal, Qp/Qs" "Simulated window"

plot-vertical:
	show="$(SHOW_PLOTS)"; \
	if [ -z "$$DISPLAY$$WAYLAND_DISPLAY" ]; then show=0; fi; \
	gnuplot -p -e "show_plot=$$show; plot_window=4" -c "$(RAYLEIGH)/response.gnu" \
	    "$(OUTPUT)/recorded-vertical/refinement-2" "$(OUTPUT)/recorded-vertical/refinement-2/response.png" "vertical, Qp/Qs" "Simulated window" 11 18 "Early vertical arrivals"

arrival:
	awk -F, -v start="11" -v end="18" '\
	    function abs(x) { return x < 0 ? -x : x } \
	    NR > 1 && $$1 >= start && $$1 <= end { \
	        n++; for(j=0;j<4;j++) { \
	            obs=$$(2+2*j); sim=$$(3+2*j); error[j]+=(obs-sim)^2; \
	            oo[j]+=obs^2; ss[j]+=sim^2; os[j]+=obs*sim; \
	            if(abs(obs)>peakObs[j]) peakObs[j]=abs(obs); \
	            if(abs(sim)>peakSim[j]) peakSim[j]=abs(sim) \
	        } \
	    } \
	    END { \
	        if (!n) exit 1; \
	        split("0 6 15 22", depth, " "); \
	        print "depth_m,observed_pga_m_s2,psd_pga_m_s2,relative_l2,correlation"; \
	        for(j=0;j<4;j++) printf "%d,%.8g,%.8g,%.8g,%.8g\n", depth[j+1], peakObs[j], peakSim[j], sqrt(error[j]/oo[j]), os[j]/sqrt(oo[j]*ss[j]) \
	    }' "$(CASE_DIR)/refinement-2/waveforms.csv" > "$(CASE_DIR)/refinement-2/arrival.csv"
	cat "$(CASE_DIR)/refinement-2/arrival.csv"

check:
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

clean:
	rm -rf -- runs
