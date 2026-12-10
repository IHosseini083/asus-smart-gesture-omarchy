#pragma once

#include "osd/osd_backend.h"

namespace asg {

bool omarchy_osd_available();
bool show_omarchy_osd(const OsdEvent& event, const OsdConfig& cfg);

}  // namespace asg
