#pragma once

#include "Box.h"

const float fps = 30.0f;
class CornersOrnament
{
public:
	CornersOrnament(Box* rb, float r = 2.0f, DirectX::XMFLOAT2 i = DirectX::XMFLOAT2(20, 20));
	
	inline void SetRatio(float r) { size = DirectX::XMFLOAT2(1, r); }
	inline void ScaleWithWidth(float w) { size = DirectX::XMFLOAT2(w, size.y * w); }
	inline void SetInset(float x, float y) { inset = DirectX::XMFLOAT2(x, y); yIncrement = y / x; }
	
	void Draw(float deltaTime);
	void Update();

private:
	Box* renderBox;
	float timePassed;
	float yIncrement;
	bool reached, a, b;
	const float frameLength = 1/fps;
	float opacityPercentage;
	DirectX::XMFLOAT2 size;
	DirectX::XMFLOAT2 inset;
	DirectX::XMFLOAT2 pos;
	Microsoft::WRL::ComPtr<ID3D11ShaderResourceView> corner;
};

