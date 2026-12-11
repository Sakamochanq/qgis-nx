#include <ProjectFileService.hpp>
#include <CrsTransform.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <limits>
#include <sys/stat.h>
#include <zlib.h>

namespace {
    constexpr double Pi = 3.14159265358979323846;
    constexpr double EarthHalf = 20037508.342789244;
    constexpr int BaseZoom = 8;
    constexpr unsigned long MaxArchiveBytes = 32UL * 1024 * 1024;
    constexpr unsigned long MaxQgsBytes = 16UL * 1024 * 1024;

    unsigned int Read16(const unsigned char *p) { return p[0] | (static_cast<unsigned int>(p[1]) << 8); }
    unsigned long Read32(const unsigned char *p) {
        return static_cast<unsigned long>(p[0]) | (static_cast<unsigned long>(p[1]) << 8) |
               (static_cast<unsigned long>(p[2]) << 16) | (static_cast<unsigned long>(p[3]) << 24);
    }
    void Put16(std::vector<unsigned char> &out, unsigned int value) {
        out.push_back(value & 255); out.push_back((value >> 8) & 255);
    }
    void Put32(std::vector<unsigned char> &out, unsigned long value) {
        for (int i = 0; i < 4; i++) out.push_back((value >> (i * 8)) & 255);
    }

    std::string XmlEscape(const std::string &value) {
        std::string out;
        for (const char c : value) {
            switch (c) {
                case '&': out += "&amp;"; break;
                case '<': out += "&lt;"; break;
                case '>': out += "&gt;"; break;
                case '\"': out += "&quot;"; break;
                case '\'': out += "&apos;"; break;
                default: out += c; break;
            }
        }
        return out;
    }

    std::string XmlUnescape(std::string value) {
        const std::pair<const char *, const char *> entities[] = {
            { "&amp;", "&" }, { "&lt;", "<" }, { "&gt;", ">" },
            { "&quot;", "\"" }, { "&apos;", "'" }
        };
        for (const auto &entity : entities) {
            size_t position = 0;
            while ((position = value.find(entity.first, position)) != std::string::npos) {
                value.replace(position, std::strlen(entity.first), entity.second);
                position += std::strlen(entity.second);
            }
        }
        return value;
    }

    std::string TagText(const std::string &xml, const std::string &tag) {
        const std::string open = "<" + tag + ">";
        const std::string close = "</" + tag + ">";
        const size_t start = xml.find(open);
        if (start == std::string::npos) return {};
        const size_t value_start = start + open.size();
        const size_t end = xml.find(close, value_start);
        return end == std::string::npos ? std::string() : XmlUnescape(xml.substr(value_start, end - value_start));
    }

    std::string Attribute(const std::string &element, const std::string &name) {
        const std::string key = name + "=\"";
        const size_t start = element.find(key);
        if (start == std::string::npos) return {};
        const size_t value_start = start + key.size();
        const size_t end = element.find('\"', value_start);
        return end == std::string::npos ? std::string() : XmlUnescape(element.substr(value_start, end - value_start));
    }

