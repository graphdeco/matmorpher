#pragma once

#ifndef ERROR

#include <iostream>

#define ERROR(msg) \
    std::cerr << msg << std::endl << std::flush; \
    throw std::runtime_error(msg);

#endif