#include "Model/ProductionModel.h"

#include <algorithm>
#include <chrono>

namespace model {

namespace {

long long toEpochMs(common::TimePoint tp) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch()).count();
}

common::TimePoint fromEpochMs(long long ms) {
    return common::TimePoint(std::chrono::milliseconds(ms));
}

}  // namespace

ProductionModel::ProductionModel(std::shared_ptr<persistence::IRecordRepository> repository)
    : repository_(std::move(repository)), nextSequenceNo_(0) {
    for (const auto& record : repository_->findAll()) {
        InternalItem internal = fromRecord(record);
        if (internal.sequenceNo >= nextSequenceNo_) {
            nextSequenceNo_ = internal.sequenceNo + 1;
        }
    }
}

persistence::Record ProductionModel::toRecord(const InternalItem& internal) {
    persistence::Record record;
    record["orderId"] = internal.item.orderId;
    record["sampleId"] = internal.item.sampleId;
    record["shortageQty"] = static_cast<long long>(internal.item.shortageQty);
    record["actualProductionQty"] = static_cast<long long>(internal.item.actualProductionQty);
    record["totalProductionMinutes"] = internal.item.totalProductionMinutes;
    record["startedAtMs"] = toEpochMs(internal.item.startedAt);
    record["expectedCompletionAtMs"] = toEpochMs(internal.item.expectedCompletionAt);
    record["status"] = std::string(internal.status == QueueStatus::InProgress ? "IN_PROGRESS" : "WAITING");
    record["sequenceNo"] = internal.sequenceNo;
    return record;
}

ProductionModel::InternalItem ProductionModel::fromRecord(const persistence::Record& record) {
    InternalItem internal{};

    if (auto it = record.find("orderId"); it != record.end()) {
        internal.item.orderId = std::get<std::string>(it->second);
    }
    if (auto it = record.find("sampleId"); it != record.end()) {
        internal.item.sampleId = std::get<std::string>(it->second);
    }
    if (auto it = record.find("shortageQty"); it != record.end()) {
        internal.item.shortageQty = static_cast<int>(std::get<long long>(it->second));
    }
    if (auto it = record.find("actualProductionQty"); it != record.end()) {
        internal.item.actualProductionQty = static_cast<int>(std::get<long long>(it->second));
    }
    if (auto it = record.find("totalProductionMinutes"); it != record.end()) {
        internal.item.totalProductionMinutes = std::get<double>(it->second);
    }
    if (auto it = record.find("startedAtMs"); it != record.end()) {
        internal.item.startedAt = fromEpochMs(std::get<long long>(it->second));
    }
    if (auto it = record.find("expectedCompletionAtMs"); it != record.end()) {
        internal.item.expectedCompletionAt = fromEpochMs(std::get<long long>(it->second));
    }
    if (auto it = record.find("status"); it != record.end()) {
        internal.status = (std::get<std::string>(it->second) == "IN_PROGRESS") ? QueueStatus::InProgress
                                                                                : QueueStatus::Waiting;
    }
    if (auto it = record.find("sequenceNo"); it != record.end()) {
        internal.sequenceNo = std::get<long long>(it->second);
    }

    return internal;
}

std::vector<ProductionModel::InternalItem> ProductionModel::loadAll() const {
    std::vector<InternalItem> items;
    for (const auto& record : repository_->findAll()) {
        items.push_back(fromRecord(record));
    }
    return items;
}

void ProductionModel::saveItem(const InternalItem& internal) {
    repository_->save(internal.item.orderId, toRecord(internal));
}

long long ProductionModel::allocateNextSequenceNo() {
    return nextSequenceNo_++;
}

void ProductionModel::enqueue(const common::OrderId& orderId,
                               const common::SampleId& sampleId,
                               int orderedQty,
                               int currentStock,
                               double yieldRate,
                               double avgProductionMinutes,
                               common::TimePoint now) {
    const int shortageQty = orderedQty - currentStock;
    const int actualProductionQty = common::ProductionCalculator::calcActualProductionQty(shortageQty, yieldRate);
    const double totalProductionMinutes =
        common::ProductionCalculator::calcTotalProductionMinutes(avgProductionMinutes, actualProductionQty);

    std::vector<InternalItem> existing = loadAll();
    const bool hasInProgress =
        std::any_of(existing.begin(), existing.end(),
                    [](const InternalItem& internal) { return internal.status == QueueStatus::InProgress; });

    InternalItem internal{};
    internal.item.orderId = orderId;
    internal.item.sampleId = sampleId;
    internal.item.shortageQty = shortageQty;
    internal.item.actualProductionQty = actualProductionQty;
    internal.item.totalProductionMinutes = totalProductionMinutes;
    internal.item.startedAt = now;
    internal.item.expectedCompletionAt = common::TimeUtil::calcExpectedCompletion(now, totalProductionMinutes);
    internal.status = hasInProgress ? QueueStatus::Waiting : QueueStatus::InProgress;
    internal.sequenceNo = allocateNextSequenceNo();

    saveItem(internal);
}

std::vector<ProductionItem> ProductionModel::checkAndCompleteProduction(common::TimePoint now) {
    std::vector<ProductionItem> completed;

    std::vector<InternalItem> all = loadAll();
    auto currentIt = std::find_if(all.begin(), all.end(), [](const InternalItem& internal) {
        return internal.status == QueueStatus::InProgress;
    });

    if (currentIt == all.end()) {
        return completed;
    }

    if (now < currentIt->item.expectedCompletionAt) {
        return completed;
    }

    completed.push_back(currentIt->item);
    repository_->remove(currentIt->item.orderId);

    std::vector<InternalItem> waiting;
    for (const auto& internal : all) {
        if (internal.status == QueueStatus::Waiting) {
            waiting.push_back(internal);
        }
    }
    std::sort(waiting.begin(), waiting.end(), [](const InternalItem& lhs, const InternalItem& rhs) {
        return lhs.sequenceNo < rhs.sequenceNo;
    });

    if (!waiting.empty()) {
        InternalItem next = waiting.front();
        next.status = QueueStatus::InProgress;
        next.item.startedAt = now;
        next.item.expectedCompletionAt =
            common::TimeUtil::calcExpectedCompletion(now, next.item.totalProductionMinutes);
        saveItem(next);
    }

    return completed;
}

std::optional<ProductionItem> ProductionModel::getCurrentItem() const {
    for (const auto& internal : loadAll()) {
        if (internal.status == QueueStatus::InProgress) {
            return internal.item;
        }
    }
    return std::nullopt;
}

std::vector<ProductionItem> ProductionModel::getWaitingQueue() const {
    std::vector<InternalItem> waiting;
    for (const auto& internal : loadAll()) {
        if (internal.status == QueueStatus::Waiting) {
            waiting.push_back(internal);
        }
    }
    std::sort(waiting.begin(), waiting.end(), [](const InternalItem& lhs, const InternalItem& rhs) {
        return lhs.sequenceNo < rhs.sequenceNo;
    });

    std::vector<ProductionItem> result;
    result.reserve(waiting.size());
    for (const auto& internal : waiting) {
        result.push_back(internal.item);
    }
    return result;
}

}  // namespace model
