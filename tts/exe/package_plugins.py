from pathlib import Path
import os
import shutil
import zipfile

ROOT = Path.cwd()
if (ROOT / "tts" / "main.js.template").exists():
    TTS_ROOT = ROOT / "tts"
    OUT_ROOT = ROOT
elif (ROOT / "main.js.template").exists():
    TTS_ROOT = ROOT
    OUT_ROOT = ROOT.parent
else:
    raise FileNotFoundError("tts/main.js.template not found")
if os.environ.get("SHERPA_SDK_LOCAL"):
    SDK = Path(os.environ["SHERPA_SDK_LOCAL"])
else:
    SDK = next((ROOT / "sherpa-sdk").iterdir())

RUNTIME = [
    "sherpa-onnx-c-api.dll",
    "onnxruntime.dll",
    "onnxruntime_providers_shared.dll",
]
TEMPLATE = (TTS_ROOT / "main.js.template").read_text(encoding="utf-8")

exe_candidates = [ROOT / "build" / "pot_tts_engine.exe", ROOT.parent / "build" / "pot_tts_engine.exe", TTS_ROOT.parent / "build" / "pot_tts_engine.exe", ROOT / "pot_tts_engine.exe"]
EXE = next((p for p in exe_candidates if p.exists()), None)
if EXE is None:
    raise FileNotFoundError("pot_tts_engine.exe not found in build or parent/build")

for name in ["matcha", "kokoro"]:
    plugin_id = "plugin.com.custom.matcha_zh_en_tts" if name == "matcha" else "plugin.com.custom.kokoro_v11_tts"
    engine = name
    stage = ROOT / "stage" / plugin_id
    if stage.exists():
        shutil.rmtree(stage)
    stage.mkdir(parents=True)

    shutil.copy2(TTS_ROOT / name / "info.json", stage / "info.json")
    shutil.copy2(TTS_ROOT / name / "icon.svg", stage / "icon.svg")
    shutil.copy2(EXE, stage / "pot_tts_engine.exe")
    for dll in RUNTIME:
        shutil.copy2(SDK / "lib" / dll, stage / dll)

    if name == "matcha":
        shutil.copytree(TTS_ROOT / "matcha/matcha-icefall-zh-en", stage / "matcha-icefall-zh-en", dirs_exist_ok=True)
        shutil.copy2(TTS_ROOT / "matcha/vocos-16khz-univ.onnx", stage / "vocos-16khz-univ.onnx")
    else:
        shutil.copytree(TTS_ROOT / "kokoro/kokoro-int8-multi-lang-v1_1", stage / "kokoro-int8-multi-lang-v1_1", dirs_exist_ok=True)

    js = TEMPLATE.replace("MATCHA_ENGINE", engine)
    (stage / "main.js").write_text(js, encoding="utf-8")

    out = OUT_ROOT / f"{plugin_id}.potext"
    if out.exists():
        out.unlink()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        for p in stage.rglob("*"):
            if p.is_file():
                zf.write(p, p.relative_to(stage))
    print(f"PACKED {out} {out.stat().st_size}")
