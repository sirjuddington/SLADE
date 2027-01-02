#pragma once

#include "AbstractTexCanvas.h"

namespace slade
{
class SideTexCanvas : public AbstractTexCanvas
{
public:
	SideTexCanvas(wxWindow* parent, string_view title);
protected:
	unsigned loadTexture(const string& name) override;
};
} // namespace slade
