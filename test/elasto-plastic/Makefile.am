# Define test scripts
TESTS =
TEST_EXTENSIONS = .sh

if HAVESALOME
MESHDIR2=./../../data/meshes/2D/Geo-Files/Salome/
MESHDIR3=./../../data/meshes/3D/Geo-Files/
else !HAVESALOME
MESHDIR2=./../../data/meshes/2D/Geo-Files/Gmsh/
MESHDIR3=./../../data/meshes/3D/Geo-Files/

TESTS += test_elasto_plastic_native.sh test_elasto_plastic_drucker_prager.sh

if HAVEMGIS
TESTS += test_elasto_plastic_mfront.sh test_elasto_plastic_drucker_prager_mfront.sh
endif
endif

# Make test scripts executable
check_SCRIPTS = $(TESTS)

# Export variables for test environment
AM_TESTS_ENVIRONMENT = \
  export NP='$(NP)'; \
  export MESHDIR2='$(MESHDIR2)'; \
  export MESHDIR3='$(MESHDIR3)';

# Ensure required files are distributed
EXTRA_DIST = $(TESTS)

NP = 4

all-local:
	@echo ""

# This target copies executables and must complete before tests run
copy-executables:
	@cp ./../../src/psd-solve/PSD_Solve ./PSD_Solve
	@cp ./../../src/psd-solve/PSD_Solve_Seq ./PSD_Solve_Seq
	@cp ./../../src/psd-preprocessor/PSD_PreProcess ./PSD_PreProcess

# Make tests depend on executables being copied
$(TESTS): copy-executables

if !HAVESALOME
test_elasto_plastic_native.sh:
	@echo '#!/bin/bash' > $@
	@echo 'set -e' >> $@
	@echo 'echo ""' >> $@
	@echo 'echo "*============================================================*"' >> $@
	@echo 'echo " Parallel 2D native von-Mises elasto-plasticity "' >> $@
	@echo 'echo "*============================================================*"' >> $@
	@echo './PSD_PreProcess -dimension 2 -tractionconditions 1 -problem elasto_plastic -dirichletconditions 2 -model von_mises -testflags > PreProcess-2D_elasto-plasticity_native.log' >> $@
	@echo '! grep -q "load.*mfront" Main.edp' >> $@
	@echo './PSD_Solve -np $(NP) Main.edp -mesh $(MESHDIR2)/quater_cylinder.msh -v 0 -ns -nw > Solve-2D_elasto-plasticity_native.log' >> $@
	@echo '! grep -q "Newton iterations maxed out" Solve-2D_elasto-plasticity_native.log' >> $@
	@echo 'echo "Native von-Mises elasto-plasticity: SUCCESS"' >> $@
	@chmod +x $@

test_elasto_plastic_drucker_prager.sh:
	@echo '#!/bin/bash' > $@
	@echo 'set -e' >> $@
	@echo 'echo ""' >> $@
	@echo 'echo "*============================================================*"' >> $@
	@echo 'echo " Parallel 2D native Drucker-Prager elasto-plasticity "' >> $@
	@echo 'echo "*============================================================*"' >> $@
	@echo './PSD_PreProcess -dimension 2 -problem elasto_plastic -dirichletconditions 4 -model drucker_prager -lagrange 2 -testflags > PreProcess-2D_drucker-prager_native.log' >> $@
	@echo '! grep -q "load.*mfront" Main.edp' >> $@
	@echo './PSD_Solve -np $(NP) Main.edp -mesh $(MESHDIR2)/strip_footing_geomechanics.msh -v 0 -ns -nw > Solve-2D_drucker-prager_native.log' >> $@
	@echo '! grep -q "Newton iterations maxed out" Solve-2D_drucker-prager_native.log' >> $@
	@echo 'test "$$(awk '\''$$1 ~ /^[0-9]+$$/ && NF == 5 {n++} END {print n+0}'\'' Solve-2D_drucker-prager_native.log)" -eq 12' >> $@
	@echo 'echo "Native Drucker-Prager elasto-plasticity: SUCCESS"' >> $@
	@chmod +x $@

