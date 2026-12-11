#include <XyzTileService.hpp>
#include <curl/curl.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <mutex>
#include <sys/stat.h>
#include <unistd.h>

namespace {
    constexpr double TilePixels = 256.0;
    constexpr std::time_t CacheTtlSeconds = 7 * 24 * 60 * 60;
    constexpr size_t MaxTileBytes = 4 * 1024 * 1024;
    constexpr size_t DownloadWorkers = 6;
    std::mutex CacheWriteMutex;

    struct Buffer {
        std::vector<unsigned char> bytes;
    };

    size_t WriteData(char *data, size_t size, size_t count, void *context) {
        const size_t length = size * count;
        auto *buffer = static_cast<Buffer *>(context);
        if (length > MaxTileBytes - std::min(MaxTileBytes, buffer->bytes.size())) return 0;
        buffer->bytes.insert(buffer->bytes.end(), data, data + length);
        return length;
    }

    int Progress(void *context, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
        return static_cast<std::atomic<bool> *>(context)->load() ? 1 : 0;
    }

    std::string ReplaceAll(std::string value, const std::string &token, const std::string &replacement) {
        size_t position = 0;
        while ((position = value.find(token, position)) != std::string::npos) {
            value.replace(position, token.size(), replacement);
            position += replacement.size();
        }
        return value;
    }

    std::string CacheDirectoryName(const std::string &name) {
        std::string safe_name;
        safe_name.reserve(name.size());
        for (const unsigned char c : name) {
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') ||
                (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.') {
                safe_name.push_back(static_cast<char>(c));
            } else if (c >= 0x80) {
                safe_name.push_back(static_cast<char>(c));
            } else {
                safe_name.push_back('_');
            }
        }
        while (!safe_name.empty() && safe_name.front() == '.') safe_name.erase(safe_name.begin());
        if (safe_name.empty()) safe_name = "XYZ_Tile";
        return safe_name;
    }

    std::string CachePath(const std::string &layer_name, const std::string &url) {
        u64 hash = 1469598103934665603ULL;
        for (const unsigned char c : url) {
            hash ^= c;
            hash *= 1099511628211ULL;
        }
        return "sdmc:/switch/qgis-nx/cache/" + CacheDirectoryName(layer_name) + "/" +
            [&hash]() {
                char filename[24];
                std::snprintf(filename, sizeof(filename), "%016llx.png", static_cast<unsigned long long>(hash));
                return std::string(filename);
            }();
    }

    bool ReadCache(const std::string &path, std::vector<unsigned char> &bytes) {
        struct stat info = {};
        if (stat(path.c_str(), &info) != 0 || std::time(nullptr) - info.st_mtime > CacheTtlSeconds) return false;
        FILE *file = std::fopen(path.c_str(), "rb");
        if (!file) return false;
        bytes.resize(static_cast<size_t>(info.st_size));
        const size_t read = std::fread(bytes.data(), 1, bytes.size(), file);
        std::fclose(file);
        if (read != bytes.size()) {
            bytes.clear();
            return false;
        }
        return bytes.size() > 8 && bytes[0] == 0x89 && bytes[1] == 'P' && bytes[2] == 'N' && bytes[3] == 'G';
    }

    void WriteCache(const std::string &path, const std::vector<unsigned char> &bytes) {
        mkdir("sdmc:/switch", 0777);
        mkdir("sdmc:/switch/qgis-nx", 0777);
        mkdir("sdmc:/switch/qgis-nx/cache", 0777);
        const size_t separator = path.find_last_of('/');
        if (separator != std::string::npos) mkdir(path.substr(0, separator).c_str(), 0777);
        FILE *file = std::fopen(path.c_str(), "wb");
        if (!file) return;
        std::fwrite(bytes.data(), 1, bytes.size(), file);
        std::fclose(file);
    }

    std::string TileUrl(const std::string &base, const s32 z, const s32 x, const s32 y) {
        std::string url = ReplaceAll(base, "{z}", std::to_string(z));
        url = ReplaceAll(url, "{x}", std::to_string(x));
        return ReplaceAll(url, "{y}", std::to_string(y));
    }
}

XyzTileService::XyzTileService() {
    Result result = socketInitializeDefault();
    if (R_FAILED(result)) {
        this->initialization_error = "Switchのソケットを初期化できませんでした (" + std::to_string(result) + ")";
        return;
    }
    this->socket_initialized = true;

    result = nifmInitialize(NifmServiceType_User);
    if (R_FAILED(result)) {
        this->initialization_error = "Switchのネットワークサービスを初期化できませんでした (" + std::to_string(result) + ")";
        return;
    }
    this->nifm_initialized = true;

    const CURLcode curl_result = curl_global_init(CURL_GLOBAL_DEFAULT);
    if (curl_result != CURLE_OK) {
        this->initialization_error = std::string("HTTP通信を初期化できませんでした: ") + curl_easy_strerror(curl_result);
        return;
    }
    this->curl_initialized = true;
}

