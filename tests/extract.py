# Takes the functions that draw the matrix out of the sketch, for screen_test.cpp
import sys
sketch = open(sys.argv[1]).read()


def function(head):
    start = sketch.index(head + " {\n")
    return sketch[start:sketch.index("\n}\n", start) + 3]


heads = ["int test_step()", "DisplayedContent get_content_to_show()", "void write_time_text()",
         "void write_reading(float value, const char *unit)", "void write_co2_reading()", "void update_screen()"]
print('const char *const NO_READING = "---";')
print("\n".join(function(head) for head in heads))
