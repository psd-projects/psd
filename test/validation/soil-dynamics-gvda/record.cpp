#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <numeric>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using Trace = std::vector<double>;
using Records = std::array<Trace, 4>; // 0, 6, 15, 22 m
constexpr std::array<int, 4> depths{0, 6, 15, 22};
constexpr double pi = 3.14159265358979323846;
constexpr double sampleStep = 0.005;

double cosineRamp(double fraction)
{
    return 0.5 * (1.0 - std::cos(pi * std::clamp(fraction, 0.0, 1.0)));
}

std::vector<std::string> splitCsv(const std::string& line)
{
    std::istringstream stream(line);
    std::vector<std::string> fields;
    for (std::string value; std::getline(stream, value, ',');)
        fields.push_back(value);
    return fields;
}

Records readArchiveCsv(const char* path, const std::string& component)
{
    std::ifstream input(path);
    std::string line;
    if (!std::getline(input, line))
        throw std::runtime_error("Cannot read the UCSB CSV header");

    const auto header = splitCsv(line);
    std::array<std::size_t, 4> columns;
    if (component != "horizontal" && component != "vertical")
        throw std::runtime_error("Expected horizontal or vertical component");
    const std::string channel = component == "vertical" ? "HNZ" : "HNA";
    for (std::size_t j = 0; j < columns.size(); ++j) {
        const auto name = "SB_GVDA_" + channel + "_0" + std::to_string(j) + " (cm/s/s)";
        const auto it = std::find(header.begin(), header.end(), name);
        if (it == header.end())
            throw std::runtime_error("Missing channel " + name);
        columns[j] = it - header.begin();
    }

    Records records;
    for (std::size_t row = 0; std::getline(input, line); ++row) {
        const auto fields = splitCsv(line);
        if (fields.size() != header.size()
            || std::abs(std::stod(fields[0]) - row * sampleStep) > 1e-7)
            throw std::runtime_error("Missing or irregular UCSB time sample");
        for (std::size_t j = 0; j < records.size(); ++j)
            records[j].push_back(0.01 * std::stod(fields[columns[j]]));
    }
    return records;
}

double lowpassKernel(double time, double passEdge, double stopEdge)
{
    const double width = stopEdge - passEdge;
    const double k = 2 * pi * time;
    if (k == 0)
        return passEdge + stopEdge;
    const double ratio = 2 * width * time;
    if (std::abs(1 - ratio * ratio) < 1e-10)
        return 0.5 * width * std::cos(k * passEdge);
    return (std::sin(k * passEdge) + std::sin(k * stopEdge))
           / (k * (1 - ratio * ratio));
}

Trace makeBandpassKernel()
{
    // A symmetric FIR gives zero phase shift. Subtract raised-cosine
    // lowpasses to retain the benchmark's original transition bands.
    constexpr double support = 40.0;
    constexpr int halfWidth = support / sampleStep;
    Trace kernel(2 * halfWidth + 1);
    for (int i = 0; i <= halfWidth; ++i) {
        const double time = i * sampleStep;
        const double value = sampleStep * cosineRamp((support - time) / 10.0)
                           * (lowpassKernel(time, 12.0, 16.0)
                              - lowpassKernel(time, 0.3, 0.6));
        kernel[halfWidth - i] = kernel[halfWidth + i] = value;
    }
    // Enforce zero DC gain after truncation.
    kernel[halfWidth] -= std::accumulate(kernel.begin(), kernel.end(), 0.0);
    return kernel;
}

Trace condition(const Trace& data, std::size_t start, std::size_t end)
{
    const std::size_t quietSamples = std::lround(10.0 / sampleStep);
    const double bias = std::accumulate(data.begin(), data.begin() + quietSamples, 0.0) / quietSamples;
    Trace record(data.begin() + start, data.begin() + end + 1);
    for (std::size_t i = 0; i < record.size(); ++i) {
        const double edgeTime = sampleStep * std::min(i, record.size() - 1 - i);
        record[i] = (record[i] - bias) * cosineRamp(edgeTime / 2.0);
    }

    static const Trace kernel = makeBandpassKernel();
    Trace padded(record.size() + kernel.size() - 1, 0.0);
    std::copy(record.begin(), record.end(), padded.begin() + kernel.size() / 2);
    for (std::size_t i = 0; i < record.size(); ++i) {
        const double edgeTime = sampleStep * std::min(i, record.size() - 1 - i);
        record[i] = std::inner_product(kernel.begin(), kernel.end(), padded.begin() + i, 0.0)
                  * cosineRamp(edgeTime);
    }
    return record;
}