XyzTileService::~XyzTileService() {
    this->cancel = true;
    if (this->worker.joinable()) this->worker.join();
    if (this->curl_initialized) curl_global_cleanup();
    if (this->nifm_initialized) nifmExit();
    if (this->socket_initialized) socketExit();
}

bool XyzTileService::Request(const std::string &layer_name, const std::string &url_template,
                             const double center_x, const double center_y,
                             const u32 zoom_percent, const s32 width, const s32 height,
                             const double coverage_scale) {
    std::lock_guard<std::mutex> lock(this->mutex);
    if (this->busy || url_template.empty() || width <= 0 || height <= 0) return false;
    if (this->worker.joinable()) this->worker.join();
    if (!this->initialization_error.empty()) {
        this->result_error = this->initialization_error;
        this->result = {};
        this->ready = true;
        return false;
    }

    NifmInternetConnectionType connection_type;
    u32 wifi_strength = 0;
    NifmInternetConnectionStatus connection_status;
    const Result network_result = nifmGetInternetConnectionStatus(&connection_type, &wifi_strength, &connection_status);
    if (R_FAILED(network_result) || connection_status != NifmInternetConnectionStatus_Connected) {
        this->result_error = "インターネットに接続されていません。Switchのネットワーク設定を確認してください";
        this->result = {};
        this->ready = true;
        return false;
    }

    const double continuous_zoom = MapTileBaseZoom + std::log2(std::max(1U, zoom_percent) / 100.0);
    // Use the nearest native XYZ level and scale the tiles for the fractional
    // part of the view zoom. This avoids requesting a large, wasteful tile grid.
    const s32 zoom = std::clamp(static_cast<s32>(std::lround(continuous_zoom)), 0, 19);
    const double scale = std::pow(2.0, continuous_zoom - zoom);
    const double tile_size = TilePixels * scale;
    const double world_size = TilePixels * std::pow(2.0, continuous_zoom);
    const double pan_scale = std::pow(2.0, continuous_zoom - MapTileBaseZoom);
    const double request_width = width * std::clamp(coverage_scale, 1.0, 3.0);
    const double request_height = height * std::clamp(coverage_scale, 1.0, 3.0);
    const double left = world_size / 2.0 + center_x * pan_scale - request_width / 2.0;
    const double top = world_size / 2.0 + center_y * pan_scale - request_height / 2.0;
    const s32 first_x = static_cast<s32>(std::floor(left / tile_size));
    const s32 first_y = static_cast<s32>(std::floor(top / tile_size));
    const s32 last_x = static_cast<s32>(std::floor((left + request_width - 1) / tile_size));
    const s32 last_y = static_cast<s32>(std::floor((top + request_height - 1) / tile_size));
    const s32 tile_count = 1 << zoom;

    DownloadedTileBatch batch = { zoom, width, height, left, top, tile_size, url_template, {} };
    std::vector<TileRequest> requests;
    const double center_tile_x = (left + request_width / 2.0) / tile_size;
    const double center_tile_y = (top + request_height / 2.0) / tile_size;
    for (s32 y = first_y; y <= last_y; y++) {
        if (y < 0 || y >= tile_count) continue;
        for (s32 x = first_x; x <= last_x; x++) {
            const s32 wrapped_x = ((x % tile_count) + tile_count) % tile_count;
            requests.push_back({ x, y, TileUrl(url_template, zoom, wrapped_x, y) });
        }
    }
    std::stable_sort(requests.begin(), requests.end(), [center_tile_x, center_tile_y](const TileRequest &a, const TileRequest &b) {
        const double ax = std::abs(a.x - center_tile_x);
        const double ay = std::abs(a.y - center_tile_y);
        const double bx = std::abs(b.x - center_tile_x);
        const double by = std::abs(b.y - center_tile_y);
        const double a_ring = std::max(ax, ay);
        const double b_ring = std::max(bx, by);
        if (a_ring != b_ring) return a_ring < b_ring;
        return ax * ax + ay * ay < bx * bx + by * by;
    });

    this->cancel = false;
    this->busy = true;
    this->ready = false;
    this->result_error.clear();
    this->result = batch;
    this->result.tiles.clear();
    this->worker = std::thread(&XyzTileService::Download, this, layer_name, std::move(batch), std::move(requests));
    return true;
}

