#include "Controller/SampleController.h"

namespace controller {

SampleController::SampleController(std::shared_ptr<model::SampleModel> sampleModel)
    : sampleModel_(std::move(sampleModel)) {
}

RegisterSampleResult SampleController::registerSample(const RegisterSampleRequest& request) {
    if (request.yieldRate <= 0.0 || request.yieldRate > 1.0) {
        return RegisterSampleResult{false, "수율은 0 초과 1 이하 범위여야 합니다."};
    }

    if (request.avgProductionMinutes <= 0.0) {
        return RegisterSampleResult{false, "평균 생산시간은 0보다 큰 값이어야 합니다."};
    }

    model::Sample sample{
        request.id,
        request.name,
        request.avgProductionMinutes,
        request.yieldRate,
        0
    };

    if (!sampleModel_->registerSample(sample)) {
        return RegisterSampleResult{false, "이미 등록된 시료 ID입니다."};
    }

    return RegisterSampleResult{true, ""};
}

std::vector<model::Sample> SampleController::getSampleList() const {
    return sampleModel_->getAllSamples();
}

std::vector<model::Sample> SampleController::searchSamples(const std::string& keyword) const {
    return sampleModel_->searchByName(keyword);
}

} // namespace controller
