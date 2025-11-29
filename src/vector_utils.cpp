#include "vector_utils.hpp"

Vector2 direction_to_vector2(Direction direction) {
    switch (direction) {
        case Direction::DOWN:      return {0.0f, 1.0f};
        case Direction::DOWNRIGHT: return {1.0f, 1.0f};
        case Direction::RIGHT:     return {1.0f, 0.0f};
        case Direction::UPRIGHT:   return {1.0f, -1.0f};
        case Direction::UP:        return {0.0f, -1.0f};
        case Direction::UPLEFT:    return {-1.0f, -1.0f};
        case Direction::LEFT:      return {-1.0f, 0.0f};
        case Direction::DOWNLEFT:  return {-1.0f, 1.0f};
        default:                   return {0.0f, 0.0f};
    }
}

Direction opposite_direction(Direction direction) {
    switch (direction) {
        case Direction::DOWN:      return Direction::UP;
        case Direction::DOWNRIGHT: return Direction::UPLEFT;
        case Direction::RIGHT:     return Direction::LEFT;
        case Direction::UPRIGHT:   return Direction::DOWNLEFT;
        case Direction::UP:        return Direction::DOWN;
        case Direction::UPLEFT:    return Direction::DOWNRIGHT;
        case Direction::LEFT:      return Direction::RIGHT;
        case Direction::DOWNLEFT:  return Direction::UPRIGHT;
        default:                   return direction;
    }
}

Direction vector_to_direction(Vector2 vector) {
    if (vector.x == 0.0f && vector.y == 1.0f)       return Direction::DOWN;
    if (vector.x == 1.0f && vector.y == 1.0f)       return Direction::DOWNRIGHT;
    if (vector.x == 1.0f && vector.y == 0.0f)       return Direction::RIGHT;
    if (vector.x == 1.0f && vector.y == -1.0f)      return Direction::UPRIGHT;
    if (vector.x == 0.0f && vector.y == -1.0f)      return Direction::UP;
    if (vector.x == -1.0f && vector.y == -1.0f)     return Direction::UPLEFT;
    if (vector.x == -1.0f && vector.y == 0.0f)      return Direction::LEFT;
    if (vector.x == -1.0f && vector.y == 1.0f)      return Direction::DOWNLEFT;
    return Direction::DOWN;
}

