#define DR_WAV_IMPLEMENTATION
#include "dr_wav.h"
#include "wav_converter.h"

#include <samplerate.h>

#include <algorithm>
#include <fstream>
#include <stdexcept>
#include <vector>

struct WavData {
    std::vector<float> interleaved;
    uint32_t channels;
    uint32_t sampleRate;
    uint64_t frameCount;
};

static WavData loadWav(const std::filesystem::path& path) {
    drwav wav;
    if (!drwav_init_file(&wav, path.c_str(), nullptr)) {
        throw std::runtime_error("Failed to open WAV file: " + path.string());
    }
    WavData data;
    data.channels = wav.channels;
    data.sampleRate = wav.sampleRate;
    data.frameCount = wav.totalPCMFrameCount;
    data.interleaved.resize(data.frameCount * data.channels);
    drwav_read_pcm_frames_f32(&wav, data.frameCount, data.interleaved.data());
    drwav_uninit(&wav);
    return data;
}

static std::vector<float> downmixToMono(const WavData& wav) {
    std::vector<float> mono(wav.frameCount);
    if (wav.channels == 1) {
        mono = wav.interleaved;
    } else {
        for (std::size_t i = 0; i < wav.frameCount; ++i) {
            float sum = 0.0f;
            for (uint32_t c = 0; c < wav.channels; ++c) {
                sum += wav.interleaved[i * wav.channels + c];
            }
            mono[i] = sum / static_cast<float>(wav.channels);
        }
    }
    return mono;
}

static std::vector<float> resampleAudio(const std::vector<float>& mono, uint32_t sourceSampleRate, double targetSampleRate) {
    const double ratio = targetSampleRate / sourceSampleRate;
    const std::size_t outputFrames = static_cast<std::size_t>(
        static_cast<double>(mono.size()) * ratio) + 1;
    std::vector<float> resampled(outputFrames);

    SRC_DATA srcData{};
    srcData.data_in = mono.data();
    srcData.data_out = resampled.data();
    srcData.input_frames = static_cast<long>(mono.size());
    srcData.output_frames = static_cast<long>(outputFrames);
    srcData.src_ratio = ratio;

    const int error = src_simple(&srcData, SRC_SINC_BEST_QUALITY, 1);
    if (error != 0) {
        throw std::runtime_error(std::string("Resampling failed: ") + src_strerror(error));
    }
    resampled.resize(static_cast<std::size_t>(srcData.output_frames_gen));
    return resampled;
}

static std::vector<uint8_t> normalizeToUint8(const std::vector<float>& samples) {
    const float minVal = *std::min_element(samples.begin(), samples.end());
    const float maxVal = *std::max_element(samples.begin(), samples.end());
    const float range = maxVal - minVal;

    std::vector<uint8_t> normalized(samples.size());
    std::transform(samples.begin(), samples.end(), normalized.begin(),
        [minVal, range](float v) -> uint8_t {
            return static_cast<uint8_t>((v - minVal) / range * 255.0f);
        });
    return normalized;
}

static void writeHeaderFile(const ConversionConfig& config, const std::vector<uint8_t>& samples) {
    std::ofstream out(config.outputPath);
    if (!out) {
        throw std::runtime_error("Failed to open output file: " + config.outputPath.string());
    }

    out << "/*    File " << config.inputPath.filename().string() << "\r\n"
        << " *    Sample rate " << static_cast<int>(config.targetSampleRate) << " Hz\r\n"
        << " */\r\n"
        << "#define " << config.variableName << "_LENGTH " << samples.size() << " \r\n\r\n"
        << "uint8_t " << config.variableName << "[] = {\r\n    ";

    constexpr int itemsPerLine = 16;
    int itemsOnLine = itemsPerLine;

    const bool smooth = config.loopSmoothing;
    const uint8_t smoothValue = static_cast<uint8_t>(
        (static_cast<int>(samples.front()) + static_cast<int>(samples.back())) / 2);
    const std::size_t totalValues = samples.size() + (smooth ? 1 : 0);

    for (std::size_t i = 0; i < totalValues; ++i) {
        const uint8_t value = (i < samples.size()) ? samples[i] : smoothValue;
        out << static_cast<int>(value);
        const bool last = (i + 1 == totalValues);
        if (last) {
            out << "    \r\n};\r\n";
        } else if (--itemsOnLine > 0) {
            out << ',';
        } else {
            itemsOnLine = itemsPerLine;
            out << ",\r\n    ";
        }
    }
}

ConversionResult convertWavToHeader(const ConversionConfig& config) {
    const WavData wavData = loadWav(config.inputPath);
    const std::vector<float> mono = downmixToMono(wavData);
    const std::vector<float> resampled = resampleAudio(mono, wavData.sampleRate, config.targetSampleRate);
    const std::vector<uint8_t> samples = normalizeToUint8(resampled);
    writeHeaderFile(config, samples);

    return { samples.size(), static_cast<double>(wavData.sampleRate), config.targetSampleRate };
}
