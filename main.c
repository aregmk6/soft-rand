#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <limits.h>
#include <time.h>

#define LINALG_IMPLEMENTATION
#include "linalg.h"
#include "utilities.h"
#include "interfaces.h"

#define STATUS_ERROR 0

#ifdef DEBUG_MODE
#include "debug.h"
#endif

int64_t get_time_nsec() {
	struct timespec ts;
	int res = clock_gettime(CLOCK_MONOTONIC, &ts);
	if (res < 0) {
		fprintf(stderr, "clock_gettime failed\n");
		exit(1);
	}
	return (int64_t)ts.tv_sec * 1e9 + (int64_t)ts.tv_nsec;
}

int64_t get_time_usec() {
	int64_t nsec = get_time_nsec();
	return nsec / 1000;
}

int64_t get_time_msec() {
	int64_t nsec = get_time_nsec();
	return nsec / 1e6;
}

void DrawRect(Renderer* renderer, int32_t X, int32_t Y, int32_t width, int32_t height, uint32_t color)
{
	Buffer *buffer = &renderer->buffer;
	
    int StartX = X;
    int EndX   = X + width;
    int StartY = Y;
    int EndY   = Y + height;

	CLAMP(StartX, 0, buffer->width);
	CLAMP(EndX, 0, buffer->width);

	CLAMP(StartY, 0, buffer->height);
	CLAMP(EndY, 0, buffer->height);

    for (int Y = StartY; Y < EndY; Y++) {
        for (int X = StartX; X < EndX; X++) {
            uint32_t* Pixel = (uint32_t*)((uint32_t*)buffer->memory + Y * buffer->width + X);
            *Pixel          = color;
        }
    }
}

void swap(int* a, int* b)
{
    int temp = *a;
    *a       = *b;
    *b       = temp;
}

bool outside(int x, int y, int w, int h) {
	return (x < 0 || x >= w || y < 0 || y >= h);
} 

void DrawLine(Renderer *renderer, Line line, uint32_t color)
{
	if ((INT_MIN == (line.x0) && INT_MIN == (line.y0)) || (INT_MIN == (line.x1) && INT_MIN == (line.y1))) return;
	
	Buffer *buffer = &renderer->buffer;
	int width = buffer->width;
	int height = buffer->height;
	
	if (line.y0 == line.y1) {
		if (line.x0 > line.x1) swap(&line.x0, &line.x1);
		int y = line.y0;
		for (int x = line.x0; x <= line.x1; ++x) {
			if (outside(x, y, width, height)) continue;
			uint32_t* pixel = (uint32_t*)((uint32_t*)buffer->memory + y * buffer->width + x);
			*pixel          = color;
		}
		return;
	}

	if (line.x0 == line.x1) {
		if (line.y0 > line.y1) swap(&line.y0, &line.y1);
		int x = line.x0;
		for (int y = line.y0; y <= line.y1; ++y) {
			if (outside(x, y, width, height)) continue;
			uint32_t* pixel = (uint32_t*)((uint32_t*)buffer->memory + y * buffer->width + x);
			*pixel          = color;
		}
		return;		
	}

	if (ABS(line.y1 - line.y0) <= ABS(line.x1 - line.x0)) {
		if (line.x0 > line.x1) {
			swap(&line.x0, &line.x1);
			swap(&line.y0, &line.y1);
		}

		int y       = line.y0;
		int y_delta = line.y1 > line.y0 ? line.y1 - line.y0 : line.y0 - line.y1;
		int error   = 2 * (y_delta - (line.x1 - line.x0));

		for (int x = line.x0; x <= line.x1; ++x) {
			if (outside(x, y, width, height)) continue;
			uint32_t* pixel = (uint32_t*)((uint32_t*)buffer->memory + y * buffer->width + x);
			*pixel          = color;
			if (error < 0) {
				error += 2 * y_delta;
			} else {
				y = line.y1 > line.y0 ? y + 1 : y - 1;
				error += 2 * (y_delta - (line.x1 - line.x0));
			}
		}
	} else {
		if (line.y0 > line.y1) {
			swap(&line.y0, &line.y1);
			swap(&line.x0, &line.x1);
		}

		int y       = line.x0;
		int y_delta = line.x1 > line.x0 ? line.x1 - line.x0 : line.x0 - line.x1;
		int error   = 2 * (y_delta - (line.y1 - line.y0));

		for (int x = line.y0; x <= line.y1; ++x) {
			if (outside(y, x, width, height)) continue;
			uint32_t* pixel = (uint32_t*)((uint32_t*)buffer->memory + x * buffer->width + y);
			*pixel          = color;
			if (error < 0) {
				error += 2 * y_delta;
			} else {
				y = line.x1 > line.x0 ? y + 1 : y - 1;
				error += 2 * (y_delta - (line.y1 - line.y0));
			}
		}
	}
}

