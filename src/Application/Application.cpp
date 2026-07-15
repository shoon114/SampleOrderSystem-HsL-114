#include "Application/Application.h"

#include <cmath>
#include <ctime>
#include <filesystem>
#include <sstream>

#include "Persistence/JsonFileRepository.h"

namespace app {

namespace {

constexpr const char* kDataDir = "data";
constexpr const char* kSampleDbPath = "data/samples.json";
constexpr const char* kOrderDbPath = "data/orders.json";
constexpr const char* kProductionDbPath = "data/production.json";

}  // namespace

Application::Application() {
    // data 디렉터리를 미리 생성해 둔다. (JsonFileRepository 자체적으로도 상위 경로를 생성하지만
    // Composition Root 시점에 명시적으로 보장한다.)
    std::filesystem::create_directories(kDataDir);

    auto sampleRepository = std::make_shared<persistence::JsonFileRepository>(kSampleDbPath);
    auto orderRepository = std::make_shared<persistence::JsonFileRepository>(kOrderDbPath);
    auto productionRepository = std::make_shared<persistence::JsonFileRepository>(kProductionDbPath);

    sampleModel_ = std::make_shared<model::SampleModel>(sampleRepository);
    orderModel_ = std::make_shared<model::OrderModel>(orderRepository);
    productionModel_ = std::make_shared<model::ProductionModel>(productionRepository);

    sampleController_ = std::make_shared<controller::SampleController>(sampleModel_);
    orderController_ = std::make_shared<controller::OrderController>(sampleModel_, orderModel_);
    approvalController_ = std::make_shared<controller::ApprovalController>(orderModel_, sampleModel_, productionModel_);
    productionController_ = std::make_shared<controller::ProductionController>(productionModel_, orderModel_, sampleModel_);
    shipmentController_ = std::make_shared<controller::ShipmentController>(orderModel_);
    monitoringController_ = std::make_shared<controller::MonitoringController>(orderModel_, sampleModel_);

    view_ = std::make_shared<view::ConsoleView>();
}

std::string Application::orderStatusToString(common::OrderStatus status) {
    switch (status) {
        case common::OrderStatus::Reserved:
            return "RESERVED";
        case common::OrderStatus::Rejected:
            return "REJECTED";
        case common::OrderStatus::Producing:
            return "PRODUCING";
        case common::OrderStatus::Confirmed:
            return "CONFIRMED";
        case common::OrderStatus::Release:
            return "RELEASE";
    }
    return "UNKNOWN";
}

std::string Application::timePointToString(common::TimePoint tp) {
    std::time_t rawTime = std::chrono::system_clock::to_time_t(tp);
    std::tm localTm{};
    localtime_s(&localTm, &rawTime);

    std::ostringstream oss;
    oss << (localTm.tm_year + 1900) << '-';
    if (localTm.tm_mon + 1 < 10) oss << '0';
    oss << (localTm.tm_mon + 1) << '-';
    if (localTm.tm_mday < 10) oss << '0';
    oss << localTm.tm_mday << ' ';
    if (localTm.tm_hour < 10) oss << '0';
    oss << localTm.tm_hour << ':';
    if (localTm.tm_min < 10) oss << '0';
    oss << localTm.tm_min << ':';
    if (localTm.tm_sec < 10) oss << '0';
    oss << localTm.tm_sec;
    return oss.str();
}

int Application::run() {
    const std::vector<std::string> mainMenu = {
        "시료 관리",
        "주문 접수",
        "주문 승인/거절",
        "생산 관리",
        "출고 처리",
        "모니터링",
        "종료",
    };

    while (true) {
        int selection = view_->promptMenuSelection("=== S-Semi 시료 생산주문관리 시스템 ===", mainMenu);
        switch (selection) {
            case 1:
                runSampleMenu();
                break;
            case 2:
                runOrderMenu();
                break;
            case 3:
                runApprovalMenu();
                break;
            case 4:
                runProductionMenu();
                break;
            case 5:
                runShipmentMenu();
                break;
            case 6:
                runMonitoringMenu();
                break;
            case 7:
                view_->showMessage("프로그램을 종료합니다.");
                return 0;
            default:
                break;
        }
    }
}

void Application::runSampleMenu() {
    const std::vector<std::string> subMenu = {
        "시료 등록",
        "시료 전체 조회",
        "시료 검색",
        "이전 메뉴로",
    };

    int selection = view_->promptMenuSelection("--- 시료 관리 ---", subMenu);
    switch (selection) {
        case 1: {
            controller::RegisterSampleRequest request;
            request.id = view_->promptText("시료 ID");
            request.name = view_->promptText("시료 이름");
            request.avgProductionMinutes = view_->promptInt("평균 생산시간(분)");
            int yieldPercent = view_->promptInt("수율(%, 1~100)");
            request.yieldRate = static_cast<double>(yieldPercent) / 100.0;

            controller::RegisterSampleResult result = sampleController_->registerSample(request);
            if (result.success) {
                view_->showMessage("시료가 등록되었습니다.");
            } else {
                view_->showMessage("시료 등록 실패: " + result.errorMessage);
            }
            break;
        }
        case 2: {
            std::vector<model::Sample> samples = sampleController_->getSampleList();
            std::vector<std::vector<std::string>> rows;
            for (const model::Sample& sample : samples) {
                rows.push_back({sample.id, sample.name,
                                 std::to_string(sample.avgProductionMinutes),
                                 std::to_string(sample.yieldRate),
                                 std::to_string(sample.stockQty)});
            }
            view_->showTable({"시료ID", "이름", "평균생산시간(분)", "수율", "재고"}, rows);
            break;
        }
        case 3: {
            std::string keyword = view_->promptText("검색어(이름)");
            std::vector<model::Sample> samples = sampleController_->searchSamples(keyword);
            std::vector<std::vector<std::string>> rows;
            for (const model::Sample& sample : samples) {
                rows.push_back({sample.id, sample.name,
                                 std::to_string(sample.avgProductionMinutes),
                                 std::to_string(sample.yieldRate),
                                 std::to_string(sample.stockQty)});
            }
            view_->showTable({"시료ID", "이름", "평균생산시간(분)", "수율", "재고"}, rows);
            break;
        }
        default:
            break;
    }
}

void Application::runOrderMenu() {
    controller::CreateOrderRequest request;
    request.sampleId = view_->promptText("시료 ID");
    request.customerName = view_->promptText("고객명");
    request.quantity = view_->promptInt("주문 수량");

    controller::CreateOrderResult result = orderController_->createOrder(request);
    if (result.success) {
        view_->showMessage("주문이 접수되었습니다. 주문번호: " + result.orderId);
    } else {
        view_->showMessage("주문 접수 실패: " + result.errorMessage);
    }
}

void Application::runApprovalMenu() {
    std::vector<model::Order> pending = approvalController_->getPendingOrders();
    std::vector<std::vector<std::string>> rows;
    for (const model::Order& order : pending) {
        rows.push_back({order.orderId, order.sampleId, order.customerName,
                         std::to_string(order.quantity), orderStatusToString(order.status),
                         timePointToString(order.createdAt)});
    }
    view_->showTable({"주문ID", "시료ID", "고객명", "수량", "상태", "접수시각"}, rows);

    if (pending.empty()) {
        view_->showMessage("승인/거절 대기 중인 주문이 없습니다.");
        return;
    }

    std::string orderId = view_->promptText("처리할 주문 ID (건너뛰려면 빈칸 입력)");
    if (orderId.empty()) {
        return;
    }

    bool approve = view_->promptConfirm("해당 주문을 승인하시겠습니까? (N 선택 시 거절)");
    if (approve) {
        controller::ApprovalResult result = approvalController_->approve(orderId);
        if (result.success) {
            if (result.resultingStatus == common::OrderStatus::Confirmed) {
                view_->showMessage("주문이 승인되었습니다. (재고 충분, 출고 대기 상태로 전환)");
            } else {
                view_->showMessage("주문이 승인되었습니다. (재고 부족, 생산 라인에 등록됨)");
            }
        } else {
            view_->showMessage("주문 승인 실패: " + result.errorMessage);
        }
    } else {
        bool rejected = approvalController_->reject(orderId);
        if (rejected) {
            view_->showMessage("주문이 거절되었습니다.");
        } else {
            view_->showMessage("주문 거절 실패: 대상 주문을 찾을 수 없거나 이미 처리된 주문입니다.");
        }
    }
}

void Application::runProductionMenu() {
    controller::ProductionStatusView status = productionController_->getStatus();

    std::vector<std::vector<std::string>> rows;
    if (status.currentItem.has_value()) {
        const model::ProductionItem& item = status.currentItem.value();
        rows.push_back({"진행중", item.orderId, item.sampleId, std::to_string(item.shortageQty),
                         std::to_string(item.actualProductionQty),
                         std::to_string(item.totalProductionMinutes), timePointToString(item.startedAt),
                         timePointToString(item.expectedCompletionAt)});
    }
    for (const model::ProductionItem& item : status.waitingQueue) {
        rows.push_back({"대기", item.orderId, item.sampleId, std::to_string(item.shortageQty),
                         std::to_string(item.actualProductionQty),
                         std::to_string(item.totalProductionMinutes), timePointToString(item.startedAt),
                         timePointToString(item.expectedCompletionAt)});
    }

    view_->showTable({"상태", "주문ID", "시료ID", "부족수량", "실생산수량", "총생산시간(분)", "시작시각",
                       "완료예정시각"},
                      rows);

    if (rows.empty()) {
        view_->showMessage("현재 생산 중이거나 대기 중인 항목이 없습니다.");
    }
}

void Application::runShipmentMenu() {
    std::vector<model::Order> shippable = shipmentController_->getShippableOrders();
    std::vector<std::vector<std::string>> rows;
    for (const model::Order& order : shippable) {
        rows.push_back({order.orderId, order.sampleId, order.customerName,
                         std::to_string(order.quantity), orderStatusToString(order.status)});
    }
    view_->showTable({"주문ID", "시료ID", "고객명", "수량", "상태"}, rows);

    if (shippable.empty()) {
        view_->showMessage("출고 대기 중인 주문이 없습니다.");
        return;
    }

    std::string orderId = view_->promptText("출고 처리할 주문 ID (건너뛰려면 빈칸 입력)");
    if (orderId.empty()) {
        return;
    }

    bool released = shipmentController_->release(orderId);
    if (released) {
        view_->showMessage("출고 처리가 완료되었습니다.");
    } else {
        view_->showMessage("출고 처리 실패: 대상 주문을 찾을 수 없거나 출고 대기 상태가 아닙니다.");
    }
}

void Application::runMonitoringMenu() {
    controller::OrderStatusCount count = monitoringController_->getOrderStatusCount();
    view_->showTable({"RESERVED", "CONFIRMED", "PRODUCING", "RELEASE"},
                      {{std::to_string(count.reserved), std::to_string(count.confirmed),
                        std::to_string(count.producing), std::to_string(count.release)}});

    std::vector<controller::SampleStockView> stockViews = monitoringController_->getStockStatus();
    std::vector<std::vector<std::string>> rows;
    for (const controller::SampleStockView& stock : stockViews) {
        std::string levelStr;
        switch (stock.level) {
            case controller::StockLevel::Sufficient:
                levelStr = "여유";
                break;
            case controller::StockLevel::Shortage:
                levelStr = "부족";
                break;
            case controller::StockLevel::Depleted:
                levelStr = "고갈";
                break;
        }
        rows.push_back({stock.sampleId, stock.name, std::to_string(stock.currentStock),
                         std::to_string(stock.totalOrderedQty), levelStr});
    }
    view_->showTable({"시료ID", "이름", "재고", "총주문수량", "재고상태"}, rows);
}

}  // namespace app