    bool ExtractQgs(const std::vector<unsigned char> &zip, std::string &xml) {
        if (zip.size() < 22) return false;
        size_t eocd = std::string::npos;
        const size_t floor = zip.size() > 65557 ? zip.size() - 65557 : 0;
        for (size_t i = zip.size() - 22;; i--) {
            if (Read32(zip.data() + i) == 0x06054b50UL) { eocd = i; break; }
            if (i == floor) break;
        }
        if (eocd == std::string::npos || eocd + 22 > zip.size()) return false;
        const unsigned int entries = Read16(zip.data() + eocd + 10);
        unsigned long offset = Read32(zip.data() + eocd + 16);
        for (unsigned int i = 0; i < entries; i++) {
            if (offset + 46 > zip.size() || Read32(zip.data() + offset) != 0x02014b50UL) return false;
            const unsigned int method = Read16(zip.data() + offset + 10);
            const unsigned long compressed = Read32(zip.data() + offset + 20);
            const unsigned long uncompressed = Read32(zip.data() + offset + 24);
            const unsigned int name_length = Read16(zip.data() + offset + 28);
            const unsigned int extra_length = Read16(zip.data() + offset + 30);
            const unsigned int comment_length = Read16(zip.data() + offset + 32);
            const unsigned long local_offset = Read32(zip.data() + offset + 42);
            if (offset + 46 + name_length + extra_length + comment_length > zip.size()) return false;
            const std::string name(reinterpret_cast<const char *>(zip.data() + offset + 46), name_length);
            if (name.size() >= 4 && name.substr(name.size() - 4) == ".qgs") {
                if (uncompressed > MaxQgsBytes || local_offset + 30 > zip.size() ||
                    Read32(zip.data() + local_offset) != 0x04034b50UL) return false;
                const unsigned int local_name = Read16(zip.data() + local_offset + 26);
                const unsigned int local_extra = Read16(zip.data() + local_offset + 28);
                const unsigned long data_offset = local_offset + 30 + local_name + local_extra;
                if (data_offset + compressed > zip.size()) return false;
                if (method == 0) {
                    if (compressed != uncompressed) return false;
                    xml.assign(reinterpret_cast<const char *>(zip.data() + data_offset), uncompressed);
                    return true;
                }
                if (method != 8) return false;
                xml.resize(uncompressed);
                z_stream stream = {};
                stream.next_in = const_cast<Bytef *>(zip.data() + data_offset);
                stream.avail_in = compressed;
                stream.next_out = reinterpret_cast<Bytef *>(&xml[0]);
                stream.avail_out = uncompressed;
                if (inflateInit2(&stream, -MAX_WBITS) != Z_OK) return false;
                const int result = inflate(&stream, Z_FINISH);
                inflateEnd(&stream);
                return result == Z_STREAM_END && stream.total_out == uncompressed;
            }
            offset += 46 + name_length + extra_length + comment_length;
        }
        return false;
    }

    bool ReadArchive(const std::string &path, std::vector<unsigned char> &bytes, std::string &error) {
        FILE *file = std::fopen(path.c_str(), "rb");
        if (!file) { error = "プロジェクトファイルを開けませんでした"; return false; }
        if (std::fseek(file, 0, SEEK_END) != 0) { std::fclose(file); error = "ファイルを読み取れません"; return false; }
        const long length = std::ftell(file);
        if (length < 22 || static_cast<unsigned long>(length) > MaxArchiveBytes || std::fseek(file, 0, SEEK_SET) != 0) {
            std::fclose(file); error = "プロジェクトファイルのサイズが不正です"; return false;
        }
        bytes.resize(length);
        const bool ok = std::fread(bytes.data(), 1, bytes.size(), file) == bytes.size();
        std::fclose(file);
        if (!ok) error = "プロジェクトファイルを読み取れませんでした";
        return ok;
    }

    bool WriteArchive(const std::string &path, const std::string &xml, std::string &error) {
        const std::string entry = "qgis-nx.qgs";
        const auto *data = reinterpret_cast<const unsigned char *>(xml.data());
        const unsigned long crc = crc32(0L, data, xml.size());
        std::vector<unsigned char> zip;
        zip.reserve(xml.size() + 128);
        Put32(zip, 0x04034b50); Put16(zip, 20); Put16(zip, 0); Put16(zip, 0);
        Put16(zip, 0); Put16(zip, 0x21); Put32(zip, crc);
        Put32(zip, xml.size()); Put32(zip, xml.size()); Put16(zip, entry.size()); Put16(zip, 0);
        zip.insert(zip.end(), entry.begin(), entry.end());
        zip.insert(zip.end(), data, data + xml.size());
        const unsigned long central_offset = zip.size();
        Put32(zip, 0x02014b50); Put16(zip, 20); Put16(zip, 20); Put16(zip, 0); Put16(zip, 0);
        Put16(zip, 0); Put16(zip, 0x21); Put32(zip, crc);
        Put32(zip, xml.size()); Put32(zip, xml.size()); Put16(zip, entry.size());
        Put16(zip, 0); Put16(zip, 0); Put16(zip, 0); Put16(zip, 0); Put32(zip, 0);
        Put32(zip, 0); zip.insert(zip.end(), entry.begin(), entry.end());
        const unsigned long central_size = zip.size() - central_offset;
        Put32(zip, 0x06054b50); Put16(zip, 0); Put16(zip, 0); Put16(zip, 1); Put16(zip, 1);
        Put32(zip, central_size); Put32(zip, central_offset); Put16(zip, 0);

        const std::string temporary = path + ".tmp";
        FILE *file = std::fopen(temporary.c_str(), "wb");
        if (!file) { error = "プロジェクトの保存先を開けませんでした"; return false; }
        const bool ok = std::fwrite(zip.data(), 1, zip.size(), file) == zip.size() && std::fflush(file) == 0;
        std::fclose(file);
        if (!ok) { std::remove(temporary.c_str()); error = "プロジェクトを書き込めませんでした"; return false; }
        struct stat existing = {};
        const bool had_previous = stat(path.c_str(), &existing) == 0;
        const std::string backup = path + ".bak";
        if (had_previous) {
            std::remove(backup.c_str());
            if (std::rename(path.c_str(), backup.c_str()) != 0) {
                std::remove(temporary.c_str()); error = "既存のプロジェクトを退避できませんでした"; return false;
            }
        }
        if (std::rename(temporary.c_str(), path.c_str()) != 0) {
            if (had_previous) std::rename(backup.c_str(), path.c_str());
            std::remove(temporary.c_str()); error = "プロジェクトファイルを置き換えられませんでした"; return false;
        }
        if (had_previous) std::remove(backup.c_str());
        return true;
    }

