# Usage: awk -v col=6 -f tutorial-waveforms.awk recorded.csv probe_0_rank_*.data
BEGIN { references = 0 }

FNR == NR {
    if (FNR == 1) {
        print "record_time_s,obs_0,psd_0"
        next
    }
    split($0, fields, ",")
    time[references] = fields[1]
    observed[references] = fields[2]
    if (references == 0)
        printf "%s,%s,0\n", time[references], observed[references]
    references++
    next
}

/^#/ { next }

{
    sample++
    offset = $1 - (time[sample] - time[0])
    if (NF != 7 || !(sample in time) || offset < -1e-8 || offset > 1e-8) {
        printf "Surface probe does not match the recorded time grid at sample %d.\n", sample > "/dev/stderr"
        invalid = 1
        exit 1
    }
    printf "%s,%s,%.12g\n", time[sample], observed[sample], $col
}

END {
    if (!invalid && (references < 2 || sample != references - 1)) {
        print "Surface probe and recorded sample counts differ." > "/dev/stderr"
        exit 1
    }
}
