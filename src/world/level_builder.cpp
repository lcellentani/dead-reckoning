#include "world/level_builder.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <glm/common.hpp>
#include <glm/geometric.hpp>
#include <glm/vector_relational.hpp>
#include <stdexcept>
#include <utility>

namespace dr::world {

namespace {

// Marks a portal until connect_portals() finds the cell behind it.
constexpr int kNotConnected = -2;

// How far an opening may be from the plane of its wall, in metres.
constexpr float kInPlane = 1e-3f;

// Rounds to 1/1024 m. Two calculations of the same corner can differ in the last digit, which would leave a crack or a
// sliver of wall. After rounding they are equal, and a float holds the result exactly.
glm::vec3 snapped(glm::vec3 point) {
    return glm::round(point * 1024.0f) / 1024.0f;
}

Quad snapped(Quad quad) {
    std::ranges::transform(quad, quad.begin(), [](glm::vec3 corner) { return snapped(corner); });
    return quad;
}

Box snapped(const Box& box) {
    return {.min = snapped(box.min), .max = snapped(box.max)};
}

// Floors dark and ceilings light, so that up and down can be told apart, and corners can be seen.
glm::vec3 shaded(glm::vec3 color, glm::vec3 normal) {
    return color * (0.8f + 0.1f * std::abs(normal.x) - 0.25f * normal.y);
}

Face make_wall(std::vector<glm::vec3> corners, glm::vec3 color) {
    Face face = make_face(std::move(corners), color);
    face.color = shaded(color, face.normal);
    return face;
}

Face make_portal(std::vector<glm::vec3> corners) {
    Face face = make_face(std::move(corners), glm::vec3{0.0f});
    face.portal_to = kNotConnected;
    return face;
}

// Puts the corners in the order that makes the face point towards `inside`.
std::vector<glm::vec3> facing(const Quad& quad, glm::vec3 inside) {
    std::vector<glm::vec3> corners(quad.begin(), quad.end());
    if (glm::dot(glm::cross(quad[1] - quad[0], quad[2] - quad[1]), inside - quad[0]) < 0.0f) {
        std::ranges::reverse(corners);
    }
    return corners;
}

glm::vec3 center_of(std::span<const glm::vec3> corners) {
    glm::vec3 sum{0.0f};
    for (const glm::vec3 corner : corners) {
        sum += corner;
    }
    return sum / static_cast<float>(corners.size());
}

bool lies_within(const Quad& opening, const Face& wall) {
    return std::ranges::all_of(opening, [&](glm::vec3 corner) {
        if (std::abs(distance_to_plane(wall, corner)) > kInPlane) {
            return false;
        }
        for (std::size_t i = 0; i < wall.corners.size(); ++i) {
            const glm::vec3 edge = wall.corners[(i + 1) % wall.corners.size()] - wall.corners[i];
            const glm::vec3 inwards = glm::normalize(glm::cross(wall.normal, edge));
            if (glm::dot(corner - wall.corners[i], inwards) < -kInPlane) {
                return false;
            }
        }
        return true;
    });
}

// Four walls around the opening, like a picture frame, and the portal in the middle.
void append_wall_with_opening(Cell& cell, const Face& wall, const Quad& opening, glm::vec3 color) {
    const glm::vec3 wall_center = center_of(wall.corners);
    const glm::vec3 opening_center = center_of(opening);
    // The opening's corners, each in the place of the wall corner that lies in the same direction.
    std::vector<glm::vec3> inner;
    for (const glm::vec3 outer : wall.corners) {
        inner.push_back(*std::ranges::max_element(
            opening, {}, [&](glm::vec3 corner) { return glm::dot(corner - opening_center, outer - wall_center); }));
    }
    for (std::size_t i = 0; i < wall.corners.size(); ++i) {
        const std::size_t next = (i + 1) % wall.corners.size();
        const bool fills_wall = wall.corners[i] == inner[i] && wall.corners[next] == inner[next];
        if (!fills_wall) {
            cell.faces.push_back(make_wall({wall.corners[i], wall.corners[next], inner[next], inner[i]}, color));
        }
    }
    cell.faces.push_back(make_portal(inner));
}

// Where to cut the room along one axis: at its own sides and at those of every obstacle.
std::vector<float> cuts_along(int axis, const Box& room, std::span<const Box> obstacles) {
    std::vector<float> cuts{room.min[axis], room.max[axis]};
    for (const Box& obstacle : obstacles) {
        cuts.push_back(glm::clamp(obstacle.min[axis], room.min[axis], room.max[axis]));
        cuts.push_back(glm::clamp(obstacle.max[axis], room.min[axis], room.max[axis]));
    }
    std::ranges::sort(cuts);
    const auto repeated = std::ranges::unique(cuts);
    cuts.erase(repeated.begin(), repeated.end());
    return cuts;
}

bool contains(const Box& box, glm::vec3 point) {
    return glm::all(glm::greaterThan(point, box.min)) && glm::all(glm::lessThan(point, box.max));
}

// One of the six sides of a box, facing into it.
Quad side_of(const Box& box, int axis, bool at_max) {
    const int b = (axis + 1) % 3;
    const int c = (axis + 2) % 3;
    Quad quad;
    for (std::size_t i = 0; i < quad.size(); ++i) {
        quad[i][axis] = at_max ? box.max[axis] : box.min[axis];
        quad[i][b] = i == 1 || i == 2 ? box.max[b] : box.min[b];
        quad[i][c] = i >= 2 ? box.max[c] : box.min[c];
    }
    if (at_max) {
        std::ranges::reverse(quad);
    }
    return quad;
}

bool same_corners(const Face& a, const Face& b) {
    return a.corners.size() == b.corners.size() && std::ranges::is_permutation(a.corners, b.corners);
}

}  // namespace

Box box_around(glm::vec3 center, glm::vec3 size) {
    return {.min = center - 0.5f * size, .max = center + 0.5f * size};
}

void add_room(std::vector<Cell>& cells, const Box& unsnapped_room, std::span<const Box> unsnapped_obstacles,
              std::span<const Quad> unsnapped_openings, const RoomColors& colors) {
    const Box room = snapped(unsnapped_room);
    std::vector<Box> obstacles;
    for (const Box& obstacle : unsnapped_obstacles) {
        obstacles.push_back(snapped(obstacle));
    }
    std::vector<Quad> openings;
    for (const Quad& opening : unsnapped_openings) {
        openings.push_back(snapped(opening));
    }

    const std::array<std::vector<float>, 3> cuts{cuts_along(0, room, obstacles), cuts_along(1, room, obstacles),
                                                 cuts_along(2, room, obstacles)};
    const auto is_solid = [&](glm::vec3 point) {
        return std::ranges::any_of(obstacles, [&](const Box& obstacle) { return contains(obstacle, point); });
    };
    std::size_t openings_placed = 0;

    for (std::size_t x = 0; x + 1 < cuts[0].size(); ++x) {
        for (std::size_t y = 0; y + 1 < cuts[1].size(); ++y) {
            for (std::size_t z = 0; z + 1 < cuts[2].size(); ++z) {
                const std::array<std::size_t, 3> index{x, y, z};
                const Box box{.min = {cuts[0][x], cuts[1][y], cuts[2][z]},
                              .max = {cuts[0][x + 1], cuts[1][y + 1], cuts[2][z + 1]}};
                const glm::vec3 center = 0.5f * (box.min + box.max);
                if (is_solid(center)) {
                    continue;
                }
                Cell cell;
                for (int side = 0; side < 6; ++side) {
                    const int axis = side / 2;
                    const bool at_max = side % 2 == 1;
                    const Quad quad = side_of(box, axis, at_max);
                    const std::vector<glm::vec3> corners(quad.begin(), quad.end());

                    const auto& axis_cuts = cuts[static_cast<std::size_t>(axis)];
                    const std::size_t i = index[static_cast<std::size_t>(axis)];
                    if (at_max ? i + 2 == axis_cuts.size() : i == 0) {
                        const Face wall = make_wall(corners, colors.walls);
                        const auto is_in_wall = [&](const Quad& candidate) { return lies_within(candidate, wall); };
                        const auto opening = std::ranges::find_if(openings, is_in_wall);
                        if (opening != openings.end()) {
                            if (std::any_of(opening + 1, openings.end(), is_in_wall)) {
                                throw std::invalid_argument("add_room: two openings are in the same wall of one cell");
                            }
                            append_wall_with_opening(cell, wall, *opening, colors.walls);
                            ++openings_placed;
                        } else {
                            cell.faces.push_back(wall);
                        }
                        continue;
                    }
                    glm::vec3 behind = center;
                    behind[axis] = at_max ? 0.5f * (axis_cuts[i + 1] + axis_cuts[i + 2])
                                          : 0.5f * (axis_cuts[i - 1] + axis_cuts[i]);
                    cell.faces.push_back(is_solid(behind) ? make_wall(corners, colors.obstacles)
                                                          : make_portal(corners));
                }
                cells.push_back(std::move(cell));
            }
        }
    }
    if (openings_placed != openings.size()) {
        throw std::invalid_argument("add_room: an opening is not inside one wall, or crosses the edge of an obstacle");
    }
}

void add_tunnel(std::vector<Cell>& cells, std::span<const Quad> rings, glm::vec3 color) {
    for (std::size_t piece = 0; piece + 1 < rings.size(); ++piece) {
        const Quad from = snapped(rings[piece]);
        const Quad to = snapped(rings[piece + 1]);
        const glm::vec3 center = 0.5f * (center_of(from) + center_of(to));
        // Every other piece is darker, which makes speed easier to see.
        const glm::vec3 piece_color = piece % 2 == 0 ? color : 0.75f * color;

        Cell cell;
        cell.faces.push_back(make_portal(facing(from, center)));
        cell.faces.push_back(make_portal(facing(to, center)));
        for (std::size_t i = 0; i < from.size(); ++i) {
            const std::size_t next = (i + 1) % from.size();
            cell.faces.push_back(make_wall(facing({from[i], from[next], to[next], to[i]}, center), piece_color));
        }
        cells.push_back(std::move(cell));
    }
}

void connect_portals(std::vector<Cell>& cells) {
    for (std::size_t from = 0; from < cells.size(); ++from) {
        for (Face& face : cells[from].faces) {
            if (face.portal_to != kNotConnected) {
                continue;
            }
            for (std::size_t to = 0; to < cells.size() && face.portal_to == kNotConnected; ++to) {
                if (to != from && std::ranges::any_of(cells[to].faces, [&](const Face& other) {
                        return other.portal_to != kWall && same_corners(face, other);
                    })) {
                    face.portal_to = static_cast<int>(to);
                }
            }
            if (face.portal_to == kNotConnected) {
                throw std::invalid_argument("connect_portals: a portal leads nowhere");
            }
        }
    }
}

}  // namespace dr::world
