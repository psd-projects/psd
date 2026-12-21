# Inputs: h, dt, triangles, and the CSV path. Read response.txt from PSD.

function absolute(value) {
    return value < 0 ? -value : value
}

function ricker(time, phase) {
    phase = pi * 4 * time
    if (phase^2 > 700)
        return 0
    return (1 - 2 * phase^2) * exp(-phase^2)
}

# Sum paired upgoing and downgoing waves in the soil layer.
function reference(time, depth, echo, distance, weight, sum) {
    time -= pulseCenter
    weight = transmission
    for (echo = 0; echo < 64; echo++) {
        distance = (2 * echo + 1) * soilHeight
        sum += weight * (ricker(time - (distance - depth) / soilSpeed) + \
                         ricker(time - (distance + depth) / soilSpeed))
        weight *= reflection
    }
    return sum
}

BEGIN {
    pi = atan2(0, -1)
    soilHeight = 20
    soilSpeed = 300
    soilImpedance = 2000 * soilSpeed
    rockImpedance = 2500 * 1000
    pulseCenter = 0.375
    transmission = rockImpedance / (rockImpedance + soilImpedance)
    reflection = (soilImpedance - rockImpedance) / (rockImpedance + soilImpedance)
    print "time_s,surface_psd_m_s2,interface_psd_m_s2,surface_edge_m_s2,"           "surface_normal_m_s2,surface_reference_m_s2,interface_reference_m_s2" > csv
}

{
    if (NF != 5 || absolute($1 - NR * dt) > 1e-10) {
        invalid = 1
        exit
    }
    for (column = 1; column <= NF; column++) {
        if ($column !~ /^[-+]?([0-9]+([.][0-9]*)?|[.][0-9]+)([eE][-+]?[0-9]+)?$/) {
            invalid = 1
            exit
        }
    }

    surface = reference($1, 0)
    interface = reference($1, soilHeight)
    printf "%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g\n",            $1, $2, $3, $4, $5, surface, interface > csv

    surfaceError += ($2 - surface)^2
    interfaceError += ($3 - interface)^2
    surfaceNorm += surface^2
    interfaceNorm += interface^2

    if (absolute($2) > pga) {
        pga = absolute($2)
        peakTime = $1
    }
    if (absolute(surface) > referencePga) {
        referencePga = absolute(surface)
        referencePeakTime = $1
    }
    if (absolute($5) > normalPeak)
        normalPeak = absolute($5)
    if (absolute($4 - $2) > edgeDifference)
        edgeDifference = absolute($4 - $2)
}

END {
    if (invalid || NR != int(3 / dt + 0.5) || surfaceNorm <= 0 || interfaceNorm <= 0) {
        print "Incomplete or invalid PSD response: " FILENAME > "/dev/stderr"
        exit 1
    }
    printf "%.12g,%.12g,%d,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g,%.12g\n",            h, dt, triangles, 100 * sqrt(surfaceError / surfaceNorm),            100 * sqrt(interfaceError / interfaceNorm), pga, referencePga,            100 * absolute(pga / referencePga - 1), peakTime, referencePeakTime,            normalPeak, edgeDifference
}