if HAVEMGIS
test_elasto_plastic_mfront.sh:
	@echo '#!/bin/bash' > $@
	@echo 'set -e' >> $@
	@echo 'echo ""' >> $@
	@echo 'echo "*============================================================*"' >> $@
	@echo 'echo " Parallel 2D elasto-plasticity with mfront "' >> $@
	@echo 'echo "*============================================================*"' >> $@
	@echo 'echo ""' >> $@
	@echo './PSD_PreProcess -dimension 2 -tractionconditions 1 -problem elasto_plastic -dirichletconditions 2 -model von_mises -useMfront -testflags > PreProcess-2D_elasto-plasticity_Parallel_Mfornt.log' >> $@
	@echo 'grep -q "MaterialHypothesis.*PLANESTRAIN" ControlParameters.edp' >> $@
	@echo 'grep -q "epsilon(Du)" LinearFormBuilderAndSolver.edp' >> $@
	@echo 'grep -q "mfrontStateVariable.*Isv1" LinearFormBuilderAndSolver.edp' >> $@
	@echo 'grep -q "IsvOld1,IsvOld2,IsvOld3,IsvOld4,IsvOld5" FemParameters.edp' >> $@
	@echo 'grep -q "IsvOld1,IsvOld2,IsvOld3,IsvOld4,IsvOld5.*=" LinearFormBuilderAndSolver.edp' >> $@
	@echo 'find . -name ControlParameters.edp -exec sed -i -e "s#../Meshes/2D/#$(MESHDIR2)#g" {} \;' >> $@
	@echo 'find . -name Main.edp -exec sed -i -e "s#../Plugins/#./../ff-files/#g" {} \;' >> $@
	@echo 'find . -name Main.edp -exec sed -i -e "s#mfront#./../../src/plugins/mfront/cpp/mfront#g" {} \;' >> $@
	@echo './PSD_Solve -n $(NP) Main.edp -v 0 -ns -nw > Solve-2D_elasto-plasticity_Parallel_Mfornt.log' >> $@
	@echo '! grep -q "Newton iterations maxed out" Solve-2D_elasto-plasticity_Parallel_Mfornt.log' >> $@
	@echo 'test "$$(awk '\''$$1 ~ /^[0-9]+$$/ && NF == 4 {n++} END {print n+0}'\'' Solve-2D_elasto-plasticity_Parallel_Mfornt.log)" -eq 20' >> $@
	@echo './PSD_PreProcess -dimension 3 -tractionconditions 1 -problem elasto_plastic -dirichletconditions 1 -model von_mises -useMfront -testflags > PreProcess-3D_elasto-plasticity_Mfront.log' >> $@
	@echo 'grep -q "epsilon(Du)" LinearFormBuilderAndSolver.edp' >> $@
	@echo 'grep -q "IsvOld1,IsvOld2,IsvOld3,IsvOld4,IsvOld5,IsvOld6,IsvOld7" FemParameters.edp' >> $@
	@echo 'grep -q "FEQF23d, FEQF23d, FEQF23d, FEQF23d, FEQF23d, FEQF23d" MeshAndFeSpace.edp' >> $@
	@echo 'grep -q "macro Ux du" Macros.edp' >> $@
	@echo 'echo ""' >> $@
	@echo 'echo "*============================================================*"' >> $@
	@echo 'echo " Checking Elasto Plasticity : SUCCESS                      "' >> $@
	@echo 'echo "*============================================================*"' >> $@
	@echo 'echo ""' >> $@
	@chmod +x $@

test_elasto_plastic_drucker_prager_mfront.sh:
	@echo '#!/bin/bash' > $@
	@echo 'set -e' >> $@
	@echo 'echo ""' >> $@
	@echo 'echo "*============================================================*"' >> $@
	@echo 'echo " Parallel 2D Drucker-Prager elasto-plasticity with MFront "' >> $@
	@echo 'echo "*============================================================*"' >> $@
	@echo './PSD_PreProcess -dimension 2 -problem elasto_plastic -dirichletconditions 4 -model drucker_prager -lagrange 2 -useMfront -testflags > PreProcess-2D_drucker-prager_mfront.log' >> $@
	@echo 'grep -q "load.*mfront" Main.edp' >> $@
	@echo 'grep -q "MaterialBehaviour.*DruckerPrager" ControlParameters.edp' >> $@
	@echo 'grep -q "mfrontQuadraturePointsPerCell.*=.*7" LinearFormBuilderAndSolver.edp' >> $@
	@echo './PSD_Solve -np $(NP) Main.edp -mesh $(MESHDIR2)/strip_footing_geomechanics.msh -v 0 -ns -nw > Solve-2D_drucker-prager_mfront.log' >> $@
	@echo '! grep -q "Newton iterations maxed out" Solve-2D_drucker-prager_mfront.log' >> $@
	@echo 'test "$$(awk '\''$$1 ~ /^[0-9]+$$/ && NF == 5 {n++} END {print n+0}'\'' Solve-2D_drucker-prager_mfront.log)" -eq 12' >> $@
	@echo 'echo "MFront Drucker-Prager elasto-plasticity: SUCCESS"' >> $@
	@chmod +x $@
endif
endif

clean-local:
	@echo ""
	@echo "*============================================================*"
	@echo " Cleaning files in :"; pwd
	@echo "*============================================================*"
	@echo ""
	rm  -f *~ *.mesh *.pvd *.vtu *.pvtu *.info *.pdf *.xyz *.dat *.gnu *.output *.csv *.edp-e
	rm  -f *~ *.log *.edp  *.sh *.trs PSD_Solve PSD_PreProcess PSD_Solve_Seq


distclean-local: clean-local
	@echo ""
	@echo "*============================================================*"
	@echo " Cleaning automake generated files"
	@echo "*============================================================*"
	@echo ""
	rm  -rf Makefile Makefile.in
