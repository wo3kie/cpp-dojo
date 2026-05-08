#include "./flat_list.hpp"
#include "./object_pool.hpp"

#include <cassert>
#include <iostream>
#include <limits>

enum EventType : int32_t {
  ETrade = 1,
  EOrderAccepted = 2,
  EOrderRejected = 3,
  EOrderUpdated = 4,
  EOrderCancelled = 5,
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

Event OrderAccepted(int32_t id, int32_t slot)
{
  return {.m1 = EventType::EOrderAccepted, .m2 = id, .m3 = slot};
}

Event OrderRejected(int32_t id)
{
  return {.m1 = EventType::EOrderRejected, .m2 = id};
}

Event OrderCancelled(int32_t id)
{
  return {.m1 = EventType::EOrderCancelled, .m2 = id};
}

Event OrderUpdated(int32_t id)
{
  return {.m1 = EventType::EOrderUpdated, .m2 = id};
}

std::ostream& operator<<(std::ostream& os, const Event& event)
{
  if (event.m4 != -1) {
      return os << "Trade: price=" << event.m1
                << ", qty=" << event.m2
                << ", maker=" << event.m3
                << ", taker=" << event.m4;
  }

  switch(event.m1) {
    case EventType::EOrderAccepted:
      return os << "OrderAccepted: id=" << event.m2 << ", slot=" << event.m3;
    case EventType::EOrderRejected:
      return os << "OrderRejected: id=" << event.m2;
    case EventType::EOrderCancelled:
      return os << "OrderCancelled: id=" << event.m2;
    case EventType::EOrderUpdated:
      return os << "OrderUpdated: id=" << event.m2;
    default:
      return os << "UnknownEvent";
  }
}

struct PriceLevel
{
  int32_t price;
  FlatList<32, Order> orders;
};

struct PriceLevels 
{
  static constexpr int32_t MAX_LEVELS = 201;
  static constexpr int32_t CENTER_INDEX = 101;

  PriceLevels(int32_t center_price)
    : _center_price(center_price)
  {
  }

  int32_t to_index(int32_t price) const { return price - _center_price + CENTER_INDEX; }
  int32_t to_price(int32_t index) const { return index + _center_price - CENTER_INDEX; }
  int32_t min_price() const { return _center_price - CENTER_INDEX; }
  int32_t max_price() const { return _center_price + (MAX_LEVELS - CENTER_INDEX - 1); }

  PriceLevel& operator[](int32_t price)
  {
    assert(price >= min_price() && price <= max_price());
    return _levels[to_index(price)];
  }

  int32_t _center_price;

  PriceLevel _levels[MAX_LEVELS];

};

struct OrderBook
{
  static constexpr int32_t MAX_ORDERS = 100;
  static constexpr int32_t MAX_LEVELS = 201;
  static constexpr int32_t CENTER_INDEX = 101;

  static constexpr int32_t SELL_ANY_PRICE = 0;
  static constexpr int32_t BUY_ANY_PRICE = std::numeric_limits<int32_t>::max();

  PriceLevels _buy_levels;
  PriceLevels _sell_levels;

  int32_t center_price;
  int32_t best_buy{-1};
  int32_t best_sell{-1};


  OrderBook(int32_t center_price)
    : center_price(center_price), _buy_levels(center_price), _sell_levels(center_price)
  {
  }

  void emit_event(const Event& event)
  {
    std::cout << event << std::endl;
  }

  void update_best_sell_after_trade(int32_t price)
  {
    if(! _buy_levels[price].orders.empty() || best_buy != price) {
      return;
    }

    for(int32_t p = price - 1; p >= _buy_levels.min_price(); --p) {
      if(! _buy_levels[p].orders.empty()) {
        return (void) (best_buy = p);
      }
    }

    best_buy = -1;
  }

  void update_best_buy_after_trade(int32_t price)
  {
    if(! _sell_levels[price].orders.empty() || best_sell != price) {
      return;
    }

    for(int32_t p = price + 1; p <= _sell_levels.max_price(); ++p) {
      if(! _sell_levels[p].orders.empty()) {
        return (void) (best_sell = p);
      }
    }

    best_sell = -1;
  }

