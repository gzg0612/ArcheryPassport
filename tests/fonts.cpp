#include "ui/widgets/theme.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>

int main() {
  lv_init();
  std::set<uint32_t> required;
  for (auto folder : {"ui/model", "ui/widgets", "ui/pages", "platform/desktop", "platform/windows"}) {
    for (auto &entry : std::filesystem::directory_iterator(folder)) {
      auto ext = entry.path().extension();
      if (ext != ".cpp" && ext != ".h")
        continue;
      std::ifstream file(entry.path(), std::ios::binary);
      std::string bytes((std::istreambuf_iterator<char>(file)), {});
      if (!file || bytes.empty())
        return 2;
      for (size_t i = 0; i < bytes.size();) {
        auto lead = static_cast<unsigned char>(bytes[i++]);
        if (lead < 128)
          continue;
        if (lead < 0xc2 || lead > 0xf4)
          return 2;
        int extra = lead < 0xe0 ? 1 : lead < 0xf0 ? 2 : 3;
        uint32_t cp = lead & (0x7f >> (extra + 1));
        for (int j = 0; j < extra; ++j) {
          if (i == bytes.size() || (bytes[i] & 0xc0) != 0x80)
            return 2;
          cp = (cp << 6) | (bytes[i++] & 0x3f);
        }
        if ((extra == 2 && cp < 0x800) || (extra == 3 && cp < 0x10000) ||
            (cp >= 0xd800 && cp <= 0xdfff) || cp > 0x10ffff)
          return 2;
        if (cp != 0xfeff)
          required.insert(cp);
      }
    }
  }
  for (int c = 32; c <= 126; ++c)
    required.insert(c);
  bool ok = true;
  auto check = [&](const lv_font_t *font, uint32_t c) {
    lv_font_glyph_dsc_t desc{};
    if (!lv_font_get_glyph_dsc(font, &desc, c, 0)) {
      std::cerr << "Missing U+" << std::hex << c << "\n";
      ok = false;
    }
  };
  for (auto font : {&ap13, &ap16, &ap20})
    for (auto c : required)
      check(font, c);
  for (auto font : {&ap22, &ap64})
    for (auto c : std::string("0123456789MX.-"))
      check(font, c);
  lv_deinit();
  return ok && required.size() > 200 ? 0 : 1;
}
