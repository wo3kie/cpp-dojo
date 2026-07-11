/*
 * Project:
 *      CxxDojo (https://github.com/wo3kie/cpp-dojo)
 *
 * Author:
 *      Lukasz Czerwinski (https://www.lukaszczerwinski.pl/)
 */

// {
//   std::vector<uint32_t> v;
//   radixsort(v);
//   Assert((v == std::vector<uint32_t>{}));
// }


#include "./assert.hpp"
#include "./radix_sort.hpp"

 void test_radixsort() {
  {
    std::vector<uint32_t> v;
    radixsort(v);
    Assert((v == std::vector<uint32_t>{}));
  }

  {
    std::vector<uint32_t> v{32};
    radixsort(v);
    Assert((v == std::vector<uint32_t>{32}));
  }

  {
    std::vector<uint32_t> v{32, 8};
    radixsort(v);
    Assert((v == std::vector<uint32_t>{8, 32}));
  }

  {
    std::vector<uint32_t> v{32, 728, 8};
    radixsort(v);
    Assert((v == std::vector<uint32_t>{8, 32, 728}));
  }

  {
    std::vector<uint32_t> v{32, 3, 728, 8};
    radixsort(v);
    Assert((v == std::vector<uint32_t>{3, 8, 32, 728}));
  }

  {
    std::vector<uint32_t> v{32, 3, 728, 8, 511};
    radixsort(v);
    Assert((v == std::vector<uint32_t>{3, 8, 32, 511, 728}));
  }

  {
    std::vector<uint32_t> v{32, 3, 13, 728, 8, 511};
    radixsort(v);
    Assert((v == std::vector<uint32_t>{3, 8, 13, 32, 511, 728}));
  }

  {
    std::vector<uint32_t> v{32, 0, 3, 13, 728, 8, 511};
    radixsort(v);
    Assert((v == std::vector<uint32_t>{0, 3, 8, 13, 32, 511, 728}));
  }

  {
    std::vector<uint32_t> v{32, 0, 3, 13, 728, 8, 511, 311};
    radixsort(v);
    Assert((v == std::vector<uint32_t>{0, 3, 8, 13, 32, 311, 511, 728}));
  }
 }

int main() {
  test_radixsort();
  
  return 0;
}
