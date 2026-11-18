#pragma once

/*
 * Project:
 *      CxxDojo (https://github.com/wo3kie/cpp-dojo)
 *
 * Author:
 *      Lukasz Czerwinski (https://www.lukaszczerwinski.pl/)
 */

#include <iterator>
#include <ranges>
#include <tuple>
#include <type_traits>
#include <utility>
#include <variant>

#include "./assert.hpp"
#include "./tuple.hpp"

template<std::ranges::view... TViews>
  requires(std::ranges::input_range<TViews> && ...)
struct zip_view: std::ranges::view_interface<zip_view<TViews...>> {
  static constexpr bool is_common_range = (std::ranges::common_range<TViews> && ...);
  static constexpr bool is_forward_range = (std::ranges::forward_range<TViews> && ...);

  struct sentinel {
    using base_sentinels = std::tuple<std::ranges::sentinel_t<TViews>...>;

    sentinel() = default;

    explicit sentinel(base_sentinels ends)
      : _ends(std::move(ends)) //
    {
    }

    const base_sentinels& base() const {
      return _ends;
    }

  private:
    base_sentinels _ends;
  };

public:
  struct iterator {
  public:
    using value_type = std::tuple<std::ranges::range_value_t<TViews>...>;
    using reference = std::tuple<std::ranges::range_reference_t<TViews>...>;
    using pointer = std::tuple<std::add_pointer_t<std::ranges::range_reference_t<TViews>>...>;
    using difference_type = std::ptrdiff_t;
    using iterator_category = std::conditional_t<is_forward_range, std::forward_iterator_tag, std::input_iterator_tag>;
    using iterator_concept = iterator_category;

  public:
    iterator() = default;

    explicit iterator(std::tuple<std::ranges::iterator_t<TViews>...> iterators)
      : _iterators(std::move(iterators)) //
    {
    }

    reference operator*() const {
      return deref(std::index_sequence_for<TViews...>{});
    }

    iterator& operator++() {
      inc(std::index_sequence_for<TViews...>{});
      return *this;
    }

    iterator operator++(int)
      requires is_forward_range
    {
      iterator copy = *this;
      ++(*this);
      return copy;
    }

    void operator++(int)
      requires(! is_forward_range)
    {
      ++(*this);
    }

    friend bool operator==(const iterator& lhs, const iterator& rhs)
      requires(is_forward_range || is_common_range)
    {
      return lhs._iterators == rhs._iterators;
    }

    friend bool operator==(const iterator& it, const sentinel& end) {
      return is_at_end(it, end, std::index_sequence_for<TViews...>{});
    }

  private:
    template<std::size_t... Is>
    static bool is_at_end(const iterator& it, const sentinel& end, std::index_sequence<Is...>) {
      return (... || (std::get<Is>(it._iterators) == std::get<Is>(end.base())));
    }

    template<std::size_t... Is>
    reference deref(std::index_sequence<Is...>) const {
      return reference{*std::get<Is>(_iterators)...};
    }

    template<std::size_t... Is>
    void inc(std::index_sequence<Is...>) {
      (..., ++std::get<Is>(_iterators));
    }

  private:
    std::tuple<std::ranges::iterator_t<TViews>...> _iterators;
  };

public:
  explicit zip_view(TViews... views)
    : _views(std::move(views)...) //
  {
  }

  iterator begin() {
    return make_iterator(std::index_sequence_for<TViews...>{});
  }

  auto end() {
    return make_end(std::index_sequence_for<TViews...>{});
  }

private:
  template<std::size_t... Is>
  iterator make_iterator(std::index_sequence<Is...>) {
    return iterator{std::make_tuple(std::ranges::begin(std::get<Is>(_views))...)};
  }

  template<std::size_t... Is>
  auto make_end(std::index_sequence<Is...>) {
    if constexpr(is_common_range) {
      return iterator{std::make_tuple(std::ranges::end(std::get<Is>(_views))...)};
    } else {
      return sentinel{std::make_tuple(std::ranges::end(std::get<Is>(_views))...)};
    }
  }

private:
  std::tuple<TViews...> _views;
};

template<std::ranges::viewable_range... Rs>
zip_view(Rs&&...) -> zip_view<std::views::all_t<Rs>...>;

struct zip_closure {
  template<std::ranges::viewable_range... Rs>
  friend auto operator|(std::tuple<Rs...>&& rs, const zip_closure& self) {
    return self(std::forward<Rs>(rs)...);
  }
};

struct zip_fn {
  template<std::ranges::viewable_range... Rs>
  auto operator()(Rs&&... rs) const {
    return zip_view{std::views::all(std::forward<Rs>(rs))...};
  }
};

inline constexpr zip_fn zip{};
