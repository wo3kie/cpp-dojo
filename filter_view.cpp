#include <iostream>
#include <ranges>
#include <sstream>
#include <vector>

#include "./assert.hpp"
#include "./filter_view.hpp"

/*
 * filter_view_test_1
 */

void filter_view_test_1() {
  std::function<bool(const int&)> isOdd = [](const int& i) -> bool { //
    return i % 2 == 1;
  };

  std::function<bool(const int&)> isEven = [](const int& i) -> bool { //
    return i % 2 == 0;
  };

  std::vector<int> vec{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

  {

    filter_view f(vec, isOdd);

    const std::vector<int> actual{f.begin(), f.end()};
    const std::vector<int> expected{1, 3, 5, 7, 9};
    Assert(actual == expected);
  }

  {
    filter_view f(std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, isOdd);

    const std::vector<int> actual{f.begin(), f.end()};
    const std::vector<int> expected{1, 3, 5, 7, 9};
    Assert(actual == expected);
  }

  {
    auto f = filter_view(vec, isOdd);

    const std::vector<int> actual{f.begin(), f.end()};
    const std::vector<int> expected{1, 3, 5, 7, 9};
    Assert(actual == expected);
  }

  {
    auto f = filter_view(std::vector<int>{1, 2, 3, 4, 5, 6, 7, 8, 9, 10}, isOdd);

    const std::vector<int> actual{f.begin(), f.end()};
    const std::vector<int> expected{1, 3, 5, 7, 9};
    Assert(actual == expected);
  }

  {
    auto f = vec | filter(isEven);

    const std::vector<int> actual{f.begin(), f.end()};
    const std::vector<int> expected{2, 4, 6, 8, 10};
    Assert(actual == expected);
  }

  {
    auto f = filter(vec, isEven);

    const std::vector<int> actual{f.begin(), f.end()};
    const std::vector<int> expected{2, 4, 6, 8, 10};
    Assert(actual == expected);
  }
}

void filter_view_test_ranges() {
  std::vector<int> values{1, 2, 3, 4, 5, 6};

  auto even = [](int value) {
    return value % 2 == 0;
  };

  auto forward = filter(values, even);
  static_assert(std::ranges::forward_range<decltype(forward)>);

  auto previous = forward.begin()++;
  Assert(*previous == 2);

  auto non_common = std::views::iota(0) | std::views::take(6);
  auto filtered_non_common = filter(non_common, even);
  static_assert(std::ranges::forward_range<decltype(filtered_non_common)>);
  static_assert(! std::ranges::common_range<decltype(filtered_non_common)>);

  std::vector<int> actual_non_common;

  for(int value : filtered_non_common) {
    actual_non_common.push_back(value);
  }

  const std::vector<int> expected{0, 2, 4};
  Assert(actual_non_common == expected);

  std::istringstream input{"1 2 3 4 5 6"};
  auto input_view = filter(std::ranges::istream_view<int>(input), even);
  static_assert(std::ranges::input_range<decltype(input_view)>);
  static_assert(! std::ranges::forward_range<decltype(input_view)>);

  std::vector<int> actual_input;
  
  for(int value : input_view) {
    actual_input.push_back(value);
  }
  
  const std::vector<int> expected_input{2, 4, 6};
  Assert(actual_input == expected_input);
}

/*
 * main
 */

int main() {
  filter_view_test_1();
  filter_view_test_ranges();
}
