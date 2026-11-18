#pragma once

/*
 * Project:
 *      CxxDojo (https://github.com/wo3kie/cpp-dojo)
 *
 * Author:
 *      Lukasz Czerwinski (https://www.lukaszczerwinski.pl/)
 */

#include <cstddef>
#include <iterator>
#include <ranges>
#include <tuple>
#include <type_traits>

template<std::ranges::view TView>
struct enumerate_view: public std::ranges::view_interface<enumerate_view<TView>> {
  template<bool IsConst>
  using maybe_const_view = std::conditional_t<IsConst, const TView, TView>;

  template<bool IsConst>
  struct sentinel {
    using base_view = maybe_const_view<IsConst>;
    using base_sentinel = std::ranges::sentinel_t<base_view>;

    sentinel() = default;

    explicit sentinel(base_sentinel end)
      : _end(std::move(end)) //
    {
    }

    base_sentinel base() const {
      return _end;
    }

  private:
    base_sentinel _end{};
  };

  template<bool IsConst>
  struct iterator {
    using base_view = maybe_const_view<IsConst>;
    using base_iterator = std::ranges::iterator_t<base_view>;
    using reference = std::tuple<std::size_t, std::ranges::range_reference_t<base_view>>;
    using value_type = std::tuple<std::size_t, std::ranges::range_value_t<base_view>>;
    using difference_type = std::ptrdiff_t;
    using iterator_category = std::input_iterator_tag;
    using iterator_concept = std::conditional_t<std::ranges::forward_range<base_view>, std::forward_iterator_tag, std::input_iterator_tag>;

    iterator() = default;

    iterator(base_iterator it, std::size_t idx)
      : _it{std::move(it)}
      , _idx{idx} //
    {
    }

    reference operator*() const {
      return {_idx, *_it};
    }

    iterator& operator++() {
      ++_idx;
      ++_it;
      return *this;
    }

    void operator++(int) {
      ++(*this);
    }

    iterator operator++(int)
      requires std::ranges::forward_range<base_view>
    {
      iterator copy = *this;
      ++(*this);
      return copy;
    }

    friend bool operator==(const iterator& lhs, const iterator& rhs) {
      return lhs._it == rhs._it;
    }

    friend bool operator==(const iterator& lhs, const sentinel<IsConst>& rhs) {
      return lhs._it == rhs.base();
    }

  private:
    base_iterator _it{};
    std::size_t _idx{0};
  };

public:
  enumerate_view() = default;

  explicit enumerate_view(TView view)
    : _view{std::move(view)} //
  {
  }

  iterator<false> begin() {
    return iterator<false>(std::ranges::begin(_view), 0);
  }

  iterator<true> begin() const
    requires std::ranges::range<const TView>
  {
    return iterator<true>(std::ranges::begin(_view), 0);
  }

  auto end() {
    if constexpr(std::ranges::common_range<TView>) {
      return iterator<false>(std::ranges::end(_view), 0);
    } else {
      return sentinel<false>(std::ranges::end(_view));
    }
  }

  auto end() const
    requires std::ranges::range<const TView>
  {
    if constexpr(std::ranges::common_range<const TView>) {
      return iterator<true>(std::ranges::end(_view), 0);
    } else {
      return sentinel<true>(std::ranges::end(_view));
    }
  }

private:
  TView _view{};
};

template<std::ranges::viewable_range R>
enumerate_view(R&&) -> enumerate_view<std::views::all_t<R>>;

struct enumerate_fn {
  auto operator()() const {
    return *this;
  }

  template<std::ranges::viewable_range R>
  auto operator()(R&& r) const {
    return enumerate_view(std::views::all(std::forward<R>(r)));
  }

  template<std::ranges::viewable_range R>
  friend auto operator|(R&& r, const enumerate_fn& self) {
    return self(std::forward<R>(r));
  }
};

inline constexpr enumerate_fn enumerate{};
