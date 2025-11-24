#pragma once
#include<map>
#include<string>
#include<thread>
#include<Windows.h>
#define VIEW2D 1
#define VIEW3D 2

class ControlHandler;

namespace GraphicsHandler {
	struct Resolution {		
		int X;
		int Y;
		Resolution(int X = 0, int Y = 0);
		bool operator==(const Resolution& resA);
	};
	struct Node {
		Node* Right{};
		Node* Left{};
		HBITMAP renderFrame;
		Node(HBITMAP renderFrame, Node* Right = nullptr, Node* Left = nullptr);
	};
	struct Point3D {
		int X{};
		int Y{};
		int Z{};
		Point3D(int X, int Y, int Z);
	};
	class View {
	public:
		void ChangeViewPosition(int X, int Y);
		void ChangeViewSize(int width, int height);
		void ChangeViewFPS(int FPS);
		void AddNewRender();
		HBITMAP& GetOldestRender();	
		Resolution& GetViewResolution();
		std::thread& GetRenderThread();
		HWND GetViewHWND();
		HDC GetViewHDC();
		int GetViewFPS();
		virtual void Render() = 0;
	protected:
		View(std::string viewName, int X, int Y, int width = 0, int height = 0);
		class RenderBuffer {
		private:
			struct Node {
				//friend class RenderBuffer;
				//friend class View;
				Node* Right{};
				Node* Left{};
				HBITMAP renderFrame;
				Node(HBITMAP renderFrame, Node* Right = nullptr, Node* Left = nullptr);
			};
			Node* Head{};
			Node* Tail{};
			int size{};
			int Size() const;
		public:
			RenderBuffer() = default;
			void AddRenderFrame(HBITMAP renderFrame);
			Node& GetOldestFrame();
		};
		RenderBuffer viewBuffer = RenderBuffer();
	private:
		friend LRESULT CALLBACK Wnd_Proc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
		void CloseWindow();
		std::string viewName;
		int X{};
		int Y{};
		int FPS{};
		HWND viewWindow = NULL;
		HDC viewHDC = NULL;	
		std::thread renderThread;
		Resolution viewResolution;
	};
	class View2D : public View {
	public:
		friend View* CreateView(std::string viewName, int viewType, int x, int y, int width, int height);
		void SetViewMap(std::string fileName);
		HBITMAP GetTileMap();
		virtual void Render() override;
		void Render(HBITMAP& renderFrame);
	private:
		View2D(std::string viewName, int X, int Y, int width, int height);
		HBITMAP memoryTileMap = NULL;
	};
	class View3D : public View {
	public:		
		friend View* CreateView(std::string viewName, int viewType, int x, int y, int width, int height);
		virtual void Render() override;
	private:
		View3D(std::string viewName, int X, int Y, int width, int height);
	};
	void Initialize();
	View* CreateView(std::string viewName, int viewType, int x, int y, int width, int height);
};