void colorfulBackground(Renderer *renderer) {
	Buffer *buffer = &renderer->buffer;
	int width = buffer->width;
	int height = buffer->height;

	Color tint = {.raw = 0xffffffff};
	
    int StartX = 0;
    int EndX   = width;
    int StartY = 0;
    int EndY   = height;

	CLAMP(StartX, 0, width);
	CLAMP(EndX, 0, width);

	CLAMP(StartY, 0, height);
	CLAMP(EndY, 0, height);

	int counter = 0;
    for (int Y = StartY; Y < EndY; ++Y) {
        for (int X = StartX; X < EndX; ++X) {
            uint32_t* Pixel = (uint32_t*)((uint32_t*)buffer->memory + Y * width + X);
            Vec4 tmp        = (Vec4){(((float)X / (float)(width)) * tint.r), 
        					         (((float)Y / (float)(height)) * tint.g),
    						         (((float)(width - X) / (float)(width)) * tint.b), tint.a};
			*Pixel = 0 + ((int)tmp.a << 24) + ((int)tmp.r << 16) + ((int)tmp.g << 8) + ((int)tmp.b << 0);
		}
	}
}

void clearBackground(Renderer *renderer, Color color) {
	DrawRect(renderer, 0, 0, renderer->buffer.width, renderer->buffer.height, color.raw);
}

static inline Vec2i projectToScreen(int h, int w, Vec3 ndc) {
	if (isnan(ndc.x)) return (Vec2i){INT_MIN, INT_MIN};
	Vec2i screen = {NDC_TO_VIEWPORT(ndc.x, w), h - 1 - NDC_TO_VIEWPORT(ndc.y, h)};
	return screen;
}

static inline Vec3 projectToNdc(Vec4 clip) {
	if (clip.w <= 0) return (Vec3){NAN, NAN, NAN};
	return V3DivS((Vec3){clip.x, clip.y, clip.z}, clip.w);
}

static inline Vec4 projectToClip(Vec4 vertex, Mat4 mvp) {
	return M4MulV4(mvp, vertex);
}

void DrawTriangle(Renderer* renderer, TriangleV2i triangle)
{
    DrawLine(renderer, (Line){triangle.p1.x, triangle.p1.y, triangle.p2.x, triangle.p2.y}, 0xffffffff);
    DrawLine(renderer, (Line){triangle.p2.x, triangle.p2.y, triangle.p3.x, triangle.p3.y}, 0xffffffff);
    DrawLine(renderer, (Line){triangle.p3.x, triangle.p3.y, triangle.p1.x, triangle.p1.y}, 0xffffffff);
}

Vec3 getNormal(Triangle triangle) {
	Vec3 AB = V3Sub(triangle.p2, triangle.p1);
	Vec3 BC = V3Sub(triangle.p3, triangle.p2);
	Vec3 normal = V3Cross(AB, BC);
	return normal;
}

Vec3 getCenter(Triangle triangle) {
	Vec3 addition = V3Add(V3Add(triangle.p1, triangle.p2), triangle.p3);
	return V3DivS(addition, 3.f);
}

bool backFaceCheck(TriangleV2 tri) {
	Vec2 AB = V2Sub(tri.p2, tri.p1);
	Vec2 BC = V2Sub(tri.p3, tri.p2);
	return (V2Cross(AB, BC) > 0);
}

void shade() {
	
}

