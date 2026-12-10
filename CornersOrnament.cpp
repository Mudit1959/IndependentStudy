#include "CornersOrnament.h"

CornersOrnament::CornersOrnament(Box* rb, float r, DirectX::XMFLOAT2 i) 
{
	renderBox = rb;
	size = DirectX::XMFLOAT2(1, r);
	inset = i;
	pos = DirectX::XMFLOAT2(0, 0);
	timePassed = 0;
	reached = false;
}

void CornersOrnament::Update()
{
	if (reached) { return; }
	if (timePassed < frameLength) { return; }

	timePassed = 0;
	
	a = pos.x < inset.x;
	b = pos.y < inset.y;
	reached = !a && !b;
	if (reached) { return; }

	pos.x += a ? 1 : 0;
	pos.y += b ? yIncrement : 0;
}

void CornersOrnament::Draw(float deltaTime) 
{
	opacityPercentage = (pos.x) / (inset.x );
	renderBox->DrawCornerOrnament(nullptr, pos, size, opacityPercentage);
	timePassed += deltaTime;
}