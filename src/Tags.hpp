#pragma once

// tools/generate_tags reads these declarations when generating mod.json.
// Native Geode settings need no runtime tag registry.
#define ADD_TAG(...) static_assert(true, "")