  int32_t trade_at_price_level(int32_t orderId, int32_t qty, PriceLevel& level)
  {
    while(qty > 0 && ! level.orders.empty()) {
      Order& otherOrder = level.orders.front();
      const int32_t tradeQty = std::min(qty, otherOrder.qty);

      emit_event(Trade(level.price, tradeQty, orderId, otherOrder.id));

      qty -= tradeQty;
      otherOrder.qty -= tradeQty;

      if(otherOrder.qty == 0) {
        level.orders.pop_front();
      } else {
        // order partially filled
      }
    }

    return qty;
  }

  int32_t trade_sell(int32_t orderId, int32_t price, int32_t qty)
  {
    if(best_buy < 0) {
      return qty;
    }

    for(int32_t p = best_buy; qty > 0 && p >= price; --p) {
      qty = trade_at_price_level(orderId, qty, _buy_levels[p]);
      update_best_sell_after_trade(p);
    }

    return qty;
  }

  int32_t trade_buy(int32_t orderId, int32_t price, int32_t qty)
  {
    if(best_sell < 0) {
      return qty;
    }

    for(int32_t p = best_sell; qty > 0 && p <= price && p <= _sell_levels.max_price(); ++p) {
      qty = trade_at_price_level(orderId, qty, _sell_levels[p]);
      update_best_buy_after_trade(p);
    }

    return qty;
  }

  void insert_order(int32_t orderId, int32_t qty, PriceLevel& price_level)
  {
    const int32_t slot = price_level.orders.push_back({orderId, qty});
    emit_event(OrderAccepted(orderId, slot));
  }

  void insert_sell_order(int32_t orderId, int32_t price, int32_t qty)
  {
    insert_order(orderId, qty, _sell_levels[price]);

    if(best_sell == -1 || price < best_sell) {
      best_sell = price;
    } else {
      // no need to update best_sell
    }
  }

  void insert_buy_order(int32_t orderId, int32_t price, int32_t qty)
  {
    insert_order(orderId, qty, _buy_levels[price]);

    if(best_buy == -1 || price > best_buy) {
      best_buy = price;
    } else {
      // no need to update best_buy
    }
  }

  void process_sell_order(int32_t orderId, int32_t price, int32_t qty)
  {
    if(price != 0) {
      qty = trade_sell(orderId, price, qty);

      if(qty != 0) {
        insert_sell_order(orderId, price, qty);
      } else {
        // order fully filled
      }
    } else {
      if(best_buy == -1) {
        emit_event(OrderRejected(orderId));
      } else {
        trade_sell(orderId, SELL_ANY_PRICE, qty);
      }
    }
  }

  void process_buy_order(int32_t orderId, int32_t price, int32_t qty)
  {
    if(price != 0) {
      qty = trade_buy(orderId, price, qty);

      if(qty != 0) {
        insert_buy_order(orderId, price, qty);
      } else {
        // order fully filled
      }
    } else {
      if(best_sell == -1) {
        emit_event(OrderRejected(orderId));
      } else {
        trade_buy(orderId, BUY_ANY_PRICE, qty);
      }
    }
  }

  void insert_order(int32_t sellSide, int32_t orderId, int32_t price, int32_t qty)
  {
    if(sellSide == 1) {
      process_sell_order(orderId, price, qty);
    } else {
      process_buy_order(orderId, price, qty);
    }
  }

  void cancel_order(int32_t sellSide, int32_t id, int32_t slot, int32_t price)
  {
    PriceLevel& level = (sellSide == 1)
                      ? _sell_levels[price]
                      : _buy_levels[price];

    assert(level.orders.at(slot).id == id);
    level.orders.remove(slot);
    emit_event(OrderCancelled(id));
  }

  void update_order(int32_t sellSide, int32_t id, int32_t slot, int32_t price, int32_t newQty)
  {
    PriceLevel& level = (sellSide == 1)
                      ? _sell_levels[price]
                      : _buy_levels[price];

    assert(level.orders.at(slot).id == id);
    level.orders.at(slot).qty = newQty;
    emit_event(OrderUpdated(id));

    if(sellSide == 1) {
      trade_sell(id, price, newQty);
    } else {
      trade_buy(id, price, newQty);
    }
  }
};

int main()
{
  OrderBook book(10'000);

  const int32_t S = 1;
  const int32_t B = 0;

  book.insert_order(B, 1, 10'001, 100);
  book.insert_order(S, 2, 10'000, 200);
}
