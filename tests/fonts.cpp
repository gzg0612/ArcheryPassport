#include "ui/widgets/theme.h"
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
#include <string>
#include <windows.h>

int main() {
  lv_init();
  std::set<uint32_t> required;
  for (auto folder : {"ui/model", "ui/widgets", "ui/pages", "platform/windows"}) {
    for (auto &entry : std::filesystem::directory_iterator(folder)) {
      auto ext = entry.path().extension();
      if (ext != ".cpp" && ext != ".h")
        continue;
      std::ifstream file(entry.path(), std::ios::binary);
      std::string bytes((std::istreambuf_iterator<char>(file)), {});
      std::wstring wide(bytes.size(), L' ');
      int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, bytes.data(),
                                  int(bytes.size()), wide.data(), int(wide.size()));
      if (!n)
        return 2;
      for (int j = 0; j < n; ++j)
        if (wide[j] > 127 && wide[j] != 0xfeff)
          required.insert(wide[j]);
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
