#include "Common.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace common {

namespace {

constexpr const char* kOrderIdPrefix = "ORD-";
constexpr size_t kDateLength = 8;   // YYYYMMDD
constexpr size_t kSeqLength = 4;    // XXXX
constexpr size_t kDateStart = 4;    // "ORD-" 길이
constexpr size_t kSeqStart = kDateStart + kDateLength + 1; // "ORD-YYYYMMDD-"

std::string formatDate(TimePoint tp) {
    const std::time_t timeT = std::chrono::system_clock::to_time_t(tp);
    std::tm localTm{};
#if defined(_WIN32)
    localtime_s(&localTm, &timeT);
#else
    localtime_r(&timeT, &localTm);
#endif
    std::ostringstream oss;
    oss << std::put_time(&localTm, "%Y%m%d");
    return oss.str();
}

// "ORD-YYYYMMDD-XXXX" 형식의 orderId에서 날짜/순번을 추출한다. 형식이 맞지 않으면 false 반환.
bool parseOrderId(const OrderId& orderId, std::string& outDate, int& outSeq) {
    if (orderId.size() != kSeqStart + kSeqLength) {
        return false;
    }
    if (orderId.compare(0, kDateStart, kOrderIdPrefix) != 0) {
        return false;
    }
    if (orderId[kDateStart + kDateLength] != '-') {
        return false;
    }
    const std::string datePart = orderId.substr(kDateStart, kDateLength);
    const std::string seqPart = orderId.substr(kSeqStart, kSeqLength);
    if (!std::all_of(datePart.begin(), datePart.end(), ::isdigit) ||
        !std::all_of(seqPart.begin(), seqPart.end(), ::isdigit)) {
        return false;
    }
    outDate = datePart;
    outSeq = std::stoi(seqPart);
    return true;
}

} // namespace

OrderId IdGenerator::nextOrderId(TimePoint now, const std::vector<OrderId>& existingOrderIds) {
    const std::string todayDate = formatDate(now);

    int maxSeq = 0;
    for (const auto& orderId : existingOrderIds) {
        std::string date;
        int seq = 0;
        if (parseOrderId(orderId, date, seq) && date == todayDate) {
            maxSeq = std::max(maxSeq, seq);
        }
    }

    const int nextSeq = maxSeq + 1;
    std::ostringstream oss;
    oss << kOrderIdPrefix << todayDate << "-" << std::setw(static_cast<int>(kSeqLength))
        << std::setfill('0') << nextSeq;
    return oss.str();
}

int ProductionCalculator::calcActualProductionQty(int shortageQty, double yieldRate) {
    if (shortageQty <= 0 || yieldRate <= 0.0) {
        return 0;
    }
    return static_cast<int>(std::ceil(static_cast<double>(shortageQty) / yieldRate));
}

double ProductionCalculator::calcTotalProductionMinutes(double avgProductionMinutes, int actualProductionQty) {
    return avgProductionMinutes * static_cast<double>(actualProductionQty);
}

TimePoint TimeUtil::now() {
    return std::chrono::system_clock::now();
}

TimePoint TimeUtil::calcExpectedCompletion(TimePoint startedAt, double totalProductionMinutes) {
    const auto durationMs = std::chrono::milliseconds(
        static_cast<long long>(totalProductionMinutes * 60.0 * 1000.0));
    return startedAt + durationMs;
}

} // namespace common
