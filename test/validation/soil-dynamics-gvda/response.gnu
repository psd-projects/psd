# Usage: gnuplot -c response.gnu results_directory [output.png] [profile_label] [window_title] [detail_start detail_end detail_title]
# Add -p -e 'show_plot=1' before -c to keep an interactive window open.
show_plot = exists("show_plot") ? show_plot : 0
plot_window = exists("plot_window") ? plot_window : 0
set terminal push
set terminal pngcairo size 1150,800 enhanced font "Sans,12"
waveforms = ARG1 . "/waveforms.csv"
set output (ARGC > 1 ? ARG2 : ARG1 . "/response.png")
profile = (ARGC > 2 ? " - " . ARG3 : "")
set datafile separator comma
set datafile columnheaders
set grid back lc rgb "#d8dfe5"
set style line 1 lc rgb "#21242b" lw 1.6 pt 6 ps 0.55
set style line 2 lc rgb "#00688b" lw 1.7 pt 7 ps 0.5
set key top right opaque
set xlabel "Time in archive record (s)"
set ylabel "Acceleration (m/s^2)"
stats waveforms using 1:(abs(column(2))) nooutput
recordStart = STATS_min_x
recordEnd = STATS_max_x
peakTime = STATS_pos_max_y
halfWindow = (recordEnd - recordStart < 38 ? (recordEnd - recordStart)/4 : 9.5)
zoomStart = (recordStart <= 48 && recordEnd >= 67 ? 48 : (peakTime - halfWindow < recordStart ? recordStart : peakTime - halfWindow))
zoomEnd = (recordStart <= 48 && recordEnd >= 67 ? 67 : (peakTime + halfWindow > recordEnd ? recordEnd : peakTime + halfWindow))
detailTitle = "Strong shaking"
if (ARGC >= 7 && real(ARG5) >= recordStart && real(ARG6) <= recordEnd && real(ARG5) < real(ARG6)) {
    zoomStart = real(ARG5)
    zoomEnd = real(ARG6)
    detailTitle = ARG7
}

do for [view=0:show_plot] {
    if (view == 1) {
        unset output
        set terminal pop
        if (GPVAL_TERM eq "qt" || GPVAL_TERM eq "wxt" || GPVAL_TERM eq "x11") {
            eval sprintf("set terminal %s %d", GPVAL_TERM, plot_window)
        }
    }

    set multiplot layout 2,1 title ("Garner Valley surface acceleration - 2010 El Mayor-Cucapah earthquake" . profile)
    set title (ARGC > 3 ? ARG4 : "Full record")
    set xrange [recordStart:recordEnd]
    plot waveforms using 1:2 with linespoints ls 1 pi 503 title "Recorded", \
         waveforms using 1:3 with linespoints ls 2 pi 503 title "PSD"

    set title detailTitle
    set xrange [zoomStart:zoomEnd]
    plot waveforms using 1:2 with linespoints ls 1 pi 83 title "Recorded", \
         waveforms using 1:3 with linespoints ls 2 pi 83 title "PSD"
    unset multiplot
}
unset output
