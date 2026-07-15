// PersistenceInterface module Unit Test
// 근거: docs/design/modules/persistence_interface.md, docs/requirement/modules/persistence_interface.md
//
// docs/rule/test.md 규칙에 따라 GTest/GMock 기반 TC를 작성하고, _DEBUG(DEBUG build)에서만
// 빌드되도록 조건 처리한다. 구현 파일(JsonFileRepository.cpp)과는 별도 파일로 관리한다.

#ifdef _DEBUG

#include "JsonFileRepository.h"

#include <filesystem>
#include <fstream>

#include <gtest/gtest.h>

namespace persistence {
namespace {

// 각 테스트마다 독립된 임시 파일 경로를 사용하고, 테스트 종료 후 정리(cleanup)한다.
class JsonFileRepositoryTest : public ::testing::Test {
protected:
    void SetUp() override {
        const auto testName =
            ::testing::UnitTest::GetInstance()->current_test_info()->name();
        filePath_ = std::filesystem::temp_directory_path() /
                    "SampleOrderSystem_PersistenceTest" /
                    (std::string("repo_") + testName + ".json");

        // 이전 실행에서 남은 파일이 있다면 제거하고 시작한다.
        std::error_code ec;
        std::filesystem::remove(filePath_, ec);
    }

    void TearDown() override {
        std::error_code ec;
        std::filesystem::remove(filePath_, ec);
        std::filesystem::remove(filePath_.parent_path(), ec);
    }

