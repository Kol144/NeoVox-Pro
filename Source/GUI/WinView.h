#pragma once
#include "Plugin/Plugin.h"
namespace nv::ui {
S::IPlugView* makeView(Plugin&);
DisplayOptions savedDisplay();
}
