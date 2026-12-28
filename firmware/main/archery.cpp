#include "training_codec.h"
#include "ui/pages/view.h"
#include "ui/model/resume.h"
#include "esp_timer.h"
#include "esp_sleep.h"
#include "esp_system.h"
#include "esp_attr.h"
#include "key_guard.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"
#include <ctime>
extern "C" {
#include "bsp_display.h"
#include "bsp_button.h"
#include "bsp_i2c.h"
#include "bsp_audio.h"
#include "bsp_battery.h"
#include "bsp_pins.h"
}

namespace {
using namespace archery;
struct Clock : IClock {
  uint64_t ms() const override { return esp_timer_get_time() / 1000; }
  int today() const override {
    time_t now = time(nullptr);
    tm local{};
    if (!localtime_r(&now, &local) || local.tm_year < 120) return 0;
    return (1900 + local.tm_year)*10000 + (1 + local.tm_mon)*100 + local.tm_mday;
  }
};

struct Store : ITrainingStore, PowerStore {
  uint32_t readPower() override {
    uint32_t code=0;
    return handle && nvs_get_u32(handle,"power1",&code)==ESP_OK ? code : 0;
  }
  bool writePower(uint32_t code) override {
    return handle && nvs_set_u32(handle,"power1",code)==ESP_OK && nvs_commit(handle)==ESP_OK;
  }
  nvs_handle_t handle{};
  size_t used = 0;
  int remainingKB() const override { return (passport::maxBytes - used) / 1024; }
  bool load(Data &data) override {
    if (nvs_flash_init() != ESP_OK ||
        nvs_open("archery", NVS_READWRITE, &handle) != ESP_OK) return false;
    size_t n = 0;
    auto result = nvs_get_blob(handle, "train1", nullptr, &n);
    if (result == ESP_ERR_NVS_NOT_FOUND) return true;
    if (result != ESP_OK || !n || n > passport::maxBytes) return false;
    std::vector<uint8_t> bytes(n);
    if (nvs_get_blob(handle, "train1", bytes.data(), &n) != ESP_OK ||
        !passport::decode(bytes.data(), n, data)) return false;
    used = n;
    return true;
  }
  bool save(const Data &data) override {
    std::vector<uint8_t> bytes;
    if (!passport::encode(data, bytes) ||
        nvs_set_blob(handle, "train1", bytes.data(), bytes.size()) != ESP_OK ||
        nvs_commit(handle) != ESP_OK) return false;
    used = bytes.size();
    return true;
  }
};

struct Edge { Key key; bool pressed; uint64_t ms; };
void button(bsp_btn_t btn, bsp_btn_ev_t ev, void *arg) {
  if (ev != BSP_BTN_PRESS && ev != BSP_BTN_RELEASE) return;
  Edge edge{btn == BSP_BTN_UP ? Up : btn == BSP_BTN_DOWN ? Down : Ok,
            ev == BSP_BTN_PRESS, uint64_t(esp_timer_get_time()) / 1000};
  auto q = static_cast<QueueHandle_t>(arg);
  if (xQueueSend(q, &edge, 0) != pdTRUE) {
    xQueueReset(q);
    edge.key = None;
    xQueueSend(q, &edge, 0);
  }
}

RTC_DATA_ATTR ResumeState retained{};

void suspendDevice(Model &m, QueueHandle_t queue, uint64_t now) {
  auto &power=m.power;
  auto fail=[&](){
    power.wake(now);
    power.lowSince=now;
    if (m.warning.empty()) m.warning=Model::sleepError;
  };
  if (bsp_button_read_mv()<BSP_BTN_MV_RELEASED_MIN || uxQueueMessagesWaiting(queue)) {
    fail();
    return;
  }
  // Fallback if the key line cannot wake the board.
  if (esp_sleep_enable_timer_wakeup(12ULL*3600*1000000)!=ESP_OK) {
    fail();
    return;
  }
  if (!retained.suspend(m)) {
    esp_sleep_disable_wakeup_source(ESP_SLEEP_WAKEUP_TIMER);
    fail();
    return;
  }
  // Once ADC ownership is released the input loop cannot be resumed.
  int level=0;
  if (bsp_button_prepare_deep_sleep(&level)!=ESP_OK ||
      esp_deep_sleep_enable_gpio_wakeup(1ULL<<BSP_BTN_GPIO,ESP_GPIO_WAKEUP_GPIO_LOW)!=ESP_OK)
    esp_restart();
  if (!level) ESP_LOGW("power","Key held during sleep handoff");
  ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_battery_sleep());
  ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_audio_sleep());
  ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_audio_prepare_deep_sleep());
  ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_i2c_prepare_deep_sleep());
  if (!bsp_lvgl_lock(1000)) esp_restart();
  ESP_ERROR_CHECK_WITHOUT_ABORT(bsp_display_prepare_deep_sleep());
  esp_deep_sleep_start();
  esp_restart();
}

