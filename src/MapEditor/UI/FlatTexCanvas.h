#pragma once

#include "AbstractTexCanvas.h"

namespace slade
{
class FlatTexCanvas : public AbstractTexCanvas
{
public:
	FlatTexCanvas(wxWindow* parent, string_view title);
protected:
	unsigned loadTexture(const string& name) override;
};
} // namespace slade
