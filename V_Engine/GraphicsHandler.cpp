#include "GraphicsHandler.h"
#include<iostream>
#include <objidl.h>
#include<gdiplus.h>
#include<chrono>
#include<math.h>
#pragma comment(lib, "Gdiplus.lib")
#define tileSize 50
#define tilesY 18
#define tilesX 32
#define DEFAULT_FPS 30

/*
*	Initializes static class variables required to register class, along with
*	container for created views'
*/
namespace GraphicsHandler {
	namespace {
		const wchar_t* VENGINE_CLASSNAME = L"VEngineGraphicsHandler";
		bool wndClassRegistered = false;
		const Resolution* DEFAULT_RES = new Resolution(1600,900);
		WNDCLASSEX wcex = {};
		std::map<HWND, GraphicsHandler::View*> OpenViews = {};

		/*	
		*	Renders oldest 2D map from View render buffer to the window, function 
		*	of each View according to determined FPS variable in View object
		*/
		void Render2D(View* view) {
			std::cout << "2D Render" << std::endl;
			View2D* view2d = (View2D*)view;
			while (view2d->GetViewHWND() != NULL) {
				UINT64 frameStart = GetTickCount64();
				UINT64 frameDelay = 1000 / view2d->GetViewFPS();
				Resolution* currentRes = &view2d->GetViewResolution();
				HDC bmpDC = CreateCompatibleDC(view->GetViewHDC());
				HBITMAP& renderFrame = view2d->GetOldestRender();
				if (currentRes == DEFAULT_RES) {					
					HGDIOBJ oldBmp = SelectObject(bmpDC, renderFrame);
					BitBlt(view->GetViewHDC(), 0, 0, tileSize * tilesX, tileSize * tilesY, bmpDC, 0, 0, SRCCOPY);
				}
				else {
					HGDIOBJ oldBmp = SelectObject(bmpDC, renderFrame);
					StretchBlt(view->GetViewHDC(), 0, 0, currentRes->X, currentRes->Y, bmpDC, 0, 0, DEFAULT_RES->X, DEFAULT_RES->Y, SRCCOPY);
				}
				DeleteDC(bmpDC);
				DeleteObject(renderFrame);
				UINT64 frameTime = GetTickCount64() - frameStart;
				if (frameTime < frameDelay) {
					std::this_thread::sleep_for(std::chrono::milliseconds(frameDelay - frameTime));
				}
			}
		}
		void Render3D(View* view) {
			std::cout << "3D Render" << std::endl;
			using GraphicsHandler::Point3D;
			using namespace Gdiplus;
			//Issue when first opening window after change
			Point3D* point1 = new Point3D(0, 0, 0);
			Point3D* point2 = new Point3D(0, 0, 1);
			PAINTSTRUCT  ps;
			BeginPaint(view->GetViewHWND(), &ps);
			Pen newPen(Color(0, 0, 0), 2);
			Graphics graphics(view->GetViewHDC());
			graphics.DrawLine(&newPen, 800, 450, 850, 400);

			EndPaint(view->GetViewHWND(), &ps);
		}
	}
}

/*
*	Main Window Procedure for each view, iterates through the currently open
*	views', and if found, calls the function for that view with the windows
*	message parameters
*/
LRESULT CALLBACK GraphicsHandler::Wnd_Proc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
	std::map<HWND, GraphicsHandler::View*>::iterator iter;
	iter = GraphicsHandler::OpenViews.find(hwnd);
	if (iter == GraphicsHandler::OpenViews.end()) {
		//Resolve because erros has occurred, should be a pointer to a View object
	}
	switch (uMsg) {
		case WM_CLOSE:
			if (iter != GraphicsHandler::OpenViews.end()) {
				iter->second->CloseWindow();
				iter->second->GetRenderThread().join();
				delete iter->second;
				GraphicsHandler::OpenViews.erase(iter->first);
			}
			DestroyWindow(hwnd);
			PostQuitMessage(0);
			return 0;
		default:
			return DefWindowProc(hwnd, uMsg, wParam, lParam);
	}	
}

/*
*	Returns proper sizing to be used for a window with the specified resolution
*	size in a RECT object
*/
RECT FindClientSizing(GraphicsHandler::Resolution res) {
	RECT adjustedRect;
	adjustedRect.left = 0;
	adjustedRect.top = 0;
	adjustedRect.bottom = res.Y;
	adjustedRect.right = res.X;
	AdjustWindowRect(&adjustedRect, WS_OVERLAPPEDWINDOW, FALSE);
	return adjustedRect;
}

