#pragma once

/*
 * Project:
 *      CxxDojo (https://github.com/wo3kie/cpp-dojo)
 *
 * Author:
 *      Lukasz Czerwinski (https://www.lukaszczerwinski.pl/)
 */

#include <cstdint>
#include <vector>

void radixsort(std::vector<uint32_t>& v) {
  const size_t n = v.size();
  std::vector<uint32_t> tmp(n);

  for(int shift = 0; shift < 32; shift += 8) {
    uint32_t count[256] = {0};

    for(size_t i = 0; i < n; i++) {
      uint32_t byte = (v[i] >> shift) & 0xFF;
      count[byte]++;
    }

    uint32_t sum = 0;

    for(int i = 0; i < 256; i++) {
      uint32_t c = count[i];
      count[i] = sum;
      sum += c;
    }

    for(size_t i = 0; i < n; i++) {
      uint32_t byte = (v[i] >> shift) & 0xFF;
      tmp[count[byte]++] = v[i];
    }

    v.swap(tmp);
  }
}
