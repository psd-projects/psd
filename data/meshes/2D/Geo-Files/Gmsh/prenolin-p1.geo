DefineConstant[ refinement = {1, Name "refinement", Min 1, Step 1} ];
Mesh.MshFileVersion = 2.2;
Mesh.Binary = 0;

Point(1) = {-10, 0, 0};
Point(2) = {  0, 0, 0};
Point(3) = { 20, 0, 0};
Point(4) = { 20, 4, 0};
Point(5) = {  0, 4, 0};
Point(6) = {-10, 4, 0};

Line(1) = {1, 2};
Line(2) = {2, 3};
Line(3) = {3, 4};
Line(4) = {4, 5};
Line(5) = {5, 6};
Line(6) = {6, 1};
Line(7) = {2, 5};

Curve Loop(1) = {1, 7, 5, 6};
Curve Loop(2) = {2, 3, 4, -7};
Plane Surface(1) = {1};
Plane Surface(2) = {2};

Transfinite Curve {1, 5} = 10*refinement + 1;
Transfinite Curve {2, 4} = 20*refinement + 1;
Transfinite Curve {3, 6, 7} = 4*refinement + 1;
Transfinite Surface {1, 2} Alternate;

Physical Surface("soil", 11) = {2};
Physical Surface("rock", 22) = {1};
Physical Curve("surface", 3) = {3};
Physical Curve("sides", 4) = {1, 2, 4, 5};
Physical Curve("radiating_base", 5) = {6};
