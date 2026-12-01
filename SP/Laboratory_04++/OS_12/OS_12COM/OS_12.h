#pragma once
#include "Interface.h"

class OS12: public IAdder, public IMultiplier
{
	public:
		OS12();
		~OS12();

		virtual HRESULT __stdcall QueryInterface(REFIID riid, void** ppvObject) override;
		virtual ULONG __stdcall AddRef() override;
		virtual ULONG __stdcall Release() override;

		virtual HRESULT __stdcall Add(const double x, const double y, double& z) override;
		virtual HRESULT __stdcall Sub(const double x, const double y, double& z) override;
		virtual HRESULT __stdcall Mul(const double x, const double y, double& z) override;
		virtual HRESULT __stdcall Div(const double x, const double y, double& z) override;
	
	private:
		volatile LONG m_referenceCount;
};