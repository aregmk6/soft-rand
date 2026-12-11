#ifndef INTERFACES_H_
#define INTERFACES_H_

#include "linalg.h"

typedef union {
	struct {
		Vec2i p1;
		Vec2i p2;
	};
	struct {
		int x0;
		int y0;
		int x1;
		int y1;
	};
} Line;

typedef union {
	uint32_t raw;
	struct {
		uint8_t r;
		uint8_t g;
		uint8_t b;
		uint8_t a;
	};
} Color;

typedef union {
	struct {
		Vec2 p1, p2, p3;		
	};
	Vec2 points[3];
} TriangleV2;

typedef union {
	struct {
		Vec2i p1, p2, p3;		
	};
	Vec2i points[3];
} TriangleV2i;

typedef union {
	struct {
		Vec3 p1, p2, p3;		
	};
	Vec3 points[3];
} Triangle;

typedef struct {
    uint32_t *memory;
    uint64_t size;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
} Buffer;

typedef struct {
    Vec3 *items;
    size_t count;
    size_t capacity;
} DaVec3;

typedef struct {
	Vec3 position;
	Vec3 orientation;
	Vec3 scale;
	
	DaVec3 vertices;
	DaInt faces;

	Vec3 bound_box_corners[8];
} Model;

typedef struct {
	Vec3 position;
	Vec3 target;
	Vec3 up;
	
	float fov;
	float z_near;
	float z_far;
	float aspect_ratio; // w/h
	
	float ortho_height;
} Camera;

typedef struct {
    Model *items;
    size_t count;
    size_t capacity;
} DaModel;

typedef struct {
    Camera *items;
    size_t count;
    size_t capacity;
} DaCamera;

typedef struct {
	DaModel models;
	DaCamera cameras;

	size_t active_camera;

	int64_t start_time; // nanoseconds

	Color bg_color;
} Scene;

typedef struct {
	Buffer buffer;
} Renderer;

#endif
