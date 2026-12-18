#pragma once

#include "strong_value.h"

namespace skeleton_solver
{
using node_id = strong_value<struct node_id_tag, int>;
using edge_id = strong_value<struct edge_id_tag, int>;
using exterior_id = strong_value<struct exterior_id_tag, int>; // an exterior node and its edge share one
}
