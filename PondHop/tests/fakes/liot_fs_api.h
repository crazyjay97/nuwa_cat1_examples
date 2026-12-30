#pragma once
#include <stddef.h>
typedef int LFILE;
LFILE liot_fopen(const char *, const char *);
int liot_fread(void *, size_t, size_t, LFILE);
int liot_fwrite(void *, size_t, size_t, LFILE);
int liot_fclose(LFILE);
