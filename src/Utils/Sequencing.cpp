#include "Sequencing.hpp"
#include "Common.hpp"

#include <vector>
#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <iostream>
#include <exception>


bool parse_sequence(const fs::path& path, std::vector<SequenceStep>& steps) {
    std::ifstream file(path);
    if (file.fail()) {
        std::cerr << "Failed to open sequencing file " << path.string() << std::endl;;
        return false;
    }

    steps.clear();
    std::string line;
    int line_num = 1;

    while (std::getline(file, line)) {
        std::istringstream iss(line);
        // Enable scientific notation and set precision for input parsing
        iss.setf(std::ios::scientific, std::ios::floatfield);
        iss.precision(10);

        SequenceStep& step = steps.emplace_back();
        try {
            if (!(iss >> step.screenshot_name_)) {
                throw std::runtime_error("Failed to read screenshot name");
            }
            step.screenshot_name_ += ".png";

            float interp_value;
            while (iss >> interp_value) {
                step.interp_values_.push_back(interp_value);
            }

            if (iss.fail() && !iss.eof()) {
                std::cerr << "Failed to parse floating point values";
                return false;
            }
        }
        catch (const std::exception& e) {
            std::cerr << "Failed to parse line " << line_num << ": " << e.what() << std::endl;
            return false;
        }
        line_num++;
    }
    return true;
}