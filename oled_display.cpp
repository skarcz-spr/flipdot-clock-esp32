#include "oled_display.hpp"
#include "config.hpp"

// The text is in a different place every time the display turns on, so that
// the same pixels are not used all the time: 5 to 10 pixels from the left edge
// and 3 to 8 from the top. Closer to the corner it is hard to read, and further
// away the longest lines would not fit.
static const int POSITIONS = 36;
static int position = 0;
// The line with the IP address is this much higher (pixels)
static const int IP_GAP = 3;

bool try_init_oled(TwoWire &wire) {
  Serial.println("[OLED] init...");

  // nothing is remembered without power, so start anywhere
  position = esp_random() % POSITIONS;

  if (!wire.begin(OLED_SDA, OLED_SCL)) return false;

  oled = Adafruit_SSD1306(OLED_W, OLED_H, &wire, OLED_RESET);
  if (!oled.begin(SSD1306_SWITCHCAPVCC, 0x3C, false, false)) return false;
  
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
  if (on) position = (position + 1) % POSITIONS;
  oled.ssd1306_command(on ? SSD1306_DISPLAYON : SSD1306_DISPLAYOFF);
}

void oled_all_pixels(bool on) { oled.ssd1306_command(on ? SSD1306_DISPLAYALLON : SSD1306_DISPLAYALLON_RESUME); }

static int line_x;
static int line_y;

// Start a new screen
static void begin_screen() {
  line_x = 5 + position % 6;
  line_y = 3 + (position / 6 + position * 3) % 6;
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
  // a gap between the small letters and the big ones; line_y is at least 3, so nothing is cut off
  line_y -= IP_GAP;
  print_line(1, String("IP: ") + ip_addr.toString());
  line_y += IP_GAP;
  print_line(2, String("Time: ") + source);
  print_line(2, gps_got_fix ? "FIX: YES" : "FIX: NO");
  print_line(2, String("CO2: ") + (isnan(co2_ppm) ? String("--") : String((int) co2_ppm)));
  oled.display();
}

void update_oled_setup(bool for_data, const String &network) {
  begin_screen();
  print_line(1, for_data ? "SAVED READINGS" : "WIFI SETUP");
  // a long name takes two lines, then there is no place for its title
  bool is_long = line_x + 6 * ((int)network.length() + 1) > OLED_W;
  if (!is_long) print_line(1, "Network:");
  print_line(1, is_long ? network : " " + network);
  print_line(1, "Password:");
  print_line(1, for_data ? " " DATA_AP_PASSWORD : " " AP_PASSWORD);
  print_line(1, "Then open:");
  print_line(1, " " AP_IP);
  oled.display();
}
