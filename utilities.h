#ifndef UTILITIES_H_
#define UTILITIES_H_

#ifdef __cplusplus
#define DECLTYPE_CAST(T) (decltype(T))
#else
#define DECLTYPE_CAST(T)
#endif // __cplusplus

// Initial capacity of a dynamic array
#ifndef DA_INIT_CAP
#define DA_INIT_CAP 256
#endif

#ifndef ASSERT
#include <assert.h>
#define ASSERT assert
#endif /* ASSERT */

#ifndef REALLOC
#include <stdlib.h>
#define REALLOC realloc
#endif /* REALLOC */

#ifndef FREE
#include <stdlib.h>
#define FREE free
#endif /* FREE */

// example struct to support da things
// typedef struct {
//     int *items;
//     size_t count;
//     size_t capacity;
// } Numbers;

#define da_reserve(da, expected_capacity)                                                                              \
    do {                                                                                                               \
        if ((expected_capacity) > (da)->capacity) {                                                                    \
            if ((da)->capacity == 0) {                                                                                 \
                (da)->capacity = DA_INIT_CAP;                                                                          \
            }                                                                                                          \
            while ((expected_capacity) > (da)->capacity) {                                                             \
                (da)->capacity *= 2;                                                                                   \
            }                                                                                                          \
            (da)->items = DECLTYPE_CAST((da)->items)REALLOC((da)->items, (da)->capacity * sizeof(*(da)->items));                    \
            ASSERT((da)->items != NULL && "Buy more RAM lol");                                                         \
        }                                                                                                              \
    } while (0)

// Append an item to a dynamic array
#define da_append(da, item)                                                                                            \
    do {                                                                                                               \
        da_reserve((da), (da)->count + 1);                                                                             \
        (da)->items[(da)->count++] = (item);                                                                           \
    } while (0)

#define da_free(da) FREE((da).items)

// Append several items to a dynamic array
#define da_append_many(da, new_items, new_items_count)                                                                 \
    do {                                                                                                               \
        da_reserve((da), (da)->count + (new_items_count));                                                             \
        memcpy((da)->items + (da)->count, (new_items), (new_items_count) * sizeof(*(da)->items));                      \
        (da)->count += (new_items_count);                                                                              \
    } while (0)

#define da_resize(da, new_size)                                                                                        \
    do {                                                                                                               \
        da_reserve((da), new_size);                                                                                    \
        (da)->count = (new_size);                                                                                      \
    } while (0)

#define da_pop(da) (da)->items[(ASSERT((da)->count > 0), --(da)->count)]
#define da_first(da) (da)->items[(ASSERT((da)->count > 0), 0)]
#define da_last(da) (da)->items[(ASSERT((da)->count > 0), (da)->count - 1)]
#define da_remove_unordered(da, i)                                                                                     \
    do {                                                                                                               \
        size_t j = (i);                                                                                                \
        ASSERT(j < (da)->count);                                                                                       \
        (da)->items[j] = (da)->items[--(da)->count];                                                                   \
    } while (0)

// Foreach over Dynamic Arrays. Example:
// ```c
// typedef struct {
//     int *items;
//     size_t count;
//     size_t capacity;
// } Numbers;
//
// Numbers xs = {0};
//
// da_append(&xs, 69);
// da_append(&xs, 420);
// da_append(&xs, 1337);
//
// da_foreach(int, x, &xs) {
//     // `x` here is a pointer to the current element. You can get its index by taking a difference
//     // between `x` and the start of the array which is `x.items`.
//     size_t index = x - xs.items;
//     log(INFO, "%zu: %d", index, *x);
// }
// ```
#define da_foreach(Type, it, da) for (Type* it = (da)->items; it < (da)->items + (da)->count; ++it)

// The Fixed Array append. `items` fields must be a fixed size array. Its size determines the capacity.
#define fa_append(fa, item) (ASSERT((fa)->count < ARRAY_LEN((fa)->items)), (fa)->items[(fa)->count++] = (item))

// general dynamic arrays

typedef struct {
    float* items;
    size_t count;
    size_t capacity;
} DaFloat;

typedef struct {
    int* items;
    size_t count;
    size_t capacity;
} DaInt;

#include <math.h>
#include "interfaces.h"

Camera camera() {
	Camera c = {.position = {0.f, 0.f, 5.f},
				.target = {0.f, 0.f, 0.f},
				.up = {0.f, 0.f, 0.f},
				.fov = 60.f,
				.z_near = 0.1f,
				.z_far = 10.f,
				.aspect_ratio = 1.f,
				.ortho_height = 400.f,
	};
	return c;
}

