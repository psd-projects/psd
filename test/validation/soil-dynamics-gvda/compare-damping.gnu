# Usage: gnuplot -c compare-damping.gnu comparison.csv output.png
set terminal pngcairo size 1150,480 enhanced font "Sans,12"
set output ARG2
set datafile separator comma
set datafile columnheaders
set title "Garner Valley horizontal surface acceleration during strong shaking"
set xlabel "Time in archive record (s)"
set ylabel "Acceleration (m/s^2)"
set xrange [48:67]
set grid back lc rgb "#d8dfe5"
set key top right opaque

set style line 1 lc rgb "#21242b" lw 2 pt 6 ps 0.6
set style line 2 lc rgb "#00688b" lw 1.7 dt 2 pt 7 ps 0.55
set style line 3 lc rgb "#a33d15" lw 1.7 dt 3 pt 9 ps 0.6
plot ARG1 using 1:2 with linespoints ls 1 pi 73 title "Recorded", \
     "" using 1:3 with linespoints ls 2 pi 83 title "PSD Rayleigh", \
     "" using 1:4 with linespoints ls 3 pi 97 title "PSD quality factors"
