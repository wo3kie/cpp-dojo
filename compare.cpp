/*
 * Project:
 *      CxxDojo (https://github.com/wo3kie/cpp-dojo)
 *
 * Author:
 *      Lukasz Czerwinski (https://www.lukaszczerwinski.pl/)
 */

#include <algorithm>
#include <cassert>
#include <cctype>
#include <cmath>
#include <compare>
#include <concepts>
#include <string>

/*
 * Struct_1
 */

struct Struct_1 {
  int text;

  auto operator<=>(const Struct_1&) const = default;
};

static_assert(std::equality_comparable<Struct_1>);

void test_Struct_1() {
  Struct_1 a{10};
  Struct_1 b{20};
  std::strong_ordering result = std::strong_ordering::equal;

  assert(a == a);
  assert(a != b);
  assert(a < b);
  assert(a <= b);
  assert(b > a);
  assert(b >= a);

  result = a <=> a;
  assert(result == 0);
  assert(result == std::strong_ordering::equal);

  result = a <=> b;
  assert(result < 0);
  assert(result == std::strong_ordering::less);

  result = b <=> a;
  assert(result > 0);
  assert(result == std::strong_ordering::greater);
}

/*
 * Struct_2
 */

struct Struct_2 {
  int i1;
  int i2;

  auto operator<=>(const Struct_2&) const = default;
};

void test_Struct_2() {
  Struct_2 s1{100, 1};
  Struct_2 s2{100, 2};
  Struct_2 s3{200, 1};
  Struct_2 s4{200, 2};
  Struct_2 s5{100, 9};
  std::strong_ordering result = std::strong_ordering::equal;

  result = s1 <=> s1;
  assert(result == std::strong_ordering::equal);

  result = s1 <=> s2;
  assert(result == std::strong_ordering::less);

  result = s1 <=> s3;
  assert(result == std::strong_ordering::less);

  result = s1 <=> s4;
  assert(result == std::strong_ordering::less);

  // The first differing member decides the result.
  assert((s5 <=> s3) == std::strong_ordering::less);
  assert(s5.i2 > s3.i2);
}

/*
 * Struct_Text
 */

struct Struct_Text {
  std::string text;

  std::weak_ordering operator<=>(const Struct_Text& rhs) const {
    auto lower = [](char c) -> char {
      return static_cast<char>(std::tolower((unsigned char)c));
    };

    std::size_t size1 = text.size();
    std::size_t size2 = rhs.text.size();
    std::size_t size = std::min(size1, size2);

    for(std::size_t i = 0; i < size; ++i) {
      char char1 = lower(text[i]);
      char char2 = lower(rhs.text[i]);

      if(char1 < char2) {
        return std::weak_ordering::less;
      }

      if(char1 > char2) {
        return std::weak_ordering::greater;
      }
    }

    if(size1 < size2) {
      return std::weak_ordering::less;
    }

    if(size1 > size2) {
      return std::weak_ordering::greater;
    }

    return std::weak_ordering::equivalent;
  }
};

// Unlike a defaulted operator<=>, a custom one does not provide operator==.
static_assert(!std::equality_comparable<Struct_Text>);

void test_Struct_Text() {
  Struct_Text s1{"aaa"};
  Struct_Text s2{"AAA"};
  Struct_Text s3{"bbb"};
  Struct_Text s4{"aaaa"};
  std::weak_ordering result = std::weak_ordering::equivalent;

  result = s1 <=> s2;
  assert(result == std::weak_ordering::equivalent);
  assert(s1.text != s2.text);

  assert((s1 <=> s4) == std::weak_ordering::less);
  assert((s4 <=> s1) == std::weak_ordering::greater);

  result = s1 <=> s3;
  assert(result == std::weak_ordering::less);

  result = s3 <=> s1;
  assert(result == std::weak_ordering::greater);
}

/*
 * nan
 */

void test_nan() {
  double nan = std::nan("");
  std::partial_ordering result = std::partial_ordering::unordered;

  result = 41.0 <=> 42.0;
  assert(result == std::partial_ordering::less);

  result = nan <=> 42.0;
  assert(result == std::partial_ordering::unordered);
  assert(!(result == 0));
  assert(!(result < 0));
  assert(!(result > 0));

  result = 42.0 <=> nan;
  assert(result == std::partial_ordering::unordered);
}

/*
 * main
 */

int main() {
  test_Struct_1();
  test_Struct_2();
  test_Struct_Text();
  test_nan();

  return 0;
}
