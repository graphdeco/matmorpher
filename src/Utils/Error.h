#pragma once

#include <iostream>

#define ERROR(msg) \
    std::cerr << msg << std::endl; \
    throw std::runtime_error(msg);