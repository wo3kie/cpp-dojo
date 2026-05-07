#include "./flat_list.hpp"
#include "./object_pool.hpp"

struct Order
{
  int32_t id;
  int32_t qty;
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
  static constexpr size_t MAX_ORDERS = 100;
  static constexpr size_t MAX_LEVELS = 100;

  PriceLevel _buy_levels[MAX_LEVELS];
  PriceLevel _sell_levels[MAX_LEVELS];

  OrderBook(int32_t /*last_known_price*/)
  {
    for(std::size_t i = 0; i < MAX_LEVELS; ++i) {
      _buy_levels[i].price = static_cast<int32_t>(i);
      _sell_levels[i].price = static_cast<int32_t>(i);
    }
  }

  void emit_trade(int32_t /*price*/, int32_t /*qty*/, int32_t /*maker*/, int32_t /*taker*/)
  {
    // OUT queue w przyszłości
  }

  int32_t trade_at_price_level(int32_t orderId, int32_t qty, PriceLevel& level)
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
    for(std::size_t i = price; qty > 0 && i != MAX_LEVELS; ++i) {
      PriceLevel& level = _buy_levels[i];
      qty = trade_at_price_level(orderId, qty, level);
    }

    return qty;
  }

  int32_t trade_buy(int32_t orderId, int32_t price, int32_t qty)
  {
    for(std::size_t i = price; qty > 0 && i != 0; --i) {
      PriceLevel& level = _sell_levels[i];
      qty = trade_at_price_level(orderId, qty, level);
    }

    return qty;
  }

  int32_t insert_order(int32_t orderId, int32_t price, int32_t qty, PriceLevel& price_level)
  {
    return price_level.orders.push_back({orderId, qty});
  }

  int32_t insert_sell_order(int32_t orderId, int32_t price, int32_t qty)
  {
    return insert_order(orderId, price, qty, _sell_levels[price]);
  }

  int32_t insert_buy_order(int32_t orderId, int32_t price, int32_t qty)
  {
    return insert_order(orderId, price, qty, _buy_levels[price]);
  }

  int32_t process_sell_order(int32_t orderId, int32_t price, int32_t qty)
  {
    qty = trade_sell(orderId, price, qty);

    if(qty > 0) {
      return insert_sell_order(orderId, price, qty);
    } else {
      return -1;
    }
  }

  int32_t process_buy_order(int32_t orderId, int32_t price, int32_t qty)
  {
    qty = trade_buy(orderId, price, qty);

    if(qty > 0) {
      return insert_buy_order(orderId, price, qty);
    } else {
      return -1;
    }
  }

  int32_t insert_order(bool sellSide, int32_t orderId, int32_t price, int32_t qty)
  {
    if(sellSide) {
      return process_sell_order(orderId, price, qty);
    } else {
      return process_buy_order(orderId, price, qty);
    }
  }
};

int main()
{
  OrderBook book(100);

  book.insert_order(false, 1, 10, 100);
  book.insert_order(false, 2, 10, 200);
  book.insert_order(true, 3, 20, 300);
}
