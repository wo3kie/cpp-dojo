#include "./flat_list.hpp"
#include "./object_pool.hpp"

enum class OrderType
{
  Limit,
  Market
};

struct Order
{
  int32_t id;
  int32_t qty;
  OrderType type;
};

struct Trade
{
  int32_t price;
  int32_t qty;
  int32_t maker;
  int32_t taker;
};

struct PriceLevel
{
  int32_t price;
  FlatList<32, Order> orders;
};

struct OrderBook
{
  static constexpr int32_t MAX_ORDERS = 100;
  static constexpr int32_t MAX_LEVELS = 100;

  PriceLevel _buy_levels[MAX_LEVELS];
  PriceLevel _sell_levels[MAX_LEVELS];

  int32_t best_bid{-1}; // highest buy price with liquidity
  int32_t best_ask{-1}; // lowest sell price with liquidity

  OrderBook(int32_t /*last_known_price*/)
  {
    for(int32_t i = 0; i < MAX_LEVELS; ++i) {
      _buy_levels[i].price = i;
      _sell_levels[i].price = i;
    }
  }

  void emit_trade(int32_t /*price*/, int32_t /*qty*/, int32_t /*maker*/, int32_t /*taker*/)
  {
  }

  void update_best_bid_after_trade(int32_t price)
  {
    if(! _buy_levels[price].orders.empty() || best_bid != price) {
      return;
    }

    for(int32_t p = price - 1; p >= 0; --p) {
      if(! _buy_levels[p].orders.empty()) {
        best_bid = p;
        return;
      }
    }

    best_bid = -1;
  }

  void update_best_ask_after_trade(int32_t price)
  {
    if(! _sell_levels[price].orders.empty() || best_ask != price) {
      return;
    }

    for(int32_t p = price + 1; p < (int32_t)MAX_LEVELS; ++p) {
      if(! _sell_levels[p].orders.empty()) {
        best_ask = p;
        return;
      }
    }

    best_ask = -1;
  }

  int32_t trade_at_price_level(int32_t orderId, int32_t /*price*/, int32_t qty, PriceLevel& level)
  {
    const int32_t trade_price = level.price;

    while(qty > 0 && ! level.orders.empty()) {
      Order& otherOrder = level.orders.front();

      int32_t& otherId = otherOrder.id;
      int32_t& otherQty = otherOrder.qty;
      int32_t tradeQty = std::min(qty, otherQty);

      emit_trade(trade_price, tradeQty, otherId, orderId);

      qty -= tradeQty;
      otherQty -= tradeQty;

      if(otherQty == 0) {
        level.orders.pop_front();
      }
    }

    return qty;
  }

  int32_t trade_sell(int32_t orderId, int32_t price, int32_t qty)
  {
    if(best_bid < 0) {
      return qty;
    }

    int32_t start = best_bid;

    for(int32_t p = start; qty > 0 && p >= price; --p) {
      PriceLevel& level = _buy_levels[p];
      qty = trade_at_price_level(orderId, level.price, qty, level);

      update_best_bid_after_trade(p);
    }

    return qty;
  }

  int32_t trade_buy(int32_t orderId, int32_t price, int32_t qty)
  {
    if(best_ask < 0) {
      return qty;
    }

    int32_t start = best_ask;

    for(int32_t p = start; qty > 0 && p <= price && p < MAX_LEVELS; ++p) {
      PriceLevel& level = _sell_levels[p];
      qty = trade_at_price_level(orderId, level.price, qty, level);

      update_best_ask_after_trade(p);
    }

    return qty;
  }

  int32_t insert_order(int32_t orderId, int32_t price, int32_t qty, OrderType type, PriceLevel& price_level)
  {
    return price_level.orders.push_back({orderId, qty, type});
  }

  int32_t insert_sell_order(int32_t orderId, int32_t price, int32_t qty, OrderType type)
  {
    int32_t r = insert_order(orderId, price, qty, type, _sell_levels[price]);

    if(best_ask < 0 || price < best_ask) {
      best_ask = price;
    }

    return r;
  }

  int32_t insert_buy_order(int32_t orderId, int32_t price, int32_t qty, OrderType type)
  {
    int32_t r = insert_order(orderId, price, qty, type, _buy_levels[price]);

    if(best_bid < 0 || price > best_bid) {
      best_bid = price;
    }

    return r;
  }

  int32_t process_sell_order(int32_t orderId, int32_t price, int32_t qty, OrderType type)
  {
    if (type == OrderType::Limit) {
      if(best_bid < 0) {
        return -1;
      }

      if (best_bid > price) {
        return -1;
      }

      qty = trade_sell(orderId, best_bid, qty);

      return -1;
    } else {
      qty = trade_sell(orderId, price, qty);

      if(qty > 0) {
        return insert_sell_order(orderId, price, qty, type);
      } else {
        return -1;
      }
    }
  }

  int32_t process_buy_order(int32_t orderId, int32_t price, int32_t qty, OrderType type)
  {
    if (type == OrderType::Limit) {
      if(best_ask < 0) {
        return -1;
      }

      if(best_ask < price) {
        return -1;
      }

      qty = trade_buy(orderId, best_ask, qty);

      return -1;
    } else {
      qty = trade_buy(orderId, price, qty);

      if(qty > 0) {
        return insert_buy_order(orderId, price, qty, type);
      } else {
        return -1;
      }
    }
  }

  int32_t insert_order(bool sellSide, int32_t orderId, int32_t price, int32_t qty, OrderType type)
  {
    if(sellSide) {
      return process_sell_order(orderId, price, qty, type);
    } else {
      return process_buy_order(orderId, price, qty, type);
    }
  }
};

int main()
{
  OrderBook book(100);

  book.insert_order(false, 1, 10, 100, OrderType::Limit);
  book.insert_order(false, 2, 10, 200, OrderType::Limit);
  book.insert_order(true, 3, 20, 300, OrderType::Limit);
}