Model cube()
{
    Vec3 CubeVertices[] = {
        (Vec3){0.0f, 0.0f, 0.0f}, (Vec3){0.0f, 0.0f, 1.0f}, (Vec3){0.0f, 1.0f, 0.0f}, (Vec3){0.0f, 1.0f, 1.0f},
        (Vec3){1.0f, 0.0f, 0.0f}, (Vec3){1.0f, 0.0f, 1.0f}, (Vec3){1.0f, 1.0f, 0.0f}, (Vec3){1.0f, 1.0f, 1.0f},
    };

    for (int i = 0; i < 8; ++i) {
        CubeVertices[i] = V3Sub(CubeVertices[i], (Vec3){0.5f, 0.5f, 0.5f});
    }

    static int CubeFaces[] = {
        1, 7, 5, 1, 3, 7, 2, 8, 4, 2, 6, 8, 1, 6, 2, 1, 5, 6, 3, 8, 7, 3, 4, 8, 1, 4, 3, 1, 2, 4, 5, 8, 6, 5, 7, 8,
    };

    Model m = {0};

    for (size_t i = 0; i < sizeof(CubeVertices) / sizeof(CubeVertices[0]); ++i) {
        da_append(&m.vertices, CubeVertices[i]);
    }

    for (size_t i = 0; i < sizeof(CubeFaces) / sizeof(CubeFaces[0]); ++i) {
        da_append(&m.faces, CubeFaces[i]);
    }

    float min_x            = -0.5;
    float min_y            = -0.5;
    float min_z            = -0.5;
    float max_x            = 0.5;
    float max_y            = 0.5;
    float max_z            = 0.5;
    m.bound_box_corners[0] = (Vec3){min_x, min_y, min_z};
    m.bound_box_corners[1] = (Vec3){min_x, max_y, min_z};
    m.bound_box_corners[2] = (Vec3){max_x, max_y, min_z};
    m.bound_box_corners[3] = (Vec3){max_x, min_y, min_z};

    m.bound_box_corners[4] = (Vec3){min_x, min_y, max_z};
    m.bound_box_corners[5] = (Vec3){min_x, max_y, max_z};
    m.bound_box_corners[6] = (Vec3){max_x, max_y, max_z};
    m.bound_box_corners[7] = (Vec3){max_x, min_y, max_z};

	m.position = (Vec3){0.f, 0.f, 0.f};
	m.orientation = (Vec3){0.f, 0.f, 0.f};
	m.scale = (Vec3){1.f, 1.f, 1.f};
	
    return m;
}

// Insperation taken from this blog post:
// https://danielsieger.com/blog/2021/03/27/generating-spheres.html
Model sphere(int stacks, int slices)
{
    Model model = {0};
    
    Vec3 top_vertex    = {0.0f, 1.0f, 0.0f};
    Vec3 bottom_vertex = {0.0f, -1.0f, 0.0f};

    da_append(&model.vertices, top_vertex);
    int top_vertex_index = model.vertices.count;
    const float radius   = 1.0f;
    for (int i = 0; i < stacks - 1; ++i) {
        float phi = M_PI * (float)(i + 1) / (float)(stacks);
        for (int j = 0; j < slices; ++j) {
            float theta = 2 * radius * M_PI * (float)(j) / (float)(slices);
            Vec3 v      = {sin(phi) * cos(theta), cos(phi), sin(phi) * sin(theta)};
            da_append(&model.vertices, v);
        }
    }

    float min_x                = -radius;
    float min_y                = -radius;
    float min_z                = -radius;
    float max_x                = radius;
    float max_y                = radius;
    float max_z                = radius;
    model.bound_box_corners[0] = (Vec3){min_x, min_y, min_z};
    model.bound_box_corners[1] = (Vec3){min_x, max_y, min_z};
    model.bound_box_corners[2] = (Vec3){max_x, max_y, min_z};
    model.bound_box_corners[3] = (Vec3){max_x, min_y, min_z};

    model.bound_box_corners[4] = (Vec3){min_x, min_y, max_z};
    model.bound_box_corners[5] = (Vec3){min_x, max_y, max_z};
    model.bound_box_corners[6] = (Vec3){max_x, max_y, max_z};
    model.bound_box_corners[7] = (Vec3){max_x, min_y, max_z};

    da_append(&model.vertices, bottom_vertex);
    int bottom_vertex_index = model.vertices.count;

    for (int i = 0; i < slices; ++i) {
        int i0 = i + 1;
        int i1 = (i + 1) % slices + 1;
        i0 += 1;
        i1 += 1; // randerer uses vertices as one based (maybe TODO for later if I'm not lazy)
        da_append(&model.faces, top_vertex_index);
        da_append(&model.faces, i1);
        da_append(&model.faces, i0);

        i0 = i + slices * (stacks - 2) + 1;
        i1 = (i + 1) % slices + slices * (stacks - 2) + 1;
        i0 += 1;
        i1 += 1;
        da_append(&model.faces, bottom_vertex_index);
        da_append(&model.faces, i0);
        da_append(&model.faces, i1);
    }

    for (int j = 0; j < stacks - 2; j++) {
        int j0 = j * slices + 1;
        int j1 = (j + 1) * slices + 1;
        for (int i = 0; i < slices; i++) {
            int i0 = j0 + i;
            int i1 = j0 + (i + 1) % slices;
            int i2 = j1 + (i + 1) % slices;
            int i3 = j1 + i;
            i0 += 1;
            i1 += 1;
            i2 += 1;
            i3 += 1;
            da_append(&model.faces, i0);
            da_append(&model.faces, i1);
            da_append(&model.faces, i2);
            da_append(&model.faces, i0);
            da_append(&model.faces, i2);
            da_append(&model.faces, i3);
        }
    }

	model.position = (Vec3){0.f, 0.f, 0.f};
	model.orientation = (Vec3){0.f, 0.f, 0.f};
	model.scale = (Vec3){1.f, 1.f, 1.f};


    return model;
}

#endif
