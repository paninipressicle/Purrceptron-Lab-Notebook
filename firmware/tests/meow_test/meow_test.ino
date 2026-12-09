// Purrceptron speaker test: four synthesized meows through the MAX98357A
// No sound files. Each meow is generated in real time from a pitch glide,
// six harmonics, vibrato, and a fade in and out.
//
// Power: bench 3.3 V into TP3, bench 5 V into TP4, both grounds on TP5, USB-C to the laptop
// Arduino IDE: ESP32S3 Dev Module, Flash Size 16MB, PSRAM Disabled,
// USB Mode "Hardware CDC and JTAG", USB CDC On Boot "Enabled". Serial Monitor at 115200.

#include <Arduino.h>
#include <math.h>

#if defined(ESP_ARDUINO_VERSION_MAJOR) && ESP_ARDUINO_VERSION_MAJOR >= 3
  #include <ESP_I2S.h>
  I2SClass i2s;
  #define CORE3 1
#else
  #include "driver/i2s.h"
  #define CORE3 0
#endif

const int I2S_BCLK = 15;   // IO15 bit clock
const int I2S_LRC  = 16;   // IO16 word select
const int I2S_DOUT = 17;   // IO17 data to the amplifier
const int FS = 16000;      // 16 kHz, 16-bit stereo, so BCLK = 512 kHz
const int FRAMES = 256;    // frames per write
const float VOLUME = 0.35f; // fraction of full scale, raise carefully

int16_t buf[FRAMES * 2];   // left and right, same sample in both

// ---------------- meow settings (kept above every function so the IDE sees the type) ----------------
struct Meow {
  const char* name;
  float dur;      // seconds
  float fStart;   // Hz
  float fPeak;    // Hz
  float fEnd;     // Hz
  float peakAt;   // 0 to 1, where the peak pitch lands
};

const Meow MEOWS[] = {
  {"classic meow",   0.70f, 450, 800, 420, 0.40f},
  {"short mew",      0.35f, 620, 950, 700, 0.45f},
  {"long plaintive", 1.10f, 400, 720, 340, 0.30f},
  {"question meow",  0.60f, 480, 600, 880, 0.15f},   // keeps rising at the end
};

void playMeow(const Meow& m);   // declared here so the IDE does not move it above the struct

// ---------------- I2S output, works on ESP32 Arduino core 2.x and 3.x ----------------
bool audioBegin() {
#if CORE3
  i2s.setPins(I2S_BCLK, I2S_LRC, I2S_DOUT);
  return i2s.begin(I2S_MODE_STD, FS, I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO);
#else
  i2s_config_t cfg = {};
  cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
  cfg.sample_rate = FS;
  cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
  cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
  cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
  cfg.dma_buf_count = 8;
  cfg.dma_buf_len = FRAMES;
  cfg.tx_desc_auto_clear = true;
  i2s_pin_config_t pins = {};
  pins.mck_io_num = I2S_PIN_NO_CHANGE;
  pins.bck_io_num = I2S_BCLK;
  pins.ws_io_num = I2S_LRC;
  pins.data_out_num = I2S_DOUT;
  pins.data_in_num = I2S_PIN_NO_CHANGE;
  if (i2s_driver_install(I2S_NUM_0, &cfg, 0, NULL) != ESP_OK) return false;
  return i2s_set_pin(I2S_NUM_0, &pins) == ESP_OK;
#endif
}

void audioWrite(int16_t* data, size_t bytes) {
#if CORE3
  i2s.write((uint8_t*)data, bytes);
#else
  size_t written;
  i2s_write(I2S_NUM_0, data, bytes, &written, portMAX_DELAY);
#endif
}

void silence(int ms) {
  memset(buf, 0, sizeof(buf));
  long n = (long)FS * ms / 1000;
  while (n > 0) {
    int f = (n < FRAMES) ? (int)n : FRAMES;
    audioWrite(buf, f * 4);
    n -= f;
  }
}

// ---------------- meow synthesis ----------------
float ease(float x) { return 0.5f - 0.5f * cosf(PI * x); }   // smooth 0 to 1

void playMeow(const Meow& m) {
  const int N = 6;                       // harmonics
  float phase[N] = {0};
  const int total = (int)(m.dur * FS);
  const int fadeIn = FS * 3 / 100;       // 30 ms
  const int fadeOut = FS * 8 / 100;      // 80 ms

  int i = 0;
  while (i < total) {
    int frames = (total - i < FRAMES) ? total - i : FRAMES;
    for (int j = 0; j < frames; j++, i++) {
      float x = (float)i / total;          // position through the meow
      float t = (float)i / FS;             // seconds

      // pitch glides up to the peak, then on to the end pitch
      float f = (x < m.peakAt)
                  ? m.fStart + (m.fPeak - m.fStart) * ease(x / m.peakAt)
                  : m.fPeak + (m.fEnd - m.fPeak) * ease((x - m.peakAt) / (1.0f - m.peakAt));
      f *= 1.0f + 0.012f * sinf(TWO_PI * 5.5f * t);   // 5.5 Hz vibrato

      // brightness: muffled "m", bright "e", rounder "ow"
      float b = (x < 0.35f) ? 0.15f + 0.85f * ease(x / 0.35f)
                            : 1.0f - 0.7f * ease((x - 0.35f) / 0.65f);

      float s = 0, norm = 0;
      for (int k = 0; k < N; k++) {
        float a = expf(-k * (1.8f - 1.4f * b));   // upper harmonics grow as b rises
        phase[k] += TWO_PI * f * (k + 1) / FS;
        if (phase[k] >= TWO_PI) phase[k] -= TWO_PI;
        s += a * sinf(phase[k]);
        norm += a;
      }
      s /= norm;

      float env = 1.0f;
      if (i < fadeIn) env = (float)i / fadeIn;
      else if (i > total - fadeOut) env = (float)(total - i) / fadeOut;
      env *= 0.6f + 0.4f * sinf(PI * x);         // swell in the middle

      int16_t v = (int16_t)(s * env * VOLUME * 32767.0f);
      buf[2 * j] = v;
      buf[2 * j + 1] = v;
    }
    audioWrite(buf, frames * 4);
  }
}

void setup() {
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT && ARDUINO_USB_MODE
  Serial.setTxTimeoutMs(0);   // keep running when no serial monitor is open
#endif
  delay(500);
  if (!audioBegin()) {
    Serial.println("I2S start failed");
    while (true) delay(1000);
  }
  Serial.println("Purrceptron meow test");
}

void loop() {
  for (const Meow& m : MEOWS) {
    Serial.printf("Playing: %s\n", m.name);
    playMeow(m);
    silence(600);
  }
  silence(3000);   // pause, then repeat
}
