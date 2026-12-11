#pragma once

#include <string>

struct Coordinate {
    double x = 0.0;
    double y = 0.0;
};

class CrsTransform {
public:
    static bool IsSupported(const std::string &auth_id);
    static bool Transform(const Coordinate &source, const std::string &source_crs,
                          const std::string &target_crs, Coordinate &target);
};
