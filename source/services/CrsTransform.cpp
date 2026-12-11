#include <CrsTransform.hpp>
#include <algorithm>
#include <array>
#include <cmath>

namespace {
    constexpr double Pi = 3.14159265358979323846;
    constexpr double DegreesToRadians = Pi / 180.0;
    constexpr double RadiansToDegrees = 180.0 / Pi;
    constexpr double SemiMajor = 6378137.0;
    constexpr double WgsInverseFlattening = 298.257223563;
    constexpr double GrsInverseFlattening = 298.257222101;
    constexpr double WebMercatorLimit = 85.0511287798066;

    enum class Kind { Geographic, WebMercator, WorldMercator, TransverseMercator };
    struct Definition {
        const char *id;
        Kind kind;
        double inverse_flattening;
        double central_meridian;
        double latitude_origin;
        double scale;
        double false_easting;
        double false_northing;
    };

    constexpr std::array<Definition, 10> Definitions = {{
        { "EPSG:3857", Kind::WebMercator, WgsInverseFlattening, 0.0, 0.0, 1.0, 0.0, 0.0 },
        { "EPSG:4326", Kind::Geographic, WgsInverseFlattening, 0.0, 0.0, 1.0, 0.0, 0.0 },
        { "EPSG:4612", Kind::Geographic, GrsInverseFlattening, 0.0, 0.0, 1.0, 0.0, 0.0 },
        { "EPSG:6668", Kind::Geographic, GrsInverseFlattening, 0.0, 0.0, 1.0, 0.0, 0.0 },
        { "EPSG:6675", Kind::TransverseMercator, GrsInverseFlattening, 137.1666666666667, 36.0, 0.9999, 0.0, 0.0 },
        { "EPSG:6676", Kind::TransverseMercator, GrsInverseFlattening, 138.5, 36.0, 0.9999, 0.0, 0.0 },
        { "EPSG:6677", Kind::TransverseMercator, GrsInverseFlattening, 139.8333333333333, 36.0, 0.9999, 0.0, 0.0 },
        { "EPSG:32654", Kind::TransverseMercator, WgsInverseFlattening, 141.0, 0.0, 0.9996, 500000.0, 0.0 },
        { "EPSG:32653", Kind::TransverseMercator, WgsInverseFlattening, 135.0, 0.0, 0.9996, 500000.0, 0.0 },
        { "EPSG:3395", Kind::WorldMercator, WgsInverseFlattening, 0.0, 0.0, 1.0, 0.0, 0.0 }
    }};

    const Definition *Find(const std::string &id) {
        const auto found = std::find_if(Definitions.begin(), Definitions.end(), [&id](const Definition &definition) {
            return id == definition.id;
        });
        return found == Definitions.end() ? nullptr : &*found;
    }

    double EccentricitySquared(const Definition &definition) {
        const double flattening = 1.0 / definition.inverse_flattening;
        return flattening * (2.0 - flattening);
    }

    double MeridionalArc(const double latitude, const double eccentricity_squared) {
        const double e4 = eccentricity_squared * eccentricity_squared;
        const double e6 = e4 * eccentricity_squared;
        return SemiMajor * ((1.0 - eccentricity_squared / 4.0 - 3.0 * e4 / 64.0 - 5.0 * e6 / 256.0) * latitude
            - (3.0 * eccentricity_squared / 8.0 + 3.0 * e4 / 32.0 + 45.0 * e6 / 1024.0) * std::sin(2.0 * latitude)
            + (15.0 * e4 / 256.0 + 45.0 * e6 / 1024.0) * std::sin(4.0 * latitude)
            - (35.0 * e6 / 3072.0) * std::sin(6.0 * latitude));
    }

