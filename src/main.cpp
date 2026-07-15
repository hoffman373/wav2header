#include "wav_converter.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string_view>

namespace {

void printUsage(std::string_view progName) {
    std::cerr << "Usage: " << progName << " <input.wav> <output.h> [options]\n"
              << "\nOptions:\n"
              << "  --rate <hz>     Target sample rate in Hz (default: 11000)\n"
              << "  --name <var>    C variable name prefix (default: WAV_DATA)\n"
              << "  --loop-smooth   Append a smoothing sample to reduce click on looped playback\n"
              << "\nExample:\n"
              << "  " << progName << " alarm.wav alarm.h --rate 22050 --name ALARM_DATA\n";
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 3) {
        printUsage(argv[0]);
        return 1;
    }

    ConversionConfig config;
    config.inputPath = argv[1];
    config.outputPath = argv[2];

    for (int i = 3; i < argc; ++i) {
        std::string_view arg = argv[i];
        if (arg == "--rate" && i + 1 < argc) {
            config.targetSampleRate = std::stod(argv[++i]);
        } else if (arg == "--name" && i + 1 < argc) {
            config.variableName = argv[++i];
        } else if (arg == "--loop-smooth") {
            config.loopSmoothing = true;
        } else {
            std::cerr << "Unknown argument: " << arg << "\n";
            printUsage(argv[0]);
            return 1;
        }
    }

    if (!std::filesystem::exists(config.inputPath)) {
        std::cerr << "Input file not found: " << config.inputPath << "\n";
        return 1;
    }

    try {
        auto result = convertWavToHeader(config);
        std::cout << "Converted: " << config.inputPath.filename().string() << "\n"
                  << "  Source rate:  " << static_cast<int>(result.sourceSampleRate) << " Hz\n"
                  << "  Target rate:  " << static_cast<int>(result.targetSampleRate) << " Hz\n"
                  << "  Sample count: " << result.sampleCount << "\n"
                  << "  Output:       " << config.outputPath << "\n";
    } catch (const std::exception& e) {
        std::cerr << "Error: " << e.what() << "\n";
        return 1;
    }

    return 0;
}
