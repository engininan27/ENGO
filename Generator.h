#pragma once
#include "Melody.h"

namespace engo
{
// Deterministic: the same genre, mood and seed always give the same melody.
Melody generate(int genre, int mood, std::uint32_t seed);
}
