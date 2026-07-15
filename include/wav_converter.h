#pragma once

#include <cstdint>
#include <cstddef>
#include <filesystem>
#include <string>

struct ConversionConfig {
    std::filesystem::path inputPath;
    std::filesystem::path outputPath;
    double targetSampleRate = 11000.0;
    std::string variableName = "WAV_DATA";
    bool loopSmoothing = false;
};

struct ConversionResult {
    std::size_t sampleCount;
    double sourceSampleRate;
    double targetSampleRate;
};

ConversionResult convertWavToHeader(const ConversionConfig& config);
