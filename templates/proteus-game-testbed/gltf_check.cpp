#define CGLTF_IMPLEMENTATION
#include <cgltf.h>
#include <cstdio>

int proteus_testbed_gltf(const char *path) {
    cgltf_options options{};
    cgltf_data *data = nullptr;
    cgltf_result result = cgltf_parse_file(&options, path, &data);
    if (result == cgltf_result_success) result = cgltf_load_buffers(&options, data, path);
    if (result == cgltf_result_success) result = cgltf_validate(data);
    if (result == cgltf_result_success) {
        printf("glTF loaded: %s (%lu meshes, %lu nodes)\n", path,
               (unsigned long)data->meshes_count, (unsigned long)data->nodes_count);
    } else {
        fprintf(stderr, "glTF parse, buffer load, or validation failed: %s (cgltf status %d)\n",
                path, (int)result);
    }
    if (data) cgltf_free(data);
    return result != cgltf_result_success;
}
