// SDKs without this optional pthread extension don't expose thread names.
extern "C" int pthread_setname_np(unsigned long, const char *) { return 0; }
