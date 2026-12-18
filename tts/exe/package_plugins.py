from pathlib import Path
import os
import shutil
import zipfile

ROOT = Path.cwd()
SDK = next((ROOT / "sherpa-sdk").iterdir())
RUNTIME = [
    "sherpa-onnx-c-api.dll",
    "onnxruntime.dll",
    "onnxruntime_providers_shared.dll",
]
TEMPLATE = (ROOT / "tts/main.js.template").read_text(encoding="utf-8")

for name in ["matcha", "kokoro"]:
    plugin_id = "plugin.com.custom.matcha_zh_en_tts" if name == "matcha" else "plugin.com.custom.kokoro_v11_tts"
    engine = name
    stage = ROOT / "stage" / plugin_id
    if stage.exists():
        shutil.rmtree(stage)
    stage.mkdir(parents=True)

    shutil.copy2(ROOT / "tts" / name / "info.json", stage / "info.json")
    shutil.copy2(ROOT / "tts" / name / "icon.svg", stage / "icon.svg")
    shutil.copy2(ROOT / "build" / "pot_tts_engine.exe", stage / "pot_tts_engine.exe")
    for dll in RUNTIME:
        shutil.copy2(SDK / "lib" / dll, stage / dll)

    if name == "matcha":
        shutil.copytree(ROOT / "tts/matcha/matcha-icefall-zh-en", stage / "matcha-icefall-zh-en", dirs_exist_ok=True)
        shutil.copy2(ROOT / "tts/matcha/vocos-16khz-univ.onnx", stage / "vocos-16khz-univ.onnx")
    else:
        shutil.copytree(ROOT / "tts/kokoro/kokoro-int8-multi-lang-v1_1", stage / "kokoro-int8-multi-lang-v1_1", dirs_exist_ok=True)

    js = TEMPLATE.replace("MATCHA_ENGINE", engine)
    (stage / "main.js").write_text(js, encoding="utf-8")

    out = ROOT / f"{plugin_id}.potext"
    if out.exists():
        out.unlink()
    with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED, compresslevel=6) as zf:
        for p in stage.rglob("*"):
            if p.is_file():
                zf.write(p, p.relative_to(stage))
    print(f"PACKED {out} {out.stat().st_size}")