void prepare(const char* path, double dt, double startTime, double endTime, const std::string& component)
{
    auto records = readArchiveCsv(path, component);
    const auto start = std::lround(startTime / sampleStep);
    const auto end = std::lround(endTime / sampleStep);
    if (start < 0 || end <= start || end >= static_cast<long>(records[0].size())
        || records[0].size() < 2000 || dt <= 0.0 || dt > 0.02)
        throw std::runtime_error("Invalid record window or integration step");
    for (auto& trace : records)
        trace = condition(trace, start, end);

    const double duration = (end - start) * sampleStep;
    const auto steps = std::lround(duration / dt);
    if (std::abs(steps * dt - duration) > 1e-8)
        throw std::runtime_error("Integration step does not divide the record window");

    std::ofstream motion("motion.txt");
    std::ofstream reference("observed.txt");
    motion << std::setprecision(16) << steps + 1 << ' ' << dt << '\n';
    reference << std::setprecision(16);
    double previousAcceleration = 0, velocity = 0, displacement = 0;
    for (long i = 0; i <= steps; ++i) {
        const double position = std::min(i * dt / sampleStep, double(end - start));
        const auto j = static_cast<std::size_t>(position);
        const auto next = std::min(j + 1, records[0].size() - 1);
        std::array<double, 4> sample;
        for (std::size_t channel = 0; channel < sample.size(); ++channel) {
            const auto& trace = records[channel];
            sample[channel] = trace[j] + (position - j) * (trace[next] - trace[j]);
        }
        if (i > 0) {
            // Integrate with the same average-acceleration Newmark update as PSD.
            const double nextVelocity = velocity + 0.5 * dt * (previousAcceleration + sample[3]);
            displacement += 0.5 * dt * (velocity + nextVelocity);
            velocity = nextVelocity;
        }
        previousAcceleration = sample[3];
        motion << displacement << '\n';
        reference << i * dt;
        for (double acceleration : sample)
            reference << ' ' << acceleration;
        reference << '\n';
    }
    if (!motion || !reference)
        throw std::runtime_error("Cannot write prepared motion");
}

Records readTraces(const char* path, double dt, bool includesZero)
{
    std::ifstream input(path);
    Records records;
    if (!includesZero)
        for (auto& trace : records)
            trace.push_back(0.0);
    for (double time; input >> time;) {
        if (std::abs(time - records[0].size() * dt) > 1e-7)
            throw std::runtime_error(std::string("Unexpected time in ") + path);
        for (auto& trace : records) {
            double value;
            if (!(input >> value) || !std::isfinite(value))
                throw std::runtime_error(std::string("Invalid acceleration in ") + path);
            trace.push_back(value);
        }
    }
    if (!input.eof() || records[0].size() < 2)
        throw std::runtime_error(std::string("Invalid trace file ") + path);
    return records;
}

double peak(const Trace& a)
{
    return std::max(std::abs(*std::min_element(a.begin(), a.end())),
                    std::abs(*std::max_element(a.begin(), a.end())));
}

double discrepancy(const Trace& observed, const Trace& predicted)
{
    double squaredError = 0;
    for (std::size_t i = 0; i < observed.size(); ++i)
        squaredError += std::pow(observed[i] - predicted[i], 2);
    return std::sqrt(squaredError / std::inner_product(observed.begin(), observed.end(), observed.begin(), 0.0));
}

void checkHarmonic(double dt, double frequency, double speed, double quality)
{
    const auto predicted = readTraces("predicted.txt", dt, false);
    const double omega = 2 * pi * frequency;
    const double discreteOmega = 2 / dt * std::tan(omega * dt / 2);
    const std::complex<double> imaginary{0, 1};
    const auto k = discreteOmega / (speed * std::sqrt(1.0 + imaginary * discreteOmega / (omega * quality)));
    const auto first = static_cast<std::size_t>(std::ceil(18.0 / dt));
    if (predicted[0].size() <= first)
        throw std::runtime_error("Harmonic check requires a record beyond 18 s");

    // Exact spatial solution of the time-discrete steady harmonic column.
    // The base amplitude is 1 mm and the surface is free of traction.
    std::ofstream metrics("harmonic.csv");
    metrics << "depth_m,relative_l2_vs_analytic\n";
    double worst = 0;
    for (std::size_t j = 0; j < depths.size(); ++j) {
        const auto amplitude = -0.001 * discreteOmega * discreteOmega
                               * std::cos(k * double(depths[j])) / std::cos(k * 22.0);
        Trace reference;
        for (auto i = first; i < predicted[j].size(); ++i)
            reference.push_back(std::real(amplitude * std::exp(imaginary * omega * (i * dt))));
        const double error = discrepancy(reference, Trace(predicted[j].begin() + first, predicted[j].end()));
        worst = std::max(worst, error);
        metrics << depths[j] << ',' << error << '\n';
    }
    if (!metrics || worst > 0.03)
        throw std::runtime_error("Harmonic attenuation or phase error exceeds 3%; see harmonic.csv");
}

