#pragma once

#include <vector>
#include <string>
#include <filesystem>

namespace fs = std::filesystem;

class SequenceStep
{
public:
    float interp_value(int index) const { return interp_values_[index]; }
    int num_values() const { return interp_values_.size(); }
    std::string screenshot_name() const { return  screenshot_name_; }

private:
    std::string screenshot_name_;
    std::vector<float> interp_values_;

    friend bool parse_sequence(const fs::path& path, std::vector<SequenceStep>& steps);
};