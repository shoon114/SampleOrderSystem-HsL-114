#include "Model/SampleModel.h"

#include <algorithm>
#include <cctype>

namespace model {

namespace {

std::string toLower(const std::string& s) {
    std::string result = s;
    std::transform(result.begin(), result.end(), result.begin(),
                    [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return result;
}

} // namespace

SampleModel::SampleModel(std::shared_ptr<persistence::IRecordRepository> repository)
    : repository_(std::move(repository)) {}

persistence::Record SampleModel::toRecord(const Sample& sample) {
    persistence::Record record;
    record["id"] = sample.id;
    record["name"] = sample.name;
    record["avgProductionMinutes"] = sample.avgProductionMinutes;
    record["yieldRate"] = sample.yieldRate;
    record["stockQty"] = static_cast<long long>(sample.stockQty);
    return record;
}

Sample SampleModel::fromRecord(const persistence::Record& record) {
    Sample sample{};

    if (auto it = record.find("id"); it != record.end()) {
        sample.id = std::get<std::string>(it->second);
    }
    if (auto it = record.find("name"); it != record.end()) {
        sample.name = std::get<std::string>(it->second);
    }
    if (auto it = record.find("avgProductionMinutes"); it != record.end()) {
        sample.avgProductionMinutes = std::get<double>(it->second);
    }
    if (auto it = record.find("yieldRate"); it != record.end()) {
        sample.yieldRate = std::get<double>(it->second);
    }
    if (auto it = record.find("stockQty"); it != record.end()) {
        sample.stockQty = static_cast<int>(std::get<long long>(it->second));
    }

    return sample;
}

bool SampleModel::registerSample(const Sample& sample) {
    if (repository_->find(sample.id).has_value()) {
        return false;
    }

    repository_->save(sample.id, toRecord(sample));
    return true;
}

std::vector<Sample> SampleModel::getAllSamples() const {
    std::vector<Sample> samples;
    for (const auto& record : repository_->findAll()) {
        samples.push_back(fromRecord(record));
    }
    return samples;
}

std::optional<Sample> SampleModel::findById(const common::SampleId& id) const {
    auto record = repository_->find(id);
    if (!record.has_value()) {
        return std::nullopt;
    }
    return fromRecord(record.value());
}

std::vector<Sample> SampleModel::searchByName(const std::string& keyword) const {
    std::vector<Sample> result;
    const std::string lowerKeyword = toLower(keyword);

    for (const auto& record : repository_->findAll()) {
        Sample sample = fromRecord(record);
        if (toLower(sample.name).find(lowerKeyword) != std::string::npos) {
            result.push_back(sample);
        }
    }

    return result;
}

bool SampleModel::decreaseStock(const common::SampleId& id, int qty) {
    auto record = repository_->find(id);
    if (!record.has_value()) {
        return false;
    }

    Sample sample = fromRecord(record.value());
    if (sample.stockQty < qty) {
        return false;
    }

    sample.stockQty -= qty;
    repository_->save(sample.id, toRecord(sample));
    return true;
}

void SampleModel::increaseStock(const common::SampleId& id, int qty) {
    auto record = repository_->find(id);
    if (!record.has_value()) {
        return;
    }

    Sample sample = fromRecord(record.value());
    sample.stockQty += qty;
    repository_->save(sample.id, toRecord(sample));
}

} // namespace model
