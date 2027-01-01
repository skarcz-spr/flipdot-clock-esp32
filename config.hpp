// Time zone used until another one is taken from a phone on the setup page.
// POSIX TZ format; the page makes rules in the same form and compares them.
#define TIMEZONE "STD-1DST-2,M3.5.0/2,M10.5.0/3"
#define TIMEZONE_NAME "Europe/Warsaw"
// Names under which they are kept in flash
#define TIMEZONE_PREF "tz_rule"
#define TIMEZONE_NAME_PREF "tz_name"

// Names under which the wifi settings are kept in flash
#define SSID_PREF "ssid"
#define PASS_PREF "password"

// How long to try new wifi settings before asking for them again
#define WIFI_TEST_TIMEOUT_MS 20000
// How often to retry when the saved network is unavailable
#define WIFI_RETRY_INTERVAL_MS 60000
// Some networks have two routers that give out addresses, and one of them may
// have no internet. When no time comes, connect again and refuse the address
// from that router: this many times quickly, later only now and then.
// Must be long enough to ask all three time servers: up to 5 s before the first
// one, and 15 s of waiting for each that does not answer.
#define TIME_RETRY_MS 50000
#define TIME_RETRY_COUNT 12
#define TIME_RETRY_SLOW_MS 600000
// How long to wait for the other router before accepting the refused one again
#define ADDRESS_WAIT_MS 30000
// How long to wait for the time after power-up before showing sensor readings
#define BOOT_TIME_WAIT_MS 15000

// WiFi setup from a phone: network opened by the clock.
// The password must have at least 8 characters.
#define AP_SSID "Clock-Setup"
#define AP_PASSWORD "clock1234"
#define AP_IP "192.168.4.1"
// The same for the page with the saved readings
#define DATA_AP_SSID "Clock-Data"
#define DATA_AP_PASSWORD "clock1234"
// How many devices can connect at once, for example a phone and a computer
#define DATA_AP_MAX_CLIENTS 2
// It closes when the page was not used for this long
#define DATA_AP_IDLE_MS 300000
// How long it stays open after "Disconnect", so that the answer gets to the phone
#define AP_DISCONNECT_DELAY_MS 1000
// How long the matrix shows 100% after a download
#define DOWNLOAD_DONE_MS 3000
// Readings older than this are not kept
#define DATA_LOG_DAYS 30
// The page shows separate statistics for this part of the day (full hours)
#define DATA_DAY_START 8
#define DATA_DAY_END 20
// How long the network stays open
#define AP_DURATION_MS 300000
// How long it stays open after a successful setup, once the phone has shown it
#define AP_CLOSE_DELAY_MS 5000
// The same if the phone does not answer: it may have to connect again
#define AP_CLOSE_MAX_MS 30000
// The same if the page shows the address of the readings and waits for "Got it"
#define AP_CLOSE_ADDRESS_MS 120000
// The readings are also at http://clock.local in the home network. Another name can
// be chosen on the setup page, for homes with more than one clock.
#define HOME_NAME "clock"
// Name under which the chosen one is kept in flash
#define CLOCK_NAME_PREF "clock_name"
// Key in flash: 0 = not there
#define HOME_PAGE_PREF "home_page"
// The program, shown on the page for updating it. Change it with every release.
#define FIRMWARE_VERSION "1 Jan 2027, 22:55"
// After this many wrong passwords on that page nobody can try for a while
#define UPDATE_MAX_WRONG 5
#define UPDATE_BLOCK_MS 60000
// The page gets the answer first, then the clock restarts
#define UPDATE_RESTART_DELAY_MS 1500
// A new program is kept when it has worked for this long and is connected to WiFi.
// Before that a restart brings back the previous one.
#define UPDATE_CONFIRM_MS 60000

// Restart the clock when the main loop was stuck for this long. Must be longer than
// the longest wait for a phone that stopped answering (about 10 s).
#define WATCHDOG_MS 30000

// The test page shows this many last messages of the program, each one up to this long
#define MESSAGES_KEPT 100
#define MESSAGE_LENGTH 75
// Tests started from that page: how long each picture is on the matrix
#define TEST_DOTS_MS 3000
#define TEST_ALERT_MS 5000
// ... and how long all pixels of the small display are on
#define TEST_OLED_MS 4000

// How often to repeat the instructions on serial
#define AP_INFO_INTERVAL_MS 30000
// Open it if there is no WiFi connection this long after power-up
#define AP_AUTO_START_MS 60000
// Hold the CO2 button this long to open it, or the RH% button for the readings
#define AP_BUTTON_HOLD_MS 5000

// How long the matrix shows the check mark after a successful setup, if the
// address is not shown
#define SETUP_OK_MS 10000
// The IP address on the matrix: first the message, then four numbers in turns
#define ADDRESS_MESSAGE_MS 3000
#define ADDRESS_NUMBER_MS 2000

// Time from the internet: these are asked when the server chosen on the setup page
// (the list is in time_server.cpp) does not answer. The page shows their names too.
#define TIME_SERVER_BACKUP_1 "pool.ntp.org"
#define TIME_SERVER_BACKUP_2 "time.cloudflare.com"
// Name under which the chosen one is kept in flash
#define TIME_SERVER_PREF "time_server"

// Flipdot matrix pinout
#define DATA_PIN 26
#define CLK_PIN 25
#define LOAD_PIN 15
#define EN_PIN 16

// Buttons
#define DISPLAY_CONTROL_PIN 36

// Photodiode (2.5V == DARK, 0V == LIGHT)
#define PHOTODIODE 39

// SCD30 CO2 sensor I2C pinout
#define SCD30_SDA 12
#define SCD30_SCL 14
// Show dashes when there was no reading for this long
#define SCD30_TIMEOUT_MS 30000

// CO2 alert: used until another threshold is chosen on the setup page (ppm)
#define CO2_ALERT_DEFAULT 1400
// Other thresholds to choose: the range with the accuracy given by the maker of SCD30
#define CO2_ALERT_MIN 400
#define CO2_ALERT_MAX 10000
// Name under which the threshold is kept in flash
#define CO2_ALERT_PREF "co2_alert"
// The same for turning the alert on and off
#define CO2_ALERT_ON_PREF "co2_alert_on"
// The threshold is compared with the median of the readings from this time.
// Half of them have to be above it, so the alert starts and ends after about
// half of this time.
#define CO2_ALERT_WINDOW_MS 600000
#define CO2_ALERT_SAMPLE_MS 10000
// The alert ends this much below the threshold (ppm)
#define CO2_ALERT_HYSTERESIS 100
// Blinking of the warning triangle
#define CO2_ALERT_BLINK_ON_MS 700
#define CO2_ALERT_BLINK_OFF_MS 400

// OLED display I2C settings
#define OLED_SDA 5
#define OLED_SCL 4

// The OLED burns in, so it is on only for this long after power-up, after
// pressing a button and after connecting to a new WiFi network
#define OLED_ON_MS 180000
