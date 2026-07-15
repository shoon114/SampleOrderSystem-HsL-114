#pragma once

// Application module (Composition Root)
// 근거: docs/design/modules/application.md
//
// 프로그램 진입점(main)으로서 PersistenceInterface -> Model -> Controller -> View
// 순으로 객체를 생성/연결하고, 메인 메뉴 루프를 실행한다.

#include <memory>
#include <string>

#include "Common/Common.h"
#include "Controller/ApprovalController.h"
#include "Controller/MonitoringController.h"
#include "Controller/OrderController.h"
#include "Controller/ProductionController.h"
#include "Controller/SampleController.h"
#include "Controller/ShipmentController.h"
#include "Model/OrderModel.h"
#include "Model/ProductionModel.h"
#include "Model/SampleModel.h"
#include "View/ConsoleView.h"

namespace app {

class Application {
public:
    Application();

    // 초기화(Persistence -> Model -> Controller -> View 연결) 후 메인 메뉴 루프를 실행하고,
    // 종료 명령 입력 시 정상 종료한다.
    int run();

private:
    void runSampleMenu();
    void runOrderMenu();
    void runApprovalMenu();
    void runProductionMenu();
    void runShipmentMenu();
    void runMonitoringMenu();

    static std::string orderStatusToString(common::OrderStatus status);
    static std::string timePointToString(common::TimePoint tp);

    // Model
    std::shared_ptr<model::SampleModel> sampleModel_;
    std::shared_ptr<model::OrderModel> orderModel_;
    std::shared_ptr<model::ProductionModel> productionModel_;

    // Controller
    std::shared_ptr<controller::SampleController> sampleController_;
    std::shared_ptr<controller::OrderController> orderController_;
    std::shared_ptr<controller::ApprovalController> approvalController_;
    std::shared_ptr<controller::ProductionController> productionController_;
    std::shared_ptr<controller::ShipmentController> shipmentController_;
    std::shared_ptr<controller::MonitoringController> monitoringController_;

    // View
    std::shared_ptr<view::ConsoleView> view_;
};

} // namespace app
