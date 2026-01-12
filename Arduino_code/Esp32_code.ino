#include <giuli_sem-project-1_inferencing.h>
#include "edge-impulse-sdk/dsp/image/image.hpp"
#include "esp_camera.h"

// ---------------- CAMERA MODEL ----------------
#define CAMERA_MODEL_AI_THINKER

#if defined(CAMERA_MODEL_AI_THINKER)
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27
#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22
#endif

// ---------------- IMAGE ----------------
#define EI_CAMERA_RAW_FRAME_BUFFER_COLS  320
#define EI_CAMERA_RAW_FRAME_BUFFER_ROWS  240
#define EI_CAMERA_FRAME_BYTE_SIZE        3

static bool is_initialised = false;
static uint8_t *snapshot_buf = nullptr;

// ---------------- CAMERA CONFIG ----------------
static camera_config_t camera_config = {
  .pin_pwdn = PWDN_GPIO_NUM,
  .pin_reset = RESET_GPIO_NUM,
  .pin_xclk = XCLK_GPIO_NUM,
  .pin_sscb_sda = SIOD_GPIO_NUM,
  .pin_sscb_scl = SIOC_GPIO_NUM,

  .pin_d7 = Y9_GPIO_NUM,
  .pin_d6 = Y8_GPIO_NUM,
  .pin_d5 = Y7_GPIO_NUM,
  .pin_d4 = Y6_GPIO_NUM,
  .pin_d3 = Y5_GPIO_NUM,
  .pin_d2 = Y4_GPIO_NUM,
  .pin_d1 = Y3_GPIO_NUM,
  .pin_d0 = Y2_GPIO_NUM,
  .pin_vsync = VSYNC_GPIO_NUM,
  .pin_href = HREF_GPIO_NUM,
  .pin_pclk = PCLK_GPIO_NUM,

  .xclk_freq_hz = 16000000,          // 20MHz can work too; 16MHz is often more stable
  .ledc_timer = LEDC_TIMER_0,
  .ledc_channel = LEDC_CHANNEL_0,

  .pixel_format = PIXFORMAT_JPEG,     // ✅ OV2640 supports JPEG (RGB888 does NOT)
  .frame_size = FRAMESIZE_QVGA,       // 320x240
  .jpeg_quality = 12,                // ✅ needed for JPEG mode
  .fb_count = 1,
  .fb_location = CAMERA_FB_IN_PSRAM,
  .grab_mode = CAMERA_GRAB_WHEN_EMPTY,
};

// ---------------- EI DATA ----------------
static int ei_camera_get_data(size_t offset, size_t length, float *out_ptr) {
  size_t pixel_ix = offset * 3;
  for (size_t i = 0; i < length; i++) {
    out_ptr[i] =
      (snapshot_buf[pixel_ix + 2] << 16) |
      (snapshot_buf[pixel_ix + 1] << 8)  |
       snapshot_buf[pixel_ix + 0];
    pixel_ix += 3;
  }
  return 0;
}

// ---------------- CAMERA INIT ----------------
bool ei_camera_init() {
  if (is_initialised) return true;
  if (esp_camera_init(&camera_config) != ESP_OK) return false;
  is_initialised = true;
  return true;
}

// ---------------- CAPTURE ----------------
bool ei_camera_capture(uint32_t img_width, uint32_t img_height) {
  if (!is_initialised) return false;

  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) return false;

  // Convert JPEG -> RGB888 into snapshot_buf (320x240x3)
  bool ok = fmt2rgb888(fb->buf, fb->len, PIXFORMAT_JPEG, snapshot_buf);

  esp_camera_fb_return(fb);
  if (!ok) return false;

  // Crop/resize to model input size if needed
  if (img_width != EI_CAMERA_RAW_FRAME_BUFFER_COLS ||
      img_height != EI_CAMERA_RAW_FRAME_BUFFER_ROWS) {

    ei::image::processing::crop_and_interpolate_rgb888(
      snapshot_buf,
      EI_CAMERA_RAW_FRAME_BUFFER_COLS,
      EI_CAMERA_RAW_FRAME_BUFFER_ROWS,
      snapshot_buf,
      img_width,
      img_height
    );
  }

  return true;
}

// ---------------- SETUP ----------------
void setup() {
  Serial.begin(115200);
  delay(500);

  snapshot_buf = (uint8_t*)malloc(
    EI_CAMERA_RAW_FRAME_BUFFER_COLS *
    EI_CAMERA_RAW_FRAME_BUFFER_ROWS *
    EI_CAMERA_FRAME_BYTE_SIZE
  );

  if (!snapshot_buf) {
    Serial.println("ERR_NO_MEM");
    return;
  }

  if (!ei_camera_init()) {
    Serial.println("ERR_CAMERA");
    return;
  }

  Serial.println("ESP32_READY");
}

// ---------------- LOOP ----------------
void loop() {
  if (!Serial.available()) return;

  String cmd = Serial.readStringUntil('\n');
  cmd.trim();
  cmd.toUpperCase();

  if (cmd != "GO") return;

  if (!ei_camera_capture(EI_CLASSIFIER_INPUT_WIDTH, EI_CLASSIFIER_INPUT_HEIGHT)) {
    Serial.println("unknown,0.000");
    return;
  }

  ei::signal_t signal;
  signal.total_length = EI_CLASSIFIER_INPUT_WIDTH * EI_CLASSIFIER_INPUT_HEIGHT;
  signal.get_data = &ei_camera_get_data;

  ei_impulse_result_t result = {0};
  if (run_classifier(&signal, &result, false) != EI_IMPULSE_OK) {
    Serial.println("unknown,0.000");
    return;
  }

  int best = 0;
  float best_v = result.classification[0].value;
  for (int i = 1; i < EI_CLASSIFIER_LABEL_COUNT; i++) {
    if (result.classification[i].value > best_v) {
      best_v = result.classification[i].value;
      best = i;
    }
  }

  if (best_v < 0.6f) {
    Serial.println("unknown,0.000");
    return;
  }

  Serial.print(ei_classifier_inferencing_categories[best]);
  Serial.print(",");
  Serial.println(best_v, 3);
}