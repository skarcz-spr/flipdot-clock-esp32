#include "oled_display.hpp"
#include "config.hpp"

bool try_init_oled(TwoWire &wire) {
  Serial.println("[OLED] init...");

  if (!wire.begin(OLED_SDA, OLED_SCL)) return false;

  oled = Adafruit_SSD1306(OLED_W, OLED_H, &wire, OLED_RESET);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C, false, false)) return false;
  
  oled.ssd1306_command(SSD1306_SETCONTRAST);
  oled.ssd1306_command(OLED_CONTRAST);

  oled.display();
  oled.clearDisplay();

  oled.setTextSize(1);
  oled.setTextColor(SSD1306_WHITE);
  oled.setCursor(0, 0);
  oled.println(F("Display Init success."));
  oled.println(F("Waiting for WiFi or GPS..."));
  oled.display();

  return true;
}

void oled_set_power(bool on) {
  oled.ssd1306_command(on ? SSD1306_DISPLAYON : SSD1306_DISPLAYOFF);
}

static int line_x;
static int line_y;

// Start a new screen. The text moves by up to 7 pixels in both directions
// every 30 seconds, so that the same pixels are not used all the time.
static void begin_screen() {
  unsigned long step = millis() / 30000;
  line_x = step % 8;
  line_y = (step / 8 + step * 3) % 8;
  oled.clearDisplay();
}

static void print_line(int size, const String &text) {
  oled.setTextSize(size);
  oled.setCursor(line_x, line_y);
  oled.print(text);
  line_y = oled.getCursorY() + 8 * size;
}

void update_oled(bool got_time_at_all, bool gps_got_fix, TimeSource time_source, IPAddress ip_addr, float co2_ppm) {
  const char *source = "NONE";
  if (got_time_at_all) {
    switch (time_source) {
      case GPS: source = "GPS"; break;
      case NTP: source = "NTP"; break;
      case LOCAL: source = "ESP"; break;
    }
  }

  begin_screen();
  print_line(1, String("IP: ") + ip_addr.toString());
  print_line(2, String("Time: ") + source);
  print_line(2, gps_got_fix ? "FIX: YES" : "FIX: NO");
  print_line(2, String("CO2: ") + (isnan(co2_ppm) ? String("--") : String((int) co2_ppm)));
  oled.display();
}

void update_oled_setup() {
  begin_screen();
  print_line(1, "WIFI SETUP");
  print_line(1, "Network:");
  print_line(1, " " AP_SSID);
  print_line(1, "Password:");
  print_line(1, " " AP_PASSWORD);
  print_line(1, "Then open:");
  print_line(1, " " AP_IP);
  oled.display();
}
