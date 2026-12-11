#pragma once

#include <string>
#include <vector>

struct ProjectLayer {
    std::string name;
    std::string url;
    bool visible;
};

struct ProjectState {
    std::vector<ProjectLayer> layers;
    // The view center is stored in the canvas' canonical EPSG:3857 base-zoom pixel space.
    double center_x = 0.0;
    double center_y = 0.0;
    unsigned int zoom_percent = 100;
    std::string crs = "EPSG:3857";
};

class ProjectFileService {
public:
    static bool Load(const std::string &path, ProjectState &state, std::string &error);
    static bool Save(const std::string &path, const ProjectState &state, std::string &error);
};
