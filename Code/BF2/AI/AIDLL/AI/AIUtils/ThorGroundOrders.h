// [CHOSEN, not recovered] Android local co-op. See docs/android-thor/BOT-ROUTING.md.
// The existing path search still owns the route. These checks only choose its endpoint.
#pragma once
#include "../Main/IAIPathfinding.h"
#include "../../../../Game/ThorCoop.h"
#include <cmath>

namespace dice { namespace hfe { namespace ai { namespace thor {

inline bool finitePoint(const Vec3& p)
{
    return std::isfinite(p.x) && std::isfinite(p.y) && std::isfinite(p.z);
}

inline float separationSq(const Vec3& a, const Vec3& b)
{
    const float x = a.x - b.x, y = a.y - b.y, z = a.z - b.z;
    return x * x + y * y + z * z;
}

// Query the active equipment map, never an island number copied from a flag.
// A polygon on the other bank of a river can be valid but disconnected.
template<class Mesh>
class GroundRoute
{
    Mesh& mesh;
    int map, equipment;
    unsigned int origin;

    unsigned int island(const Vec3& point) const
    {
        unsigned int poly = ~0u, id = ~0u;
        unsigned char material;
        if (!finitePoint(point) || !mesh.getPolygon(point, map, poly, id, equipment)
            || id == ~0u || poly == ~0u || !mesh.getMaterial(map, id, poly, material)
            || material == 5)
            return ~0u;
        return id;
    }

public:
    GroundRoute(Mesh& nav, int layer, int type, const Vec3& from)
        : mesh(nav), map(layer), equipment(type), origin(~0u)
    {
        if (map >= 0 && mesh.isMapUsed(map))
            origin = island(from);
    }

    bool anchored() const { return origin != ~0u; }
    bool accepts(const Vec3& point) const { return anchored() && island(point) == origin; }

    // Try a bounded segment, nearest the preferred point first. On failure leave
    // the caller's destination untouched. The native line sampler can overshoot.
    bool segment(const Vec3& preferred, const Vec3& end, Vec3& destination) const
    {
        if (!anchored() || !finitePoint(preferred) || !finitePoint(end)) return false;
        for (int i = 0; i < 10; ++i) {
            const float t = i / 9.0f;
            const Vec3 p = {preferred.x + (end.x - preferred.x) * t,
                            preferred.y + (end.y - preferred.y) * t,
                            preferred.z + (end.z - preferred.z) * t};
            if (!accepts(p)) continue;
            destination = p;
            return true;
        }
        return false;
    }

    // Both endpoints are behind the existing impact reference and in the
    // weapon's range band. Avoid walking all the way to an unreachable target.
    bool firingPoint(const Vec3& aim, const Vec3& direction, float near, float far,
                     bool tooClose, Vec3& destination) const
    {
        if (!std::isfinite(near) || !std::isfinite(far) || near < 0 || far < near ||
            !finitePoint(direction) || separationSq(direction, {0, 0, 0}) < 0.99f)
            return false;
        const float margin = std::fmin(3.0f, (far - near) * 0.5f);
        auto position = [&](float distance) -> Vec3 {
            return {aim.x - distance * direction.x, aim.y - distance * direction.y,
                    aim.z - distance * direction.z};
        };
        const Vec3 preferred = position(tooClose ? near + margin : far - margin);
        return segment(preferred, position(tooClose ? far : near), destination)
            || segment(preferred, position(tooClose ? near : far), destination);
    }

    // Preserve dispersion for a squad. Try the near edge and two flanks when
    // authored order markers or random points fall outside the connected mesh.
    template<class Scatter>
    bool capture(const Vec3& from, const Vec3& centre, float radius,
                 Scatter scatter, Vec3& destination) const
    {
        if (!anchored() || !finitePoint(centre) || !std::isfinite(radius) || radius <= 0) return false;
        const float inner = 0.8f * radius;
        if (separationSq(from, centre) <= inner * inner) {
            destination = from;
            return true;
        }
        for (int i = 0; i < 8; ++i) {
            Vec3 candidate = centre;
            scatter(candidate);
            if (separationSq(candidate, centre) <= inner * inner && accepts(candidate)) {
                destination = candidate;
                return true;
            }
        }
        const float dx = from.x - centre.x, dz = from.z - centre.z;
        const float distance = std::sqrt(dx * dx + dz * dz);
        const float x = distance > 0.001f ? dx / distance : 1.0f;
        const float z = distance > 0.001f ? dz / distance : 0.0f;
        for (float fraction : {0.75f, 0.40f}) {
            const float r = radius * fraction;
            const Vec3 ring[] = {{centre.x + x * r, centre.y, centre.z + z * r},
                                 {centre.x - z * r, centre.y, centre.z + x * r},
                                 {centre.x + z * r, centre.y, centre.z - x * r},
                                 {centre.x - x * r, centre.y, centre.z - z * r}};
            for (const Vec3& point : ring)
                if (accepts(point)) { destination = point; return true; }
        }
        if (!accepts(centre)) return false;
        destination = centre;
        return true;
    }
};

// The dynamic chase is retained for a target on the driver's island.
// Otherwise stop at a reachable firing position. Keep the normal logic on
// maps with no ground navigation at the vehicle's current location.
template<class Mesh>
inline bool follow(Mesh& nav, int map, int equipment, const Vec3& from, const Vec3& target,
                   Vec3& approach, bool assisted)
{
    if (assisted) {
        const GroundRoute<Mesh> route(nav, map, equipment, from);
        if (route.anchored()) {
            if (route.accepts(target)) return true;
            if (!route.segment(target, from, approach)) approach = from;
            return false;
        }
    }
    if (map < 0) return true;
    if (!nav.isMapUsed(map)) { approach = from; return false; }
    if (nav.isValidPosition(map, equipment, target, true)) return true;
    unsigned int polygon, island;
    const bool found = nav.findClosestValidPolygon(polygon, island, approach, map, target, from, 10, equipment);
    if (assisted && !found) approach = from;
    return false;
}

// All three axes are signed. In particular, reversing with no yaw must not
// disappear when compared with a zero sprint input.
inline float effort(float throttle, float sprint, float yaw)
{
    return std::fmax(std::fabs(throttle), std::fmax(std::fabs(sprint), std::fabs(yaw)));
}

// Only shorten a retry when there has been sustained drive input and almost
// no displacement. Keep the normal turn, slow progress and idle allowances.
inline bool blocked(bool infantry, float drive, float distanceSq, double seconds)
{
    return std::fabs(drive) > 0.1f && distanceSq <= 0.25f && seconds >= (infantry ? 4.0 : 7.0);
}

// The caller has already intersected the obstacle sphere with the projected
// lane. Allow 1.25 s of closing time plus a buffer, respecting stricter limits.
inline float trafficLimit(float limit, bool friendly, float alignment,
                          float clearance, float forwardSpeed, float leadSpeed)
{
    if (!friendly || alignment < 0.75f || forwardSpeed <= 2.0f || clearance > 15.0f ||
        !std::isfinite(clearance) || !std::isfinite(leadSpeed))
        return limit;
    const float allowed = std::fmax(0.0f, leadSpeed) + std::fmax(0.0f, clearance - 1.5f) / 1.25f;
    return allowed < forwardSpeed && allowed < limit ? allowed : limit;
}

}}}} // namespace dice::hfe::ai::thor