void drawModel(Renderer *renderer, Camera *camera, Model *model, Mat4 vp_mat) {
	Mat4 translate = M4Translate(model->position);
	Mat4 rotate = M4RotateAngles(model->orientation);
	Mat4 scale = M4ScaleV3(model->scale);
	Mat4 id = M4Identity();
	Mat4 model_mat = M4MulM4(translate, M4MulM4(rotate, scale));
	Mat4 mvp_mat = M4MulM4(vp_mat, model_mat);

	DaInt faces = model->faces;
	DaVec3 vertices = model->vertices;
	
	int counter = 0;
	TriangleV2i tri_2d = {0};
	TriangleV2 tri_2d_ndc = {0};
	Triangle tri_3d = {0};
	for (size_t i = 0; i < faces.count; ++i) {
		Vec4 v4 = {.x = vertices.items[faces.items[i]].x, .y = vertices.items[faces.items[i]].y, .z = vertices.items[faces.items[i]].z, .w = 1.f};
		Vec4 clip = projectToClip(v4, mvp_mat);
		Vec3 ndc = projectToNdc(clip);
		Vec2i screen = projectToScreen(renderer->buffer.height, renderer->buffer.width, ndc);

		tri_2d_ndc.points[counter] = ndc.xy;
		tri_2d.points[counter] = screen;
		tri_3d.points[counter] = (Vec3){v4.x, v4.y, v4.z};
		
		if (counter == 2) {
			Vec3 normal = getNormal(tri_3d);
			Vec3 center = getCenter(tri_3d);
			Vec3 tri_to_cam = V3Sub(camera->position, center);
			if (backFaceCheck(tri_2d_ndc)) {
				DrawTriangle(renderer, tri_2d);					
			}
		}
		
		counter = (counter + 1) % 3;
	}
}

void doRender(Renderer* renderer, Scene *scene)
{
	colorfulBackground(renderer);
		
	Camera *cur_camera = &scene->cameras.items[scene->active_camera];
	Mat4 proj = M4Perspective(DEG_TO_RAD(cur_camera->fov), cur_camera->aspect_ratio, cur_camera->z_near, cur_camera->z_far);
	Mat4 view = M4LookAt(cur_camera->position, cur_camera->target, cur_camera->up);
	Mat4 vp_mat = M4MulM4(proj, view);
	
	DaModel models = scene->models;
	for (size_t i = 0; i < models.count; ++i) {
		drawModel(renderer, cur_camera, models.items + i, vp_mat);
	}
}

void updateScene(Scene *scene) {
	float R = 8.f;
	float theta = (float)get_time_msec() - (float)scene->start_time;
	theta = DEG_TO_RAD(theta);
	float speed = theta * 0.1f;
	
	Model *sphere = scene->models.items + 0;
	sphere->position = (Vec3){R * cos(speed), 0.f, R * sin(speed)};
}

