#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#define LINALG_IMPLEMENTATION
#include "linalg.h"
#include "utilities.h"
#include "interfaces.h"

#define STATUS_ERROR 0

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

void DrawLine(Renderer *renderer, Line line, uint32_t color)
{
	Buffer *buffer = &renderer->buffer;
	
	if (line.y0 == line.y1) {
		if (line.x0 > line.x1) swap(&line.x0, &line.x1);
		int y = line.y0;
		for (int x = line.x0; x <= line.x1; ++x) {
			uint32_t* pixel = (uint32_t*)((uint32_t*)buffer->memory + y * buffer->width + x);
			*pixel          = color;
		}
		return;
	}

	if (line.x0 == line.x1) {
		if (line.y0 > line.y1) swap(&line.y0, &line.y1);
		int x = line.x0;
		for (int y = line.y0; y <= line.y1; ++y) {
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
		int error   = y_delta;

		for (int x = line.x0; x <= line.x1; ++x) {
			if (error < 0) {
				error += 2 * y_delta;
			} else {
				y = line.y1 > line.y0 ? y + 1 : y - 1;
				error += 2 * (y_delta - (line.x1 - line.x0));
			}
			uint32_t* pixel = (uint32_t*)((uint32_t*)buffer->memory + y * buffer->width + x);
			*pixel          = color;
		}
	} else {
		if (line.y0 > line.y1) {
			swap(&line.y0, &line.y1);
			swap(&line.x0, &line.x1);
		}

		int y       = line.x0;
		int y_delta = line.x1 > line.x0 ? line.x1 - line.x0 : line.x0 - line.x1;
		int error   = y_delta;

		for (int x = line.y0; x <= line.y1; ++x) {
			if (error < 0) {
				error += 2 * y_delta;
			} else {
				y = line.x1 > line.x0 ? y + 1 : y - 1;
				error += 2 * (y_delta - (line.y1 - line.y0));
			}
			uint32_t* pixel = (uint32_t*)((uint32_t*)buffer->memory + x * buffer->width + y);
			*pixel          = color;
		}
	}
}

void drawBackground(Renderer *renderer, Color color) {
	DrawRect(renderer, 0, 0, renderer->buffer.width, renderer->buffer.height, color.raw);
}

Vec2i projectVertexToScreen(Renderer *renderer, Vec4 vertex, Mat4 mvp) {
	Vec4 clip = M4MulV4(mvp, vertex);
	Vec2 ndc = V2DivS((Vec2){clip.x, clip.y}, clip.w);
	Vec2i screen = {NDC_TO_VIEWPORT(ndc.x, renderer->buffer.width), NDC_TO_VIEWPORT(ndc.y, renderer->buffer.height)};
}

void DrawTriangle(Renderer* renderer, TriangleV2i triangle)
{
    DrawLine(renderer, (Line){triangle.p1.x, triangle.p1.y, triangle.p2.x, triangle.p2.y}, 0xff00aa44);
    DrawLine(renderer, (Line){triangle.p2.x, triangle.p2.y, triangle.p3.x, triangle.p3.y}, 0xff00aa44);
    DrawLine(renderer, (Line){triangle.p3.x, triangle.p3.y, triangle.p1.x, triangle.p1.y}, 0xff00aa44);
}


void drawModel(Renderer *renderer, Model *model, Mat4 vp_mat) {
	Mat4 translate = M4Translate(model->position);
	Mat4 rotate = M4RotateAngles(model->orientation);
	Mat4 scale = M4ScaleV3(model->scale);
	Mat4 id = M4Identity();
	Mat4 model_mat = M4MulM4(scale, M4MulM4(rotate, translate));
	Mat4 mvp_mat = M4MulM4(vp_mat, model_mat);

	DaInt faces = model->faces;
	DaVec3 vertices = model->vertices;
	
	int counter = 0;
	TriangleV2i t = {0};
	for (size_t i = 0; i < faces.count; ++i) {
		Vec4 v4 = {.xyz = vertices.items[faces.items[i]], 1.f};
		t.points[counter] = projectVertexToScreen(renderer, v4, mvp_mat);
		
		if (counter == 2) DrawTriangle(renderer, t);		
		
		counter = (counter + 1) % 3;
	}
}

void DoRender(Renderer* renderer, Scene *scene)
{
	Color bg_color = {0};
	drawBackground(renderer, bg_color);

	Camera *cur_camera = &scene->cameras.items[scene->active_camera];
	Mat4 proj = M4Perspective(cur_camera->fov, cur_camera->aspect_ratio, cur_camera->z_near, cur_camera->z_far);
	Mat4 view = M4LookAt(cur_camera->position, cur_camera->target, cur_camera->up);
	Mat4 vp_mat = M4MulM4(proj, view);
	
	DaModel models = scene->models;
	for (size_t i = 0; i < models.count; ++i) {
		drawModel(renderer, models.items + i, vp_mat);
	}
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

    XMapWindow(MainDisplay, MainWindow);

    XStoreName(MainDisplay, MainWindow, "Moving rectangle. Use arrow keys to move.");

    Atom WM_DELETE_WINDOW = XInternAtom(MainDisplay, "WM_DELETE_WINDOW", False);
    if (!XSetWMProtocols(MainDisplay, MainWindow, &WM_DELETE_WINDOW, 1)) {
        printf("Couldn't register WM_DELETE_WINDOW property \n");
    }

    int BitsPerPixel  = 32;
    int BytesPerPixel = BitsPerPixel / 8;
    // int WindowBufferSize = WindowWidth * WindowHeight * BytesPerPixel;

	// scene things
    Buffer b = {};
    b.width  = WindowWidth;
    b.height = WindowHeight;
    b.pitch  = b.width * BytesPerPixel;
    b.size   = b.pitch * b.height;
    b.memory = (uint8_t*)malloc(b.size);
	
	Renderer renderer = {.buffer = b};
	Buffer *buffer = &renderer.buffer;

	Scene scene = {0};
	da_append(&scene.cameras, camera());
	da_append(&scene.models, cube());
	
    /* int StepSize = 5; */

    int Offset                = 0;
    int BytesBetweenScanlines = 0;
    XImage* WindowBuffer =
        XCreateImage(MainDisplay, VisualInfo.visual, VisualInfo.depth, ZPixmap, Offset, (char*)buffer->memory,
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
                buffer->memory = (uint8_t*)malloc(buffer->size);

                WindowBuffer =
                    XCreateImage(MainDisplay, VisualInfo.visual, VisualInfo.depth, ZPixmap, Offset,
                                 (char*)buffer->memory, WindowWidth, WindowHeight, BitsPerPixel, BytesBetweenScanlines);
            } break;
            }
        }

		Color bg_color = {.raw = 0x00000000};

		DoRender(&renderer, &scene);
		
        int SourceX = 0;
        int SourceY = 0;
        int DestX   = 0;
        int DestY   = 0;
        XPutImage(MainDisplay, MainWindow, Context, WindowBuffer, SourceX, SourceY, DestX, DestY, WindowWidth,
                  WindowHeight);
    }
}
