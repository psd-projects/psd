/**************************************************************************************
*                                                                                     *
*           This file is a part of PSD project                                        *
*                                                                                     *
*       -------------------------------------------------------------------           *
*                                                                                     *
*       Copyright 2019-2026 CEA/DES                                                   *
*                                                                                     *
*       Licensed under the Apache License, Version 2.0  (the "License");              *
*       you may not use this file except in compliance with the License.              *
*       You may obtain a copy of the License at                                       *
*                                                                                     *
*           http://www.apache.org/licenses/LICENSE-2.0                                *
*                                                                                     *
*       Unless required by applicable law or agreed to in writing, software           *
*       distributed under the License is distributed on an  "AS IS"  BASIS,           *
*       WITHOUT  WARRANTIES  OR  CONDITIONS  OF  ANY  KIND,  either express           *
*       or implied. See  the License  for  the  specific language governing           *
*       permissions and limitations under the License.                                *
*                                                                                     *
*       -------------------------------------------------------------------           *
*                                                                                     *
*                                                                                     *
* Comment: Use the -format msh2 format to genrate the mesh                            *
*          Garner Valley, Bonilla et al. (2002), Table 2.                             *
*          https://archuleta.faculty.geol.ucsb.edu/library/pdf/2002-FBetal-BSSA.pdf   * 
*          Depth increases along -y.                                                  *
*                                                                                     *
**************************************************************************************/

DefineConstant[ refinement = {1, Name "refinement", Min 1, Step 1} ];
Mesh.MshFileVersion = 2.2;
Mesh.Binary = 0;

Point(1) = {2, -22, 0};
Point(2) = {2, -15, 0};
Point(3) = {2,  -6, 0};
Point(4) = {2,   0, 0};
Point(5) = {0,   0, 0};
Point(6) = {0,  -6, 0};
Point(7) = {0, -15, 0};
Point(8) = {0, -22, 0};

Line(1) = {1, 2};
Line(2) = {2, 3};
Line(3) = {3, 4};
Line(4) = {4, 5};
Line(5) = {5, 6};
Line(6) = {6, 7};
Line(7) = {7, 8};
Line(8) = {8, 1};
Line(9) = {2, 7};
Line(10) = {3, 6};

Curve Loop(1) = {1, 9, 7, 8};
Curve Loop(2) = {2, 10, 6, -9};
Curve Loop(3) = {3, 4, 5, -10};
Plane Surface(1) = {1};
Plane Surface(2) = {2};
Plane Surface(3) = {3};

Transfinite Curve {1, 7} = 7*refinement + 1;
Transfinite Curve {2, 6} = 9*refinement + 1;
Transfinite Curve {3, 5} = 6*refinement + 1;
Transfinite Curve {4, 8, 9, 10} = 2*refinement + 1;
Transfinite Surface {1, 2, 3} Alternate;

Physical Surface("depth_0_6", 11) = {3};
Physical Surface("depth_6_15", 22) = {2};
Physical Surface("depth_15_22", 33) = {1};
Physical Curve("free_surface", 3) = {4};
Physical Curve("sides", 4) = {1, 2, 3, 5, 6, 7};
Physical Curve("prescribed_base", 5) = {8};
