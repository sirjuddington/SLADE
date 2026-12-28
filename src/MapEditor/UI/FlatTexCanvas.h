#pragma once

#include "UI/Canvas/GL/GLCanvas.h"

namespace slade
{
class FlatTexCanvas : public GLCanvas
{
public:
	FlatTexCanvas(wxWindow* parent);
	~FlatTexCanvas() override = default;

	string texName() const { return texname_; }
	void   setTexture(const string& texture);
	void   draw() override;

private:
	unsigned texture_ = 0;
	string   texname_;
};
} // namespace slade
