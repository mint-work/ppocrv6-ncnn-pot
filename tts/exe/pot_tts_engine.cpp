#include "sherpa-onnx/c-api/cxx-api.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

using namespace sherpa_onnx::cxx;

static std::string Base64Decode(const std::string &input) {
  static const std::string table =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  int value = 0;
  int bits = -6;
  for (unsigned char c : input) {
    if (c == '=') break;
    std::size_t pos = table.find(static_cast<char>(c));
    if (pos == std::string::npos) continue;
    value = (value << 6) | static_cast<int>(pos);
    bits += 6;
    if (bits >= 0) {
      out.push_back(static_cast<char>((value >> bits) & 0xff));
      bits -= 8;
    }
  }
  return out;
}

static std::filesystem::path PluginDir(const char *argv0) {
  std::filesystem::path p(argv0);
  std::filesystem::path dir = p.parent_path();
  if (dir.empty()) dir = std::filesystem::current_path();
  return std::filesystem::absolute(dir);
}

static std::string Join(const std::filesystem::path &dir, const char *name) {
  return (dir / name).string();
}

int main(int argc, char *argv[]) {
  if (argc < 4) {
    std::cerr << "usage: pot_tts_engine.exe ENGINE TEXT_B64 OUTPUT_WAV\n";
    return 2;
  }

  std::string engine = argv[1];
  std::string text = Base64Decode(argv[2]);
  std::string output = argv[3];
  if (text.empty()) {
    std::cerr << "empty text\n";
    return 2;
  }

  std::filesystem::path base = PluginDir(argv[0]);

  try {
    OfflineTtsConfig config;
    config.model.num_threads = 2;
    config.max_num_sentences = 1;

    if (engine == "kokoro") {
      std::filesystem::path dir = base / "kokoro-int8-multi-lang-v1_1";
      config.model.kokoro.model = Join(dir, "model.int8.onnx");
      config.model.kokoro.voices = Join(dir, "voices.bin");
      config.model.kokoro.tokens = Join(dir, "tokens.txt");
      config.model.kokoro.lexicon =
          Join(dir, "lexicon-us-en.txt") + "," + Join(dir, "lexicon-zh.txt");
      config.rule_fsts = Join(dir, "phone-zh.fst") + "," +
                         Join(dir, "date-zh.fst") + "," +
                         Join(dir, "number-zh.fst");
    } else if (engine == "matcha") {
      std::filesystem::path dir = base / "matcha-icefall-zh-en";
      config.model.matcha.acoustic_model = Join(dir, "model-steps-3.onnx");
      config.model.matcha.vocoder = Join(base, "vocos-16khz-univ.onnx");
      config.model.matcha.lexicon = Join(dir, "lexicon.txt");
      config.model.matcha.tokens = Join(dir, "tokens.txt");
      config.rule_fsts = Join(dir, "phone-zh.fst") + "," +
                         Join(dir, "date-zh.fst") + "," +
                         Join(dir, "number-zh.fst");
    } else {
      std::cerr << "unknown engine: " << engine << "\n";
      return 2;
    }

    auto tts = OfflineTts::Create(config);
    if (!tts.Get()) {
      std::cerr << "failed to create TTS engine\n";
      return 1;
    }

    GenerationConfig gen;
    gen.sid = engine == "kokoro" ? 3 : 0;
    gen.speed = 1.0f;

    GeneratedAudio audio = tts.Generate(text, gen);
    if (audio.samples.empty()) {
      std::cerr << "generated audio is empty\n";
      return 1;
    }

    Wave wave;
    wave.samples = std::move(audio.samples);
    wave.sample_rate = audio.sample_rate;
    if (!WriteWave(output, wave)) {
      std::cerr << "failed to write wave: " << output << "\n";
      return 1;
    }
    return 0;
  } catch (const std::exception &e) {
    std::cerr << e.what() << "\n";
    return 1;
  }
}
