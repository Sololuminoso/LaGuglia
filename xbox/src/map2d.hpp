#ifndef MAP2D_HPP
#define MAP2D_HPP

#include "types.hpp"

namespace Map2D {

ActMap generateActMap(int actNumber);
bool isNodeReachable(const ActMap& map, int floor, int col);

} // namespace Map2D

#endif
