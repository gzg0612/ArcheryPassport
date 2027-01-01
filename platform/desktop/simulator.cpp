#define SDL_MAIN_HANDLED
#include "platform/host/store.h"
#include "ui/pages/view.h"
#include "ui/model/resume.h"
#include <SDL.h>
#include <cstring>
#include <ctime>
#include "simulator.h"
#ifdef __APPLE__
#include "platform/macos/lock.h"
#endif
using namespace archery;
namespace {
struct Display {
  SDL_Window *window = nullptr;
  SDL_Surface *pixels = nullptr;
#ifdef __APPLE__
  SDL_Renderer *renderer = nullptr;
  SDL_Texture *texture = nullptr;
#endif
  alignas(8) uint16_t buffer[240 * 20]{};
  bool changed = true;
  bool inverted = false;
  void applyDirection(bool next) {
    if (next == inverted)
      return;
    inverted = next;
    // Pixels from the old orientation cannot survive a partial redraw.
    lv_obj_invalidate(lv_screen_active());
  }
  ~Display() {
#ifdef __APPLE__
    if (texture)
      SDL_DestroyTexture(texture);
    if (renderer)
      SDL_DestroyRenderer(renderer);
#endif
    if (pixels)
      SDL_FreeSurface(pixels);
    if (window)
      SDL_DestroyWindow(window);
  }
  bool show() {
#ifdef __APPLE__
    // Render to the full backing store, including when switching displays.
    Uint8 r, g, b;
    SDL_GetSurfaceColorMod(pixels, &r, &g, &b);
    if (SDL_UpdateTexture(texture, nullptr, pixels->pixels, pixels->pitch) ||
        SDL_SetTextureColorMod(texture, r, g, b) ||
        SDL_RenderCopy(renderer, texture, nullptr, nullptr))
      return false;
    SDL_RenderPresent(renderer);
#else
    auto surface = SDL_GetWindowSurface(window);
    if (surface) {
      SDL_BlitScaled(pixels, nullptr, surface, nullptr);
      SDL_UpdateWindowSurface(window);
    }
#endif
    changed = false;
    return true;
  }
  static void flush(lv_display_t *display, const lv_area_t *area,
                    uint8_t *src) {
    auto &self = *static_cast<Display *>(lv_display_get_user_data(display));
    int bytes = (area->x2 - area->x1 + 1) * 2;
    for (int y = area->y1; y <= area->y2; y++) {
      auto row =
          static_cast<uint8_t *>(self.pixels->pixels) +
          (self.inverted ? self.pixels->h - 1 - y : y) * self.pixels->pitch;
      if (!self.inverted)
        std::memcpy(row + area->x1 * 2, src, bytes);
      else {
        for (int x = area->x1; x <= area->x2; ++x)
          std::memcpy(row + (self.pixels->w - 1 - x) * 2,
                      src + (x - area->x1) * 2, 2);
      }
      src += bytes;
    }
    self.changed = true;
    lv_display_flush_ready(display);
  }
  bool init(bool smoke) {
    Uint32 flags = smoke ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN;
#ifdef __APPLE__
    flags |= SDL_WINDOW_ALLOW_HIGHDPI;
#endif
    window =
        SDL_CreateWindow("Archery Passport  |  Up  Down  Enter",
                         SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 480,
                         640, flags);
    pixels =
        SDL_CreateRGBSurfaceWithFormat(0, 240, 320, 16, SDL_PIXELFORMAT_RGB565);
    if (!window || !pixels)
      return false;
#ifdef __APPLE__
    renderer = SDL_CreateRenderer(window, -1, 0);
    if (!renderer)
      return false;
    texture = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_RGB565,
                                SDL_TEXTUREACCESS_STREAMING, 240, 320);
    if (!texture || SDL_SetTextureScaleMode(texture, SDL_ScaleModeNearest))
      return false;
#endif
    lv_init();
    lv_tick_set_cb(SDL_GetTicks);
    auto d = lv_display_create(240, 320);
    lv_display_set_user_data(d, this);
    lv_display_set_buffers(d, buffer, nullptr, sizeof buffer,
                           LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(d, flush);
    return true;
  }
  void scale(int n) {
    SDL_SetWindowSize(window, 240 * n, 320 * n);
    changed = true;
  }
  bool capture(const string &name) {
    lv_refr_now(nullptr);
    return show() && SDL_SaveBMP(pixels, name.c_str()) == 0;
  }
};
Key mapKey(SDL_Keycode code) {
  switch (code) {
  case SDLK_UP:
    return Up;
  case SDLK_DOWN:
    return Down;
  case SDLK_RETURN:
  case SDLK_KP_ENTER:
    return Ok;
  default:
    return None;
  }
}
int smokeTest(Display &display, View &view, Model &m) {
  auto shot = [&](string name) {
    view.draw(m);
    return display.capture(name + ".bmp");
  };
  auto send = [&](std::initializer_list<Key> keys) {
    for (auto k : keys) {
      m.physicalInput(k);
      display.applyDirection(m.t.data().inverted);
      view.draw(m);
      lv_refr_now(nullptr);
    }
  };
  if (!shot("home"))
    return 10;
  // Compare the same logical scene in both orientations, including a partial
  // update.
  auto pixel = [&](int x, int y) {
    auto row = static_cast<uint8_t *>(display.pixels->pixels) +
               y * display.pixels->pitch;
    uint16_t color;
    std::memcpy(&color, row + 2 * x, 2);
    return color;
  };
  std::vector<uint16_t> reference;
  for (int y = 0; y < 320; ++y)
    for (int x = 0; x < 240; ++x)
      reference.push_back(pixel(x, y));
  display.applyDirection(true);
  lv_refr_now(nullptr);
  lv_area_t area{15, 12, 121, 45};
  lv_obj_invalidate_area(lv_screen_active(), &area);
  lv_refr_now(nullptr);
  for (int y = 0; y < 320; ++y)
    for (int x = 0; x < 240; ++x)
      if (pixel(239 - x, 319 - y) != reference[y * 240 + x])
        return 32;
  display.applyDirection(false);
  lv_refr_now(nullptr);
  for (int y = 0; y < 320; ++y)
    for (int x = 0; x < 240; ++x)
      if (pixel(x, y) != reference[y * 240 + x])
        return 33;
  send({Up, Up, Ok, Ok});
  if (m.page() != Calculator || !shot("amo")) return 50;
  send({Back, Down, Ok});
  if (!shot("span")) return 51;
  send({Back, Down, Ok, Up, Ok, Ok, Ok});
  if (!shot("foc")) return 52;
  send({Down, Ok});
  if (!shot("digits")) return 53;
  send({Back, Back, Back, Down, Ok, Down, Down, Down});
  if (!shot("direction"))
    return 28;
  send({Ok});
  if (!display.inverted || !shot("inverted"))
    return 29;
  // A held physical Down produces Undo before orientation mapping.
  send({Undo});
  if (m.page() != Home || m.index() + 1 != int(m.menu().rows.size()) || !shot("controls"))
    return 30;
  send({Ok, Up, Up, Up, Ok, Back, Down});
  if (display.inverted || m.page() != Home || m.index() != 0)
    return 31;
  m.warning = "保存失败，请检查空间后重试";
  if (!shot("error"))
    return 22;
  m.warning.clear();
  send({Up, Ok, Down, Ok});
  m.nick = "WWWWWWWWWWWW";
  if (!shot("nickname"))
    return 23;
  send({Back, Back, Down});
  for (int n : {1, 2, 3}) {
    display.scale(n);
    int w, h;
    SDL_GetWindowSize(display.window, &w, &h);
    if (w != 240 * n || h != 320 * n || !display.show())
      return 11;
#ifdef __APPLE__
    int pw, ph;
    if (SDL_GetRendererOutputSize(display.renderer, &pw, &ph) ||
        pw < w || ph < h || pw * h != ph * w)
      return 54;
    SDL_Log("%dx%d points -> %dx%d pixels", w, h, pw, ph);
#endif
  }
  send({Down, Down, Ok});
  if (!shot("empty"))
    return 12;
  send({Back, Up, Up, Ok, Down, Down, Down, Down});
  if (!shot("preset"))
    return 13;
  send({Down, Down, Down, Down, Down});
  if (!shot("bows"))
    return 27;
  send({Up, Up, Up, Up, Up});
  send({Ok, Down, Ok});
  if (!shot("setup"))
    return 14;
  send({Ok, Ok, Ok, Ok, Down, Ok, Ok, Down});
  if (!shot("score"))
    return 15;
  send({Ok});
  if (!shot("review") || m.page() != Review ||
      m.t.current().stats().total != 56)
    return 16;
  send({Undo, Ok, Back, Down, Ok, Down, Ok});
  if (!shot("summary") || m.page() != Summary)
    return 17;
  send({Ok, Down, Down, Ok, Down, Down, Ok, Ok, Down, Ok});
  if (!shot("trend") || m.page() != Trend)
    return 18;
  send({Back, Down, Ok});
  if (!shot("hits"))
    return 19;
  send({Back, Down, Down, Down, Ok});
  if (!shot("delete") || m.page() != Delete)
    return 20;
  send({Ok, Back, Back, Back});
  for (int n = 0; n < 100; n++)
    send({Ok, Back});
  if (m.page() != Home || m.t.history().size() != 1)
    return 21;
  send({Up, Up, Ok, Ok, Ok, Ok});
  if (m.page() != Score)
    return 26;
  send({Down, Down, Down, Down, Down, Ok, Back, Down, Ok, Down, Ok});
  if (m.page() != Summary)
    return 24;
  send({Ok, Down, Down, Ok, Down, Down, Ok, Ok, Down, Ok});
  return m.page() == Trend && m.t.history().size() == 2 && shot("line") ? 0
                                                                        : 25;
}
int run(bool smoke, unsigned long processId) {
  Display display;
  if (!display.init(smoke))
    return 2;
  std::filesystem::path folder;
#ifdef __APPLE__
  TrainingLock lock;
#endif
  if (!smoke) {
    char *dir = SDL_GetPrefPath("ArcheryPassport", "Training");
    if (!dir)
      return 3;
    folder = std::filesystem::u8path(dir);
    SDL_free(dir);
#ifdef __APPLE__
    if (!lock.acquire(folder)) {
      SDL_SetError("Cannot lock training data. Check permissions or close the other window.");
      return 3;
    }
#endif
  }
  auto path = smoke ? std::filesystem::path(
                          "smoke-" + std::to_string(processId) + ".ap1")
                    : folder / "training.ap1";
  if (smoke && std::filesystem::exists(path))
    return 4;
  FileStore store(path);
  LocalClock clock;
  Training training(store, clock);
  Model model(training, clock);
  PowerFile prefs(smoke ? std::filesystem::path(path.string()+".power") : folder/"power1.txt");
  model.attach(prefs);
  auto &power=model.power;
  ResumeState retained{};
  uint64_t jump=0;
  auto now=[&](){return clock.ms()+jump;};
  int level=0;
  bool plugged=false;
  auto battery=[&](){
    static constexpr int percent[]={82,19,4,-1};
    static constexpr int voltage[]={4010,3580,3320,-1};
    power.sample(percent[level],voltage[level],plugged,now());
  };
  battery();
  View view(lv_screen_active());
  display.applyDirection(training.data().inverted);
  view.draw(model);
  Buttons buttons;
  auto brightness = [&]() {
    auto b = uint8_t(power.light(training.data().brightness) * 255 / 100);
    const char *titles[]={"Archery Passport | F5 +30s  F6 +5min  F7 Battery  F8 Charge",
                          "Archery Passport | Dim","Archery Passport | Screen off",
                          "Archery Passport | Deep sleep"};
    SDL_SetWindowTitle(display.window,titles[power.stage]);
    display.changed=true;
    SDL_SetSurfaceColorMod(display.pixels, b, b, b);
  };
  brightness();
  auto handle = [&](Key key) {
    if (key != None) {
      model.physicalInput(key);
      display.applyDirection(training.data().inverted);
      brightness();
      view.draw(model);
    }
  };
  auto press=[&](Key k) {
    bool asleep=power.stage==Power::Sleep;
    bool swallow=power.wake(now());
    if (asleep) retained.restore(model);
    if (!swallow) buttons.press(k,clock.ms());
    else view.draw(model);
    brightness();
  };
  auto tickPower=[&](){
    auto next=power.target(now(),buttons.held!=None);
    if (next==power.stage) return;
    if (next==Power::Sleep) {
      if (!retained.suspend(model)) {
        power.wake(now());
        power.lowSince=now();
        if (model.warning.empty()) model.warning=Model::sleepError;
      }
    } else power.stage=next;
    brightness();
    view.draw(model);
  };
  if (smoke) {
    auto rc=smokeTest(display,view,model);
    if (!rc) {
      model.home();
      model.input(Up);
      model.input(Ok);
      model.stack.back().index=6;
      model.input(Ok);
      view.draw(model);
      if (model.page()!=PowerMenu || !display.capture("power.bmp")) rc=40;
      model.home();
      if (!training.start(Plan{},0)) rc=41;
      model.scoring();
      power.wake(now());
      jump+=30000; tickPower();
      if (power.stage!=Power::Dim) rc=42;
      jump+=30000; tickPower();
      if (power.stage!=Power::Dark) rc=43;
      press(Ok);
      handle(buttons.release(Ok,clock.ms()+800));
      if (training.current().size() || model.page()!=Score || buttons.held!=None) rc=44;
      jump+=300000; tickPower();
      if (power.stage!=Power::Sleep || training.active()) rc=45;
      press(Ok);
      handle(buttons.release(Ok,clock.ms()+60));
      if (!training.active() || training.current().size() || model.page()!=Score) rc=46;
    }
    std::filesystem::remove(path);
    std::filesystem::remove(prefs.path);
    lv_deinit();
    return rc;
  }
  bool done = false;
  while (!done) {
    SDL_Event e;
    while (SDL_PollEvent(&e)) {
      if (e.type == SDL_QUIT)
        done = true;
      if (e.type == SDL_WINDOWEVENT) {
        if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST)
          buttons.cancel();
        display.changed = true;
      }
      if (e.type == SDL_KEYDOWN && !e.key.repeat) {
        auto k = e.key.keysym.sym;
        if (k==SDLK_F5 || k==SDLK_F6) {
          jump+=k==SDLK_F5 ? 30000 : 300000;
          tickPower();
        } else if (k==SDLK_F7 || k==SDLK_F8) {
          if (k==SDLK_F7) level=(level+1)%4;
          else plugged=!plugged;
          battery();
          view.draw(model);
        } else if (k >= SDLK_1 && k <= SDLK_3)
          display.scale(k - SDLK_0);
        else if (k == SDLK_F12) {
          auto pathName =
              folder / ("screen-" + std::to_string(std::time(nullptr)) + "-" +
                        std::to_string(clock.ms()) + ".bmp");
          if (display.capture(pathName.u8string()))
            SDL_SetWindowTitle(display.window, pathName.u8string().c_str());
          else {
            model.warning = "保存失败";
            view.draw(model);
          }
        } else if (mapKey(k) != None)
          press(mapKey(k));
      }
      if (e.type == SDL_KEYUP && mapKey(e.key.keysym.sym)!=None) {
        power.last=now();
        handle(buttons.release(mapKey(e.key.keysym.sym), clock.ms()));
      }
    }
    handle(buttons.tick(clock.ms()));
    tickPower();
    lv_timer_handler();
    if (display.changed && !display.show())
      return 5;
    SDL_Delay(5);
  }
  if (training.active())
    training.pause();
  lv_deinit();
  return 0;
}
} // namespace
int runSimulator(bool smoke, unsigned long processId) {
  SDL_SetMainReady();
  int code = SDL_Init(SDL_INIT_VIDEO | SDL_INIT_TIMER) ? 1 : run(smoke, processId);
  if (code && !smoke)
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "Archery Passport",
                             SDL_GetError(), nullptr);
  SDL_Quit();
  return code;
}
