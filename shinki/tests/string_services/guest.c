extern int tables(void *, void *), toSJ8(void *, int, const char *),
    toSJ16(void *, int, const void *), fromSJ8(void *, int, const char *),
    fromSJ16(void *, int, const char *);
static unsigned short ascii[65536];
extern int mode(int, int, int), frame(unsigned, int, int, int);
extern int ccc8(const char *), ccc16(const void *), cccSJ(const char *),
    convert8(void *, int, const char *), convert16(void *, int, const void *),
    syslen(const char *), syscopy(char *, const char *),
    syscat(char *, const char *), delay(int);
static char buf[256];
void _start(void) {
  mode(0, 480, 272);
  frame(0x04000000, 512, 3, 0);
  for (int i = 1; i < 128; ++i)
    ascii[i] = i;
  tables(ascii, ascii);
  for (;;) {
    delay(400000);
    ccc8("Unicode length test");
    delay(400000);
    ccc16(u"Unicode wide length");
    delay(400000);
    cccSJ("\x82\xa0\x82\xa2\x82\xa4\x82\xa6");
    delay(400000);
    convert8(buf, 256, "Unicode conversion test");
    delay(400000);
    convert16(buf, 256, u"Wide conversion test");
    delay(400000);
    toSJ8(buf, 256, "UTF eight to Shift JIS");
    delay(400000);
    toSJ16(buf, 256, u"Wide to Shift JIS");
    delay(400000);
    fromSJ8(buf, 256, "Shift JIS to UTF eight");
    delay(400000);
    fromSJ16(buf, 256, "Shift JIS to wide");
    delay(400000);
    syslen("String length test");
    delay(400000);
    syscopy(buf, "String copy test");
    delay(400000);
    syscat(buf, " plus more");
  }
}
