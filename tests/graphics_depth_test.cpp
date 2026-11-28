#include <windows.h>
#include <d3d9.h>
#include <cstdio>

int main(int argc, char **argv)
{
	HWND window = CreateWindowA("STATIC", "", WS_OVERLAPPED, 0, 0, 64, 64, nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
	IDirect3D9 *d3d = Direct3DCreate9(D3D_SDK_VERSION);
	if (!window || !d3d) return 1;
	D3DPRESENT_PARAMETERS pp = {};
	pp.Windowed=TRUE; pp.SwapEffect=D3DSWAPEFFECT_DISCARD; pp.hDeviceWindow=window;
	pp.BackBufferFormat=D3DFMT_X8R8G8B8; pp.BackBufferWidth=pp.BackBufferHeight=64;
	pp.MultiSampleType=D3DMULTISAMPLE_4_SAMPLES; pp.EnableAutoDepthStencil=TRUE; pp.AutoDepthStencilFormat=D3DFMT_D24S8;
	IDirect3DDevice9 *dev=nullptr;
	UINT adapter = argc > 1 ? (UINT)atoi(argv[1]) : 0;
	HRESULT created = d3d->CreateDevice(adapter,D3DDEVTYPE_HAL,window,D3DCREATE_SOFTWARE_VERTEXPROCESSING,&pp,&dev);
	if (FAILED(created)) { std::printf("adapter %u device creation failed: %08lx\n",adapter,created); return 2; }
	IDirect3DTexture9 *texture=nullptr; IDirect3DSurface9 *color=nullptr,*depth=nullptr;
	if (FAILED(dev->CreateTexture(256,256,1,D3DUSAGE_RENDERTARGET,D3DFMT_X8R8G8B8,D3DPOOL_DEFAULT,&texture,nullptr)) ||
	    FAILED(dev->CreateDepthStencilSurface(256,256,D3DFMT_D24S8,D3DMULTISAMPLE_NONE,0,FALSE,&depth,nullptr))) return 3;
	texture->GetSurfaceLevel(0,&color);
	D3DSURFACE_DESC c={}, z={}; color->GetDesc(&c); depth->GetDesc(&z);
	if (FAILED(dev->SetRenderTarget(0,color)) || FAILED(dev->SetDepthStencilSurface(depth))) return 4;
	HRESULT cleared=dev->Clear(0,nullptr,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0,1.0f,0);
	std::printf("main=%d offscreen-color=%d offscreen-depth=%d clear=%08lx\n",int(pp.MultiSampleType),int(c.MultiSampleType),int(z.MultiSampleType),cleared);
	depth->Release(); color->Release(); texture->Release(); dev->Release(); d3d->Release(); DestroyWindow(window);
	return c.MultiSampleType==D3DMULTISAMPLE_NONE && z.MultiSampleType==D3DMULTISAMPLE_NONE && SUCCEEDED(cleared) ? 0 : 5;
}
