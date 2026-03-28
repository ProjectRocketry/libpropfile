#include "prop_hc_interface.h"
#include <cstdint>
#include <variant>
#include <span>
std::vector<uint8_t> serialize(const LinkedPropellant& prop);
std::vector<uint8_t> serializeStripped(const StrippedPropellant& prop);
std::variant<LinkedPropellant, StrippedPropellant> deserialize(std::span<const uint8_t> propbin, bool forceStripped);