/*
*	Initializes graphics handler, and registers the extended windows class for
*	views and creates Window Procedure, must be called before creating a
*	view
*/
void GraphicsHandler::Initialize() {
	if (not wndClassRegistered) {
		wcex.cbSize = sizeof(WNDCLASSEX);
		wcex.style = CS_OWNDC;
		wcex.lpfnWndProc = Wnd_Proc;
		wcex.cbClsExtra = 0;
		wcex.cbWndExtra = 0;
		wcex.hInstance = GetModuleHandle(NULL);
		wcex.hIcon = NULL;
		wcex.hCursor = NULL;
		wcex.hbrBackground = NULL;
		wcex.lpszMenuName = NULL;
		wcex.lpszClassName = VENGINE_CLASSNAME;
		RegisterClassEx(&wcex);
		wndClassRegistered = true;
		ULONG_PTR token;
		Gdiplus::GdiplusStartupInput gdiplusStartupInput;
		Gdiplus::GdiplusStartup(&token, &gdiplusStartupInput, NULL);
	}	
}

/*
*	Creates the specified 2D or 3D view based on the parametrs pass to CreateView(),
*	with viewType being either constant VIEW2D or VIEW3D
*/
GraphicsHandler::View* GraphicsHandler::CreateView(std::string viewName, int viewType, int x, int y, int width, int height) {
	switch (viewType) {
		case VIEW2D: {
			View2D* view2d = new View2D(viewName, x, y, width, height);
			if (view2d->GetViewHWND() != NULL) {
				OpenViews[view2d->GetViewHWND()] = view2d;
			}
			return view2d;
		}
		case VIEW3D: {
			View3D* view3d = new View3D(viewName, x, y, width, height);
			if (view3d->GetViewHWND() != NULL) {
				OpenViews[view3d->GetViewHWND()] = view3d;
			}
			return view3d;
		}
		default: {
			return nullptr;
		}
	}
}

/*
*	Compares both x and y resolutions and returns true if both are equal,
*	otherwise false
*/
bool GraphicsHandler::Resolution::operator==(const Resolution& resA) {
	return X == resA.X && Y == resA.Y;
}

/*
*	Sets both x and y values for Resolution
*/
GraphicsHandler::Resolution::Resolution(int X, int Y) {
	this->X = X;
	this->Y = Y;
}

/*No extra implementation from base class*/
GraphicsHandler::View2D::View2D(std::string viewName, int X, int Y, int width, int height) : 
	GraphicsHandler::View::View(viewName, X, Y, width, height) {
}

/*No extra implementation from base class*/
GraphicsHandler::View3D::View3D(std::string viewName, int X, int Y, int width, int height) :
	GraphicsHandler::View::View(viewName, X, Y, width, height) {

}

/*
*	Creates the window for each view using specified paramaters for position and size,
*	window name may only include ASCII characters ( to be changed in the future),
*	window default FPS is 30
*/
GraphicsHandler::View::View(std::string viewName,int X, int Y, int width, int height)
{
	this->X = X;
	this->Y = Y;
	this->FPS = DEFAULT_FPS;
	viewResolution = Resolution(width, height);
	this->viewName = viewName;
	RECT adjustedRect = FindClientSizing(viewResolution);
	viewWindow = CreateWindowEx(
		WS_EX_OVERLAPPEDWINDOW,
		VENGINE_CLASSNAME,
		std::wstring(viewName.begin(), viewName.end()).c_str(),
		WS_OVERLAPPEDWINDOW,
		X,
		Y,
		adjustedRect.right - adjustedRect. left,
		adjustedRect.bottom - adjustedRect.top,
		nullptr,
		nullptr,
		GetModuleHandle(NULL),
		NULL);
	if (viewWindow != NULL) {
		ShowWindow(viewWindow, SW_SHOW);
		viewHDC = GetDC(viewWindow);
		renderThread = std::thread(GraphicsHandler::Render2D, this);
	}
}

/*
*	Changes x and y coordinate of the view's window to parameters X and Y,
*	then updates HWND and redraws accordingly to new location, ignoring any
*	change in size
*/
void GraphicsHandler::View::ChangeViewPosition(int X, int Y) {
	this->X = X;
	this->Y = Y;
	if (viewWindow == NULL) { /*throw error*/return; }
	SetWindowPos(viewWindow, NULL, X, Y, NULL, NULL, SWP_NOSIZE);
}

/*
*	Changes width and height of the view's window to parameters width and height,
*	then updates HWND and redraws accordingly to new width and height, ignoring
*	any change in position
*/
void GraphicsHandler::View::ChangeViewSize(int width, int height) {
	viewResolution.X = width;
	viewResolution.Y = height;
	RECT adjustedRect = FindClientSizing(viewResolution);
	if (viewWindow == NULL) { /*throw error*/return; }
	SetWindowPos(viewWindow, NULL, NULL, NULL, adjustedRect.right, adjustedRect.bottom, SWP_NOMOVE);
}

