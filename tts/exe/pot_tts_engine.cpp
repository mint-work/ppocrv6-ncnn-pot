#include "sherpa-onnx/c-api/c-api.h"

#include <cstring>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

static std::string Base64Decode(const std::string &input) {
  static const std::string table =
      "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
  std::string out;
  int value = 0;
  int bits = 0;
  for (unsigned char c : input) {
    if (c == '=') break;
    std::size_t pos = table.find(static_cast<char>(c));
    if (pos == std::string::npos) continue;
    value = (value << 6) | static_cast<int>(pos);
    bits += 6;
    if (bits >= 8) {
      bits -= 8;
      out.push_back(static_cast<char>((value >> bits) & 0xff));
    }
  }
  return out;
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

  std::filesystem::path base =
      std::filesystem::absolute(std::filesystem::path(argv[0]).parent_path());

  SherpaOnnxOfflineTtsConfig config;
  std::memset(&config, 0, sizeof(config));
  config.model.num_threads = 2;
  config.model.debug = 0;
  config.model.provider = "cpu";
  config.max_num_sentences = 1;
  config.silence_scale = 0.2f;

  std::string lex1, lex2, lexfull, model1, kokoroVoices, ruleFsts, voc1, tok1;
  if (engine == "kokoro") {
    std::filesystem::path dir = base / "kokoro-int8-multi-lang-v1_1";
    model1 = Join(dir, "model.int8.onnx");
    config.model.kokoro.model = model1.c_str();
    kokoroVoices = Join(dir, "voices.bin");
    config.model.kokoro.voices = kokoroVoices.c_str();
    tok1 = Join(dir, "tokens.txt");
    config.model.kokoro.tokens = tok1.c_str();
    lex1 = Join(dir, "lexicon-us-en.txt");
    lex2 = Join(dir, "lexicon-zh.txt");
    lexfull = lex1 + "," + lex2;
    config.model.kokoro.lexicon = lexfull.c_str();
    ruleFsts = Join(dir, "phone-zh.fst") + "," + Join(dir, "date-zh.fst") +
               "," + Join(dir, "number-zh.fst");
    config.rule_fsts = ruleFsts.c_str();
  } else if (engine == "matcha") {
    std::filesystem::path dir = base / "matcha-icefall-zh-en";
    model1 = Join(dir, "model-steps-3.onnx");
    config.model.matcha.acoustic_model = model1.c_str();
    voc1 = Join(base, "vocos-16khz-univ.onnx");
    config.model.matcha.vocoder = voc1.c_str();
    tok1 = Join(dir, "tokens.txt");
    config.model.matcha.tokens = tok1.c_str();
    lex1 = Join(dir, "lexicon.txt");
    config.model.matcha.lexicon = lex1.c_str();
    ruleFsts = Join(dir, "phone-zh.fst") + "," + Join(dir, "date-zh.fst") +
               "," + Join(dir, "number-zh.fst");
    config.rule_fsts = ruleFsts.c_str();
  } else {
    std::cerr << "unknown engine: " << engine << "\n";
    return 2;
  }

  std::cerr << "DEBUG model=" << config.model.kokoro.model
            << " voices=" << config.model.kokoro.voices
            << " lexicon=" << config.model.kokoro.lexicon
            << " rule_fsts=" << config.rule_fsts << "\n";
  const SherpaOnnxOfflineTts *tts = SherpaOnnxCreateOfflineTts(&config);
  if (!tts) {
    std::cerr << "failed to create TTS engine\n";
    return 1;
  }

  int32_t sid = engine == "kokoro" ? 3 : 0;
  const SherpaOnnxGeneratedAudio *audio =
      SherpaOnnxOfflineTtsGenerate(tts, text.c_str(), sid, 1.0f);
  if (!audio || audio->n <= 0 || !audio->samples) {
    std::cerr << "generated audio is empty\n";
    if (audio) SherpaOnnxDestroyOfflineTtsGeneratedAudio(audio);
    SherpaOnnxDestroyOfflineTts(tts);
    return 1;
  }

  int ok = SherpaOnnxWriteWave(audio->samples, audio->n, audio->sample_rate,
                               output.c_str());
  SherpaOnnxDestroyOfflineTtsGeneratedAudio(audio);
  SherpaOnnxDestroyOfflineTts(tts);
  if (!ok) {
    std::cerr << "failed to write wave: " << output << "\n";
    return 1;
  }
  return 0;
}
