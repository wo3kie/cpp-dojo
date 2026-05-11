#include "./flat_list.hpp"
#include "./object_pool.hpp"

#include <cassert>
#include <iostream>
#include <limits>

namespace bl /* branchless */ {

template<std::signed_integral T>
inline T max0(T x) noexcept {
    return x & ~(x >> (sizeof(T)*8 - 1));
}

}

enum EventType : int32_t
{
  ETrade = 1,

  ECreateAccepted,
  ECreateRejected,
  
  EUpdateAccepted,
  EUpdateRejected,

  ECancelAccepted,
  ECancelRejected,

  EOrderExpired,

};

struct Order
{
  int32_t id;
  int32_t qty;
};

struct Event
{
  int32_t m1{-1};
  int32_t m2{-1};
  int32_t m3{-1};
  int32_t m4{-1};
};

Event Trade(int32_t price, int32_t qty, int32_t maker, int32_t taker)
{
  return {.m1 = price, .m2 = qty, .m3 = maker, .m4 = taker};
}

Event CreateAccepted(int32_t id, int32_t slot)
{
  return {.m1 = EventType::ECreateAccepted, .m2 = id, .m3 = slot};
}

Event CreateRejected(int32_t id, int32_t size)
{
  return {.m1 = EventType::ECreateRejected, .m2 = id, .m3 = size};
}

Event CancelAccepted(int32_t id)
{
  return {.m1 = EventType::ECancelAccepted, .m2 = id};
}

Event CancelRejected(int32_t id)
{
  return {.m1 = EventType::ECancelRejected, .m2 = id};
}

Event OrderExpired(int32_t id)
{
  return {.m1 = EventType::EOrderExpired, .m2 = id};
}

std::ostream& operator<<(std::ostream& os, const Event& event)
{
  if (event.m4 != -1) {
    os << "Trade: price=" << event.m1 << ", qty=" << event.m2 << ", maker=" << event.m3 << ", taker=" << event.m4;
  } else if (event.m1 == EventType::ECreateAccepted) {
    os << "CreateAccepted: id=" << event.m2 << ", slot=" << event.m3;
  } else if (event.m1 == EventType::ECreateRejected) {
    os << "CreateRejected: id=" << event.m2 << ", size=" << event.m3;
  } else if (event.m1 == EventType::ECancelAccepted) {
    os << "CancelAccepted: id=" << event.m2;
  } else if (event.m1 == EventType::ECancelRejected) {
    os << "CancelRejected: id=" << event.m2;
  } else if (event.m1 == EventType::EOrderExpired) {
    os << "OrderExpired: id=" << event.m2;
  } else {
    os << "UnknownEvent: m1=" << event.m1 << ", m2=" << event.m2 << ", m3=" << event.m3 << ", m4=" << event.m4;
  }
  return os;
}

struct PriceLevel
{
  FlatList<32, Order> orders;
};


template<typename Type, int32_t Size>
struct _Array
{
  static_assert((Size & (Size - 1)) == 0);

public:
  Type& operator[](int32_t index)
  {
    index = index & (Size - 1);
    return _data[index];
  }

  const Type& operator[](int32_t index) const
  {
    index = index & (Size - 1);
    return _data[index];
  }

  std::array<Type, Size>& data()
  {
    return _data;
  }

  const std::array<Type, Size>& data() const
  {
    return _data;
  }

private:
  std::array<Type, Size> _data;
};


template<int32_t Levels>
struct PriceLevels
{
  static_assert((Levels & (Levels - 1)) == 0);

  PriceLevels(int32_t center_price = 0, int32_t center_index = 0)
    : _center_price(center_price)
    , _center_index(center_index)
  {
  }

  int32_t levels() const {
    return Levels;
  }

  int32_t min_price() const
  {
    return bl::max0(_center_price - Levels);
  }

  int32_t max_price() const
  {
    return _center_price + Levels;
  }

  PriceLevel& index(int32_t index)
  {
    index += _center_index;
    return _levels[index];
  }

  const PriceLevel& index(int32_t index) const
  {
    index += _center_index;
    return _levels[index];
  }

  PriceLevel& price(int32_t price)
  {
    assert(price >= min_price() && price <= max_price());
    return _levels[_center_index + (price - _center_price)];
  }

  const PriceLevel& price(int32_t price) const
  {
    assert(price >= min_price() && price <= max_price());
    return _levels[_center_index + (price - _center_price)];
  }

  int32_t price_to_index(int32_t price) const
  {
    assert(price >= min_price() && price <= max_price());
    return _center_index + (price - _center_price);
  }

private:
  int32_t _center_price;
  int32_t _center_index;

  _Array<PriceLevel, Levels> _levels;
};

template<int32_t Levels>
struct OrderBook
{
  static constexpr int32_t MAX_ORDERS = 100;

  int32_t _sell_top_price;
  int32_t _buy_top_price;

  PriceLevels<Levels> _sell_levels;
  PriceLevels<Levels> _buy_levels;

  OrderBook(int32_t center_price)
    : _sell_top_price{-1}
    , _buy_top_price{-1}
    , _buy_levels(center_price)
    , _sell_levels(center_price)
  {
  }

  void emit_event(const Event& event)
  {
    std::cout << event << std::endl;
  }