    std::filesystem::path filePath_;
};

// 요구사항: JSON 파일이 없는 상태(존재하지 않는 파일)에서 시작해도 정상 동작해야 한다(파일 자동 생성).
TEST_F(JsonFileRepositoryTest, ConstructWithNonExistentFile_CreatesFileAutomatically) {
    ASSERT_FALSE(std::filesystem::exists(filePath_));

    JsonFileRepository repo(filePath_);

    EXPECT_TRUE(std::filesystem::exists(filePath_));
    EXPECT_TRUE(repo.findAll().empty());
}

// 요구사항: save 후 find로 동일한 레코드를 조회할 수 있어야 한다.
TEST_F(JsonFileRepositoryTest, SaveAndFind_ReturnsStoredRecord) {
    JsonFileRepository repo(filePath_);

    Record record;
    record["name"] = std::string("Sample-001");
    record["quantity"] = static_cast<long long>(10);

    repo.save("id-1", record);

    const auto found = repo.find("id-1");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(std::get<std::string>(found->at("name")), "Sample-001");
    EXPECT_EQ(std::get<long long>(found->at("quantity")), 10);
}

// 요구사항: 존재하지 않는 id로 조회하면 std::nullopt를 반환해야 한다.
TEST_F(JsonFileRepositoryTest, FindNonExistentId_ReturnsNullopt) {
    JsonFileRepository repo(filePath_);

    const auto found = repo.find("no-such-id");

    EXPECT_FALSE(found.has_value());
}

// 요구사항: findAll은 저장된 모든 레코드를 반환해야 한다.
TEST_F(JsonFileRepositoryTest, FindAll_ReturnsAllRecords) {
    JsonFileRepository repo(filePath_);

    Record record1;
    record1["name"] = std::string("Sample-001");
    Record record2;
    record2["name"] = std::string("Sample-002");
    Record record3;
    record3["name"] = std::string("Sample-003");

    repo.save("id-1", record1);
    repo.save("id-2", record2);
    repo.save("id-3", record3);

    const auto all = repo.findAll();

    EXPECT_EQ(all.size(), 3u);
}

// 요구사항: 저장된 레코드가 없는 경우 findAll은 빈 vector를 반환해야 한다.
TEST_F(JsonFileRepositoryTest, FindAll_EmptyRepository_ReturnsEmptyVector) {
    JsonFileRepository repo(filePath_);

    EXPECT_TRUE(repo.findAll().empty());
}

// 요구사항: remove 후에는 find로 해당 레코드를 조회할 수 없어야 한다.
TEST_F(JsonFileRepositoryTest, Remove_RecordNoLongerFound) {
    JsonFileRepository repo(filePath_);

    Record record;
    record["name"] = std::string("Sample-001");
    repo.save("id-1", record);
    ASSERT_TRUE(repo.find("id-1").has_value());

    repo.remove("id-1");

    EXPECT_FALSE(repo.find("id-1").has_value());
}

// 요구사항: 존재하지 않는 id를 remove해도 예외 없이 아무 동작도 하지 않아야 한다.
TEST_F(JsonFileRepositoryTest, RemoveNonExistentId_DoesNothing) {
    JsonFileRepository repo(filePath_);

    Record record;
    record["name"] = std::string("Sample-001");
    repo.save("id-1", record);

    EXPECT_NO_THROW(repo.remove("no-such-id"));
    EXPECT_TRUE(repo.find("id-1").has_value());
}

// 요구사항: 동일 id로 save를 다시 호출하면 레코드가 갱신(update)되어야 한다.
TEST_F(JsonFileRepositoryTest, SaveWithSameId_UpdatesExistingRecord) {
    JsonFileRepository repo(filePath_);

    Record record1;
    record1["name"] = std::string("Sample-001");
    repo.save("id-1", record1);

    Record record2;
    record2["name"] = std::string("Sample-001-updated");
    repo.save("id-1", record2);

    const auto found = repo.find("id-1");
    ASSERT_TRUE(found.has_value());
    EXPECT_EQ(std::get<std::string>(found->at("name")), "Sample-001-updated");
    EXPECT_EQ(repo.findAll().size(), 1u);
}

// 요구사항(plan.md): 재실행(다른 인스턴스로 같은 파일 경로 재오픈) 시에도 데이터가 유지되어야 한다.
TEST_F(JsonFileRepositoryTest, DataPersistsAcrossRepositoryInstances) {
    {
        JsonFileRepository repo(filePath_);
        Record record;
        record["name"] = std::string("Sample-001");
        record["quantity"] = static_cast<long long>(42);
        repo.save("id-1", record);
    }
    // repo(첫 번째 인스턴스)가 소멸된 뒤, 같은 파일 경로로 새 인스턴스를 생성해도
    // 이전에 저장된 데이터가 그대로 남아있어야 한다.
    {
        JsonFileRepository reopened(filePath_);
        const auto found = reopened.find("id-1");
        ASSERT_TRUE(found.has_value());
        EXPECT_EQ(std::get<std::string>(found->at("name")), "Sample-001");
        EXPECT_EQ(std::get<long long>(found->at("quantity")), 42);
    }
}

// 요구사항: 다양한 FieldValue 타입(bool/long long/double/string/monostate)이
// 정확히 왕복 저장/조회(round trip)되어야 한다.
TEST_F(JsonFileRepositoryTest, FieldValueRoundTrip_AllVariantTypes) {
    JsonFileRepository repo(filePath_);

    Record record;
    record["flag"] = true;
    record["count"] = static_cast<long long>(-123);
    record["ratio"] = 3.14;
    record["label"] = std::string("hello world");
    record["empty"] = std::monostate{};

    repo.save("id-1", record);

    const auto found = repo.find("id-1");
    ASSERT_TRUE(found.has_value());

    EXPECT_TRUE(std::holds_alternative<bool>(found->at("flag")));
    EXPECT_EQ(std::get<bool>(found->at("flag")), true);

    EXPECT_TRUE(std::holds_alternative<long long>(found->at("count")));
    EXPECT_EQ(std::get<long long>(found->at("count")), -123);

    EXPECT_TRUE(std::holds_alternative<double>(found->at("ratio")));
    EXPECT_DOUBLE_EQ(std::get<double>(found->at("ratio")), 3.14);

    EXPECT_TRUE(std::holds_alternative<std::string>(found->at("label")));
    EXPECT_EQ(std::get<std::string>(found->at("label")), "hello world");

    EXPECT_TRUE(std::holds_alternative<std::monostate>(found->at("empty")));
}

// 여러 레코드에 걸쳐서도 재실행 후 전체 데이터가 유지되는지 확인한다.
TEST_F(JsonFileRepositoryTest, DataPersistsAcrossInstances_MultipleRecords) {
    {
        JsonFileRepository repo(filePath_);
        Record r1;
        r1["name"] = std::string("Sample-001");
        Record r2;
        r2["name"] = std::string("Sample-002");
        repo.save("id-1", r1);
        repo.save("id-2", r2);
        repo.remove("id-1");
    }
    {
        JsonFileRepository reopened(filePath_);
        EXPECT_FALSE(reopened.find("id-1").has_value());
        const auto found2 = reopened.find("id-2");
        ASSERT_TRUE(found2.has_value());
        EXPECT_EQ(std::get<std::string>(found2->at("name")), "Sample-002");
        EXPECT_EQ(reopened.findAll().size(), 1u);
    }
}

}  // namespace
}  // namespace persistence

#endif  // _DEBUG
