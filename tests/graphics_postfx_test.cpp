#include <windows.h>
#include <d3d9.h>
#include <cstdio>
#include <fstream>
#include <vector>

struct Vertex { float x,y,z,rhw; DWORD color; float u,v; };
int main()
{
	HWND window = CreateWindowA("STATIC", "", WS_OVERLAPPED, 0, 0, 32, 32, nullptr, nullptr, GetModuleHandle(nullptr), nullptr);
	IDirect3D9 *d3d = Direct3DCreate9(D3D_SDK_VERSION);
	if (!window || !d3d) return 1;
	D3DPRESENT_PARAMETERS pp = {};
	pp.Windowed = TRUE; pp.SwapEffect = D3DSWAPEFFECT_DISCARD; pp.hDeviceWindow = window;
	pp.BackBufferFormat = D3DFMT_X8R8G8B8; pp.BackBufferWidth = pp.BackBufferHeight = 32;
	IDirect3DDevice9 *dev = nullptr;
	if (FAILED(d3d->CreateDevice(0, D3DDEVTYPE_HAL, window, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &pp, &dev))) return 2;
	std::ifstream input("src/extras/shaders/obj/colourfilterVC_PS.cso", std::ios::binary | std::ios::ate);
	if (!input) return 3;
	std::streamsize bytes = input.tellg(); input.seekg(0);
	std::vector<DWORD> code((size_t(bytes) + 3) / 4);
	if (!input.read((char*)code.data(), bytes)) return 4;
	IDirect3DPixelShader9 *shader = nullptr;
	if (FAILED(dev->CreatePixelShader(code.data(), &shader))) return 5;
	IDirect3DTexture9 *texture = nullptr, *target = nullptr;
	IDirect3DSurface9 *surface = nullptr, *readback = nullptr;
	if (FAILED(dev->CreateTexture(32,32,1,0,D3DFMT_A8R8G8B8,D3DPOOL_MANAGED,&texture,nullptr)) ||
	    FAILED(dev->CreateTexture(32,32,1,D3DUSAGE_RENDERTARGET,D3DFMT_A8R8G8B8,D3DPOOL_DEFAULT,&target,nullptr))) return 6;
	D3DLOCKED_RECT lock = {};
	if (FAILED(texture->LockRect(0, &lock, nullptr, 0))) return 7;
	for (int y=0;y<32;y++) for (int x=0;x<32;x++)
		((DWORD*)((char*)lock.pBits+y*lock.Pitch))[x] = x>=12 && x<20 && y>=12 && y<20 ? 0xFFFFFFFF : 0xFF101010;
	texture->UnlockRect(0);
	target->GetSurfaceLevel(0, &surface);
	if (FAILED(dev->SetRenderTarget(0, surface))) return 8;
	dev->SetDepthStencilSurface(nullptr);
	dev->SetTexture(0, texture);
	dev->SetSamplerState(0,D3DSAMP_MINFILTER,D3DTEXF_POINT);
	dev->SetSamplerState(0,D3DSAMP_MAGFILTER,D3DTEXF_POINT);
	dev->SetRenderState(D3DRS_ZENABLE,FALSE);
	dev->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
	dev->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
	dev->SetFVF(D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1);
	dev->SetPixelShader(shader);
	float color[4]={0,0,0,0}, size[4]={1.0f/32,1.0f/32,31.5f/32,31.5f/32};
	dev->SetPixelShaderConstantF(10,color,1); dev->SetPixelShaderConstantF(11,size,1);
	Vertex quad[]={{-.5f,-.5f,.5f,1,0xFFFFFFFF,0,0},{31.5f,-.5f,.5f,1,0xFFFFFFFF,1,0},
	               {-.5f,31.5f,.5f,1,0xFFFFFFFF,0,1},{31.5f,31.5f,.5f,1,0xFFFFFFFF,1,1}};
	if (FAILED(dev->BeginScene())) return 9;
	HRESULT drawn=dev->DrawPrimitiveUP(D3DPT_TRIANGLESTRIP,2,quad,sizeof(Vertex));
	dev->EndScene(); if (FAILED(drawn)) return 10;
	if (FAILED(dev->CreateOffscreenPlainSurface(32,32,D3DFMT_A8R8G8B8,D3DPOOL_SYSTEMMEM,&readback,nullptr)) ||
	    FAILED(dev->GetRenderTargetData(surface,readback)) || FAILED(readback->LockRect(&lock,nullptr,D3DLOCK_READONLY))) return 11;
	auto pixel = [&](int x,int y) { return ((DWORD*)((char*)lock.pBits+y*lock.Pitch))[x] & 255; };
	unsigned dark=pixel(3,3), halo=pixel(9,16), bright=pixel(16,16);
	readback->UnlockRect();
	std::printf("dark=%u glow=%u bright=%u\n",dark,halo,bright);
	readback->Release(); surface->Release(); target->Release(); texture->Release(); shader->Release(); dev->Release(); d3d->Release(); DestroyWindow(window);
	return dark>=14 && dark<=18 && halo>dark && bright>=250 ? 0 : 12;
}