void run(void *) {
  Clock clock;
  Store store;
  Training training(store, clock);
  Model model(training, clock);
  model.attach(store);
  auto &power=model.power;
  key_guard_t guard{};
  if (esp_reset_reason()==ESP_RST_DEEPSLEEP) {
    retained.restore(model);
    if (esp_sleep_get_wakeup_cause()==ESP_SLEEP_WAKEUP_GPIO)
      key_guard_arm(&guard,esp_timer_get_time(),10000000);
  }
  Buttons keys;
  auto queue = xQueueCreate(16, sizeof(Edge));
  ESP_ERROR_CHECK(queue ? ESP_OK : ESP_ERR_NO_MEM);
  ESP_ERROR_CHECK(bsp_i2c_init());
  bool gauge=bsp_battery_init()==ESP_OK;
  uint64_t nextSample=0;
  ESP_ERROR_CHECK(bsp_display_init());
  auto display = bsp_lvgl_init();
  ESP_ERROR_CHECK(display ? ESP_OK : ESP_FAIL);
  ESP_ERROR_CHECK(bsp_lvgl_lock(1000) ? ESP_OK : ESP_ERR_TIMEOUT);
  View view(lv_screen_active());
  bsp_lvgl_unlock();
  auto render = [&]() {
    auto &data = training.data();
    ESP_ERROR_CHECK(bsp_lvgl_lock(1000) ? ESP_OK : ESP_ERR_TIMEOUT);
    auto rotation=data.inverted ? LV_DISPLAY_ROTATION_180 : LV_DISPLAY_ROTATION_0;
    if (lv_display_get_rotation(display)!=rotation) lv_display_set_rotation(display,rotation);
    view.draw(model);
    bsp_lvgl_unlock();
    bsp_display_backlight(power.light(data.brightness));
  };
  render();
  ESP_ERROR_CHECK(bsp_button_init(button, queue));
  if (guard.armed)
    key_guard_sync_released(&guard,bsp_button_read_mv()>=BSP_BTN_MV_RELEASED_MIN);
  power.wake(clock.ms());
  for (;;) {
    bool dirty=false;
    Edge edge{};
    Key key = None;
    if (xQueueReceive(queue, &edge, pdMS_TO_TICKS(25))) {
      if (edge.key == None) keys.cancel();
      else if (!key_guard_consume(&guard,!edge.pressed,esp_timer_get_time())) {
        dirty=power.stage!=Power::On;
        bool swallow=power.wake(clock.ms());
        if (edge.pressed) {
          if (!swallow) keys.press(edge.key,edge.ms);
        } else key=keys.release(edge.key,edge.ms);
      }
    } else {
      key = keys.tick(clock.ms());
    }
    if (key != None) {
      model.physicalInput(key);
      dirty=true;
    }
    uint64_t now=clock.ms();
    if (now>=nextSample) {
      if (!gauge && nextSample) gauge=bsp_battery_init()==ESP_OK;
      int soc=gauge ? bsp_battery_soc() : -1;
      int mv=gauge ? bsp_battery_mv() : -1;
      dirty |= power.sample(soc,mv,false,now);
      nextSample=now+5000;
    }
    auto target=power.target(now,keys.held!=None);
    if (target!=power.stage) {
      if (target==Power::Sleep) suspendDevice(model,queue,now);
      else power.stage=target;
      dirty=true;
    }
    if (dirty) render();
  }
}
} // namespace

extern "C" void app_main(void) {
  ESP_ERROR_CHECK(xTaskCreate(run, "archery", 16384, nullptr, 4, nullptr) == pdPASS
                      ? ESP_OK : ESP_ERR_NO_MEM);
}
