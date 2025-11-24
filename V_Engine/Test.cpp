#include "GraphicsHandler.h"
#include<time.h>
#include<thread>
#include<chrono>

using namespace GraphicsHandler;

int main()
{
	GraphicsHandler::Initialize();
	/*View* view = GraphicsHandler::CreateView("Test 2D Window", VIEW2D, 0, 0, 1600, 900);
	View2D* view2d = (View2D*) view;
	while (2 == 3) {
		view2d->SetViewMap("Images/tst1.jpeg");
		HBITMAP viewMap = view2d->GetTileMap();
		view2d->Render(viewMap);
		std::this_thread::sleep_for(std::chrono::milliseconds(2000));
		view2d->SetViewMap("Images/tst5.jpg");
		viewMap = view2d->GetTileMap();
		view2d->Render(viewMap);
		std::this_thread::sleep_for(std::chrono::milliseconds(2000));
	}*/
	
	View* view = GraphicsHandler::CreateView("Test 3D Window", VIEW3D, 0, 0, 1600, 900);
	View3D* view3d = (View3D*)view;
	view3d->Render();
	MSG msg;
	while (GetMessage(&msg, 0, 0, 0) != 0)
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);

	}

	return 0;
}