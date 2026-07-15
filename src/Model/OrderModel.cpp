#include "Model/OrderModel.h"

#include <chrono>

namespace model {

namespace {

std::string statusToString(common::OrderStatus status) {
    switch (status) {
        case common::OrderStatus::Reserved:  return "RESERVED";
        case common::OrderStatus::Rejected:  return "REJECTED";
        case common::OrderStatus::Producing: return "PRODUCING";
        case common::OrderStatus::Confirmed: return "CONFIRMED";
        case common::OrderStatus::Release:   return "RELEASE";
    }
    return "RESERVED";
}

common::OrderStatus statusFromString(const std::string& status) {
    if (status == "REJECTED")  return common::OrderStatus::Rejected;
    if (status == "PRODUCING") return common::OrderStatus::Producing;
    if (status == "CONFIRMED") return common::OrderStatus::Confirmed;
    if (status == "RELEASE")   return common::OrderStatus::Release;
    return common::OrderStatus::Reserved;
}

long long toEpochMillis(common::TimePoint tp) {
    return std::chrono::duration_cast<std::chrono::milliseconds>(tp.time_since_epoch()).count();
}

common::TimePoint fromEpochMillis(long long millis) {
    return common::TimePoint(std::chrono::milliseconds(millis));
}

} // namespace

OrderModel::OrderModel(std::shared_ptr<persistence::IRecordRepository> repository)
    : repository_(std::move(repository)) {}

persistence::Record OrderModel::toRecord(const Order& order) {
    persistence::Record record;
    record["orderId"] = order.orderId;
    record["sampleId"] = order.sampleId;
    record["customerName"] = order.customerName;
    record["quantity"] = static_cast<long long>(order.quantity);
    record["status"] = statusToString(order.status);
    record["createdAt"] = toEpochMillis(order.createdAt);
    return record;
}

Order OrderModel::fromRecord(const persistence::Record& record) {
    Order order{};

    if (auto it = record.find("orderId"); it != record.end()) {
        order.orderId = std::get<std::string>(it->second);
    }
    if (auto it = record.find("sampleId"); it != record.end()) {
        order.sampleId = std::get<std::string>(it->second);
    }
    if (auto it = record.find("customerName"); it != record.end()) {
        order.customerName = std::get<std::string>(it->second);
    }
    if (auto it = record.find("quantity"); it != record.end()) {
        order.quantity = static_cast<int>(std::get<long long>(it->second));
    }
    if (auto it = record.find("status"); it != record.end()) {
        order.status = statusFromString(std::get<std::string>(it->second));
    }
    if (auto it = record.find("createdAt"); it != record.end()) {
        order.createdAt = fromEpochMillis(std::get<long long>(it->second));
    }

    return order;
}

common::OrderId OrderModel::createOrder(const common::SampleId& sampleId,
                                         const std::string& customerName,
                                         int quantity) {
    std::vector<common::OrderId> existingOrderIds;
    for (const auto& record : repository_->findAll()) {
        Order existing = fromRecord(record);
        existingOrderIds.push_back(existing.orderId);
    }

    const common::TimePoint now = common::TimeUtil::now();
    const common::OrderId newOrderId = common::IdGenerator::nextOrderId(now, existingOrderIds);

    Order order{};
    order.orderId = newOrderId;
    order.sampleId = sampleId;
    order.customerName = customerName;
    order.quantity = quantity;
    order.status = common::OrderStatus::Reserved;
    order.createdAt = now;

    repository_->save(order.orderId, toRecord(order));
    return newOrderId;
}

bool OrderModel::transition(const common::OrderId& orderId, common::OrderStatus from, common::OrderStatus to) {
    auto record = repository_->find(orderId);
    if (!record.has_value()) {
        return false;
    }

    Order order = fromRecord(record.value());
    if (order.status != from) {
        return false;
    }

    order.status = to;
    repository_->save(order.orderId, toRecord(order));
    return true;
}

bool OrderModel::approveConfirmed(const common::OrderId& orderId) {
    return transition(orderId, common::OrderStatus::Reserved, common::OrderStatus::Confirmed);
}

bool OrderModel::approveProducing(const common::OrderId& orderId) {
    return transition(orderId, common::OrderStatus::Reserved, common::OrderStatus::Producing);
}

bool OrderModel::reject(const common::OrderId& orderId) {
    return transition(orderId, common::OrderStatus::Reserved, common::OrderStatus::Rejected);
}

bool OrderModel::completeProduction(const common::OrderId& orderId) {
    return transition(orderId, common::OrderStatus::Producing, common::OrderStatus::Confirmed);
}

bool OrderModel::release(const common::OrderId& orderId) {
    return transition(orderId, common::OrderStatus::Confirmed, common::OrderStatus::Release);
}

std::optional<Order> OrderModel::findById(const common::OrderId& orderId) const {
    auto record = repository_->find(orderId);
    if (!record.has_value()) {
        return std::nullopt;
    }
    return fromRecord(record.value());
}

std::vector<Order> OrderModel::findByStatus(common::OrderStatus status) const {
    std::vector<Order> result;
    for (const auto& record : repository_->findAll()) {
        Order order = fromRecord(record);
        if (order.status == status) {
            result.push_back(order);
        }
    }
    return result;
}

std::vector<Order> OrderModel::getAllOrders() const {
    std::vector<Order> orders;
    for (const auto& record : repository_->findAll()) {
        orders.push_back(fromRecord(record));
    }
    return orders;
}

} // namespace model
