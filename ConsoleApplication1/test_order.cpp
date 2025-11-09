#include "test_order.hpp"
#include <gtest/gtest.h>

TEST(MoneyTest, ConstructorThrowsOnNegative) {
    EXPECT_THROW(Money(-1), std::invalid_argument);
}

TEST(MoneyTest, AdditionAndEquality) {
    Money a(100), b(250);
    EXPECT_EQ((a + b).cents, 350);
    a += b;
    EXPECT_EQ(a.cents, 350);
    EXPECT_TRUE(a == Money(350));
}

TEST(DiscountTest, ZeroPercent) {
    Money m(10000);
    EXPECT_EQ(apply_discount(m, 0).cents, 10000);
}

TEST(DiscountTest, HundredPercent) {
    Money m(999);
    EXPECT_EQ(apply_discount(m, 100).cents, 0);
}

TEST(DiscountTest, InvalidPercentThrows) {
    Money m(100);
    EXPECT_THROW(apply_discount(m, -5), std::invalid_argument);
    EXPECT_THROW(apply_discount(m, 101), std::invalid_argument);
}

TEST(DiscountTest, RoundingDownCheck) {
    Money m(999);
    EXPECT_EQ(apply_discount(m, 10).cents, 999 - 99); // 99.9 → 99
}

TEST(VATTest, TwentyPercent) {
    Money m(10000);
    EXPECT_EQ(apply_vat(m, 20).cents, 12000);
}

TEST(VATTest, InvalidPercentThrows) {
    Money m(100);
    EXPECT_THROW(apply_vat(m, -1), std::invalid_argument);
    EXPECT_THROW(apply_vat(m, 101), std::invalid_argument);
}

TEST(OrderTest, AddValidItemIncreasesCount) {
    Order o;
    OrderItem i{ "SKU1", Money(1000), 2 };
    o.add_item(i);
    EXPECT_EQ(o.items_count(), 1);
}

TEST(OrderTest, AddItemWithZeroQuantityThrows) {
    Order o;
    OrderItem i{ "SKU1", Money(1000), 0 };
    EXPECT_THROW(o.add_item(i), std::invalid_argument);
}

TEST(OrderTest, SubtotalWithMultipleItems) {
    Order o;
    o.add_item({ "A", Money(1000), 2 }); 
    o.add_item({ "B", Money(500), 1 });  
    EXPECT_EQ(o.subtotal().cents, 2500);
}

TEST(OrderTest, TotalWithDiscount) {
    Order o;
    o.add_item({ "A", Money(1000), 2 });
    EXPECT_EQ(o.total_with_discount(50).cents, 1000);
}

TEST(OrderTest, TotalWithDiscountAndVAT) {
    Order o;
    o.add_item({ "A", Money(1000), 2 }); 
    EXPECT_EQ(o.total_with_discount_and_vat(50, 20).cents, 1200);
}

TEST(OrderTest, IsValidScenarios) {
    Order invalidEmpty;
    EXPECT_FALSE(invalidEmpty.is_valid());

    Order invalidSku;
    invalidSku.add_item({ "", Money(1000), 1 });
    EXPECT_FALSE(invalidSku.is_valid());

    Order invalidPrice;
    invalidPrice.add_item({ "A", Money(0), 1 });
    EXPECT_FALSE(invalidPrice.is_valid());

    Order valid;
    valid.add_item({ "A", Money(1000), 1 });
    EXPECT_TRUE(valid.is_valid());
}

Money apply_discount(const Money& original, int discountPercent) {
    if (discountPercent < 0 || discountPercent > 100) {
        throw std::invalid_argument("discountPercent must be between 0 and 100");
    }
    long long discount = original.cents * discountPercent / 100;
    return Money{ original.cents - discount };
}

Money apply_vat(const Money& original, int vatPercent) {
    if (vatPercent < 0 || vatPercent > 100) {
        throw std::invalid_argument("vatPercent must be between 0 and 100");
    }
    long long vat = original.cents * vatPercent / 100;
    return Money{ original.cents + vat };
}

void Order::add_item(const OrderItem& item) {
    if (item.quantity <= 0) {
        throw std::invalid_argument("quantity must be > 0");
    }
    items_.push_back(item);
}

std::size_t Order::items_count() const {
    return items_.size();
}

Money Order::subtotal() const {
    Money sum{ 0 };
    for (const auto& it : items_) {
        sum += it.total();
    }
    return sum;
}

Money Order::total_with_discount(int discountPercent) const {
    Money sub = subtotal();
    return apply_discount(sub, discountPercent);
}

Money Order::total_with_discount_and_vat(int discountPercent, int vatPercent) const {
    Money discounted = total_with_discount(discountPercent);
    return apply_vat(discounted, vatPercent);
}

bool Order::is_valid() const {
    if (items_.empty()) return false;
    for (const auto& it : items_) {
        if (it.sku.empty()) return false;
        if (it.quantity <= 0) return false;
        if (it.unitPrice.cents <= 0) return false;
    }
    return true;
}