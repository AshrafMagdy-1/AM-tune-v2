# بناء صيغ التشغيل الأصلية (EXE, VST3, VST, AAX, ARA)

يتضمن مجلد `native-juce/` مشروع **CMake + JUCE** جاهزًا للتصريف إلى الصيغ الأصلية على ويندوز:
- **Standalone (`.exe`)** — لا يحتاج SDKs إضافية
- **VST3 (`.vst3`)** — مدمج داخل JUCE
- **VST2 (`.dll`)** — يتطلب مسار Steinberg VST2 SDK (`-DVST2_SDK_DIR=...`)
- **AAX (`.aaxplugin`)** — يتطلب Avid AAX SDK وتوقيع iLok (`-DAAX_SDK_DIR=...`)
- **ARA** — يتطلب Celemony ARA SDK (`-DARA_SDK_DIR=...`)

## خطوات البناء على Windows (Visual Studio 2022 + CMake)
```powershell
cmake -B build -G "Visual Studio 17 2022" -A x64 `
  -DJUCE_DIR="C:/SDKs/JUCE" `
  -DVST2_SDK_DIR="C:/SDKs/VST2_SDK" `
  -DAAX_SDK_DIR="C:/SDKs/AAX_SDK" `
  -DARA_SDK_DIR="C:/SDKs/ARA_SDK"

cmake --build build --config Release
```
تظهر الملفات الناتجة داخل `build/ArabTune_artefacts/Release/` (كل صيغة في مجلدها: `Standalone/Arab-Tune.exe`, `VST3/Arab-Tune.vst3`, `VST/Arab-Tune.dll`, `AAX/Arab-Tune.aaxplugin`).