    std::string QgisUrl(std::string url) {
        size_t position = 0;
        while ((position = url.find('{', position)) != std::string::npos) { url.replace(position, 1, "%7B"); position += 3; }
        position = 0;
        while ((position = url.find('}', position)) != std::string::npos) { url.replace(position, 1, "%7D"); position += 3; }
        return url;
    }

    std::string AppUrl(std::string url) {
        size_t position = 0;
        while ((position = url.find("%7B", position)) != std::string::npos) { url.replace(position, 3, "{"); position++; }
        position = 0;
        while ((position = url.find("%7D", position)) != std::string::npos) { url.replace(position, 3, "}"); position++; }
        return url;
    }

    std::string LayerId(const ProjectLayer &layer, size_t index) {
        unsigned long long hash = 1469598103934665603ULL;
        for (const unsigned char c : layer.url) { hash ^= c; hash *= 1099511628211ULL; }
        char suffix[32]; std::snprintf(suffix, sizeof(suffix), "_%zu_%08llx", index, hash & 0xffffffffULL);
        std::string id = "qgis_nx";
        for (const unsigned char c : layer.name) {
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') id += c;
            else if (id.size() < 20) id += '_';
        }
        id += suffix;
        return id;
    }

    std::string BuildQgs(const ProjectState &state) {
        const std::string crs = CrsTransform::IsSupported(state.crs) ? state.crs : "EPSG:3857";
        const std::string epsg = crs.substr(crs.find(':') + 1);
        const bool geographic = crs == "EPSG:4326" || crs == "EPSG:4612" || crs == "EPSG:6668";
        const double world_pixels = 256.0 * (1 << BaseZoom);
        const double center_mx = state.center_x / world_pixels * (2.0 * EarthHalf);
        const double center_my = -state.center_y / world_pixels * (2.0 * EarthHalf);
        const double scale = std::max(0.01, state.zoom_percent / 100.0);
        const double map_unit_per_pixel = (2.0 * EarthHalf) / world_pixels;
        const double half_width = (930.0 / (2.0 * scale)) * map_unit_per_pixel;
        const double half_height = (754.0 / (2.0 * scale)) * map_unit_per_pixel;
        double xmin = center_mx - half_width;
        double xmax = center_mx + half_width;
        double ymin = center_my - half_height;
        double ymax = center_my + half_height;
        if (crs != "EPSG:3857") {
            xmin = ymin = std::numeric_limits<double>::infinity();
            xmax = ymax = -std::numeric_limits<double>::infinity();
            for (const Coordinate &corner : std::array<Coordinate, 4>{{
                    { center_mx - half_width, center_my - half_height },
                    { center_mx - half_width, center_my + half_height },
                    { center_mx + half_width, center_my - half_height },
                    { center_mx + half_width, center_my + half_height } }}) {
                Coordinate projected{};
                if (!CrsTransform::Transform(corner, "EPSG:3857", crs, projected)) continue;
                xmin = std::min(xmin, projected.x);
                xmax = std::max(xmax, projected.x);
                ymin = std::min(ymin, projected.y);
                ymax = std::max(ymax, projected.y);
            }
            if (!std::isfinite(xmin) || !std::isfinite(xmax) || !std::isfinite(ymin) || !std::isfinite(ymax)) {
                xmin = center_mx - half_width;
                xmax = center_mx + half_width;
                ymin = center_my - half_height;
                ymax = center_my + half_height;
            }
        }
        const std::string spatial_ref = "<spatialrefsys><srid>" + epsg + "</srid><authid>" + crs +
            "</authid><description>" + crs + "</description></spatialrefsys>";

        std::string xml = "<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n";
        xml += "<qgis version=\"3.40.0-Bratislava\" projectname=\"qgis-nx\" qgisNxCenterX=\"" + std::to_string(state.center_x) +
               "\" qgisNxCenterY=\"" + std::to_string(state.center_y) + "\" qgisNxZoom=\"" + std::to_string(state.zoom_percent) +
               "\" qgisNxCrs=\"" + XmlEscape(crs) + "\">\n";
        xml += "<homePath path=\"\"/><title>QGIS Nx</title>\n";
        xml += "<projectCrs>" + spatial_ref + "</projectCrs>\n";
        xml += "<layer-tree-group checked=\"Qt::Checked\" name=\"\" expanded=\"1\">\n";
        for (size_t i = 0; i < state.layers.size(); i++) {
            const auto &layer = state.layers[i];
            const std::string id = LayerId(layer, i);
            xml += "<layer-tree-layer id=\"" + id + "\" name=\"" + XmlEscape(layer.name) + "\" checked=\"" +
                   (layer.visible ? "Qt::Checked" : "Qt::Unchecked") + "\" source=\"type=xyz\" providerKey=\"wms\" expanded=\"0\"/>\n";
        }
        xml += "</layer-tree-group>\n";
        char view[512];
        std::snprintf(view, sizeof(view), "<mapcanvas name=\"theMapCanvas\" annotationsVisible=\"1\"><units>%s</units><extent><xmin>%.12f</xmin><ymin>%.12f</ymin><xmax>%.12f</xmax><ymax>%.12f</ymax></extent><rotation>0</rotation><destinationsrs>%s</destinationsrs></mapcanvas>\n",
            geographic ? "degrees" : "meters", xmin, ymin, xmax, ymax, spatial_ref.c_str());
        xml += view;
        xml += "<projectlayers>\n";
        for (size_t i = 0; i < state.layers.size(); i++) {
            const auto &layer = state.layers[i];
            const std::string id = LayerId(layer, i);
            const std::string datasource = "type=xyz&amp;url=" + XmlEscape(QgisUrl(layer.url)) + "&amp;zmax=19&amp;zmin=0&amp;crs=EPSG3857";
            xml += "<maplayer type=\"raster\" autoRefreshEnabled=\"0\" hasScaleBasedVisibilityFlag=\"0\" minScale=\"1e+8\" maxScale=\"0\" styleCategories=\"AllStyleCategories\">\n";
            xml += "<extent><xmin>-20037508.342789244</xmin><ymin>-20037508.342789244</ymin><xmax>20037508.342789244</xmax><ymax>20037508.342789244</ymax></extent>\n";
            xml += "<id>" + id + "</id><datasource>" + datasource + "</datasource><layername>" + XmlEscape(layer.name) + "</layername>\n";
            xml += "<srs><spatialrefsys><wkt>PROJCS[&quot;WGS 84 / Pseudo-Mercator&quot;]</wkt><proj4>+proj=merc +a=6378137 +b=6378137 +units=m +no_defs</proj4><srsid>3857</srsid><srid>3857</srid><authid>EPSG:3857</authid><description>WGS 84 / Pseudo-Mercator</description><projectionacronym>merc</projectionacronym><ellipsoidacronym>WGS84</ellipsoidacronym><geographicflag>false</geographicflag></spatialrefsys></srs>\n";
            xml += "<provider>wms</provider><noData><noDataList useSrcNoData=\"0\" bandNo=\"1\"/></noData><map-layer-style-manager current=\"default\"><map-layer-style name=\"default\"/></map-layer-style-manager><flags><Identifiable>1</Identifiable><Removable>1</Removable><Searchable>1</Searchable></flags><customproperties><property value=\"Undefined\" key=\"identify/format\"/></customproperties>\n";
            xml += "<pipe><provider><resampling enabled=\"false\" zoomedInResamplingMethod=\"nearestNeighbour\" zoomedOutResamplingMethod=\"nearestNeighbour\" maxOversampling=\"2\"/></provider><rasterrenderer band=\"1\" type=\"singlebandcolordata\" nodataColor=\"\" alphaBand=\"-1\" opacity=\"1\"><rasterTransparency/><minMaxOrigin><limits>None</limits><extent>WholeRaster</extent><statAccuracy>Estimated</statAccuracy><cumulativeCutLower>0.02</cumulativeCutLower><cumulativeCutUpper>0.98</cumulativeCutUpper><stdDevFactor>2</stdDevFactor></minMaxOrigin></rasterrenderer><brightnesscontrast brightness=\"0\" gamma=\"1\" contrast=\"0\"/><huesaturation colorizeBlue=\"128\" grayscaleMode=\"0\" colorizeStrength=\"100\" colorizeRed=\"255\" colorizeOn=\"0\" colorizeGreen=\"128\" saturation=\"0\"/><rasterresampler maxOversampling=\"2\"/><resamplingStage>resamplingFilter</resamplingStage></pipe><blendMode>0</blendMode></maplayer>\n";
        }
        xml += "</projectlayers><layerorder>";
        for (size_t i = 0; i < state.layers.size(); i++) xml += "<layer id=\"" + LayerId(state.layers[i], i) + "\"/>";
        xml += "</layerorder><properties><Paths><Absolute type=\"bool\">false</Absolute></Paths><SpatialRefSys><ProjectionsEnabled type=\"int\">1</ProjectionsEnabled></SpatialRefSys></properties><visibility-presets/><transformContext/><projectMetadata><identifier/><parentidentifier/><language/><type/><title>QGIS Nx</title><abstract/><links/><author>QGIS Nx</author><creation/></projectMetadata><Annotations/><Layouts/><Bookmarks/><ProjectViewSettings UseProjectScales=\"0\"><Scales/><DefaultViewExtent xmin=\"";
        char ext[512];
        std::snprintf(ext, sizeof(ext), "%.12f\" ymin=\"%.12f\" xmax=\"%.12f\" ymax=\"%.12f\">%s</DefaultViewExtent></ProjectViewSettings></qgis>\n",
            xmin, ymin, xmax, ymax, spatial_ref.c_str());
        xml += ext;
        return xml;
    }