void XyzTileService::Download(std::string layer_name, DownloadedTileBatch batch, std::vector<TileRequest> requests) {
    std::atomic<size_t> next_request{ 0 };
    std::mutex error_mutex;
    std::string error;
    auto download_worker = [&]() {
      CURL *curl = curl_easy_init();
      char curl_error[CURL_ERROR_SIZE] = {};
      while (!this->cancel.load()) {
        const size_t request_index = next_request.fetch_add(1);
        if (request_index >= requests.size()) break;
        const auto &request = requests[request_index];
        const std::string cache_path = CachePath(layer_name, request.url);
        DownloadedTile tile = { request.x, request.y, {} };
        if (!ReadCache(cache_path, tile.bytes)) {
            if (!curl) {
                std::lock_guard<std::mutex> error_lock(error_mutex);
                if (error.empty()) error = "HTTP初期化に失敗しました";
                continue;
            }
            Buffer buffer;
            curl_error[0] = '\0';
            curl_easy_setopt(curl, CURLOPT_URL, request.url.c_str());
            curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, curl_error);
            curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
            curl_easy_setopt(curl, CURLOPT_MAXREDIRS, 4L);
            curl_easy_setopt(curl, CURLOPT_CONNECTTIMEOUT_MS, 8000L);
            curl_easy_setopt(curl, CURLOPT_TIMEOUT_MS, 12000L);
            curl_easy_setopt(curl, CURLOPT_MAXFILESIZE_LARGE, static_cast<curl_off_t>(MaxTileBytes));
            curl_easy_setopt(curl, CURLOPT_USERAGENT, "QGIS-Nx/1.0.1 (+https://github.com/Sakamochanq/qgis-nx)");
            curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteData);
            curl_easy_setopt(curl, CURLOPT_WRITEDATA, &buffer);
            curl_easy_setopt(curl, CURLOPT_NOPROGRESS, 0L);
            curl_easy_setopt(curl, CURLOPT_XFERINFOFUNCTION, Progress);
            curl_easy_setopt(curl, CURLOPT_XFERINFODATA, &this->cancel);
            const CURLcode code = curl_easy_perform(curl);
            long response = 0;
            curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &response);
            if (code != CURLE_OK || response != 200 || buffer.bytes.size() < 8 ||
                buffer.bytes[0] != 0x89 || buffer.bytes[1] != 'P' || buffer.bytes[2] != 'N' || buffer.bytes[3] != 'G') {
                if (!this->cancel.load()) {
                    std::lock_guard<std::mutex> error_lock(error_mutex);
                    if (!error.empty()) continue;
                    if (code != CURLE_OK) {
                        error = std::string("通信に失敗しました: ") + (curl_error[0] ? curl_error : curl_easy_strerror(code));
                    } else {
                        error = "タイルを取得できませんでした (HTTP " + std::to_string(response) + ")";
                    }
                }
                continue;
            }
            tile.bytes = std::move(buffer.bytes);
            std::lock_guard<std::mutex> cache_lock(CacheWriteMutex);
            WriteCache(cache_path, tile.bytes);
        }
        {
            std::lock_guard<std::mutex> lock(this->mutex);
            this->result.tiles.push_back(std::move(tile));
            this->ready = true;
        }
      }
      if (curl) curl_easy_cleanup(curl);
    };

    std::vector<std::thread> workers;
    const size_t worker_count = std::min(DownloadWorkers, requests.size());
    workers.reserve(worker_count);
    for (size_t i = 0; i < worker_count; i++) workers.emplace_back(download_worker);
    for (auto &thread : workers) thread.join();

    {
        std::lock_guard<std::mutex> lock(this->mutex);
        this->result.zoom = batch.zoom;
        this->result.width = batch.width;
        this->result.height = batch.height;
        this->result.left = batch.left;
        this->result.top = batch.top;
        this->result.tile_size = batch.tile_size;
        this->result.source_key = batch.source_key;
        this->result_error = error;
        this->busy = false;
        this->ready = true;
    }
}

bool XyzTileService::Poll(DownloadedTileBatch &batch, std::string &error) {
    {
        std::lock_guard<std::mutex> lock(this->mutex);
        if (!this->ready) return false;
        batch.zoom = this->result.zoom;
        batch.width = this->result.width;
        batch.height = this->result.height;
        batch.left = this->result.left;
        batch.top = this->result.top;
        batch.tile_size = this->result.tile_size;
        batch.source_key = this->result.source_key;
        batch.tiles = std::move(this->result.tiles);
        error = std::move(this->result_error);
        this->ready = false;
    }
    if (this->worker.joinable()) this->worker.join();
    return true;
}

bool XyzTileService::IsBusy() const {
    std::lock_guard<std::mutex> lock(this->mutex);
    return this->busy;
}