int main()
{
    Display* MainDisplay = XOpenDisplay(0);
    Window RootWindow    = XDefaultRootWindow(MainDisplay);

    int DefaultScreen = DefaultScreen(MainDisplay);
    GC Context        = XDefaultGC(MainDisplay, DefaultScreen);

    int ScreenDepth        = 24;
    XVisualInfo VisualInfo = {};
    if (STATUS_ERROR == XMatchVisualInfo(MainDisplay, DefaultScreen, ScreenDepth, TrueColor, &VisualInfo)) {
        printf("ERROR: No matching visual info\n");
    }

    int WindowX          = 0;
    int WindowY          = 0;
    int WindowWidth      = 800;
    int WindowHeight     = 600;
    int BorderWidth      = 0;
    int WindowDepth      = VisualInfo.depth;
    int WindowClass      = InputOutput;
    Visual* WindowVisual = VisualInfo.visual;

    int AttributeValueMask                = CWBackPixel | CWEventMask;
    XSetWindowAttributes WindowAttributes = {};
    WindowAttributes.background_pixel     = 0xffffccaa;
    WindowAttributes.event_mask           = StructureNotifyMask | KeyPressMask | KeyReleaseMask | ExposureMask;

    Window MainWindow = XCreateWindow(MainDisplay, RootWindow, WindowX, WindowY, WindowWidth, WindowHeight, BorderWidth,
                                      WindowDepth, WindowClass, WindowVisual, AttributeValueMask, &WindowAttributes);

	XColor black = {0};
	static char noData[] = { 0,0,0,0,0,0,0,0 };
	Pixmap bitmapNoData = XCreateBitmapFromData(MainDisplay, MainWindow, noData, 8, 8);
	Cursor invisibleCursor = XCreatePixmapCursor(MainDisplay, bitmapNoData, bitmapNoData, &black, &black, 0, 0);
	XDefineCursor(MainDisplay, MainWindow, invisibleCursor);
	
    XMapWindow(MainDisplay, MainWindow);

    XStoreName(MainDisplay, MainWindow, "Software Rendered Poopoo");

    Atom WM_DELETE_WINDOW = XInternAtom(MainDisplay, "WM_DELETE_WINDOW", False);
    if (!XSetWMProtocols(MainDisplay, MainWindow, &WM_DELETE_WINDOW, 1)) {
        printf("Couldn't register WM_DELETE_WINDOW property \n");
    }

	int BitsPerPixel = 32;
	int BytesPerPixel = 32 / 8;
	
	Renderer renderer = {
		.buffer = {
			.width  = WindowWidth,             
			.height = WindowHeight,            
			.pitch  = WindowWidth * sizeof(uint32_t), 
			.size   = WindowWidth * WindowHeight * sizeof(uint32_t),      
			.memory = malloc(WindowWidth * WindowHeight * sizeof(uint32_t)),
		},
	};
	Buffer *buffer = &renderer.buffer;

	Scene scene = {0};
	scene.bg_color = (Color) {.raw = 0xff000000};
	scene.start_time = get_time_msec();
	
	Camera c = camera();
	c.position = (Vec3){0.f, 10.f, 20.f};
	c.aspect_ratio = buffer->width / (float)buffer->height;
	da_append(&scene.cameras, c);
	
	Model s = sphere(30, 30);
	s.scale = (Vec3){5.f, 5.f, 5.f};
	da_append(&scene.models, s);
	
    int Offset                = 0;
    int BytesBetweenScanlines = 0;
    XImage* WindowBuffer = XCreateImage(MainDisplay, VisualInfo.visual, VisualInfo.depth, ZPixmap, Offset, (char*)buffer->memory,
                     WindowWidth, WindowHeight, BitsPerPixel, BytesBetweenScanlines);
    int IsWindowOpen = 1;

    while (IsWindowOpen) {

        while (XPending(MainDisplay) > 0) {
            XEvent GeneralEvent = {};

            XNextEvent(MainDisplay, &GeneralEvent);

            switch (GeneralEvent.type) {
            case KeyPress:
            case KeyRelease: {
                XKeyPressedEvent* Event = (XKeyPressedEvent*)&GeneralEvent;
                if (Event->keycode == XKeysymToKeycode(MainDisplay, XK_Escape)) {
                    IsWindowOpen = 0;
                }

                if (Event->keycode == XKeysymToKeycode(MainDisplay, XK_Down)) {
                } else if (Event->keycode == XKeysymToKeycode(MainDisplay, XK_Up)) {
                } else if (Event->keycode == XKeysymToKeycode(MainDisplay, XK_Right)) {
                } else if (Event->keycode == XKeysymToKeycode(MainDisplay, XK_Left)) {
                }

            } break;

            case ClientMessage: {
                XClientMessageEvent* Event = (XClientMessageEvent*)&GeneralEvent;
                if ((Atom)Event->data.l[0] == WM_DELETE_WINDOW) {
                    XDestroyWindow(MainDisplay, MainWindow);
                    IsWindowOpen = 0;
                }
            } break;

            case ConfigureNotify: {
                XConfigureEvent* Event = (XConfigureEvent*)&GeneralEvent;
                WindowWidth            = Event->width;
                WindowHeight           = Event->height;

                // NOTE: XDestroyImage also frees Memory, so no need to free from our side
                XDestroyImage(WindowBuffer);

                buffer->width  = WindowWidth;
                buffer->height = WindowHeight;
                buffer->pitch  = buffer->width * BytesPerPixel;
                buffer->size   = buffer->pitch * buffer->height;
                buffer->memory = malloc(buffer->size);

                WindowBuffer =
                    XCreateImage(MainDisplay, VisualInfo.visual, VisualInfo.depth, ZPixmap, Offset,
                                 (char*)buffer->memory, WindowWidth, WindowHeight, BitsPerPixel, BytesBetweenScanlines);
            } break;
            }
        }

		clearBackground(&renderer, (Color){.raw = 0x00000000});
		updateScene(&scene);
		doRender(&renderer, &scene);
		
        int SourceX = 0;
        int SourceY = 0;
        int DestX   = 0;
        int DestY   = 0;
        XPutImage(MainDisplay, MainWindow, Context, WindowBuffer, SourceX, SourceY, DestX, DestY, WindowWidth,
                  WindowHeight);
    }

	XFreeCursor(MainDisplay, invisibleCursor);
	XFreePixmap(MainDisplay, bitmapNoData);
}
