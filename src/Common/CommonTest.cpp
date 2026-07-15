// Common module(IdGenerator/ProductionCalculator/TimeUtil)에 대한 GTest 기반 Unit Test.
// docs/rule/test.md 규칙에 따라 DEBUG build(_DEBUG)에서만 컴파일된다.
#ifdef _DEBUG

#include "Common.h"

#include <chrono>
#include <cmath>

#include <gtest/gtest.h>

namespace {

using common::IdGenerator;
using common::OrderId;
using common::OrderStatus;
using common::ProductionCalculator;
using common::TimePoint;
using common::TimeUtil;

// 2024-01-15 00:00:00 (local time) 근처의 임의의 고정 시각을 만들기 위한 헬퍼.
// TimePoint는 system_clock 기준이므로, 특정 로컬 날짜에 정확히 대응시키기보다는
// "현재 시각"을 기준으로 삼고, IdGenerator가 만들어내는 날짜 문자열을 그대로 재사용해
// existingOrderIds를 구성한다.
TimePoint fixedNow() {
    return TimeUtil::now();
}

} // namespace

// ---------------------------------------------------------------------------
// OrderStatus: RESERVED/REJECTED/PRODUCING/CONFIRMED/RELEASE 5종 고정 (requirement #1)
// ---------------------------------------------------------------------------
TEST(OrderStatusTest, HasExactlyFiveDistinctValues) {
    const OrderStatus values[] = {
        OrderStatus::Reserved,
        OrderStatus::Rejected,
        OrderStatus::Producing,
        OrderStatus::Confirmed,
        OrderStatus::Release,
    };

    for (size_t i = 0; i < std::size(values); ++i) {
        for (size_t j = i + 1; j < std::size(values); ++j) {
            EXPECT_NE(values[i], values[j])
                << "OrderStatus 값이 서로 달라야 한다. (index " << i << ", " << j << ")";
        }
    }
}

// ---------------------------------------------------------------------------
// IdGenerator::nextOrderId (requirement #2)
// ---------------------------------------------------------------------------

TEST(IdGeneratorTest, FirstOrderIdOfTheDayStartsAtSequenceOne) {
    const TimePoint now = fixedNow();
    const OrderId id = IdGenerator::nextOrderId(now, {});

    // "ORD-YYYYMMDD-0001" 형식이어야 하며, 총 길이는 "ORD-"(4) + 8 + "-"(1) + 4 = 17.
    ASSERT_EQ(id.size(), 17u);
    EXPECT_EQ(id.substr(0, 4), "ORD-");
    EXPECT_EQ(id.substr(12, 1), "-");
    EXPECT_EQ(id.substr(13, 4), "0001");
}

TEST(IdGeneratorTest, ContinuesFromMaxSequenceOfSameDate) {
    const TimePoint now = fixedNow();
    const OrderId first = IdGenerator::nextOrderId(now, {});
    const std::string datePart = first.substr(4, 8);

    const std::vector<OrderId> existing = {
        "ORD-" + datePart + "-0001",
        "ORD-" + datePart + "-0003",
        "ORD-" + datePart + "-0002",
    };

    const OrderId next = IdGenerator::nextOrderId(now, existing);
    EXPECT_EQ(next, "ORD-" + datePart + "-0004");
}

TEST(IdGeneratorTest, IgnoresEntriesFromDifferentDate) {
    const TimePoint now = fixedNow();
    const OrderId today = IdGenerator::nextOrderId(now, {});
    const std::string todayDate = today.substr(4, 8);

    // 과거 날짜의 대량 채번 데이터가 있어도, 오늘 날짜 기준으로는 0001부터 다시 시작한다.
    const std::vector<OrderId> existing = {
        "ORD-19990101-9999",
        "ORD-20200101-0050",
    };

    const OrderId next = IdGenerator::nextOrderId(now, existing);
    EXPECT_EQ(next, "ORD-" + todayDate + "-0001");
}

TEST(IdGeneratorTest, IgnoresMalformedExistingIds) {
    const TimePoint now = fixedNow();
    const OrderId today = IdGenerator::nextOrderId(now, {});
    const std::string todayDate = today.substr(4, 8);

    const std::vector<OrderId> existing = {
        "NOT-AN-ORDER-ID",
        "ORD-" + todayDate,          // 순번 누락
        "ORD-" + todayDate + "-AB",  // 순번이 숫자가 아님, 자릿수도 다름
        "ORD-" + todayDate + "-0005", // 유일하게 유효한 항목
    };

    const OrderId next = IdGenerator::nextOrderId(now, existing);
    EXPECT_EQ(next, "ORD-" + todayDate + "-0006");
}

