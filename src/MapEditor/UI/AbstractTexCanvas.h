#pragma once

#include "UI/Canvas/GL/GLCanvas.h"

namespace slade
{
class AbstractTexCanvas : public GLCanvas
{
public:
	AbstractTexCanvas(wxWindow* parent, string_view title);

	~AbstractTexCanvas() override = default;

	string texName() const { return texname_; }

	void setTexture(const string& tex);

	void draw() override;
protected:
	virtual unsigned loadTexture(const string& name) = 0;
private:
	unsigned texture_ = 0;
	string   texname_;
	string   title_;
};
} // namespace slade
