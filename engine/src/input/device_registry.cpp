#include <proteus/input.h>

#include <array>
#include <new>

struct ProteusInputDeviceRegistry {
    std::array<ProteusInputDeviceInfo, PROTEUS_INPUT_MAX_DEVICES> devices{};
    uint32_t count = 0;
};

namespace {
constexpr uint32_t kDeviceInfoSize = sizeof(ProteusInputDeviceInfo);

int32_t find_index(const ProteusInputDeviceRegistry& registry, int64_t device_id) noexcept {
    for (uint32_t index = 0; index < registry.count; ++index) {
        if (registry.devices[index].device_id == device_id)
            return static_cast<int32_t>(index);
    }
    return -1;
}

ProteusInputDeviceResult copy_info(const ProteusInputDeviceInfo& source,
                                   ProteusInputDeviceInfo* output) noexcept {
    if (!output || output->struct_size < kDeviceInfoSize)
        return PROTEUS_INPUT_DEVICE_ERROR;
    *output = source;
    return PROTEUS_INPUT_DEVICE_OK;
}
} // namespace

extern "C" ProteusInputDeviceRegistry* proteus_input_device_registry_create(void) {
    return new (std::nothrow) ProteusInputDeviceRegistry;
}

extern "C" void proteus_input_device_registry_destroy(ProteusInputDeviceRegistry* registry) {
    delete registry;
}

extern "C" ProteusInputDeviceResult proteus_input_device_registry_add(
    ProteusInputDeviceRegistry* registry, int64_t device_id,
    uint32_t device_type, uint64_t capabilities) {
    if (!registry || device_id < 0 || device_type > PROTEUS_INPUT_DEVICE_SENSOR)
        return PROTEUS_INPUT_DEVICE_ERROR;
    if (find_index(*registry, device_id) >= 0)
        return PROTEUS_INPUT_DEVICE_DUPLICATE;
    if (registry->count >= PROTEUS_INPUT_MAX_DEVICES)
        return PROTEUS_INPUT_DEVICE_FULL;

    ProteusInputDeviceInfo info{};
    info.struct_size = kDeviceInfoSize;
    info.device_id = device_id;
    info.device_type = device_type;
    info.capabilities = capabilities;
    info.player_index = PROTEUS_INPUT_PLAYER_UNASSIGNED;
    info.connected = 1;
    registry->devices[registry->count++] = info;
    return PROTEUS_INPUT_DEVICE_OK;
}

extern "C" ProteusInputDeviceResult proteus_input_device_registry_remove(
    ProteusInputDeviceRegistry* registry, int64_t device_id) {
    if (!registry || device_id < 0) return PROTEUS_INPUT_DEVICE_ERROR;
    const int32_t found = find_index(*registry, device_id);
    if (found < 0) return PROTEUS_INPUT_DEVICE_NOT_FOUND;
    const uint32_t index = static_cast<uint32_t>(found);
    for (uint32_t move = index; move + 1 < registry->count; ++move)
        registry->devices[move] = registry->devices[move + 1];
    registry->devices[--registry->count] = ProteusInputDeviceInfo{};
    return PROTEUS_INPUT_DEVICE_OK;
}

extern "C" ProteusInputDeviceResult proteus_input_device_registry_assign_player(
    ProteusInputDeviceRegistry* registry, int64_t device_id, uint32_t player_index) {
    if (!registry || device_id < 0 ||
        (player_index != PROTEUS_INPUT_PLAYER_UNASSIGNED &&
         player_index >= PROTEUS_INPUT_MAX_PLAYERS)) {
        return PROTEUS_INPUT_DEVICE_ERROR;
    }
    const int32_t found = find_index(*registry, device_id);
    if (found < 0) return PROTEUS_INPUT_DEVICE_NOT_FOUND;
    registry->devices[static_cast<uint32_t>(found)].player_index = player_index;
    return PROTEUS_INPUT_DEVICE_OK;
}

extern "C" uint32_t proteus_input_device_registry_count(
    const ProteusInputDeviceRegistry* registry) {
    return registry ? registry->count : 0;
}

extern "C" ProteusInputDeviceResult proteus_input_device_registry_get(
    const ProteusInputDeviceRegistry* registry, uint32_t index,
    ProteusInputDeviceInfo* info) {
    if (!registry || !info || info->struct_size < kDeviceInfoSize)
        return PROTEUS_INPUT_DEVICE_ERROR;
    if (index >= registry->count) return PROTEUS_INPUT_DEVICE_NOT_FOUND;
    return copy_info(registry->devices[index], info);
}

extern "C" ProteusInputDeviceResult proteus_input_device_registry_find(
    const ProteusInputDeviceRegistry* registry, int64_t device_id,
    ProteusInputDeviceInfo* info) {
    if (!registry || !info || info->struct_size < kDeviceInfoSize || device_id < 0)
        return PROTEUS_INPUT_DEVICE_ERROR;
    const int32_t found = find_index(*registry, device_id);
    if (found < 0) return PROTEUS_INPUT_DEVICE_NOT_FOUND;
    return copy_info(registry->devices[static_cast<uint32_t>(found)], info);
}