TEST(IdGeneratorTest, ProgramRestartScenarioContinuesSequenceWithoutDuplication) {
    // "재실행 후에도 기존 데이터 기준으로 이어서 채번" 요구사항 검증:
    // 여러 번 채번한 결과를 누적한 뒤 다시 채번해도 항상 새로운(중복되지 않는) ID가 나와야 한다.
    const TimePoint now = fixedNow();
    std::vector<OrderId> existing;

    for (int i = 0; i < 5; ++i) {
        const OrderId generated = IdGenerator::nextOrderId(now, existing);
        for (const auto& e : existing) {
            EXPECT_NE(e, generated) << "이미 존재하는 주문번호와 중복되면 안 된다.";
        }
        existing.push_back(generated);
    }

    const std::string datePart = existing.front().substr(4, 8);
    EXPECT_EQ(existing[0], "ORD-" + datePart + "-0001");
    EXPECT_EQ(existing[4], "ORD-" + datePart + "-0005");
}

// ---------------------------------------------------------------------------
// ProductionCalculator::calcActualProductionQty (constraints.md: 실 생산량 = ceil(부족분/수율))
// ---------------------------------------------------------------------------

TEST(ProductionCalculatorTest, CalcActualProductionQty_ExactDivision) {
    // 부족분 20, 수율 1.0 -> 20
    EXPECT_EQ(ProductionCalculator::calcActualProductionQty(20, 1.0), 20);
}

TEST(ProductionCalculatorTest, CalcActualProductionQty_YieldRateExample) {
    // constraints.md 예시: 수율 0.5인 경우, 부족분 10 -> ceil(10/0.5) = 20
    EXPECT_EQ(ProductionCalculator::calcActualProductionQty(10, 0.5), 20);
}

TEST(ProductionCalculatorTest, CalcActualProductionQty_RoundsUpNonDivisibleResult) {
    // 7 / 0.9 = 7.777... -> ceil = 8
    EXPECT_EQ(ProductionCalculator::calcActualProductionQty(7, 0.9), 8);
}

TEST(ProductionCalculatorTest, CalcActualProductionQty_ZeroShortageReturnsZero) {
    EXPECT_EQ(ProductionCalculator::calcActualProductionQty(0, 0.9), 0);
}

TEST(ProductionCalculatorTest, CalcActualProductionQty_NegativeShortageIsDefendedToZero) {
    EXPECT_EQ(ProductionCalculator::calcActualProductionQty(-5, 0.9), 0);
}

TEST(ProductionCalculatorTest, CalcActualProductionQty_ZeroYieldRateIsDefendedToZero) {
    // 수율 0으로 나누는 것을 방지하는 방어 로직 검증.
    EXPECT_EQ(ProductionCalculator::calcActualProductionQty(10, 0.0), 0);
}

TEST(ProductionCalculatorTest, CalcActualProductionQty_NegativeYieldRateIsDefendedToZero) {
    EXPECT_EQ(ProductionCalculator::calcActualProductionQty(10, -0.5), 0);
}

// ---------------------------------------------------------------------------
// ProductionCalculator::calcTotalProductionMinutes (총 생산 시간 = 평균 생산시간 * 실 생산량)
// ---------------------------------------------------------------------------

TEST(ProductionCalculatorTest, CalcTotalProductionMinutes_NormalCase) {
    EXPECT_DOUBLE_EQ(ProductionCalculator::calcTotalProductionMinutes(30.0, 10), 300.0);
}

TEST(ProductionCalculatorTest, CalcTotalProductionMinutes_ZeroQtyYieldsZeroMinutes) {
    EXPECT_DOUBLE_EQ(ProductionCalculator::calcTotalProductionMinutes(30.0, 0), 0.0);
}

TEST(ProductionCalculatorTest, CalcTotalProductionMinutes_FractionalAverage) {
    EXPECT_DOUBLE_EQ(ProductionCalculator::calcTotalProductionMinutes(12.5, 3), 37.5);
}

// ---------------------------------------------------------------------------
// TimeUtil::now / TimeUtil::calcExpectedCompletion
// ---------------------------------------------------------------------------

TEST(TimeUtilTest, NowReturnsCurrentRealTime) {
    const auto before = std::chrono::system_clock::now();
    const auto sampled = TimeUtil::now();
    const auto after = std::chrono::system_clock::now();

    EXPECT_LE(before, sampled);
    EXPECT_LE(sampled, after);
}

TEST(TimeUtilTest, CalcExpectedCompletion_AddsMinutesToStartTime) {
    const TimePoint startedAt = TimeUtil::now();
    const TimePoint expected = TimeUtil::calcExpectedCompletion(startedAt, 90.0); // 1시간 30분

    const auto diff = std::chrono::duration_cast<std::chrono::seconds>(expected - startedAt);
    EXPECT_EQ(diff.count(), 90 * 60);
}

TEST(TimeUtilTest, CalcExpectedCompletion_ZeroMinutesReturnsSameTime) {
    const TimePoint startedAt = TimeUtil::now();
    const TimePoint expected = TimeUtil::calcExpectedCompletion(startedAt, 0.0);

    EXPECT_EQ(expected, startedAt);
}

TEST(TimeUtilTest, CalcExpectedCompletion_FractionalMinutes) {
    const TimePoint startedAt = TimeUtil::now();
    const TimePoint expected = TimeUtil::calcExpectedCompletion(startedAt, 1.5); // 90초

    const auto diff = std::chrono::duration_cast<std::chrono::milliseconds>(expected - startedAt);
    EXPECT_EQ(diff.count(), 90000);
}

#endif // _DEBUG
