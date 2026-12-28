#pragma once

#include "UI/Canvas/GL/GLCanvas.h"

namespace slade
{
class SideTexCanvas : public GLCanvas
{
public:
	SideTexCanvas(wxWindow* parent, string_view title);

	~SideTexCanvas() override = default;

	string texName() const { return texname_; }

	void setTexture(const string& tex);

	void draw() override;
private:
	unsigned texture_ = 0;
	string   texname_;
	string   title_;
};
} // namespace slade
