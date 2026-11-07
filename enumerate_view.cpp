#include <iostream>
#include <ranges>
#include <sstream>
#include <vector>

#include "./assert.hpp"
#include "./enumerate_view.hpp"

void test_basic() {
  std::vector<char> vec{'a', 'b', 'c'};

  {
    enumerate_view e(vec);
    const std::vector<std::tuple<std::size_t, char>> actual{e.begin(), e.end()};
    const std::vector<std::tuple<std::size_t, char>> expected{{0, 'a'}, {1, 'b'}, {2, 'c'}};
    assert(actual == expected);
    static_assert(std::is_same_v<decltype(e), enumerate_view<std::ranges::ref_view<std::vector<char>>>>);
  }

  {
    enumerate_view e(std::vector<char>{'a', 'b', 'c'});
    const std::vector<std::tuple<std::size_t, char>> actual{e.begin(), e.end()};
    const std::vector<std::tuple<std::size_t, char>> expected{{0, 'a'}, {1, 'b'}, {2, 'c'}};
    assert(actual == expected);
    static_assert(std::is_same_v<decltype(e), enumerate_view<std::ranges::owning_view<std::vector<char>>>>);
  }

  {
    auto e = enumerate_view(vec);
    const std::vector<std::tuple<std::size_t, char>> actual{e.begin(), e.end()};
    const std::vector<std::tuple<std::size_t, char>> expected{{0, 'a'}, {1, 'b'}, {2, 'c'}};
    assert(actual == expected);
  }

  {
    auto e = vec | enumerate();
    const std::vector<std::tuple<std::size_t, char>> actual{e.begin(), e.end()};
    const std::vector<std::tuple<std::size_t, char>> expected{{0, 'a'}, {1, 'b'}, {2, 'c'}};
    assert(actual == expected);
  }

  {
    auto e = vec | enumerate;
    const std::vector<std::tuple<std::size_t, char>> actual{e.begin(), e.end()};
    const std::vector<std::tuple<std::size_t, char>> expected{{0, 'a'}, {1, 'b'}, {2, 'c'}};
    assert(actual == expected);
  }

  {
    auto e = enumerate(vec);
    const std::vector<std::tuple<std::size_t, char>> actual{e.begin(), e.end()};
    const std::vector<std::tuple<std::size_t, char>> expected{{0, 'a'}, {1, 'b'}, {2, 'c'}};
    assert(actual == expected);
  }
}

void test_non_common_range() {
  auto taken = std::views::iota(0) | std::views::take(3);
  std::vector<std::tuple<std::size_t, int>> actual;

  for(auto [i, x] : taken | enumerate) {
    actual.emplace_back(i, x);
  }

  const std::vector<std::tuple<std::size_t, int>> expected{{0, 0}, {1, 1}, {2, 2}};
  assert(actual == expected);
}

void test_input_range() {
  std::istringstream iss("10 20 30");
  std::vector<std::tuple<std::size_t, int>> actual;

  for(auto [i, x] : std::ranges::istream_view<int>(iss) | enumerate) {
    actual.emplace_back(i, x);
  }

  const std::vector<std::tuple<std::size_t, int>> expected{{0, 10}, {1, 20}, {2, 30}};
  assert(actual == expected);
}

void test_const_view() {
  std::vector<char> vec{'a', 'b', 'c'};
  const auto e = enumerate(vec);
  std::vector<std::tuple<std::size_t, char>> actual;

  for(auto [i, c] : e) {
    actual.emplace_back(i, c);
  }

  const std::vector<std::tuple<std::size_t, char>> expected{{0, 'a'}, {1, 'b'}, {2, 'c'}};
  assert(actual == expected);
}

void test_iterator_concept() {
  std::vector<char> vec{'a', 'b', 'c'};
  static_assert(std::ranges::forward_range<decltype(enumerate(vec))>);

  std::istringstream iss;
  static_assert(std::ranges::input_range<decltype(enumerate(std::ranges::istream_view<int>(iss)))>);
  static_assert(! std::ranges::forward_range<decltype(enumerate(std::ranges::istream_view<int>(iss)))>);
}

int main() {
  test_basic();
  test_non_common_range();
  test_input_range();
  test_const_view();
  test_iterator_concept();
}