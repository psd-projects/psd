# Usage: gnuplot -c response.gnu acceleration.csv response.png
set terminal pngcairo size 1100,760 enhanced font "Sans,12"
set output ARG2
set datafile separator comma
set datafile columnheaders
set xrange [0.15:1.8]
set grid xtics ytics back lc rgb "#d8dfe5"
set ylabel "Acceleration (m/s^2)"
set style line 1 lc rgb "#00688b" lw 2 pt 7 ps 0.55 pi 83
set style line 2 lc rgb "#a43722" lw 1.4 dt 2 pt 6 ps 0.7 pi 71

set multiplot layout 2,1 title "PRENOLIN P1 - Linear-elastic seismic site response"
set title "Free surface"
set key top right
plot ARG1 using 1:2 with linespoints ls 1 title "PSD", \
     ARG1 using 1:6 with linespoints ls 2 title "Analytical SH solution"

set title "Soil-rock interface"
set xlabel "Time (s)"
unset key
plot ARG1 using 1:3 with linespoints ls 1, \
     ARG1 using 1:7 with linespoints ls 2
unset multiplot