    bool DecodeDataSource(const std::string &datasource, std::string &url) {
        const size_t start = datasource.find("type=xyz&url=");
        if (start == std::string::npos) return false;
        const size_t url_start = start + std::strlen("type=xyz&url=");
        size_t end = datasource.find("&zmax=", url_start);
        if (end == std::string::npos) end = datasource.find("&zmin=", url_start);
        if (end == std::string::npos) end = datasource.find("&crs=", url_start);
        if (end == std::string::npos) end = datasource.size();
        url = AppUrl(datasource.substr(url_start, end - url_start));
        return !url.empty();
    }

    double NumberTag(const std::string &xml, const std::string &tag, double fallback) {
        const std::string value = TagText(xml, tag);
        if (value.empty()) return fallback;
        char *end = nullptr;
        const double number = std::strtod(value.c_str(), &end);
        return end == value.c_str() ? fallback : number;
    }
}

bool ProjectFileService::Load(const std::string &path, ProjectState &state, std::string &error) {
    std::vector<unsigned char> archive;
    if (!ReadArchive(path, archive, error)) return false;
    std::string xml;
    if (!ExtractQgs(archive, xml)) { error = "QGZ内に読み取れるQGSプロジェクトがありません"; return false; }

    ProjectState loaded;
    std::map<std::string, ProjectLayer> by_id;
    size_t position = 0;
    while ((position = xml.find("<maplayer", position)) != std::string::npos) {
        const size_t end = xml.find("</maplayer>", position);
        if (end == std::string::npos) break;
        const size_t block_end = end + std::strlen("</maplayer>");
        const std::string block = xml.substr(position, block_end - position);
        const std::string datasource = TagText(block, "datasource");
        ProjectLayer layer;
        if (DecodeDataSource(datasource, layer.url)) {
            layer.name = TagText(block, "layername");
            if (layer.name.empty()) layer.name = "XYZ Tile";
            layer.visible = true;
            const std::string id = TagText(block, "id");
            by_id[id] = layer;
        }
        position = block_end;
    }
    std::vector<std::string> ordered_ids;
    position = 0;
    while ((position = xml.find("<layer-tree-layer", position)) != std::string::npos) {
        const size_t end = xml.find('>', position);
        if (end == std::string::npos) break;
        const std::string element = xml.substr(position, end - position + 1);
        const std::string id = Attribute(element, "id");
        auto layer = by_id.find(id);
        if (layer != by_id.end()) {
            layer->second.visible = Attribute(element, "checked") != "Qt::Unchecked" && Attribute(element, "checked") != "0";
            ordered_ids.push_back(id);
        }
        position = end + 1;
    }
    for (const auto &id : ordered_ids) loaded.layers.push_back(by_id[id]);
    for (const auto &entry : by_id) {
        if (std::find(ordered_ids.begin(), ordered_ids.end(), entry.first) == ordered_ids.end()) loaded.layers.push_back(entry.second);
    }

    const std::string center_x = Attribute(xml.substr(0, xml.find('>') + 1), "qgisNxCenterX");
    const std::string center_y = Attribute(xml.substr(0, xml.find('>') + 1), "qgisNxCenterY");
    const std::string zoom = Attribute(xml.substr(0, xml.find('>') + 1), "qgisNxZoom");
    const std::string crs = Attribute(xml.substr(0, xml.find('>') + 1), "qgisNxCrs");
    if (!crs.empty()) loaded.crs = crs;
    if (crs.empty()) {
        const size_t project_crs_start = xml.find("<projectCrs>");
        const size_t project_crs_end = project_crs_start == std::string::npos
            ? std::string::npos : xml.find("</projectCrs>", project_crs_start);
        if (project_crs_end != std::string::npos) {
            const std::string project_crs = xml.substr(project_crs_start, project_crs_end - project_crs_start);
            const std::string auth_id = TagText(project_crs, "authid");
            if (CrsTransform::IsSupported(auth_id)) loaded.crs = auth_id;
        }
    }
    if (!CrsTransform::IsSupported(loaded.crs)) loaded.crs = "EPSG:3857";
    if (!center_x.empty() && !center_y.empty() && !zoom.empty()) {
        loaded.center_x = std::strtod(center_x.c_str(), nullptr);
        loaded.center_y = std::strtod(center_y.c_str(), nullptr);
        loaded.zoom_percent = static_cast<unsigned int>(std::strtoul(zoom.c_str(), nullptr, 10));
    } else {
        const size_t canvas_start = xml.find("<mapcanvas");
        const size_t canvas_end = canvas_start == std::string::npos ? std::string::npos : xml.find("</mapcanvas>", canvas_start);
        const std::string canvas = canvas_end == std::string::npos ? xml : xml.substr(canvas_start, canvas_end - canvas_start);
        const double xmin = NumberTag(canvas, "xmin", -EarthHalf);
        const double xmax = NumberTag(canvas, "xmax", EarthHalf);
        const double ymin = NumberTag(canvas, "ymin", -EarthHalf);
        const double ymax = NumberTag(canvas, "ymax", EarthHalf);
        const double world_meters = 2.0 * EarthHalf;
        double mercator_xmin = xmin;
        double mercator_xmax = xmax;
        double mercator_ymin = ymin;
        double mercator_ymax = ymax;
        if (loaded.crs != "EPSG:3857") {
            mercator_xmin = mercator_ymin = std::numeric_limits<double>::infinity();
            mercator_xmax = mercator_ymax = -std::numeric_limits<double>::infinity();
            for (const Coordinate &corner : std::array<Coordinate, 4>{{
                    { xmin, ymin }, { xmin, ymax }, { xmax, ymin }, { xmax, ymax } }}) {
                Coordinate projected{};
                if (!CrsTransform::Transform(corner, loaded.crs, "EPSG:3857", projected)) continue;
                mercator_xmin = std::min(mercator_xmin, projected.x);
                mercator_xmax = std::max(mercator_xmax, projected.x);
                mercator_ymin = std::min(mercator_ymin, projected.y);
                mercator_ymax = std::max(mercator_ymax, projected.y);
            }
            if (!std::isfinite(mercator_xmin) || !std::isfinite(mercator_xmax) ||
                !std::isfinite(mercator_ymin) || !std::isfinite(mercator_ymax)) {
                mercator_xmin = xmin; mercator_xmax = xmax;
                mercator_ymin = ymin; mercator_ymax = ymax;
                loaded.crs = "EPSG:3857";
            }
        }
        loaded.center_x = ((mercator_xmin + mercator_xmax) / 2.0) / world_meters * (256.0 * (1 << BaseZoom));
        loaded.center_y = -((mercator_ymin + mercator_ymax) / 2.0) / world_meters * (256.0 * (1 << BaseZoom));
        const double width = std::max(1.0, mercator_xmax - mercator_xmin);
        loaded.zoom_percent = static_cast<unsigned int>(std::clamp(std::lround((930.0 * (world_meters / (256.0 * (1 << BaseZoom))) / width) * 100.0), 25L, 204800L));
    }
    if (loaded.zoom_percent == 0) loaded.zoom_percent = 100;
    state = std::move(loaded);
    return true;
}

bool ProjectFileService::Save(const std::string &path, const ProjectState &state, std::string &error) {
    return WriteArchive(path, BuildQgs(state), error);
}
