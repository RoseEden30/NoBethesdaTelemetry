#pragma once

#include "RE/Skyrim.h"
#include "SKSE/SKSE.h"

#include <algorithm>
#include <cstdint>
#include <filesystem>
#include <memory>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

#include <Windows.h>
#include <winhttp.h>
#include <detours/detours.h>

namespace logger = SKSE::log;
using namespace std::literals;