/*
*	Changes set FPS for given specified view
*/
void GraphicsHandler::View::ChangeViewFPS(int FPS)
{
	this->FPS = FPS;
}

/*
*	Sets viewWindow member to NULL, ending loop of render thread and cleaning up
*	any data members
*/
void GraphicsHandler::View::CloseWindow() {
	viewWindow = NULL;
}

HBITMAP& GraphicsHandler::View::GetOldestRender() {
	return viewBuffer.GetOldestFrame().renderFrame;
}

/*
*	Retrives view's width and height as a pointer to a Resolution object, where
*	where X is the width and Y is the height
*/
GraphicsHandler::Resolution& GraphicsHandler::View::GetViewResolution() {
	return viewResolution;
}

std::thread& GraphicsHandler::View::GetRenderThread() {
	return renderThread;
}

/*
*	Retrieves view's HDC for drawing
*/
HDC GraphicsHandler::View::GetViewHDC() {
	return viewHDC;
}

/*	
*	Retrives the view's HWND
*/
HWND GraphicsHandler::View::GetViewHWND() {
	return viewWindow;
}

/*
*	Retrieves the view's FPS
*/
int GraphicsHandler::View::GetViewFPS() {
	return FPS;
}


/*
*	Retrieve the view2d's tilemap
*/
HBITMAP GraphicsHandler::View2D::GetTileMap()
{
	return memoryTileMap;
}


void GraphicsHandler::View2D::Render() {

}

/*
*	Renders tilemap of 2D space, along with entitiy sprites in scene
*	not suitable for platformer style 2D space and adds it to the back of the
*   render buffer, if creating platform style use
*	a ViewPlatform2D type, sends call to Render2D()
*/
void GraphicsHandler::View2D::Render(HBITMAP& renderFrame) {
	viewBuffer.AddRenderFrame(renderFrame);
}

/*
*	Loads image file into a memory bitmap to be used for rendering to the view,
*	where fileName is the path to image file. Supported formats: JPEG, PNG, BMP, 
*	GIF, JPEG, PNG, TIFF, Exif, WMF, and EMF. Must call function Initialize first.
*/
void GraphicsHandler::View2D::SetViewMap(std::string fileName) {
	Gdiplus::Bitmap* newMap = Gdiplus::Bitmap::FromFile(std::wstring(fileName.begin(), fileName.end()).c_str(), FALSE);
	newMap->GetHBITMAP(Gdiplus::Color(), &memoryTileMap);
}

/**/
void GraphicsHandler::View3D::Render() {
	GraphicsHandler::Render3D(this);
}

/*
*	Adds new render frame node to the render buffer onto the right
*/
void GraphicsHandler::View::RenderBuffer::AddRenderFrame(HBITMAP renderFrame) {
	if (renderFrame == NULL || size >= 240) {
		return;
	}
	if (Head == nullptr) {
		Head = new Node(renderFrame);
		Tail = Head;
	}
	else {
		Node* temp = Tail;
		Tail = new Node(renderFrame, temp);
		temp->Right = Tail;
		temp = nullptr;
	}
	size++;
}

/*
*	Returns oldest from from queue in the view's render buffer from the left
*/
GraphicsHandler::View::RenderBuffer::Node& GraphicsHandler::View::RenderBuffer::GetOldestFrame() {
	if (Head == nullptr) {
		Node* tempNode = new Node(NULL);
		return *tempNode;
	} 
	else if (Head == Tail) {
		Node& tempNode = *Head;
		Head = nullptr;
		Tail = nullptr;
		return tempNode;
		size--;
	}
	else {
		Node* tempNode = Head;
		Head = tempNode->Right;
		Head->Right->Left = Head;
		return *tempNode;
		size--;
	}
}

/*
*	Returns current size of queue in the view's render buffer
*/
int GraphicsHandler::View::RenderBuffer::Size() const {
	return size;
}

/*
*	Instantiates new node with the frame and new left and right nodes, if left and right aren't
*	specified, left and right will be nullptr
*/
GraphicsHandler::View::RenderBuffer::Node::Node(HBITMAP renderFrame, Node* Left, Node* Right) {
	this->renderFrame = renderFrame;
	this->Left = Left;
	this->Right = Right;
}

GraphicsHandler::Point3D::Point3D(int X, int Y, int Z) {
	this->X;
	this->Y;
	this->Z;
}