#pragma once
// I TRK del 1990 non stanno nel repository: le prove che li vogliono si saltano dove non ci sono, invece di fallire.
#include <filesystem>
#include <string>
#include "doctest.h"
inline bool senza_1990() { std::error_code e; return !std::filesystem::exists(std::string(STUNTS_PISTE) + "/DEFAULT.TRK", e); }
#define VUOLE_IL_1990 * doctest::skip(senza_1990())
