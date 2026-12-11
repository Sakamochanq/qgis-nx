#pragma once

#include <switch.h>
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

constexpr s32 MapTileBaseZoom = 8;

struct DownloadedTile {
    s32 x;
    s32 y;
    std::vector<unsigned char> bytes;
};

struct DownloadedTileBatch {
    s32 zoom;
    s32 width;
    s32 height;
    double left;
    double top;
    double tile_size;
    std::string source_key;
    std::vector<DownloadedTile> tiles;
};

class XyzTileService {
public:
    XyzTileService();
    ~XyzTileService();
    XyzTileService(const XyzTileService &) = delete;
    XyzTileService &operator=(const XyzTileService &) = delete;

    bool Request(const std::string &layer_name, const std::string &url_template,
                 const double center_x, const double center_y,
                 const u32 zoom_percent, const s32 width, const s32 height,
                 const double coverage_scale = 1.0);
    bool Poll(DownloadedTileBatch &batch, std::string &error);
    bool IsBusy() const;

private:
    struct TileRequest {
        s32 x;
        s32 y;
        std::string url;
    };

    void Download(std::string layer_name, DownloadedTileBatch batch,
                  std::vector<TileRequest> requests);

    mutable std::mutex mutex;
    std::thread worker;
    std::atomic<bool> cancel{false};
    bool busy = false;
    bool ready = false;
    DownloadedTileBatch result;
    std::string result_error;
    std::string initialization_error;
    bool socket_initialized = false;
    bool nifm_initialized = false;
    bool curl_initialized = false;
};
