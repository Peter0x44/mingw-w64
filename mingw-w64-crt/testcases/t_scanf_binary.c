#define __USE_MINGW_ANSI_STDIO 1
#include <stdio.h>
#include <wchar.h>

/* mingw-w64 headers */
#include "libtest.h"

/*
 * Test the C23 %b conversion and the 0b/0B prefix accepted by %b and %i.
 *
 * `count` is the number of characters consumed, as reported by %n, which checks
 * that the first character after the number is left in the input.
 */
#define TEST(input, conv, expected_value, expected_count) \
  { input, L##input, conv "%n", L##conv L"%n", expected_value, expected_count }

static const struct {
  const char *input;
  const wchar_t *winput;
  const char *format;
  const wchar_t *wformat;
  int value;
  int count;
} tests[] = {
  /* %b without a prefix */
  TEST ("0",       "%b",  0,   1),
  TEST ("101",     "%b",  5,   3),
  TEST ("00101",   "%b",  5,   5),
  TEST ("+101",    "%b",  5,   4),
  TEST ("-101",    "%b", -5,   4),
  TEST ("  101",   "%b",  5,   5),
  TEST ("1012",    "%b",  5,   3),
  TEST ("101b1",   "%b",  5,   3),

  /* %b with a prefix */
  TEST ("0b101",   "%b",  5,   5),
  TEST ("0B101",   "%b",  5,   5),
  TEST ("+0b101",  "%b",  5,   6),
  TEST ("-0b101",  "%b", -5,   6),
  TEST ("0b1012",  "%b",  5,   5),
  TEST ("0x1",     "%b",  0,   1),

  /* the prefix and the sign count towards the field width */
  TEST ("10111",   "%3b", 5,   3),
  TEST ("0b10111", "%5b", 5,   5),
  TEST ("-0b111",  "%5b", -3,  5),
  TEST ("0b1",     "%1b", 0,   1),

  /* %i detects the base from the prefix */
  TEST ("0b101",   "%i",  5,   5),
  TEST ("0B101",   "%i",  5,   5),
  TEST ("-0b101",  "%i", -5,   6),
  TEST ("0b1012",  "%i",  5,   5),
  TEST ("0b10111", "%5i", 5,   5),
  TEST ("0b1",     "%1i", 0,   1),
  TEST ("0",       "%i",  0,   1),
  TEST ("101",     "%i",  101, 3),
  TEST ("0101",    "%i",  65,  4),
  TEST ("0x101",   "%i",  257, 5),

  /* other conversions do not accept the prefix; `b` is a hexadecimal digit */
  TEST ("0b101",   "%d",  0,   1),
  TEST ("0b101",   "%u",  0,   1),
  TEST ("0b101",   "%o",  0,   1),
  TEST ("0b101",   "%x",  0xb101, 5),
};

static int failures;

static void check (const char *func, const char *input, const char *format,
                   int ret, int value, int count,
                   int expected_value, int expected_count)
{
  if (ret == 1 && value == expected_value && count == expected_count)
    return;
  fprintf (stderr, "FAIL: %s(\"%s\", \"%s\"): returned %d, value %d, count %d; "
                   "expected 1, %d, %d\n",
           func, input, format, ret, value, count, expected_value, expected_count);
  ++failures;
}

int main (void)
{
  static const char bits[] =
    "0b1000000000000000000000000000000000000000000000000000000000000001";
  static const wchar_t wbits[] =
    L"0b1000000000000000000000000000000000000000000000000000000000000001";
  /* Not passed as literals as the compiler may not know about %b */
  static const char *const llformat = "%llb";
  static const wchar_t *const wllformat = L"%llb";
  const unsigned long long llexpected = 0x8000000000000001ull;
  unsigned long long ll;
  size_t i;

  mingw_test_init ();

  for (i = 0; i < sizeof (tests) / sizeof (tests[0]); i++)
    {
      int ret, value, count;

      value = count = -99;
      ret = sscanf (tests[i].input, tests[i].format, &value, &count);
      check ("sscanf", tests[i].input, tests[i].format, ret, value, count,
             tests[i].value, tests[i].count);

      value = count = -99;
      ret = swscanf (tests[i].winput, tests[i].wformat, &value, &count);
      check ("swscanf", tests[i].input, tests[i].format, ret, value, count,
             tests[i].value, tests[i].count);
    }

  ll = 0;
  if (sscanf (bits, llformat, &ll) != 1 || ll != llexpected)
    {
      fprintf (stderr, "FAIL: sscanf(\"%s\", \"%%llb\"): value %#llx\n", bits, ll);
      ++failures;
    }

  ll = 0;
  if (swscanf (wbits, wllformat, &ll) != 1 || ll != llexpected)
    {
      fprintf (stderr, "FAIL: swscanf(\"%s\", \"%%llb\"): value %#llx\n", bits, ll);
      ++failures;
    }

  return failures != 0;
}
