#include "framework/entities/hackeableobject.h"
#include "framework/utils.h"

#define MARGIN 30.f

void HackeableObject::render(float w, float h, float x, float y) {
	drawText(MARGIN + x, MARGIN + y + h*2, this->name, Vector3(1, 1, 1),2);
	int i = 0;
	for (const auto& child : this->accessibleObjects) {
		i += 30;
		child->render(w, h, x + MARGIN, y + i);
	}
}