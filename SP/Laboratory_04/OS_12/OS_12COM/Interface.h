#pragma once
#include <objbase.h>


static const CLSID CLSID_OS12 = 
{
	0x1122aabb,
	0x2026,
	0x2006,
	{0x1f, 0x2e, 0x3d, 0x4c, 0x5b, 0x6a, 0x79, 0x88}
};


static const IID IID_IAdder =
{
	0xdd22cc88,
	0x4321, 
	0x1234,
	{ 0xac, 0xca, 0xac, 0xca, 0xac, 0xca, 0xac, 0xca }
};


static const IID IID_IMultiplier =
{ 
	0xcedababa,
	0x1111,
	0x2222,
	{ 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77 } 
};


interface IAdder : IUnknown
{
	virtual HRESULT __stdcall Add(const double x, const double y, double& z) = 0;
	virtual HRESULT __stdcall Sub(const double x, const double y, double& z) = 0;
};


interface IMultiplier : IUnknown
{
	virtual HRESULT __stdcall Mul(const double x, const double y, double& z) = 0;
	virtual HRESULT __stdcall Div(const double x, const double y, double& z) = 0;
};