  void insert_sell_order(int32_t orderId, int32_t price, int32_t qty) {
    if (price <= _sell_levels.min_price()) {
      return emit_event(CreateRejected(orderId, qty));
    }

    if (price >= _sell_levels.max_price()) {
      return emit_event(CreateRejected(orderId, qty));
    }

    PriceLevel& level = _sell_levels.price(price);
    int32_t slot = level.orders.push_back({orderId, qty});

    if(slot != -1) {
      emit_event(CreateAccepted(orderId, slot));
      
      if (_sell_top_price == -1 || price < _sell_top_price) {
        _sell_top_price = price;
      }
    } else {
      emit_event(CreateRejected(orderId, qty));
    }
  }

  void insert_buy_order(int32_t orderId, int32_t price, int32_t qty) {
    int32_t min_price = _buy_levels.min_price();

    if (price <= min_price) {
      return emit_event(CreateRejected(orderId, qty));
    }

    int32_t max_price = _buy_levels.max_price();

    if (price >= max_price) {
      return emit_event(CreateRejected(orderId, qty));
    }

    PriceLevel& level = _buy_levels.price(price);
    int32_t slot = level.orders.push_back({orderId, qty});

    if(slot != -1) {
      emit_event(CreateAccepted(orderId, slot));

      if (_buy_top_price == -1 || price > _buy_top_price) {
        _buy_top_price = price;
      }
    } else {
      emit_event(CreateRejected(orderId, qty));
    }
  }
};

struct MatchingEngine 
{
  OrderBook<4> _order_book;

  MatchingEngine(int32_t center_price)
    : _order_book(center_price)
  {
  }

  void emit_event(const Event& event)
  {
    std::cout << event << std::endl;
  }

  int32_t trade_at_price_level(int32_t orderId, int32_t price, int32_t qty, PriceLevel& level)
  {
    while(qty > 0 && ! level.orders.empty()) {
      Order& otherOrder = level.orders.front();
      int32_t tradeQty = std::min(qty, otherOrder.qty);
      
      qty -= tradeQty;
      otherOrder.qty -= tradeQty;
      
      emit_event(Trade(price, tradeQty, orderId, otherOrder.id));
      
      if(otherOrder.qty == 0) {
        level.orders.front().id = -1;
        level.orders.pop_front();
      }
    }

    return qty;
  }

  int32_t trade_sell(int32_t orderId, int32_t price, int32_t qty)
  {
    int32_t level_price_from = _order_book._buy_top_price;
    
    if (level_price_from == -1) {
      return qty;
    }
    
    int32_t level_price_to = _order_book._buy_levels.min_price();
    int32_t level_index = _order_book._buy_levels.price_to_index(level_price_from);

    while(qty != 0) {
      if (level_price_from < price) {
        break;
      }

      if (level_price_from < level_price_to) {
        break;
      }

      PriceLevel& level = _order_book._buy_levels.index(level_index);
      qty = trade_at_price_level(orderId, level_price_from, qty, level);

      if (level.orders.empty()) {
        _order_book._buy_top_price -= 1;
      }

      level_price_from -= 1;
      level_index -= 1;
    }

    return qty;
  }

  int32_t trade_buy(int32_t orderId, int32_t price, int32_t qty)
  {
    int32_t level_price_from = _order_book._sell_top_price;
    
    if (level_price_from == -1) {
      return qty;
    }
    
    int32_t level_price_to = _order_book._sell_levels.max_price();
    int32_t level_index = _order_book._sell_levels.price_to_index(level_price_from);

    while(qty != 0) {
      if (level_price_from > price) {
        break;
      }

      if (level_price_from > level_price_to) {
        break;
      }

      PriceLevel& level = _order_book._sell_levels.index(level_index);
      qty = trade_at_price_level(orderId, level_price_from, qty, level);

      if (level.orders.empty()) {
        _order_book._sell_top_price += 1;
      }

      level_price_from += 1;
      level_index += 1;
    }

    return qty;
  }

  void insert_sell_limit_level_order(int32_t orderId, int32_t price, int32_t qty)
  {
    qty = trade_sell(orderId, price, qty);
    
    if (qty != 0) {
      _order_book.insert_sell_order(orderId, price, qty);
    }
  }

  void insert_sell_market_order(int32_t orderId, int32_t qty)
  {
    qty = trade_sell(orderId, 0, qty);
    
    if (qty != 0) {
      emit_event(CreateRejected(orderId, qty));
    }
  }

  void insert_buy_limit_level_order(int32_t orderId, int32_t price, int32_t qty)
  {
    qty = trade_buy(orderId, price, qty);
    
    if (qty != 0) {
      _order_book.insert_buy_order(orderId, price, qty);
    }
  }

  void insert_buy_market_order(int32_t orderId, int32_t qty)
  {
    qty = trade_buy(orderId, 9999, qty);
    
    if (qty != 0) {
      emit_event(CreateRejected(orderId, qty));
    }
  }
};

void test_1()
{
  MatchingEngine engine(100);

  engine.insert_buy_limit_level_order(1, 100, 100);
  engine.insert_sell_limit_level_order(2, 100, 100);
}

void test_2()
{
  MatchingEngine engine(100);

  engine.insert_buy_limit_level_order(1, 100, 100);
  engine.insert_sell_limit_level_order(2, 100, 80);
  engine.insert_sell_limit_level_order(3, 100, 20);
  engine.insert_sell_limit_level_order(4, 100, 20);
  engine.insert_buy_limit_level_order(5, 100, 20);
}

void test_3()
{
  MatchingEngine engine(100);

  engine.insert_buy_limit_level_order(1, 100, 100);
  engine.insert_buy_limit_level_order(2, 101, 100);
  engine.insert_buy_limit_level_order(3, 102, 100);

  engine.insert_sell_market_order(4, 250);
  engine.insert_sell_market_order(5, 250);
}

int main()
{
  test_3();

  return 0;
}