    bool Inverse(const Coordinate &point, const Definition &definition, Coordinate &geographic) {
        const double eccentricity_squared = EccentricitySquared(definition);
        const double eccentricity = std::sqrt(eccentricity_squared);
        if (definition.kind == Kind::Geographic) {
            geographic = point;
            return std::isfinite(point.x) && std::isfinite(point.y) && std::abs(point.y) <= 90.0;
        }
        if (definition.kind == Kind::WebMercator) {
            geographic.x = point.x / SemiMajor * RadiansToDegrees;
            geographic.y = (2.0 * std::atan(std::exp(point.y / SemiMajor)) - Pi / 2.0) * RadiansToDegrees;
            return std::isfinite(geographic.x) && std::isfinite(geographic.y);
        }
        if (definition.kind == Kind::WorldMercator) {
            const double longitude = point.x / SemiMajor;
            const double psi = point.y / SemiMajor;
            double latitude = 2.0 * std::atan(std::exp(psi)) - Pi / 2.0;
            for (unsigned int i = 0; i < 10; i++) {
                const double sine = std::sin(latitude);
                const double ratio = (1.0 - eccentricity * sine) / (1.0 + eccentricity * sine);
                const double value = std::log(std::tan(Pi / 4.0 + latitude / 2.0))
                                   + eccentricity / 2.0 * std::log(ratio);
                const double derivative = (1.0 - eccentricity_squared) /
                    (std::cos(latitude) * (1.0 - eccentricity_squared * sine * sine));
                if (!std::isfinite(derivative) || derivative == 0.0) return false;
                const double delta = (value - psi) / derivative;
                latitude -= delta;
                if (std::abs(delta) < 1e-13) break;
            }
            geographic = { longitude * RadiansToDegrees, latitude * RadiansToDegrees };
            return std::isfinite(geographic.x) && std::isfinite(geographic.y) && std::abs(geographic.y) < 90.0;
        }

        const double e_prime_squared = eccentricity_squared / (1.0 - eccentricity_squared);
        const double meridional_origin = MeridionalArc(definition.latitude_origin * DegreesToRadians, eccentricity_squared);
        const double meridional = meridional_origin + (point.y - definition.false_northing) / definition.scale;
        const double mu = meridional / (SemiMajor * (1.0 - eccentricity_squared / 4.0
            - 3.0 * std::pow(eccentricity_squared, 2) / 64.0 - 5.0 * std::pow(eccentricity_squared, 3) / 256.0));
        const double e1 = (1.0 - std::sqrt(1.0 - eccentricity_squared)) /
                          (1.0 + std::sqrt(1.0 - eccentricity_squared));
        const double phi1 = mu + (3.0 * e1 / 2.0 - 27.0 * std::pow(e1, 3) / 32.0) * std::sin(2.0 * mu)
            + (21.0 * e1 * e1 / 16.0 - 55.0 * std::pow(e1, 4) / 32.0) * std::sin(4.0 * mu)
            + 151.0 * std::pow(e1, 3) / 96.0 * std::sin(6.0 * mu)
            + 1097.0 * std::pow(e1, 4) / 512.0 * std::sin(8.0 * mu);
        const double sin_phi = std::sin(phi1);
        const double cos_phi = std::cos(phi1);
        const double tan_phi = std::tan(phi1);
        const double n1 = SemiMajor / std::sqrt(1.0 - eccentricity_squared * sin_phi * sin_phi);
        const double r1 = SemiMajor * (1.0 - eccentricity_squared) /
            std::pow(1.0 - eccentricity_squared * sin_phi * sin_phi, 1.5);
        const double t1 = tan_phi * tan_phi;
        const double c1 = e_prime_squared * cos_phi * cos_phi;
        const double d = (point.x - definition.false_easting) / (n1 * definition.scale);
        const double latitude = phi1 - (n1 * tan_phi / r1) * (d * d / 2.0
            - (5.0 + 3.0 * t1 + 10.0 * c1 - 4.0 * c1 * c1 - 9.0 * e_prime_squared) * std::pow(d, 4) / 24.0
            + (61.0 + 90.0 * t1 + 298.0 * c1 + 45.0 * t1 * t1 - 252.0 * e_prime_squared
               - 3.0 * c1 * c1) * std::pow(d, 6) / 720.0);
        const double longitude = definition.central_meridian * DegreesToRadians + (d
            - (1.0 + 2.0 * t1 + c1) * std::pow(d, 3) / 6.0
            + (5.0 - 2.0 * c1 + 28.0 * t1 - 3.0 * c1 * c1 + 8.0 * e_prime_squared
               + 24.0 * t1 * t1) * std::pow(d, 5) / 120.0) / cos_phi;
        geographic = { longitude * RadiansToDegrees, latitude * RadiansToDegrees };
        return std::isfinite(geographic.x) && std::isfinite(geographic.y) && std::abs(geographic.y) < 90.0;
    }

