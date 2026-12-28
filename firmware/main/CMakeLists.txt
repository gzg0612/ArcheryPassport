idf_component_register(
    SRCS "archery.cpp" "training_codec.cpp"
         "shared/core/training/training.cpp" "shared/ui/model/model.cpp"
         "shared/ui/pages/view.cpp"
         "shared/ui/fonts/ap13.c" "shared/ui/fonts/ap16.c" "shared/ui/fonts/ap20.c"
         "shared/ui/fonts/ap22.c" "shared/ui/fonts/ap64.c"
    INCLUDE_DIRS "." "shared"
    REQUIRES bsp esp_hw_support esp_system esp_timer nvs_flash lvgl
)
target_compile_features(${COMPONENT_LIB} PRIVATE cxx_std_17)
target_compile_definitions(${COMPONENT_LIB} PRIVATE LV_LVGL_H_INCLUDE_SIMPLE=1)
