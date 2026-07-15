# Common Design

근거: `docs/requirement/modules/common.md`

## Module의 역할

여러 module(View/Controller/Model/PersistenceInterface)이 공유하는 타입, enum, 채번/계산/시간 유틸리티를 제공한다. 다른 module에 의존하지 않는 최하위 module이다.

## Module Public API

```cpp
namespace common {

// 주문 상태. requirement: RESERVED/REJECTED/PRODUCING/CONFIRMED/RELEASE 5종 고정.
enum class OrderStatus {
    Reserved,
    Rejected,
    Producing,
    Confirmed,
    Release
};

using SampleId = std::string;
using OrderId  = std::string;
using TimePoint = std::chrono::system_clock::time_point;

// 시료 ID / 주문번호 채번 유틸.
class IdGenerator {
public:
    // 예: "S-001" 형태. 마지막 발급 번호 기준 증가.
    static SampleId nextSampleId();

    // 예: "ORD-YYYYMMDD-XXXX" 형태. now 기준 날짜 + 당일 순번.
    static OrderId nextOrderId(TimePoint now);
};

// 생산량/생산시간 계산 유틸. 단위: 생산시간은 분(minute).
class ProductionCalculator {
public:
    // 실 생산량 = ceil(부족분 / 수율)
    static int calcActualProductionQty(int shortageQty, double yieldRate);

    // 총 생산 시간(분) = 평균 생산시간(분) * 실 생산량
    static double calcTotalProductionMinutes(double avgProductionMinutes, int actualProductionQty);
};

// 현재 시각(현실 시간) 조회 및 완료 예정 시각 계산 유틸.
class TimeUtil {
public:
    static TimePoint now();

    // 완료 예정 시각 = 시작 시각 + 총 생산 시간(분)
    static TimePoint calcExpectedCompletion(TimePoint startedAt, double totalProductionMinutes);
};

} // namespace common
```

## Module Dependency

- 없음 (C++ 표준 라이브러리만 사용).
