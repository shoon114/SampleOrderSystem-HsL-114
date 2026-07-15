// SampleController module Unit Test
// 근거: docs/design/modules/sample_controller.md, docs/requirement/modules/sample_controller.md
//
// docs/rule/test.md 규칙에 따라 GTest 기반 TC를 작성하고, _DEBUG(DEBUG build)에서만
// 빌드되도록 조건 처리한다. 구현 파일(SampleController.cpp)과는 별도 파일로 관리한다.

#ifdef _DEBUG

#include "Controller/SampleController.h"

#include <filesystem>
#include <memory>

#include <gtest/gtest.h>

#include "Model/SampleModel.h"
#include "Persistence/JsonFileRepository.h"

namespace controller {
namespace {

using persistence::JsonFileRepository;

class SampleControllerTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto testName =
            ::testing::UnitTest::GetInstance()->current_test_info()->name();
        filePath_ = std::filesystem::temp_directory_path() /
                    "SampleOrderSystem_SampleControllerTest" /
                    (std::string("repo_") + testName + ".json");

        std::error_code ec;
        std::filesystem::remove(filePath_, ec);
    }

    void TearDown() override {
        std::error_code ec;
        std::filesystem::remove(filePath_, ec);
        std::filesystem::remove(filePath_.parent_path(), ec);
    }

    std::shared_ptr<model::SampleModel> makeSampleModel() {
        return std::make_shared<model::SampleModel>(
            std::make_shared<JsonFileRepository>(filePath_));
    }

    static RegisterSampleRequest makeRequest(const std::string& id, double yield = 0.9,
                                              double avgMinutes = 30.0) {
        RegisterSampleRequest req{};
        req.id = id;
        req.name = "Wafer-A";
        req.avgProductionMinutes = avgMinutes;
        req.yieldRate = yield;
        return req;
    }

    std::filesystem::path filePath_;
};

// 요구사항 #1: 정상 값 입력 시 등록에 성공해야 한다.
TEST_F(SampleControllerTest, RegisterSample_ValidInput_Succeeds) {
    SampleController controller(makeSampleModel());

    const auto result = controller.registerSample(makeRequest("SMP-001"));

    EXPECT_TRUE(result.success);
    EXPECT_TRUE(result.errorMessage.empty());
}

// 요구사항 #1: 수율이 0이면 실패해야 한다(0 초과 조건 위반).
TEST_F(SampleControllerTest, RegisterSample_YieldRateZero_Fails) {
    SampleController controller(makeSampleModel());

    const auto result = controller.registerSample(makeRequest("SMP-001", 0.0));

    EXPECT_FALSE(result.success);
    EXPECT_FALSE(result.errorMessage.empty());
}

// 요구사항 #1: 수율이 음수이면 실패해야 한다.
TEST_F(SampleControllerTest, RegisterSample_YieldRateNegative_Fails) {
    SampleController controller(makeSampleModel());

    const auto result = controller.registerSample(makeRequest("SMP-001", -0.1));

    EXPECT_FALSE(result.success);
}

// 요구사항 #1: 수율이 1을 초과하면 실패해야 한다.
TEST_F(SampleControllerTest, RegisterSample_YieldRateAboveOne_Fails) {
    SampleController controller(makeSampleModel());

    const auto result = controller.registerSample(makeRequest("SMP-001", 1.1));

    EXPECT_FALSE(result.success);
}

// 요구사항 #1: 수율이 정확히 1이면(경계값) 성공해야 한다.
TEST_F(SampleControllerTest, RegisterSample_YieldRateExactlyOne_Succeeds) {
    SampleController controller(makeSampleModel());

    const auto result = controller.registerSample(makeRequest("SMP-001", 1.0));

    EXPECT_TRUE(result.success);
}

// 요구사항 #1: 평균 생산시간이 0이면 실패해야 한다.
TEST_F(SampleControllerTest, RegisterSample_AvgProductionMinutesZero_Fails) {
    SampleController controller(makeSampleModel());

    const auto result = controller.registerSample(makeRequest("SMP-001", 0.9, 0.0));

    EXPECT_FALSE(result.success);
}

// 요구사항 #1: 평균 생산시간이 음수이면 실패해야 한다.
TEST_F(SampleControllerTest, RegisterSample_AvgProductionMinutesNegative_Fails) {
    SampleController controller(makeSampleModel());

    const auto result = controller.registerSample(makeRequest("SMP-001", 0.9, -5.0));

    EXPECT_FALSE(result.success);
}

// 요구사항 #1: 이미 등록된 시료 ID면 실패해야 한다.
TEST_F(SampleControllerTest, RegisterSample_DuplicateId_Fails) {
    auto sampleModel = makeSampleModel();
    SampleController controller(sampleModel);

    ASSERT_TRUE(controller.registerSample(makeRequest("SMP-001")).success);

    const auto result = controller.registerSample(makeRequest("SMP-001"));

    EXPECT_FALSE(result.success);
    EXPECT_FALSE(result.errorMessage.empty());
}

// 요구사항 #2: 전체 시료 목록 조회.
TEST_F(SampleControllerTest, GetSampleList_ReturnsAllRegisteredSamples) {
    SampleController controller(makeSampleModel());

    controller.registerSample(makeRequest("SMP-001"));
    controller.registerSample(makeRequest("SMP-002"));

    const auto list = controller.getSampleList();
    EXPECT_EQ(list.size(), 2u);
}

// 요구사항 #2: 등록된 시료가 없으면 빈 목록을 반환해야 한다.
TEST_F(SampleControllerTest, GetSampleList_NoSamples_ReturnsEmpty) {
    SampleController controller(makeSampleModel());

    EXPECT_TRUE(controller.getSampleList().empty());
}

// 요구사항 #3: 이름 키워드로 검색해 일치하는 시료만 반환해야 한다.
TEST_F(SampleControllerTest, SearchSamples_MatchingKeyword_ReturnsMatchesOnly) {
    auto sampleModel = makeSampleModel();
    SampleController controller(sampleModel);

    RegisterSampleRequest waferReq = makeRequest("SMP-001");
    waferReq.name = "Wafer-Alpha";
    controller.registerSample(waferReq);

    RegisterSampleRequest chipReq = makeRequest("SMP-002");
    chipReq.name = "Chip-Beta";
    controller.registerSample(chipReq);

    const auto result = controller.searchSamples("Wafer");
    ASSERT_EQ(result.size(), 1u);
    EXPECT_EQ(result.front().id, "SMP-001");
}

// 요구사항 #3: 일치하는 시료가 없으면 빈 벡터를 반환해야 한다.
TEST_F(SampleControllerTest, SearchSamples_NoMatch_ReturnsEmpty) {
    SampleController controller(makeSampleModel());
    controller.registerSample(makeRequest("SMP-001"));

    EXPECT_TRUE(controller.searchSamples("NonExistent").empty());
}

}  // namespace
}  // namespace controller

#endif  // _DEBUG
