#!/bin/bash
# Tests of the program on a computer (macOS with the Xcode command line tools and Python 3).
# The real .cpp files of the clock are compiled with stand-ins for the hardware from stubs/.
cd "$(dirname "$0")" || exit 1
rm -rf out && mkdir out
# "unsigned long" has 64 bits here but 32 bits on the ESP32, where millis() overflows after 49.7 days
sed 's/unsigned long/uint32_t/g' ../co2_alert.cpp > out/co2_alert.32.cpp
python3 extract.py ../flipdot_clock_esp.ino > out/screen_part.inc || exit 1

FLAGS="-std=gnu++2b -g -O1 -w -I. -Istubs -I.."
CHECKS="-fsanitize=address,undefined -fno-sanitize-recover=undefined"
TESTS="gps_test time_zone_test co2_alert_test dhcp_and_servers_test data_log_test screen_test clock_name_test messages_test sensor_test"
for t in $TESTS readings; do clang++ $FLAGS $CHECKS $t.cpp -o out/$t & done
for t in sector_change_test gps_time_zone_test; do clang++ $FLAGS -O2 $t.cpp -o out/$t & done
wait
# the parts of the server have variables with the same names, so they are compiled separately
PARTS="ap_portal wifi_manager update_page web_page setup_page data_page data_log co2_alert clock_name clock_display time_zone time_server test_page messages gps_interface"
for p in $PARTS; do clang++ $FLAGS $CHECKS -c ../$p.cpp -o out/$p.o & done
clang++ $FLAGS $CHECKS -c server_test.cpp -o out/server_test.o & wait
clang++ $CHECKS out/*.o -o out/server_test

# run <name> <command>: the result goes to out/<name>.txt, a test may take 2 minutes at most
run() {
  local name=$1; shift
  perl -e 'alarm shift; exec @ARGV or exit 127' 120 "$@" > out/$name.txt 2>&1
  echo $? > out/$name.exit
}
for t in $TESTS gps_time_zone_test server_test; do run $t ./out/$t & done
for d in 0 1 2 3; do { run make_$d ./out/readings $d; run readings_$d python3 check_readings.py $d; } & done
wait
run check_zones python3 check_zones.py &
for cut in 0 1 2 3 4 5 6 7 8 9; do run cut_$cut ./out/sector_change_test $cut & done
wait

failed=0
for f in out/*.exit; do
  name=$(basename $f .exit)
  if [ "$(cat $f)" = 0 ]; then echo "OK     $name: $(tail -1 out/$name.txt | cut -c1-120)"
  else echo "FAILED $name (out/$name.txt)"; grep -m 10 "WRONG\|rror" out/$name.txt; failed=1; fi
done
exit $failed
