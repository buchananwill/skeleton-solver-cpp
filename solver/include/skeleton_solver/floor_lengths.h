#pragma once

#include "strong_value.h"

namespace skeleton_solver
{
using perceptual_floor_length = strong_value<struct perceptual_floor_length_tag, double>; // unit space
using noise_floor_length = strong_value<struct noise_floor_length_tag, double>;           // unit space
}
