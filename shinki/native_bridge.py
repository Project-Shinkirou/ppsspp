"""Adapt a private Windows build copy until CoreKit's libretro bridge supports null PCM."""
from pathlib import Path
import sys

source, output = map(Path, sys.argv[1:])
code = source.read_text(encoding="utf8")


def replace_once(old, new):
    global code
    if code.count(old) != 1:
        raise RuntimeError(f"Review CoreKit bridge changes at {old!r}")
    code = code.replace(old, new)


replace_once("  HWAVEOUT audio = nullptr;", """  HWAVEOUT audio = nullptr;
  bool nullAudio = false;
  uint64_t nullFrames = 0;
  int nullPeak = 0;""")
replace_once("  static const B format = lit(producer.format);", """  static const B format = lit(producer.format);
  static const B devices[] = {lit("native"), lit("nullaudiodevice")};
  static const B labels[] = {lit("Native"), lit("Null audio device")};
  static const ShinkiEmuConfigField device = {
      lit("headless_audio_device"), lit("Headless audio device"), lit("Audio"),
      {ShinkiEmuVALUE_ENUM, 0, 0, 0, devices[0]}, 0, 0, 0, 0, 0,
      ShinkiEmuCONFIG_FLAG_ADVANCED, devices, 2, lit("Audio endpoint for headless tests"), labels};""")
replace_once("        nullptr,\n        0,\n        lit(producer.name)", "        &device,\n        1,\n        lit(producer.name)")
replace_once("  Session *empty = nullptr;", """  if (r->configuration_count > 1 || (r->configuration_count && (!r->configuration ||
      reinterpret_cast<uintptr_t>(r->configuration) % alignof(ShinkiEmuConfigEntry))))
    return ShinkiEmuINVALID_ARGUMENT;
  for (size_t i = 0; i < r->configuration_count; ++i) {
    const auto &field = r->configuration[i];
    if (field.id.len != sizeof("headless_audio_device") - 1 || !field.id.data ||
        str(field.id) != "headless_audio_device" || field.value.kind != ShinkiEmuVALUE_ENUM ||
        !field.value.text.data || field.value.text.len > sizeof("nullaudiodevice") - 1)
      return ShinkiEmuINVALID_ARGUMENT;
    auto value = str(field.value.text);
    if (value != "native" && value != "nullaudiodevice")
      return ShinkiEmuINVALID_ARGUMENT;
    s->nullAudio = value == "nullaudiodevice";
  }
  Session *empty = nullptr;""")
replace_once("    if (rate)\n      waveOutOpen", "    if (rate && !s->nullAudio)\n      waveOutOpen")
replace_once("  if (s->audio && !s->samples.empty())", """  if (s->nullAudio) {
    s->nullFrames += s->samples.size() / 2;
    for (int sample : s->samples)
      s->nullPeak = std::max(s->nullPeak, std::abs(sample));
  }
  if (s->audio && !s->samples.empty())""")
replace_once("  s->worker.join();", r"""  s->worker.join();
  if (s->nullAudio)
    fprintf(stderr, "PPSSPP nullaudiodevice frames=%llu peak=%d\n",
            (unsigned long long)s->nullFrames, s->nullPeak);""")
output.parent.mkdir(parents=True, exist_ok=True)
output.write_text(code, encoding="utf8")
