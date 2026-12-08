#ifndef UTILS_H
#define UTILS_H

#include <cstdio>

struct FileCloser {
  void operator()(FILE *f) const noexcept {
    if (f)
      pclose(f);
  }
};

void clearBuffer();
void checkIfExtractionFailed();

#endif