double psa(const Trace& acceleration, double dt, double period)
{
    // Average-acceleration Newmark integration of a unit-mass oscillator.
    const double omega = 2 * pi / period;
    const double stiffness = omega * omega;
    const double damping = 0.1 * omega;
    const int substeps = std::max(1, static_cast<int>(std::ceil(40 * dt / period)));
    const double step = dt / substeps;
    const double denominator = 1 + damping * step / 2 + stiffness * step * step / 4;
    double u = 0, v = 0, a = -acceleration[0], maximum = 0;
    const std::size_t end = acceleration.size() + std::ceil(period / dt);
    for (std::size_t i = 1; i < end; ++i) {
        const double left = i - 1 < acceleration.size() ? acceleration[i - 1] : 0;
        const double right = i < acceleration.size() ? acceleration[i] : 0;
        for (int j = 1; j <= substeps; ++j) {
            const double up = u + step * v + step * step * a / 4;
            const double vp = v + 0.5 * step * a;
            const double ground = left + double(j) / substeps * (right - left);
            a = (-ground - damping * vp - stiffness * up) / denominator;
            u = up + step * step * a / 4;
            v = vp + 0.5 * step * a;
            maximum = std::max(maximum, std::abs(u));
        }
    }
    return stiffness * maximum;
}

void compare(double dt, double start)
{
    const auto observed = readTraces("observed.txt", dt, true);
    const auto predicted = readTraces("predicted.txt", dt, false);
    const auto n = observed[0].size();
    if (predicted[0].size() != n)
        throw std::runtime_error("Observed and PSD sample counts differ");

    std::ofstream wave("waveforms.csv"), metrics("metrics.csv");
    wave << std::setprecision(12)
         << "record_time_s,obs_0,psd_0,obs_6,psd_6,obs_15,psd_15,obs_22,psd_22\n";
    for (std::size_t i = 0; i < n; ++i) {
        wave << start + i * dt;
        for (std::size_t j = 0; j < depths.size(); ++j)
            wave << ',' << observed[j][i] << ',' << predicted[j][i];
        wave << '\n';
    }
    metrics << std::setprecision(10)
            << "depth_m,observed_pga_m_s2,psd_pga_m_s2,relative_l2,correlation\n";
    for (std::size_t j = 0; j < depths.size(); ++j) {
        const double oo = std::inner_product(observed[j].begin(), observed[j].end(), observed[j].begin(), 0.0);
        const double pp = std::inner_product(predicted[j].begin(), predicted[j].end(), predicted[j].begin(), 0.0);
        const double op = std::inner_product(observed[j].begin(), observed[j].end(), predicted[j].begin(), 0.0);
        metrics << depths[j] << ',' << peak(observed[j]) << ',' << peak(predicted[j]) << ','
                << discrepancy(observed[j], predicted[j]) << ',' << op / std::sqrt(oo * pp) << '\n';
    }

    std::ofstream spectra("spectra.csv");
    spectra << "period_s,observed_psa_m_s2,psd_psa_m_s2\n";
    for (int i = 0; i <= 45; ++i) {
        const double period = 0.1 * std::pow(20.0, i / 45.0);
        spectra << period << ',' << psa(observed[0], dt, period) << ',' << psa(predicted[0], dt, period) << '\n';
    }
    if (discrepancy(observed[3], predicted[3]) > 1e-4)
        throw std::runtime_error("PSD does not reproduce the prescribed within motion at the base");
    if (!wave || !metrics || !spectra)
        throw std::runtime_error("Cannot write comparison products");
}

int main(int argc, char** argv)
{
    try {
        if ((argc == 6 || argc == 7) && std::string(argv[1]) == "prepare")
            prepare(argv[2], std::stod(argv[3]), std::stod(argv[4]), std::stod(argv[5]),
                    argc == 7 ? argv[6] : "horizontal");
        else if (argc == 4 && std::string(argv[1]) == "compare")
            compare(std::stod(argv[2]), std::stod(argv[3]));
        else if (argc == 6 && std::string(argv[1]) == "harmonic")
            checkHarmonic(std::stod(argv[2]), std::stod(argv[3]), std::stod(argv[4]), std::stod(argv[5]));
        else
            throw std::runtime_error("Usage: record prepare CSV DT START END [COMPONENT] | record compare DT START | record harmonic DT FREQ SPEED Q");
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