    bool Forward(const Coordinate &geographic, const Definition &definition, Coordinate &point) {
        if (!std::isfinite(geographic.x) || !std::isfinite(geographic.y) || std::abs(geographic.y) >= 90.0) return false;
        const double longitude = geographic.x * DegreesToRadians;
        const double latitude = geographic.y * DegreesToRadians;
        if (definition.kind == Kind::Geographic) {
            point = geographic;
            return true;
        }
        if (definition.kind == Kind::WebMercator) {
            const double clamped_latitude = std::clamp(geographic.y, -WebMercatorLimit, WebMercatorLimit) * DegreesToRadians;
            point = { SemiMajor * longitude, SemiMajor * std::log(std::tan(Pi / 4.0 + clamped_latitude / 2.0)) };
            return true;
        }
        const double eccentricity_squared = EccentricitySquared(definition);
        const double eccentricity = std::sqrt(eccentricity_squared);
        if (definition.kind == Kind::WorldMercator) {
            const double sine = std::sin(latitude);
            const double ratio = (1.0 - eccentricity * sine) / (1.0 + eccentricity * sine);
            point = { SemiMajor * longitude, SemiMajor * (std::log(std::tan(Pi / 4.0 + latitude / 2.0)
                * std::pow(ratio, eccentricity / 2.0))) };
            return std::isfinite(point.x) && std::isfinite(point.y);
        }

        const double e_prime_squared = eccentricity_squared / (1.0 - eccentricity_squared);
        const double sin_phi = std::sin(latitude);
        const double cos_phi = std::cos(latitude);
        const double tan_phi = std::tan(latitude);
        const double n = SemiMajor / std::sqrt(1.0 - eccentricity_squared * sin_phi * sin_phi);
        const double t = tan_phi * tan_phi;
        const double c = e_prime_squared * cos_phi * cos_phi;
        const double a = cos_phi * (longitude - definition.central_meridian * DegreesToRadians);
        const double m = MeridionalArc(latitude, eccentricity_squared);
        const double m0 = MeridionalArc(definition.latitude_origin * DegreesToRadians, eccentricity_squared);
        point.x = definition.false_easting + definition.scale * n * (a + (1.0 - t + c) * std::pow(a, 3) / 6.0
            + (5.0 - 18.0 * t + t * t + 72.0 * c - 58.0 * e_prime_squared) * std::pow(a, 5) / 120.0);
        point.y = definition.false_northing + definition.scale * ((m - m0) + n * tan_phi * (a * a / 2.0
            + (5.0 - t + 9.0 * c + 4.0 * c * c) * std::pow(a, 4) / 24.0
            + (61.0 - 58.0 * t + t * t + 600.0 * c - 330.0 * e_prime_squared) * std::pow(a, 6) / 720.0));
        return std::isfinite(point.x) && std::isfinite(point.y);
    }
}

bool CrsTransform::IsSupported(const std::string &auth_id) {
    return Find(auth_id) != nullptr;
}

bool CrsTransform::Transform(const Coordinate &source, const std::string &source_crs,
                             const std::string &target_crs, Coordinate &target) {
    const Definition *source_definition = Find(source_crs);
    const Definition *target_definition = Find(target_crs);
    if (!source_definition || !target_definition) return false;
    if (source_crs == target_crs) {
        target = source;
        return std::isfinite(source.x) && std::isfinite(source.y);
    }
    Coordinate geographic;
    if (!Inverse(source, *source_definition, geographic)) return false;
    return Forward(geographic, *target_definition, target);
}
