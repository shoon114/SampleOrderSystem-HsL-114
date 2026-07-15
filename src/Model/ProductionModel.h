#pragma once

// ProductionModel module
// 근거: docs/design/modules/production_model.md
//
// 단일 생산 라인의 생산 큐(FIFO)와 생산 진행 상태를 관리하고, 부족분에 대한
// 실 생산량/총 생산시간을 계산하며, 명령 기반(현실 시간 비교)으로 생산 완료
// 여부를 판정한다.

#include <memory>
#include <optional>
#include <vector>

#include "Common/Common.h"
#include "Persistence/IRecordRepository.h"

namespace model {

struct ProductionItem {
    common::OrderId orderId;
    common::SampleId sampleId;
    int shortageQty;                 // 부족분 = 주문 수량 - 등록 시점 재고
    int actualProductionQty;          // ceil(부족분 / 수율)
    double totalProductionMinutes;    // 평균 생산시간(분) * 실 생산량
    common::TimePoint startedAt;
    common::TimePoint expectedCompletionAt;
};

class ProductionModel {
public:
    explicit ProductionModel(std::shared_ptr<persistence::IRecordRepository> repository);

    // 재고 부족 승인 건을 생산 큐에 등록(enqueue). 부족분/실생산량/총생산시간/완료예정시각을 계산해 저장한다.
    // 큐가 비어 있던 경우 즉시 IN PROGRESS로 시작되고, 그렇지 않으면 대기 상태로 등록된다.
    void enqueue(const common::OrderId& orderId,
                 const common::SampleId& sampleId,
                 int orderedQty,
                 int currentStock,
                 double yieldRate,
                 double avgProductionMinutes,
                 common::TimePoint now);

    // now 기준으로 진행 중 항목의 완료 예정 시각을 지났는지 판정한다.
    // 완료된 항목은 큐에서 제거되고 반환되며, 다음 대기 항목이 FIFO 순서로 생산 시작 상태가 된다.
    // 완료 항목이 없으면 빈 벡터를 반환한다. (통상 한 번 호출에 최대 1건 완료)
    std::vector<ProductionItem> checkAndCompleteProduction(common::TimePoint now);

    std::optional<ProductionItem> getCurrentItem() const;  // 진행 중(IN PROGRESS) 항목
    std::vector<ProductionItem> getWaitingQueue() const;   // 대기 중 항목, FIFO 순서

private:
    // 생산 큐 내 항목의 진행 상태. Public API의 ProductionItem에는 포함되지 않고
    // 내부 저장(Record) 구분을 위해서만 사용한다.
    enum class QueueStatus { InProgress, Waiting };

    struct InternalItem {
        ProductionItem item;
        QueueStatus status;
        long long sequenceNo;  // FIFO 순서 판정을 위한 등록 순번
    };

    static persistence::Record toRecord(const InternalItem& internal);
    static InternalItem fromRecord(const persistence::Record& record);

    std::vector<InternalItem> loadAll() const;
    void saveItem(const InternalItem& internal);
    long long allocateNextSequenceNo();

    std::shared_ptr<persistence::IRecordRepository> repository_;
    long long nextSequenceNo_;
};

}  // namespace model
